#pragma once
#include <atomic>
#include <cstdint>
#include <string_view>

namespace gtav::stage1 {
// Identifies the packaged Fix12B templates after legacy-key removal. A renamed
// or edited profile is opt-out. Never rewrite the copy on the SD card.
inline uint64_t TemplateId(std::string_view text) {
  if (text.starts_with("\xef\xbb\xbf")) text.remove_prefix(3);
  while (!text.empty() && (text.back()=='\r'||text.back()=='\n')) text.remove_suffix(1);
  uint64_t id=14695981039346656037ull;
  for (unsigned char c:text) if (c!='\r') id=(id^c)*1099511628211ull;
  return id;
}
inline bool Managed(std::string_view name,std::string_view text) {
  if (name=="@S01") return text.empty();
  if (name=="Equilibrio.toml") return TemplateId(text)==0x192f417800b502bcull;
  if (name=="Equilibrio - NX Combinado.toml") return TemplateId(text)==0x01df9bc882f407bbull;
  if (name=="Performance.toml") return TemplateId(text)==0xb1f2ac860468fc73ull;
  return false;
}
// Config priority is below command line, environment and saved pause overrides.
// All supported templates have vehicle density <= 0.50 at startup.
inline constexpr std::string_view defaults=R"PERF(
gtav_ped_full_updates = 12
gtav_vehicle_budget_percent = 60
gtav_ambient_traffic = false
gtav_native_stats = false
gtav_diag_pass_sample_frames = 0
gtav_shadow_scale = 0.75
)PERF";
inline std::atomic<bool> active{false};
inline bool SummaryDue(bool reduced,double seconds,uint32_t frames) {
  // Two pacing samplers each hold 256 entries. Flush early even at uncapped rates.
  return seconds >= (reduced ? 3.0 : 1.0) || (reduced && frames>=240);
}
// GET_FRAME_COUNT, sub_82C876A8 in this build, reads 0x83DE0000 - 9240 + 4.
inline constexpr uint32_t frameCounter=0x83DDDBECu;
struct FramePolicy {
  uint32_t frame=0;
  bool seen=false;
  bool shadowOwned=false;
  bool Begin(uint32_t index) {
    if (seen && frame==index) return false;
    frame=index;
    seen=true;
    return true;
  }
  // Return 0 for no command, 1 for one reset, or a scale to renew this frame.
  float Shadow(float scale,bool movie) {
    if (!movie && scale>0.f && scale<1.f) { shadowOwned=true;return scale; }
    if (!shadowOwned) return 0.f;
    shadowOwned=false;
    return 1.f;
  }
};
void ApplyFrameBudgets(uint8_t* base,bool movie);
}
