#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <rex/graphics/pipeline/texture/util.h>
namespace gtav::native {
inline void CopyResolveTexels(uint8_t* to, const uint8_t* from, uint32_t width, uint32_t height,
                              uint32_t pitch, uint32_t bpp, bool linear) {
  if (width == pitch && !(height & 31)) {
    std::memcpy(to, from, (size_t(pitch) * height) << bpp);
    return;
  }
  const uint32_t run_texels = std::clamp(16u >> bpp, 1u, 8u);
  for (uint32_t y = 0; y < height; ++y) {
    if (linear) {
      const size_t at = (size_t(y) * pitch) << bpp;
      std::memcpy(to + at, from + at, size_t(width) << bpp);
      continue;
    }
    for (uint32_t x = 0; x < width;) {
      const uint32_t n = std::min(width-x, run_texels-(x&(run_texels-1)));
      const size_t at = size_t(rex::graphics::texture_util::GetTiledOffset2D(x,y,pitch,bpp));
      std::memcpy(to+at, from+at, size_t(n)<<bpp);
      x+=n;
    }
  }
}
}
