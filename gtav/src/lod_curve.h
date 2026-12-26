#pragma once
#include <cmath>
#include <cstdint>

namespace lodfix {
constexpr float protected_distance = 100.0f; // Guest distance units, experimental.
inline float protection_distance(double units) {
    return std::isfinite(units) && units >= 0 && units <= 8192
        ? static_cast<float>(units) : protected_distance;
}
inline float threshold(float factor, float units, float margin, float native,
                       uint32_t table_offset, float scale, float radius = protected_distance) {
    if (!(scale > 0 && scale < 1) || table_offset > 24 || (table_offset & 3)
        || !(units > 0 && units < 8191) || !(factor > 0) || !std::isfinite(native))
        return native;
    const float distance = factor * units;
    if (!(distance > radius) || !std::isfinite(distance))
        return native;
    return std::fma(scale, distance - radius, radius) + margin;
}
}
