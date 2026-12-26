#pragma once
#include "core5.h"
#include "transfer7.h"
#include "transfer8.h"
#include <cstdint>
#include <cstring>
#include <algorithm>

namespace core3gpu {
#ifdef CORE3_GPU_CONTROL
inline constexpr bool enabled=false;
#else
inline constexpr bool enabled=true;
#endif
// Plume uses startIndex in elements. Only use full windows inside a guaranteed allocation.
struct Window {uint64_t offset; uint32_t size, first;};
inline Window window(uint64_t offset,uint32_t bytes,uint32_t unit,uint64_t capacity,bool use){
 constexpr uint32_t width=1u<<20;
 Window original{offset,bytes,0};
 if(!use || !bytes || (unit!=2&&unit!=4) || offset%unit || bytes%unit)return original;
 const uint64_t begin=offset&~uint64_t(width-1), delta=offset-begin;
 if(begin>capacity||width>capacity-begin||bytes>width-delta)return original;
 return {begin,width,uint32_t(delta/unit)};
}
struct Binding {
 const void* set=nullptr;
 uint32_t at[3]{};
 bool update(const void* next,const uint32_t* offsets){
   if(next==set && at[0]==offsets[0] && at[1]==offsets[1] && at[2]==offsets[2])return false;
   set=next;std::memcpy(at,offsets,sizeof at);return true;
 }
};
// Bank contents for immutable frame packet ranges. Never compare undefined gaps.
template<class Use> bool same(const Use* use,const uint8_t* a,const uint8_t* b){
 if(!use)return std::memcmp(a,b,4096)==0;
 for(const auto& r:use->runs)if(r.count&&std::memcmp(a+16u*r.first,b+16u*r.first,16u*r.count))return false;
 return true;
}
// One ordered write for each byte of a full bank. Fall back on noncanonical runs.
template<class Use,class Swap> uint32_t writeBank(uint8_t* dst,const uint8_t* src,const Use* use,Swap swap){
 if(!use){swap(dst,src,4096);return 4096;}
 uint32_t end=0,covered=0;
 for(const auto& r:use->runs){
   if(r.first<end){
     std::memset(dst,0,4096);
     for(const auto& t:use->runs)if(t.count)swap(dst+16u*t.first,src+16u*t.first,16u*t.count);
     return 0;
   }
   end=r.first+r.count;
 }
 end=0;
 for(const auto& r:use->runs){
   const uint32_t at=16u*r.first,n=16u*r.count;
   if(end<at)std::memset(dst+end,0,at-end);
   if(n)swap(dst+at,src+at,n);
   end=at+n;covered+=n;
 }
 if(end<4096)std::memset(dst+end,0,4096-end);
 return covered;
}
template<class Allocation,class Use> struct Bank {
 struct Entry{const Use* use=nullptr;uint32_t offset=0;Allocation gpu{};bool valid=false;};
 Entry cache[8]{};
 int mode=9;
 transfer7::History<Allocation,Use> history;
 core5::Gate gate;
 void reset(int m=9){mode=m==5||m==9||m==10?m:3;history.reset();gate={};for(auto& e:cache)e.valid=false;}
 Entry& slot(const Use* u){auto p=reinterpret_cast<uintptr_t>(u);return cache[((p>>4)^(p>>9))&7];}
 template<class Packet> bool find(const Use* u,uint32_t at,const uint8_t* src,const Packet& packet,Allocation& out){
   auto& e=slot(u);
   if(!e.valid||e.use!=u)return false;
   if(e.offset!=at){
     const auto* prior=packet.At(e.offset);
     if(!prior||!src)return false;
     if(mode==9&&u&&!u->runs.empty()){
       const auto& r=u->runs.back();
       if(r.count){
         const unsigned tail=16u*(unsigned(r.first)+r.count-1);
         if(std::memcmp(src+tail,prior+tail,16))return false;
       }
     }
     if(!same(u,src,prior))return false;
   }
   out=e.gpu;return true;
 }
 void save(const Use* u,uint32_t at,Allocation a){slot(u)={u,at,a,true};}
};
// The shadow and converted slice must originate from the same load, including on a guest write.
template<class Allocation> struct Indices {
 static constexpr unsigned limit=4096;
 struct Slot{
   const uint8_t* candidate=nullptr; const uint8_t* key=nullptr;uint32_t bytes=0;uint16_t lo=0,hi=0;Allocation gpu{};
   alignas(16) uint8_t source[limit];
   bool match(const uint8_t* p,uint32_t n)const{
    return p&&n&&n<=limit&&p==key&&bytes==n&&std::memcmp(source,p,n)==0;
   }
 };
 Slot slots[16];
 void reset(){for(auto& s:slots)s.key=s.candidate=nullptr;}
 Slot* probe(const uint8_t* ptr,uint64_t bytes){
   if(!ptr||!bytes||bytes>limit)return nullptr;
   uintptr_t k=uintptr_t(ptr);
   auto& s=slots[((k>>4)^(k>>11)^(bytes>>4))&15];
   // Avoid shadow copies for one-off ranges. Always recompare admitted guest bytes.
   if(s.candidate!=ptr){s.candidate=ptr;return nullptr;}
   return &s;
 }
};
struct Stats{
 uint64_t zeroSaved=0,tracked=0,recurrent=0,sharedHits=0,cooldowns=0,bankMiss=0,bankHits=0,bytesAvoided=0,bindSkips=0,ibHits=0,ibMiss=0,ibBytes=0,ibBinds=0;
 void add(const Stats& r){
   zeroSaved+=r.zeroSaved;tracked+=r.tracked;recurrent+=r.recurrent;sharedHits+=r.sharedHits;cooldowns+=r.cooldowns;bankMiss+=r.bankMiss;bankHits+=r.bankHits;bytesAvoided+=r.bytesAvoided;bindSkips+=r.bindSkips;
   ibHits+=r.ibHits;ibMiss+=r.ibMiss;ibBytes+=r.ibBytes;ibBinds+=r.ibBinds;
 }
};
}
