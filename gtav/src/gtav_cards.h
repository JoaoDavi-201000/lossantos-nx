#pragma once
#include <cstring>
#include <cstdint>
namespace gtav {
inline void MarkCards(uint8_t* base, uint32_t a, uint32_t n) {
#if defined(REX_STORE_CARDS)
  if (!n) return;
  const uint32_t first = a >> 12, last = uint32_t((uint64_t(a) + n - 1) >> 12);
  if (first == last)
    base[first] = 0;
  else
    std::memset(base + first, 0, last - first + 1);
#endif
}
}
