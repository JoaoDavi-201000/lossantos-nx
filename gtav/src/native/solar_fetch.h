#pragma once
#include <cstdint>
#include <algorithm>
namespace gtav::native {
struct V105SolarSpan {uint32_t first=0,end=0,bytes=0;int32_t delta=0;};
// Preserve the guest's declared stream; overlay only complete texels in the intersection.
inline bool V105SolarOverlap(uint32_t base,uint64_t extent,uint32_t address,uint32_t offset,uint32_t size,V105SolarSpan* out) {
 if(!out||size<=offset||base>=0x20000000u||!extent||extent>0x20000000ull-base)return false;
 uint64_t start=uint64_t(address&0x1fffffffu)+offset, end=start+size-offset;
 if(start>=0x20000000ull||end>0x20000000ull||((start|base)&7u))return false;
 uint64_t lo=std::max<uint64_t>(start,base),hi=std::min<uint64_t>(end,uint64_t(base)+extent);
 if(hi<=lo||hi-lo<8||size-offset>2u*1024u*1024u)return false;
 *out={uint32_t(lo-base),uint32_t(hi-base),size-offset,int32_t(int64_t(base)-int64_t(start))};
 return true;
}
constexpr uint32_t V105TileOffset(uint32_t x,uint32_t y,uint32_t pitch) {
 const uint32_t tile=(((x>>5)+(y>>5)*((pitch+31)>>5))<<9)&0x1fffffffu;
 const uint32_t micro=(((x&7)+((y<<2)&24))<<3);
 const uint32_t a=2*(tile+(micro&~15u))+(micro&15u)+(((y>>3)&1u)<<9)+((y&1u)<<4);
 const uint32_t b=((2*((x>>3)+((y>>2)&2u)))&6u)+((y>>4)&1u);
 return ((b&1u)<<11)+(((a>>6)&7u)<<8)+((b&~1u)<<5)+((a&~511u)<<3)+(a&63u);
}
constexpr uint32_t V105Swap(uint32_t w,uint32_t e) {
 if(e==1||e==2)w=((w&0x00ff00ffu)<<8)|((w>>8)&0x00ff00ffu);
 if(e==2||e==3)w=(w<<16)|(w>>16);
 return w;
}
}
