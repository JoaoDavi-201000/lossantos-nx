#pragma once
#include <array>
#include <cstdint>
namespace portrait4 {
inline constexpr bool candidate(bool consumer,unsigned slot,unsigned format,unsigned size){
 return consumer&&slot==2&&format==18&&(size&0x3ffffffu)==0x7e03fu;
}
struct Recent {
 struct Entry { uint32_t address=0; uint64_t serial=0; };
 std::array<Entry,16> entries{};
 uint64_t serial=0;
 void complete(uint32_t addr,unsigned w,unsigned h) {
  if(!addr||w!=16||h!=16)return;
  ++serial;
  entries[serial%entries.size()]={addr&0x1fffffff,serial};
 }
 uint64_t latest(uint32_t addr)const{
  uint64_t best=0;
  for(auto& e:entries)if(e.address==(addr&0x1fffffff)&&e.serial>best)best=e.serial;
  return best;
 }
};
template<class Texture> bool prepare(Texture& t,uint64_t serial,uint64_t frame){
 const bool fresh=serial&&t.portraitSerial!=serial;
 if(fresh){
  t.portraitSerial=serial;
  t.pending_frame=t.exact_ui_frame=~0ull;
  t.raw_hash=0;
  t.failed=false;
 }
 // Even the first request may have failed before we identified the consumer.
 if(t.failed&&t.portraitAttempt!=frame)t.retry_frame=frame;
 t.portraitAttempt=frame;
 return fresh;
}
}

#include <atomic>
#include <algorithm>
namespace portrait4 {
inline std::atomic<uint32_t> goodWrites{0};
// Published only after a nonempty BC1 portrait reaches its actual consumer
// at the same physical address as a completed Fixed16 write.
inline std::atomic<uint32_t> displayed{0};
inline std::atomic<bool> missed{false};
inline void observed(uint32_t address,uint64_t serial,bool valid){
 if(address&&serial&&valid){
  displayed.store(uint32_t(serial),std::memory_order_release);missed=false;
 }else if(address&&!valid)missed=true;
}
template<class Data> bool emptyImage(const Data& bytes){
 return std::all_of(bytes.begin(),bytes.end(),[](auto x){return x==0;});
}
// The TU27 headshot manager reference-counts a matching ped. Warm the cold
// rendering path in free roam and always release our own reference.
struct Warm {
 uint32_t ped=0,model=0,handle=0,baseline=0;
 uint64_t since=0,next=0,readySince=0;
 unsigned attempts=0;
 bool done=false;
 template<class Acquire,class Ready,class Release>
 void poll(uint64_t ms,uint32_t h,uint32_t m,bool safe,Acquire acquire,Ready ready,Release release){
  if(ped!=h||model!=m||ms<since){
   if(handle)release(handle);
   *this={};ped=h;model=m;since=ms;next=ms;
  }
  if(handle){
   const bool valid=safe&&ready(handle);
   if(!valid)readySince=0;
   else if(!readySince)readySince=ms;
   const bool ok=valid&&displayed.load()!=baseline&&ms-readySince>=150;
   if(!safe||ok||ms-since>=6000){
    release(handle);handle=0;done=ok;readySince=0;
    if(!safe&&attempts)--attempts;
    next=ms+(attempts>=3?15000:450);
   }
  }
  if(!h||!m||!safe||handle||ms<next)return;
  if((done||attempts>=3)&&missed.exchange(false)){done=false;attempts=0;}
  if(done)return;
  if(attempts>=3){
    if(displayed.load()==baseline)return;
    attempts=0;
  }
  baseline=displayed.load();since=ms;++attempts;
  uint32_t slot=acquire(h);
  if(slot>0&&slot<=24)handle=slot;
  next=ms+(attempts>=3?15000:900);
 }
};
}
