#pragma once
#include <cstdint>
namespace gtav::material12 {
constexpr bool character(uint64_t vs,uint64_t ps){
 return (vs==0xBC8CC712E1FF9E09ull&&ps==0x80C9315790BC7CB7ull)||
        (vs==0x46F66BC6A91EA184ull&&ps==0xDE4071E481A9E461ull);
}
constexpr bool diffuse(unsigned slot,const uint32_t* w){
 const auto fmt=w[1]&63u,width=1u+(w[2]&8191u),height=1u+((w[2]>>13)&8191u);
 return !slot&&(w[0]&3u)==2&&((w[5]>>9)&3u)==1&&fmt>=18&&fmt<=20&&
        width==height&&(width==256||width==512||width==1024);
}
// Streaming can reuse a virtual address. Size alone cannot identify a BC resource.
constexpr bool compatible(const uint32_t* w,unsigned fmt,unsigned width,unsigned height,bool depth){
 return !depth&&fmt==(w[1]&63u)&&width==1u+(w[2]&8191u)&&height==1u+((w[2]>>13)&8191u);
}
}
