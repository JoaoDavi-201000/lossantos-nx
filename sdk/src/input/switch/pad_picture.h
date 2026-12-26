#pragma once
#include <cstdint>
namespace pad_picture {
enum Style : uint8_t { Unknown, Portable, Grip, Pro };
constexpr Style Select(Style last, bool handheld, Style external, bool handInput, bool extInput) {
  if (!handheld) return external == Unknown ? last : external;
  if (external == Unknown) return Portable;
  if (handInput != extInput) return handInput ? Portable : external;
  return last == external ? external : Portable;
}
}
