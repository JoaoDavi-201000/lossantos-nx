#pragma once
#include <atomic>
namespace gtav::winter {
inline std::atomic_bool outdoors{false};
inline bool shade(bool paused,bool overlay){
 return !paused&&!overlay&&outdoors.load(std::memory_order_relaxed);
}
}
