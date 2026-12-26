#pragma once
#include <cstdint>
#include <cstring>
#include <new>
#include <memory>
namespace transfer8 {
// One byte per 256 bytes of a specific upload buffer. A one proves all bytes are zero.
// Never read mapped GPU memory. Moving a chunk moves the owner, not the tag array.
struct State {
 std::unique_ptr<uint8_t[]> marks;
 uint8_t* claim(uint64_t capacity,uint64_t start,uint64_t bytes,bool track){
   if(!bytes||start>capacity||bytes>capacity-start)return nullptr;
   const bool own=track&&!(start&255)&&!(bytes&255);
   if(!marks&&own)marks.reset(new(std::nothrow) uint8_t[(capacity-1)/256+1]());
   if(!marks)return nullptr;
   auto* at=marks.get()+start/256;
   if(own)return at;
   std::memset(at,0,(start+bytes-1)/256-start/256+1);
   return nullptr;
 }
};
template<class Use> inline bool sparse(const Use* u){
 unsigned end=0;
 for(const auto& r:u->runs){
   if(!r.count)continue;
   if(r.first>=end+32)return true;
   end=r.first+r.count;
 }
 return end<=224;
}
inline unsigned gap(uint8_t* dst,unsigned first,unsigned end,const uint8_t* known,uint8_t* next){
 if(first==end)return 0;
 unsigned a=(first+255)/256,b=end/256;
 if(a>=b){std::memset(dst+first,0,end-first);return 0;}
 std::memset(next+a,1,b-a);
 if(std::memcmp(known+a,next+a,b-a)){
   std::memset(dst+first,0,end-first);return 0;
 }
 if(first<a*256)std::memset(dst+first,0,a*256-first);
 if(b*256<end)std::memset(dst+b*256,0,end-b*256);
 return (b-a)*256;
}
template<class Use,class Swap> inline unsigned write(uint8_t* dst,const uint8_t* src,const Use* use,uint8_t* tags,Swap swap){
 uint8_t next[16]={};
 unsigned end=0,skipped=0;
 for(const auto& r:use->runs){
   if(!r.count)continue;
   unsigned at=unsigned(r.first)*16,n=unsigned(r.count)*16;
   if(at<end){
     std::memset(tags,0,16);std::memset(dst,0,4096);
     for(const auto& x:use->runs)if(x.count)swap(dst+x.first*16,src+x.first*16,x.count*16);
     return 0;
   }
   skipped+=gap(dst,end,at,tags,next);
   swap(dst+at,src+at,n);end=at+n;
 }
 skipped+=gap(dst,end,4096,tags,next);
 std::memcpy(tags,next,sizeof next);
 return skipped;
}
}
