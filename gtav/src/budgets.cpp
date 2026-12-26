// Adapted from LoLrD/gtav-nx v0.2.0. Stock physics by default.
#include "gtav_cutscene.h"
#include "gtav_guest.h"
#include "stage1_perf.h"
#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>
#include "stage2_audio.h"
#include "stage2_cancel.inl"
#include <algorithm>
#include <bit>
REX_EXTERN(__imp__sub_82D850E8);
REXCVAR_DEFINE_INT32(gtav_vehicle_budget_percent,100,"GTAV","Full vehicle simulation budget").range(30,100);
REXCVAR_DEFINE_INT32(gtav_ped_full_updates,0,"GTAV","Pedestrian update budget; 0 retains stock fidelity").range(0,35);
REXCVAR_DEFINE_INT32(gtav_engine_sounds_percent,100,"GTAV","Detailed vehicle audio budget").range(30,100);
namespace gtav {
using guest::Get;
inline uint32_t Load32(uint8_t* b,uint32_t a){return Get(b+a);}
inline void Store32(uint8_t* b,uint32_t a,uint32_t v){guest::Put(b+a,v);MarkCards(b,a,4);}
constexpr uint32_t kVehicleBudgets[3] = {0x83BA7BD0u, 0x83BA7BD4u, 0x83BA7BD8u};
constexpr uint32_t kGameVehicleBudgets[3] = {10, 20, 14};
uint32_t Share(uint32_t value, int32_t percent) { return std::max(1u, (value * uint32_t(percent) + 50u) / 100u); }
// Only own values we have written or that match the stock baseline.
void UpdateOwned(uint8_t* base,uint32_t addr,uint32_t stock,uint32_t desired,uint32_t& owned) {
  const auto current=Load32(base,addr);
  if (current!=stock && (!owned || current!=owned)) { owned=0; return; }
  if (current!=desired) Store32(base,addr,desired);
  owned=desired==stock?0:desired;
}
void ApplyOptionalBudgets(uint8_t* base,bool cutscene,bool managed) {
  static uint32_t owned[3]{};
  const int p= cutscene ? 0 : REXCVAR_GET(gtav_ped_full_updates);
  if (managed) return;
  const int a= cutscene ? 100 : REXCVAR_GET(gtav_engine_sounds_percent);
  if (!managed && (p || owned[0])) UpdateOwned(base,0x8390D2E0u,std::bit_cast<uint32_t>(35.f),
      std::bit_cast<uint32_t>(p ? float(p) : 35.f),owned[0]);
  if (a != 100 || owned[1] || owned[2]) {
    UpdateOwned(base,0x838EC12Cu,5,Share(5,a),owned[1]);
    UpdateOwned(base,0x838ECD64u,8,Share(8,a),owned[2]);
  }
}
}
// One writer for managed profiles. Only touch a complete stock tuple or
// our own previous tuple. Never multiply an already reduced limit.
void gtav::stage1::ApplyFrameBudgets(uint8_t* base,bool movie) {
  // Engine voices use the same frame boundary as pedestrians. Restore only
  // limits that are stock or still contain our last write.
  static uint32_t engines[2]{};
  const int audio=movie ? 100 : REXCVAR_GET(gtav_engine_sounds_percent);
  UpdateOwned(base,0x838EC12Cu,5,Share(5,audio),engines[0]);
  UpdateOwned(base,0x838ECD64u,8,Share(8,audio),engines[1]);
  static uint32_t pedOwned=0;
  const int ped=movie ? 0 : REXCVAR_GET(gtav_ped_full_updates);
  UpdateOwned(base,0x8390D2E0u,std::bit_cast<uint32_t>(35.f),
              std::bit_cast<uint32_t>(ped>0 ? float(ped) : 35.f),pedOwned);
  static uint32_t last[3]{};
  bool stock=true,ours=last[0]!=0;
  for (int i=0;i<3;++i) {
    const auto value=Load32(base,kVehicleBudgets[i]);
    stock &= value==kGameVehicleBudgets[i];
    ours &= value==last[i];
  }
  if (!stock && !ours) { last[0]=0;return; }
  const int pct=movie ? 100 : REXCVAR_GET(gtav_vehicle_budget_percent);
  for (int i=0;i<3;++i) {
    const auto target=Share(kGameVehicleBudgets[i],pct);
    if (target!=(stock ? kGameVehicleBudgets[i] : last[i]))
      Store32(base,kVehicleBudgets[i],target);
    last[i]=pct<100 ? target : 0;
  }
}
REX_HOOK_RAW(sub_82D850E8) {
  __imp__sub_82D850E8(ctx, base);
  const int32_t percent = REXCVAR_GET(gtav_vehicle_budget_percent);
  const bool cutscene=gtav::CutscenePlaying(base);
  const bool managed=gtav::stage1::active.load(std::memory_order_acquire);
  gtav::ApplyOptionalBudgets(base,cutscene,managed);
  if (managed) return;
  if (percent >= 100 || cutscene) return;
  for (int i = 0; i < 3; ++i)
    if (gtav::Load32(base, gtav::kVehicleBudgets[i]) != gtav::kGameVehicleBudgets[i]) return;
  for (int i = 0; i < 3; ++i)
    gtav::Store32(base, gtav::kVehicleBudgets[i], gtav::Share(gtav::kGameVehicleBudgets[i], percent));
}

