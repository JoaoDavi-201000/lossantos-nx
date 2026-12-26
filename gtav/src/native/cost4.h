#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <utility>

namespace gtav::cost4 {
// The render thread produces and retires each sample in order. Never join the
// current CPU frame to the previous slot's GPU timestamps. No new GPU queries.
struct Frame {
  uint64_t index=0, tick=0;
  uint64_t io[5]{};
  uint64_t slow=0;
  double record=0, cpu=0, slot=0, acquire=0;
  unsigned width=0,height=0,fg=0;
  bool tv=false,world=false,cut=false;
};
struct Summary {
  unsigned n=0,cpuN=0,gpuN=0,over50=0,slowReads=0,ioGaps=0,slowReadGaps=0;
  uint64_t first=0,last=0,reads=0,bytes=0,readUs=0;
  double wall=0,cpu=0,gpu=0,wait=0,acquire=0,p50=0,p95=0,p99=0,low=0,peak=0;
};

template<unsigned Slots, unsigned N=180>
class Window {
  static_assert(Slots && N);
  std::array<Frame,Slots> pending{};
  std::array<double,N> intervals{};
  Frame prev{};
  Summary sum{};
public:
  void skip(unsigned slot){ pending[slot]=Frame{.cut=true}; }
  void put(unsigned slot,const Frame& f){ pending[slot]=f; }
  void reset(){prev={};sum={};}
  void clear(){reset();pending={};}
  template<class Emit>
  void retire(unsigned slot,double gpuMs,uint64_t hz,Emit emit){
    const auto f=std::exchange(pending[slot],Frame{});
    if(f.cut||!hz){reset();return;}
    // Repeated intermediate or HUD-only submissions are not base frames.
    if(!f.world)return;
    const Frame p=prev;
    prev=f;
    if(!p.world || p.fg!=f.fg || p.tv!=f.tv || p.width!=f.width || p.height!=f.height ||
       f.tick<=p.tick || f.tick-p.tick>2*hz || f.slow<p.slow ||
       f.io[0]<p.io[0] || f.io[1]<p.io[1] || f.io[2]<p.io[2]){
      sum={};return;
    }
    if(!sum.n)sum.first=p.index;
    sum.last=f.index;
    double dt=double(f.tick-p.tick)*1000./hz;
    intervals[sum.n++]=dt;
    sum.wall+=f.record;sum.wait+=f.slot;sum.acquire+=f.acquire;
    if(f.cpu>0 && f.cpu<2000){sum.cpu+=f.cpu;++sum.cpuN;}
    if(gpuMs>0 && gpuMs<1000){sum.gpu+=gpuMs;++sum.gpuN;}
    sum.reads+=f.io[0]-p.io[0];sum.bytes+=f.io[1]-p.io[1];
    sum.readUs+=f.io[2]-p.io[2];sum.slowReads+=unsigned(f.slow-p.slow);
    if(dt>50){
      ++sum.over50;
      sum.ioGaps+=f.io[0]>p.io[0];
      sum.slowReadGaps+=f.slow>p.slow;
    }
    if(sum.n<N)return;
    std::sort(intervals.begin(),intervals.end());
    sum.p50=intervals[(N*50+99)/100-1];
    sum.p95=intervals[(N*95+99)/100-1];
    sum.p99=intervals[(N*99+99)/100-1];sum.peak=intervals.back();
    constexpr unsigned tail=(N+99)/100;
    double slow=0;for(unsigned k=N-tail;k<N;++k)slow+=intervals[k];
    sum.low=1000.*tail/slow;
    sum.wall/=N;sum.wait/=N;sum.acquire/=N;
    sum.cpu=sum.cpuN?sum.cpu/sum.cpuN:-1;
    sum.gpu=sum.gpuN?sum.gpu/sum.gpuN:-1;
    emit(sum,f);
    sum={};
  }
};
}
