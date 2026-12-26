#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

namespace gtav::native::drs {
// The render thread reads the existing main-list timestamp after the slot fence.
// No additional GPU commands, polling or waits. One sample per retired frame.
struct Sample {
 double ms=0;
 float scale=0;
 void retire(uint64_t ns){ms=ns>0&&ns<1000000000ull?ns/1.e6:0;}
 Sample take(){return std::exchange(*this,Sample{});}
};
template<unsigned N> inline thread_local std::array<Sample,N> slots{};

struct Controller {
 float ceiling=1;
 int mode=0;
 unsigned level=0, hot=0, cold=0, cooldown=0;
 int fps=0;
 double mean=0;
 void reset(float maximum,int requested){
  *this={};
  ceiling=maximum;
  if(maximum>0.35f && maximum<=1.5f && (requested==1||requested==2))mode=requested;
 }
 float scale(unsigned index)const{
  // The third rung is smaller than a full aggressive step. Keep the
  // backend's absolute minimum even for an already-low portable profile.
  const float reduction=index==3?(mode==2?.5f:.3f):.1f*mode*index;
  return std::max(.35f,ceiling*(1.f-reduction));
 }
 float current()const{return scale(level);}
 void clear(){mean=0;hot=cold=0;}
 bool update(Sample sample,int limit,bool scene,bool pressure){
  if(!mode)return false;
  int target=limit<=0?60:std::clamp(limit,10,60);
  if(fps!=target){fps=target;cooldown=0;clear();}
  if(!scene||pressure){clear();return false;}
  if(sample.scale!=current()||!(sample.ms>0 && sample.ms<200)){hot=cold=0;return false;}
  if(cooldown){--cooldown;return false;}
  mean=mean?mean+(sample.ms-mean)*.125:sample.ms;
  const double budget=1000./target;
  const double ratio=level?scale(level-1)/current():1.;
  // A larger target must fit even after estimating its extra pixel cost.
  const bool aggressive=mode==2;
  hot=mean>budget*(aggressive?.90:.97) ? hot+1:0;
  cold=mean*ratio*ratio<budget*(aggressive?.73:.82) ? cold+1:0;
  if(hot>=(aggressive?6u:10u) && level<3 && scale(level+1)<current())++level;
  else if(cold>=(aggressive?144u:108u) && level)--level;
  else return false;
  // Leave time for old GPU samples and retired surfaces to drain.
  cooldown=12;clear();
  return true;
 }
};

// End the lifetime of a target only when the next frame will use a different
// physical extent. Keep the original cache key for the full-size UI lookup.
template<class Targets,class Expected,class Release>
bool retireChanged(Targets& targets,Expected expected,Release release){
 bool changed=false;
 for(auto i=targets.begin();i!=targets.end();){
  auto& t=i->second;
  if(!t.texture||t.scale==expected(i->first)){++i;continue;}
  release(t);
  i=targets.erase(i);changed=true;
 }
 return changed;
}

// A resolve can be temporal history. Keep it until a newer image of the same
// guest surface exists. Never retire storage-bound images or a live alias.
template<class Cache,class ByAddress,class Index,class Release>
bool retireSuperseded(Cache& cache,ByAddress& byAddress,const Index& latest,
                      const Index& depth,uint64_t frame,Release release){
 bool changed=false;
 for(auto it=cache.begin();it!=cache.end();){
  const auto& key=it->first;
  const auto& r=it->second;
  auto pointsHere=[&](const Index& index){
   auto i=index.find(key.address);
   return i!=index.end()&&i->second==key;
  };
  auto list=byAddress.find(key.address);
  if(!r.texture||r.storage_index!=~0u||r.layers!=1||r.mips!=1||
     frame<r.used_frame+4||pointsHere(latest)||pointsHere(depth)||list==byAddress.end()){
   ++it;continue;
  }
  auto& variants=list->second;
  auto newer=[&](auto k){
   if(k.scale_bits==key.scale_bits)return false;
   auto match=k;match.scale_bits=key.scale_bits;
   if(match!=key)return false;
   auto i=cache.find(k);
   return i!=cache.end()&&i->second.texture&&i->second.serial>r.serial;
  };
  if(!std::any_of(variants.begin(),variants.end(),newer)){++it;continue;}
  std::erase(variants,key);
  release(it->second);
  it=cache.erase(it);changed=true;
 }
 return changed;
}
}
