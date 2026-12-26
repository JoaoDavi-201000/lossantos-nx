// LoLrD/gtav-nx 05deb66, GPL-3.0. TU27 adaptation, see NOTICE-NX.
#include "gtav_cards.h"
#include "gtav_cutscene.h"
#include "stage1_perf.h"
#include "opt12/bridge.h"

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>

#include <algorithm>
#include <atomic>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>

REXCVAR_DEFINE_INT32(gtav_shadow_cascade3_every,1,"GTAV","Far cascade only; 1=stock, 2=alternate").range(1,2);
REXCVAR_DEFINE_INT32(gtav_early_reflection_every,1,"GTAV","Prepare reflection every 1 or 2 frames").range(1,2);
REXCVAR_DEFINE_INT32(gtav_reflection_near_m,0,"GTAV","Detailed reflections; zero keeps original").range(0,1000);
REXCVAR_DEFINE_INT32(gtav_reflection_far_m,0,"GTAV","Silhouettes; zero keeps original").range(0,4000);
REXCVAR_DECLARE(bool,gtav_reflection_draws);
namespace {
inline uint32_t FrameIndex(const uint8_t* base) {
 uint32_t v;std::memcpy(&v,base+gtav::stage1::frameCounter,4);return __builtin_bswap32(v);
}
using gtav::MarkCards;

constexpr uint32_t kCsmBase = 0x83AEA730u;
constexpr uint32_t kCascade3Center = 4176u;
constexpr uint32_t kReflParaboloidCb = 0x8270B048u;

inline uint32_t LoadBe32(const uint8_t* base, uint32_t ea) {
  uint32_t v;
  std::memcpy(&v, base + ea, 4);
  return __builtin_bswap32(v);
}

inline void StoreBe32(uint8_t* base, uint32_t ea, uint32_t v) {
  v = __builtin_bswap32(v);
  std::memcpy(base + ea, &v, 4);
  MarkCards(base, ea, 4);
}

constexpr uint32_t kCascadePhase = 0;
constexpr uint32_t kReflectionPhase = 1;

bool SkipThisFrame(int32_t every, uint32_t phase, uint32_t& age,const uint8_t* base) {
  const uint32_t n = uint32_t(every);
  if (FrameIndex(base) % n == phase % n) return false;
  return ++age < 2 * n;
}

float LoadBeF32(const uint8_t* p) {
  uint32_t v;
  std::memcpy(&v, p, 4);
  return std::bit_cast<float>(__builtin_bswap32(v));
}

void StoreBeF32(uint8_t* p, float f) {
  const uint32_t v = __builtin_bswap32(std::bit_cast<uint32_t>(f));
  std::memcpy(p, &v, 4);
}

void TurnOffsetWithSun(const uint8_t* old_axes, const uint8_t* new_axes, const uint8_t* old_center,
                       const uint8_t* scale, uint8_t* offset) {
  double world[3]{};
  for (int k = 0; k < 3; ++k)
    for (int i = 0; i < 3; ++i) world[k] += double(LoadBeF32(old_center + 4 * i)) * LoadBeF32(old_axes + 16 * k + 4 * i);
  for (int i = 0; i < 3; ++i) {
    double center = 0.0;
    for (int k = 0; k < 3; ++k) center += world[k] * LoadBeF32(new_axes + 16 * k + 4 * i);
    const double moved = (double(LoadBeF32(old_center + 4 * i)) - center) * LoadBeF32(scale + 4 * i);
    StoreBeF32(offset + 4 * i, float(LoadBeF32(offset + 4 * i) + moved));
  }
}

float MaxFloatDiffBe(const uint8_t* a, const uint8_t* b, uint32_t count) {
  float m = 0.0f;
  for (uint32_t i = 0; i < count; ++i) {
    uint32_t ua, ub;
    std::memcpy(&ua, a + i * 4u, 4);
    std::memcpy(&ub, b + i * 4u, 4);
    ua = __builtin_bswap32(ua);
    ub = __builtin_bswap32(ub);
    float fa, fb;
    std::memcpy(&fa, &ua, 4);
    std::memcpy(&fb, &ub, 4);
    if(!std::isfinite(fa)||!std::isfinite(fb))return 1000.f;
    m = std::max(m, std::fabs(fa - fb));
  }
  return m;
}

thread_local uint32_t g_c3_age = 0;
thread_local uint64_t g_c3_full_frame = 0;
thread_local bool g_c3_valid = false;
thread_local uint8_t g_c3_sun_rot[48]{};
thread_local uint8_t g_c3_scale[16]{};
thread_local uint8_t g_c3_offset[16]{};
thread_local uint8_t g_c3_center[16]{};

thread_local uint32_t g_refl_age = 0;
thread_local uint64_t g_refl_full_frame = 0;
thread_local bool g_refl_primed = false;
thread_local bool t_skip_reflection = false;

thread_local uint32_t previousViewport=0;
thread_local const uint8_t* owner=nullptr;
thread_local const uint8_t* reflectionOwner=nullptr;
}
namespace gtav::rates {
void Cascade(PPCContext& ctx,uint8_t* base,Original run) {
  const int32_t every = REXCVAR_GET(gtav_shadow_cascade3_every);
  if (every != 2 || !ctx.r3.u32 || ctx.r3.u32>0xfffff000u) {
    g_c3_valid = false;
    run(ctx, base);
    return;
  }
  const uint32_t slot = LoadBe32(base, kCsmBase + 20832u) ^ 1u;
  if(slot>1){g_c3_valid=false;run(ctx,base);return;}
  const uint32_t r29 = kCsmBase + 3040u + slot * 4752u;
  const uint32_t phase = ctx.r3.u32;
  const bool enabled =
      int32_t(LoadBe32(base, phase + 20u)) != -1 && base[kCsmBase + 2209u] != 0 && base[kCsmBase + 2211u] == 0;
  const uint32_t num_cascades = LoadBe32(base, r29 + 4720u);
  const uint32_t draw_limit = LoadBe32(base, kCsmBase + 2692u);
  if (!enabled || gtav::CutscenePlaying(base) || num_cascades != 4u || draw_limit < 4u) {
    g_c3_valid = false;
    run(ctx, base);
    return;
  }
  const uint8_t* cur_rot = base + r29 + 80u;
  const uint8_t* cur_scale = base + r29 + 192u;
  const uint8_t* cur_offset = base + r29 + 256u;
  const bool continuous = g_c3_valid && owner==base && uint32_t(FrameIndex(base)-g_c3_full_frame)==1 && MaxFloatDiffBe(cur_rot, g_c3_sun_rot, 12) < 0.002f &&
                          MaxFloatDiffBe(cur_scale, g_c3_scale, 4) < 0.02f &&
                          MaxFloatDiffBe(cur_offset, g_c3_offset, 4) < 0.25f;
  const bool skip = continuous && SkipThisFrame(every, kCascadePhase, g_c3_age,base);
  if (!skip) {
    std::memcpy(g_c3_sun_rot, cur_rot, sizeof(g_c3_sun_rot));
    std::memcpy(g_c3_scale, cur_scale, sizeof(g_c3_scale));
    std::memcpy(g_c3_offset, cur_offset, sizeof(g_c3_offset));
    std::memcpy(g_c3_center, base + r29 + kCascade3Center, sizeof(g_c3_center));
    owner=base;
    g_c3_valid = true;
    g_c3_age = 0;
    g_c3_full_frame = FrameIndex(base);
    run(ctx, base);
    return;
  }

  uint8_t offset[16];
  std::memcpy(offset, g_c3_offset, sizeof(offset));
  TurnOffsetWithSun(g_c3_sun_rot, cur_rot, g_c3_center, g_c3_scale, offset);
  if(MaxFloatDiffBe(offset,cur_offset,4)>=0.25f){g_c3_valid=false;run(ctx,base);return;}
  std::memcpy(base + r29 + 192u, g_c3_scale, 16);
  std::memcpy(base + r29 + 256u, offset, 16);
  MarkCards(base, r29 + 192u, 80);
  StoreBe32(base, r29 + 4720u, 3u);
  run(ctx, base);
  StoreBe32(base, r29 + 4720u, num_cascades);
}

void Reflection(PPCContext& ctx,uint8_t* base,Original run) {
  struct Restore{bool old;~Restore(){t_skip_reflection=old;}} restore{t_skip_reflection};
  t_skip_reflection=false;
  const int32_t every = REXCVAR_GET(gtav_reflection_draws)?REXCVAR_GET(gtav_early_reflection_every):1;
  if (every != 2 || !ctx.r3.u32 || ctx.r3.u32>0xfffff000u) {
    g_refl_primed = false;
    t_skip_reflection = false;
    run(ctx, base);
    return;
  }
  const uint32_t phase = ctx.r3.u32;
  const bool frozen = base[0x83AC9ECEu] != 0 && LoadBe32(base, 0x839164D8u) == 0;
  const uint32_t viewport_obj = LoadBe32(base, phase + 996u);
  const bool active = !frozen && int32_t(LoadBe32(base, phase + 20u)) != -1 && viewport_obj != 0 && viewport_obj<=0xfffff000u &&
                      (base[viewport_obj + 1172u] & 0x80u) != 0;
  if (!active || gtav::CutscenePlaying(base)) {
    g_refl_primed = false;
    t_skip_reflection = false;
    run(ctx, base);
    return;
  }
  if (g_refl_primed && previousViewport==viewport_obj && reflectionOwner==base && uint32_t(FrameIndex(base)-g_refl_full_frame)==1 && SkipThisFrame(every, kReflectionPhase, g_refl_age,base)) {
    t_skip_reflection = true;
  } else {
    previousViewport=viewport_obj;reflectionOwner=base;
    g_refl_primed = true;
    g_refl_age = 0;
    g_refl_full_frame = FrameIndex(base);
    t_skip_reflection = false;
  }
  run(ctx, base);
  t_skip_reflection = false;
}


bool SkipCube(){return t_skip_reflection;}
bool SkipMap(uint32_t which){return t_skip_reflection && which==kReflParaboloidCb;}
void Clamp(uint8_t* base,uint32_t frame){
 if (!frame||frame>0xfffff000u||gtav::CutscenePlaying(base)||!REXCVAR_GET(gtav_reflection_draws))return;
 const int near=REXCVAR_GET(gtav_reflection_near_m),far=REXCVAR_GET(gtav_reflection_far_m);
 auto cap=[&](uint32_t word,int n){
   const uint32_t at=frame+4*word;
   const float f=LoadBeF32(base+at);
   if(n>0&&std::isfinite(f)&&f>float(n))StoreBe32(base,at,std::bit_cast<uint32_t>(float(n)));
 };
 cap(338,near);cap(340,far);
}
}
#include "streams.inl"
