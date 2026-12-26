#pragma once
#include <cstdint>
#include <cstring>
namespace transfer7 {
// Packet offsets are immutable until BeginFrame. Hash samples only select a set.
// Never touch holes in a sparse capture, or accept different offsets by hash.
template<class A,class Use> struct History {
 struct Entry {const Use* use=nullptr; uint32_t at=0,tag=0; A alloc{};};
 struct Set {Entry ways[2]; uint32_t epoch=0; unsigned next=0;};
 Set sets[256]{};
 uint32_t epoch=1,seen=0,hits=0,skip=0,collisions=0;
 void reset(){
   if(!++epoch){for(auto& s:sets)s.epoch=0;epoch=1;}
   seen=hits=skip=collisions=0;
 }
 bool active(){if(!skip)return true;--skip;return false;}
 void note(bool hit){
   hits+=hit;
   // After the first 256 distinct packets allow another 64 probes for recurrence.
   // A sample collision is never a hit. Avoid re-reading long prefixes on unique edits.
   if(++seen==320||(collisions>=32&&!hits)){
     if(hits<4)skip=2048;
     seen=hits=collisions=0;
   }
 }
 static uint32_t word(const uint8_t* p){uint32_t v;std::memcpy(&v,p,4);return v;}
 static bool signature(const Use* u,const uint8_t* src,uint32_t& tag){
   unsigned lo=0,end=256;
   if(u){
    if(u->runs.empty()){tag=0;return true;}
    const auto& a=u->runs.front();const auto& b=u->runs.back();
    if(!a.count||!b.count||a.first>=256||unsigned(b.first)+b.count>256)return false;
    lo=a.first;end=unsigned(b.first)+b.count;
   }
   uint32_t h=word(src+16*lo)*0x9e3779b1u+word(src+16*end-4);
   h^=h>>16;h*=0x85ebca6bu;tag=h^(h>>13);
   return true;
 }
 Set& bucket(const Use* u,uint32_t tag){
   const auto ptr=reinterpret_cast<uintptr_t>(u);
   auto& s=sets[(tag^(ptr>>4)^(ptr>>10))&255];
   if(s.epoch!=epoch){s.epoch=epoch;s.next=0;for(auto& e:s.ways)e.alloc.cpu=nullptr;}
   return s;
 }
 template<class Packet,class Equal>
 bool lookup(Set& s,const Use* u,uint32_t tag,uint32_t at,const uint8_t* src,const Packet& f,A& out,Equal equal){
   for(auto& e:s.ways){
     if(!e.alloc.cpu||e.tag!=tag||e.use!=u)continue;
     if(e.at!=at){
       auto prior=f.AtChecked(e.at,4096);
       if(!prior||!equal(u,src,prior)){++collisions;continue;}
     }
     out=e.alloc;return true;
   }
   return false;
 }
 static void save(Set& s,const Use* u,uint32_t tag,uint32_t at,A a){
   if(a.cpu)s.ways[s.next++&1]={u,at,tag,a};
 }
};
// Exact copies of shared blocks, excluding indirect fetch records. No CPU read from GPU mappings.
template<class A> struct Shared {
 struct Slot {A alloc{};alignas(16) uint8_t bytes[2048];};
 Slot slots[8];
 void reset(){for(auto& s:slots)s.alloc.cpu=nullptr;}
 static unsigned key(const uint8_t* p){
   uint32_t x,y,z;std::memcpy(&x,p,4);std::memcpy(&y,p+512,4);std::memcpy(&z,p+192,4);
   return ((x^(y*33u)^(z*131u))*2654435761u)>>29;
 }
 Slot& slot(const uint8_t* p){return slots[key(p)];}
 bool find(const uint8_t* p,A& a){
   auto& s=slot(p);
   if(!s.alloc.cpu||std::memcmp(p,s.bytes,sizeof s.bytes))return false;
   a=s.alloc;return true;
 }
 void save(const uint8_t* p,A a){
   if(!a.cpu)return;
   auto& s=slot(p);std::memcpy(s.bytes,p,sizeof s.bytes);s.alloc=a;
 }
};
}
