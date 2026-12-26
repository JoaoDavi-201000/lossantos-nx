#pragma once
#include <cstdint>
// Keep a held face button from becoming a new press across a layout change.
struct SwitchFaceTransition {
  uint64_t previous=0, blocked=0;
  bool swapped=false;
  uint64_t Filter(uint64_t held, uint64_t faces, bool next) {
    if(next!=swapped) blocked|=previous;
    swapped=next;
    previous=held&faces;
    blocked&=previous;
    return held&~blocked;
  }
};
