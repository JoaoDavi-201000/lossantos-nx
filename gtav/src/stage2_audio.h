// TU27 audio adaptation, based on LoLrD/gtav-nx v0.3.0, GPL-3.0.
// See src/gtav/cmake/audio_schedule.py for the exact guest integration points.
#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <string_view>
#include "gtav_cutscene.h"
#include "stage1_perf.h"

namespace gtav::audio2 {
inline constexpr std::string_view defaults=R"CFG(
gtav_engine_sounds_percent = 40
gtav_audio_controller_ms = 33
)CFG";
inline constexpr uint32_t original=15, tick=33, window=2*tick, delay=tick+12;
inline std::atomic<bool> scheduled{false};
inline bool Enabled(const uint8_t* base) {
  return scheduled.load(std::memory_order_relaxed) && !CutscenePlaying(base);
}
inline uint32_t Read(const uint8_t* base,uint32_t at) {
  uint32_t word;
  std::memcpy(&word,base+at,sizeof(word));
  return __builtin_bswap32(word);
}
// Only the two aircraft loads get the long-range value. Other readers never
// see a temporary change to the global vehicle range.
inline uint32_t AircraftRange(const uint8_t* base,uint32_t originalAddress) {
  return originalAddress==0x838ecd5cu && stage1::active.load(std::memory_order_relaxed) &&
         !CutscenePlaying(base) && Read(base,0x838ecd64u)<8 ? 0x838ecd74u : originalAddress;
}
constexpr uint32_t Horizon(uint32_t period) {
  return std::clamp<uint32_t>(std::min(period,window)*4,original,2*window-original);
}
constexpr uint32_t Align(uint32_t elapsed,uint32_t start) {
  const auto distance=start-elapsed;
  return distance<=window ? start : elapsed;
}
inline thread_local struct Timing {
  uint32_t ready=0,late=0,worst=0,cancelled=0;
} timing;
inline void Late(uint32_t elapsed,uint32_t start) {
  auto diff=elapsed-start;
  ++timing.ready;
  timing.late+=diff>2;
  timing.worst=std::max(diff,timing.worst);
}
inline bool Starts(uint32_t wait) {
  if(wait>window)return false;
  ++timing.ready;
  return true;
}
constexpr bool Stopping(uint8_t state,uint8_t flags) {
  return (state&8) || ((state&16) && (flags&64) && !(flags&32));
}
}
