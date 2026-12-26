#pragma once

#include <array>
#include <chrono>
#include <cstdint>

namespace gtav::native {

// One sample per present. Keep the last boundary at or before the cutoff
// so the numerator counts exactly the intervals in the denominator.
class HudFpsWindow {
 public:
  using Time = std::chrono::steady_clock::time_point;
  void Reset() { head_ = size_ = 0; }

  uint32_t Update(Time now, bool fresh, bool complete, int mode) {
    Sample next{now, 0, 0};
    if (size_) {
      const Sample& last = samples_[(head_ + size_ - 1) % kCapacity];
      if (now <= last.time) {
        Reset();
      } else {
        next.fresh = last.fresh + unsigned(fresh);
        next.complete = last.complete + unsigned(complete);
      }
    }
    const auto cutoff = now - std::chrono::milliseconds(200);
    while (size_ > 1 && (size_ == kCapacity ||
                         samples_[(head_ + 1) % kCapacity].time <= cutoff)) {
      head_ = (head_ + 1) % kCapacity;
      --size_;
    }
    samples_[(head_ + size_) % kCapacity] = next;
    if (++size_ < 2) return 0;
    const Sample& first = samples_[head_];
    const uint32_t frames = mode == 1 ? next.fresh - first.fresh :
                            mode == 2 ? next.complete - first.complete : size_ - 1;
    const double seconds = std::chrono::duration<double>(now - first.time).count();
    return static_cast<uint32_t>(frames / seconds + 0.5);
  }

 private:
  struct Sample {
    Time time;
    uint32_t fresh, complete;
  };
  static constexpr unsigned kCapacity = 64;
  std::array<Sample, kCapacity> samples_{};
  unsigned head_ = 0, size_ = 0;
};

}  // namespace gtav::native
