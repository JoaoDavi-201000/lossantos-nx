#pragma once
#include "cost4.h"
#include <cstdio>
#include <memory>
namespace gtav::stall12 {
struct Sample {
 cost4::Frame f{};
 uint64_t used=0;
 double dt=0,gpu=-1,shader=0,pipeline=0,texture=0;
 int limit=0;
 unsigned dump=0,pipes=0,draws=0,textures=0,output=0;
};
struct Trace {
 std::array<Sample,256> frames{};
 unsigned count=0;
 uint64_t cause=0,hz=0;
 bool save(const char* path)const{
  auto file=std::fopen(path,"wb");
  if(!file)return false;
  bool ok=std::fputs("trigger,frame,tick,hz,dt_ms,record_ms,cpu_ms,gpu_ms,slot_ms,acquire_ms,shader_ms,pipeline_ms,texture_ms,new_pipelines,draws,textures,reads_total,bytes_total,read_us_total,slow_reads_total,used_bytes,w,h,tv,fg,limit,output_fps,pgo_sequence\n",file)>=0;
  for(unsigned i=0;i<count&&ok;i++){
   auto& x=frames[i];auto& f=x.f;
   ok=std::fprintf(file,"%u,%llu,%llu,%llu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%u,%u,%u,%llu,%llu,%llu,%llu,%llu,%u,%u,%u,%u,%d,%u,%u\n",
    unsigned(f.tick==cause),(unsigned long long)f.index,(unsigned long long)f.tick,(unsigned long long)hz,x.dt,f.record,f.cpu,x.gpu,f.slot,f.acquire,
    x.shader,x.pipeline,x.texture,x.pipes,x.draws,x.textures,(unsigned long long)f.io[0],(unsigned long long)f.io[1],
    (unsigned long long)f.io[2],(unsigned long long)f.slow,(unsigned long long)x.used,f.width,f.height,unsigned(f.tv),f.fg,x.limit,x.output,x.dump)>=0;
  }
  return !std::fclose(file)&&ok;
 }
};
template<unsigned Slots> struct Recorder {
 std::array<Sample,Slots> pending{};
 Trace ring{};
 unsigned next=0,filled=0,emitted=0;
 uint64_t last=0,until=0,hold=0,memAt=0,used=0;
 double baseline=0;
 std::shared_ptr<Trace> trace;
 void clear(){last=filled=next=until=hold=0;baseline=0;pending={};trace.reset();}
 void skip(unsigned slot){pending[slot]={};}
 void put(unsigned slot,Sample x){pending[slot]=x;}
 template<class Emit> void flush(Emit emit){
  if(trace){++emitted;emit(std::exchange(trace,{}));}
 }
 template<class Memory,class Emit,class Alarm>
 void retire(unsigned slot,double gpu,uint64_t hz,Memory memory,Emit emit,Alarm alarm){
  auto x=std::exchange(pending[slot],Sample{});
  auto& f=x.f;
  if(f.cut||!hz){flush(emit);last=filled=next=0;baseline=0;return;}
  if(!f.world)return;
  if(last&&f.tick<=last){flush(emit);last=filled=next=hold=0;baseline=0;}
  if(!memAt||f.tick-memAt>=hz){used=memory();memAt=f.tick;}
  x.used=used;x.gpu=gpu>0?gpu:-1;
  x.dt=last?1000.*double(f.tick-last)/hz:0;
  last=f.tick;
  bool slow=x.dt>=100. || (baseline>0&&x.dt>=65.&&x.dt>=baseline*2.5);
  if(!slow&&x.dt>0)baseline=baseline?baseline+(x.dt-baseline)/16:x.dt;
  // Group bursts. Keep exceptional long gaps even when a previous burst is active.
  if(slow&&(f.tick>=hold||x.dt>2000.)){
   alarm(x);
   hold=f.tick+5*hz;
   if(trace&&x.dt>2000.)flush(emit);
   if(!trace&&emitted<96){
    try {trace=std::make_shared<Trace>();}catch(...){}
    if(trace){
     trace->cause=f.tick;trace->hz=hz;until=f.tick+hz;
     for(unsigned i=filled;i;i--){
      auto& old=ring.frames[(next+128-i)%128];
      if(f.tick-old.f.tick<=2*hz||i<=4)trace->frames[trace->count++]=old;
     }
    }
   }
  }
  ring.frames[next]=x;next=(next+1)%128;filled=std::min(128u,filled+1);
  if(trace){
   trace->frames[trace->count++]=x;
   if(f.tick>=until||trace->count==trace->frames.size())flush(emit);
  }
 }
};
}
