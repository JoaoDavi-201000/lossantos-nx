#pragma once
#include "mod_state.h"
#include <bit>
#include <cstdint>
#include <cstring>
namespace gtav::mods::water {
// Read-only companion to TU27's native partition, never swapped into the allocator.
constexpr uint32_t header=0x83abf7c8;
constexpr unsigned cells=17*24,quads=4992,levels=4928,bytes=quads+cells*28;
constexpr float height=90.f;
inline std::atomic<bool> installed=false;
inline std::atomic<uint32_t> live{0},storage{0};
inline unsigned half(const uint8_t* p){return unsigned(p[0])*256+p[1];}
inline uint32_t word(const uint8_t* p){return (half(p)<<16)|half(p+2);}
inline void put(uint8_t* p,unsigned v){p[0]=uint8_t(v>>8);p[1]=uint8_t(v);}
inline void store(uint8_t* p,uint32_t v){put(p,v>>16);put(p+2,v);}
inline bool valid(const uint8_t* h){
 auto addr=word(h);unsigned n=half(h+4),cap=half(h+6);
 return addr>=65536 && !(addr&3)&&n&&n<=cap&&cap<=8192&&uint64_t(addr)+28ull*cap<=0x100000000ull;
}
inline void build(uint8_t* a){
 std::memset(a,0,bytes);
 constexpr auto z=std::bit_cast<uint32_t>(height);
 store(a+4896,cells);
 // Level zero is the actual sea surface, not an unused second copy at Z=0.
 store(a+levels,z);store(a+levels+16,1);
 for(int i=0;i<int(cells);++i){
  auto g=a+12*i;auto q=a+quads+28*i;
  store(g,z);store(g+4,z);put(g+8,1);put(g+10,i);
  int x=(i/24-8)*500,y=(i%24-8)*500;
  put(q,x);put(q+2,y);put(q+4,x+500);put(q+6,y+500);
  store(q+8,0xffffffffu);store(q+20,z);q[24]=0x20;
 }
}
inline void Activate(bool exterior){
 live.store(exterior&&installed.load()?storage.load():0,std::memory_order_release);
}
}
