#pragma once
#include <cstdint>
#include <cstring>
#include <string_view>
namespace core5 {
constexpr uint32_t blend(uint32_t raw,uint32_t mask,unsigned i){return ((mask>>(i*4))&15u)?raw:0x00010001u;}
struct Gate {
 unsigned seen=0,hits=0,skip=0;
 bool active(){if(!skip)return true; --skip;return false;}
 void result(bool hit){
   hits+=hit;
   if(++seen==64){if(hits<6)skip=256;hits=seen=0;}
 }
};
constexpr bool target(unsigned dl){return dl==0x12||dl==7||dl==1;}
constexpr bool protectedPS(uint64_t ps){
 switch(ps){
 case 0x2BEC04ECC14C6938ull:case 0xCDF6F8AFE6B027DFull:case 0x5654D726FE32564Full:
 case 0x573D4BDC84C05B85ull:case 0x6C26E1A79AF98EB0ull:case 0xAD6CF36657FA782Eull:
 case 0x5F690C522CC56AE9ull:case 0x8B0BCF2313B3EBC0ull:case 0x5416149FB75EBA3Bull:
 case 0x79ADDC94809F8033ull:case 0xD1A3920B7F80DF06ull:return true;
 default:return false;
 }
}
inline std::string_view source(const uint8_t* b,size_t n){
 if(!b||n<16||memcmp(b,"BDK3",4))return {};
 uint32_t len,bin;memcpy(&len,b+8,4);memcpy(&bin,b+12,4);
 if(!len||len>n-16||!bin||bin>n-16-len)return {};
 std::string_view s(reinterpret_cast<const char*>(b+16),len);
 while(!s.empty()&&!s.back())s.remove_suffix(1);
 return s;
}
inline bool pair(std::string_view a,std::string_view b){
 constexpr std::string_view t="layout(early_fragment_tests) in;\n";
 auto p=b.find(t);
 if(a.empty()||p==b.npos||!p||b[p-1]!='\n'||a.size()+t.size()!=b.size()||a.find(t)!=a.npos)return false;
 for(auto token:{"gl_FragDepth","gl_SampleMask","imageStore","atomic","imageAtomic","buffer "})
   if(a.find(token)!=a.npos)return false;
 return a.substr(0,p)==b.substr(0,p)&&a.substr(p)==b.substr(p+t.size());
}
// Feature bits are sampled at device creation. No change to pixel count or sampling.
struct Options {
 bool merge,compression,precise,zcull;
 constexpr Options(int mask,bool m,bool c,bool p,bool z):
   merge(m||(mask&1)),compression(c||(mask&2)),precise(compression&&(p||(mask&2))),zcull(z||(mask&4)){}
};
}
