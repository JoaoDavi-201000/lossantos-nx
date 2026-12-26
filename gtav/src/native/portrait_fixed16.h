#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>

namespace gtav::native::portrait {

constexpr uint64_t kCompressor = 0x79ADDC94809F8033ull;
constexpr uint64_t kConsumer = 0xD1A3920B7F80DF06ull;
constexpr uint32_t kFixed16Guest = 26;
constexpr uint32_t kBC1Guest = 18;
constexpr uint32_t kMaxSide = 32;

constexpr int ExponentBias(uint32_t bits) {
  const int bias = int(bits & 63);
  return bias < 32 ? bias : bias - 64;
}

// The host resolve and its DXT1 view describe the same bytes in different units.
constexpr bool IncompatibleFixed16Alias(uint32_t fetch_format, uint32_t w, uint32_t h,
                                        uint32_t resolve_format, uint32_t rw, uint32_t rh) {
  return fetch_format == kBC1Guest && resolve_format == kFixed16Guest &&
         rw && rh && rw <= kMaxSide && rh <= kMaxSide && w == rw * 4 && h == rh * 4;
}

struct Layout {
  uint32_t x, y, width, height, pitch, endian;
  bool tiled;
  int word_shift = 0;

  size_t Offset(uint32_t column, uint32_t row) const {
    const uint32_t sx = x + column, sy = y + row;
    if (!tiled) return (size_t(sy) * pitch + sx) * 8;
    // Xenos 2D tiled address. Here one texel is a four-word Fixed16 block (8 bytes).
    const uint32_t macro = ((sx >> 5) + (sy >> 5) * ((pitch + 31) >> 5)) << 10;
    const uint32_t micro = ((sx & 7) + ((sy & 14) << 2)) << 3;
    const uint32_t offset = macro + ((micro & ~15u) << 1) + (micro & 15) + ((sy & 1) << 4);
    return ((offset & ~511u) << 3) + ((sy & 16) << 7) + ((offset & 448) << 2) +
           (((((sy & 8) >> 2) + (sx >> 3)) & 3) << 6) + (offset & 63);
  }

  size_t RequiredBytes() const {
    if (!width || !height || width > kMaxSide || height > kMaxSide ||
        x > kMaxSide - width || y > kMaxSide - height || pitch > 16384 ||
        width + x > pitch || endian > 3 || word_shift < -22 || word_shift > 9)
      return 0;
    size_t end = 0;
    for (uint32_t row = 0; row < height; ++row)
      for (uint32_t column = 0; column < width; ++column)
        end = std::max(end, Offset(column, row) + 8);
    return end;
  }
};

inline uint16_t Fixed16Word(float value, int shift = 0) {
  if (!std::isfinite(value)) return 0;
  return uint16_t(std::lround(std::clamp(std::ldexp(value, shift), -32768.0f, 32767.0f)));
}

inline bool StoreBlocks(const Layout& layout, std::span<const uint8_t> rgba32f,
                        size_t row_bytes, std::span<uint8_t> guest) {
  const size_t required = layout.RequiredBytes();
  if (!required || guest.size() < required || row_bytes < size_t(layout.width) * 16 ||
      row_bytes > rgba32f.size() / layout.height)
    return false;
  for (uint32_t row = 0; row < layout.height; ++row)
    for (uint32_t column = 0; column < layout.width; ++column) {
      float samples[4];
      std::memcpy(samples, rgba32f.data() + row * row_bytes + column * 16, sizeof(samples));
      uint8_t block[8];
      for (size_t c = 0; c < 4; ++c) {
        const uint16_t word = Fixed16Word(samples[c], layout.word_shift);
        block[c * 2] = uint8_t(word);
        block[c * 2 + 1] = uint8_t(word >> 8);
      }
      constexpr unsigned kEndianXor[4] = {0, 1, 3, 2};
      uint8_t* dst = guest.data() + layout.Offset(column, row);
      for (unsigned b = 0; b < 8; ++b)
        dst[b] = block[b ^ kEndianXor[layout.endian]];
    }
  return true;
}

}  // namespace gtav::native::portrait

