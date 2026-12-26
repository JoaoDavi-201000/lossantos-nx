#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>

#include <atomic>
#include <chrono>
#include <cstring>
#if defined(__SWITCH__) && defined(__aarch64__)
#include "v102_ramp.h"
REXCVAR_DECLARE(bool, gtav_native_rewrites);
REXCVAR_DECLARE(int32_t, gtav_nr_check);
#endif

REXCVAR_DEFINE_BOOL(gtav_audio_diag, false, "GTAV", "Log how often the game's audio mixer runs");
REXCVAR_DEFINE_BOOL(gtav_audio_reverb, true, "GTAV", "Run the game's reverb effect (off: its send buffers are silenced)");

namespace {
std::atomic<uint64_t> g_mix{0}, g_mix_silent{0};
std::chrono::steady_clock::time_point g_last = std::chrono::steady_clock::now();

void Report() {
  const auto now = std::chrono::steady_clock::now();
  const double s = std::chrono::duration<double>(now - g_last).count();
  if (s < 10.0) return;
  g_last = now;
  REXLOG_INFO("[audio-dsp] per second: mix {:.0f} ({:.0f} with zero gain)", g_mix.exchange(0) / s,
              g_mix_silent.exchange(0) / s);
}
}  // namespace

REX_EXTERN(__imp__sub_831B5F98);
REX_HOOK_RAW(sub_831B5F98) {
  bool silent = true;
  for (int i = 0; i < 4; ++i) silent &= ctx.v1.u32[i] == 0 && ctx.v2.u32[i] == 0;
  if (REXCVAR_GET(gtav_audio_diag)) {
    g_mix.fetch_add(1, std::memory_order_relaxed);
    if (silent) g_mix_silent.fetch_add(1, std::memory_order_relaxed);
    Report();
  }
  if (!silent) {
#if defined(__SWITCH__) && defined(__aarch64__)
    const uint32_t src=ctx.r3.u32,dst=ctx.r4.u32;
    if (REXCVAR_GET(gtav_native_rewrites) && !REXCVAR_GET(gtav_nr_check) &&
        gtav::v102::RampEligible(src,dst)) {
      ctx.fpscr.enableFlushMode();
      gtav::v102::Ramp(base+src,base+dst,ctx.v1.f32,ctx.v2.f32);
#if defined(REX_STORE_CARDS)
      for(uint32_t page=dst>>12;page<=uint32_t((uint64_t(dst)+1023)>>12);++page) base[page]=0;
#endif
      return;
    }
#endif
    __imp__sub_831B5F98(ctx, base);
    return;
  }
  ctx.v0 = ctx.v1;
  ctx.r9.u64 = 16;
  ctx.r10.u64 = ctx.r3.u64 + 256;
  ctx.r11.u64 = ctx.r4.u64 + 1024;
  ctx.ctr.u64 = 0;
}

REX_EXTERN(__imp__sub_831FBD48);
REX_HOOK_RAW(sub_831FBD48) {
  const uint32_t effect = ctx.r3.u32;
  uint32_t active;
  std::memcpy(&active, base + effect + 2416, 4);
  if (REXCVAR_GET(gtav_audio_reverb) || base[effect + 2428] != 0 || active == 0) {
    __imp__sub_831FBD48(ctx, base);
    return;
  }
  for (uint32_t i = 0; i < 4; ++i) {
    uint32_t buffer;
    std::memcpy(&buffer, base + ctx.r4.u32 + i * 4, 4);
    std::memset(base + __builtin_bswap32(buffer), 0, 1024);
  }
}
