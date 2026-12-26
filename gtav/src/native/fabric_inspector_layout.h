#pragma once

#include <algorithm>
#include <cstdint>

namespace fabric_inspector {

inline constexpr uint64_t kBudget = 32u << 20;

struct Region {
  uint32_t x, y, width, height, row_texels;
  uint64_t offset, size;
};

constexpr Region Plan(uint32_t width, uint32_t height, uint32_t block_width,
                      uint32_t block_bytes, bool screen, bool final, uint64_t used) {
  const uint64_t budget = final ? kBudget : kBudget - (3u << 20);
  if (!width || !height || (block_width != 1 && block_width != 4) ||
      !block_bytes || block_bytes > 16 || (block_bytes & (block_bytes - 1)) ||
      used > budget || (screen && block_width != 1) ||
      (!screen && (width > 512 || height > 512))) return {};
  const uint32_t w = screen ? std::min(width, 640u) : width;
  const uint32_t h = screen ? std::min(height, 360u) : height;
  const uint32_t row_bytes = (((w + block_width - 1) / block_width) * block_bytes + 63u) & ~63u;
  const uint64_t size = uint64_t(row_bytes) * ((h + block_width - 1) / block_width);
  const uint64_t offset = (used + 255u) & ~255ull;
  if (offset + size > budget) return {};
  return {(width - w) / 2, (height - h) / 2, w, h, row_bytes / block_bytes * block_width, offset, size};
}

constexpr int DrawGroup(uint32_t draw_list, uint64_t ps, uint32_t indices) {
  if (draw_list != 18) return -1;
  if (ps == 0x80C9315790BC7CB7ull) {
    if (indices == 13023) return 0;
    if (indices == 8925) return 1;
  }
  if (ps == 0xAF560FD364BC8388ull) {
    if (indices == 6330) return 2;
    if (indices == 5265) return 3;
  }
  return -1;
}

} // namespace fabric_inspector
