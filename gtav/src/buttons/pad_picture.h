#pragma once
#include <zstd.h>
#include <cstdint>
#include <vector>
namespace gtav::pad_art {
#include "pad_art.inc"
constexpr uint64_t Original = 0x85C0712BF9A621B6ULL;
constexpr size_t Size = 4u*(1024*1024+512*512+256*256);
inline bool Expand(unsigned style, std::vector<uint8_t>& out) {
 const unsigned char* src; size_t length;
 switch(style){
 case 1: src=Portatil;length=sizeof Portatil;break;
 case 2: src=Grip;length=sizeof Grip;break;
 case 3: src=Pro;length=sizeof Pro;break;
 default:return false;
 }
 out.resize(Size);
 return ZSTD_decompress(out.data(),Size,src,length)==Size;
}
template<class Texture, class Format>
bool Replace(Texture& t,uint64_t hash,unsigned style,Format rgba) {
 if(hash!=Original || t.volume || t.width!=256 || t.height!=256 || t.depth!=1)return false;
 Texture replacement{};
 if(!Expand(style,replacement.data))return false;
 replacement.format=rgba;
 replacement.width=replacement.height=1024;
 replacement.mip_count=3;
 uint32_t offset=0;
 for(unsigned m=0;m<3;++m){
  uint32_t n=1024u>>m;
  replacement.mips[m]={offset,n,n,n};
  offset+=4*n*n;
 }
 t=std::move(replacement);
 return true;
}
}
