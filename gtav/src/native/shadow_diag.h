#pragma once
#include <cmath>
#include <cstdint>
#include <limits>

namespace gtav::native::shadow_diag {

inline int32_t QuantizedDepthBias(float offset, bool float24) {
  if (!std::isfinite(offset)) return 0;
  const bool negative = offset < 0.0f;
  const float scale = float24 ? float(1u << 21) : float((1u << 24) - 1);
  const double units = std::ceil(double(std::fabs(offset) * scale)) * (float24 ? 8.0 : 1.0);
  // Preserve signed rounding and D24FS8's eight-unit step at the limits.
  const int32_t limit = negative ? std::numeric_limits<int32_t>::min()
                                : std::numeric_limits<int32_t>::max() - (float24 ? 7 : 0);
  if (units >= std::abs(double(limit))) return limit;
  return int32_t(negative ? -units : units);
}

constexpr bool UseQuantizedBias(bool enabled, uint8_t list, uint32_t pitch) {
  // Local shadow pass reproduced at the vault. Leave outdoor cascades alone.
  return enabled && list == 12 && pitch == 320;
}

constexpr uint64_t kFloorVs = 0x66C2AF9F40401B8Bull;
constexpr uint64_t kFloorPs = 0xAF560FD364BC8388ull;
constexpr uint64_t kAdditionalFloorPs = 0x4D55E0B08C1D11C1ull;
constexpr uint32_t kPositionDecl = 0x002A23B9u;
constexpr uint32_t kFloorStride = 44;

struct FloorDraw {
  uint8_t list;
  uint64_t vs, ps;
  uint32_t primitive, indices, stride, position_decl;
  bool indexed;
};

constexpr uint32_t FloorGroup(const FloorDraw& d, uint32_t w0, uint32_t w1, uint32_t w2, uint32_t w5) {
  if (d.list != 18 || d.vs != kFloorVs || !d.indexed || d.primitive != 4 ||
      d.stride != kFloorStride || d.position_decl != kPositionDecl ||
      (w0 & 3u) != 2u || ((w5 >> 9) & 3u) != 1u)
    return 0;
  constexpr uint32_t k4x4 = 3u | (3u << 13), k128x128 = 127u | (127u << 13);
  constexpr uint32_t kBC1 = 18, kDXN = 49, kDXT5A = 59;
  const uint32_t size = w2 & 0x03FFFFFFu, format = w1 & 63u;
  if (d.ps == kAdditionalFloorPs)
    return d.indices == 6 && size == k4x4 && format == kDXT5A ? 4 : 0;
  if (d.ps != kFloorPs) return 0;
  if (d.indices == 12) return size == k4x4 && format == kDXN ? 1 : 0;
  if (d.indices != 6 || size != k128x128) return 0;
  if (format == kDXT5A) return 2;
  return format == kBC1 ? 3 : 0;
}

constexpr bool SuppressFloor(int mode, uint32_t group) {
  return group >= 1 && group <= 4 && (mode == 5 || mode == int(group));
}
}  // namespace gtav::native::shadow_diag
