#pragma once
#include <cstdint>

namespace gtav::native::lodfix_v2 {
constexpr uint64_t candidate_vs = 0x49CD0CC3ED116BB1ull;
constexpr uint64_t candidate_ps = 0x6CF5AEFAC1AE0E8Eull;
constexpr uint32_t candidate_group = 6;

struct DrawSignature {
  uint32_t list, primitive, index_count, vertex_bytes;
  uint64_t vs, ps;
  bool indexed, index32;
};

constexpr bool Matches(const DrawSignature& d, uint32_t w0, uint32_t w1, uint32_t w2, uint32_t w5) {
  return d.list == 18 && d.vs == candidate_vs && d.ps == candidate_ps &&
         d.indexed && !d.index32 && d.primitive == 4 &&
         d.index_count == 555 && d.vertex_bytes == 3288 &&
         (w0 & 3u) == 2u && ((w5 >> 9) & 3u) == 1u &&
         (w1 & 63u) == 18 && (w2 & 0x03FFFFFFu) == (255u | (255u << 13));
}

constexpr bool Suppress(int mode, uint32_t group) {
  return mode == 6 && group == candidate_group;
}
}
