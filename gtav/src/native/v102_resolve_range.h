#pragma once
#include <cstdint>
namespace gtav::native {
inline bool V102ResolveRange(uint32_t base,uint64_t extent,uint32_t address,
                             uint32_t offset,uint32_t length,uint64_t* start) {
  const uint64_t first=uint64_t(address)+offset;
  if(!length||((first|length)&3u)||first<base||first>0x1fffffffull||
     extent>0x20000000ull-base) return false;
  const uint64_t relative=first-base;
  if(relative>=extent||length>extent-relative)return false;
  *start=relative;return true;
}
}
