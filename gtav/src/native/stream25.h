#pragma once
#include <algorithm>
#include <bit>
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>
// The existing GCC profile predates these helpers and the two edited paths.
// Future training builds collect the new code normally.
#ifdef LSNX_USE_FIX12L_BASE
#define LS25_UNTRAINED __attribute__((no_profile_instrument_function))
#else
#define LS25_UNTRAINED
#endif
namespace gtav::stream25 {
// Align periodic safety hashes to different phases. A dirty watch still forces
// validation immediately. Never extend the maximum age selected by the user.
LS25_UNTRAINED inline bool fresh(uint64_t frame,uint64_t last,uint64_t period,uint64_t key) {
  if (frame<last || frame-last>=period) return false;
  // The four shipped graphics presets sample stable textures every six frames.
  if(period==6) return frame==last || frame%6!=key%6;
  if (last==frame || period<8 || (period&(period-1))) return true;
  const auto phase=(key^(key>>32)^(key>>16))&(period-1);
  return (frame&(period-1))!=phase;
}
// Only ordinary 2D BC color maps with an actual guest mip chain qualify.
LS25_UNTRAINED inline bool eligible(const uint32_t *w) {
  const unsigned width=(w[2]&8191)+1,height=((w[2]>>13)&8191)+1;
  const unsigned fmt=w[1]&63;
  return (w[0]&3)==2 && ((w[5]>>9)&3)==1 && (w[5]>>12)!=0 &&
         fmt>=18 && fmt<=20 && ((w[3]>>23)&3)!=2 && !(w[4]&60) &&
         ((w[4]>>6)&15)>=1 && width>=256 && height>=256 &&
         width<=2048 && height<=2048 && !(width&(width-1)) && !(height&(height-1));
}
// Only a new, usable world resolve waiting on textures or minor shader
// work may bypass a repeat. A partial frame never becomes a capture.
struct StreamPacing {
  uint64_t firstMs=0;
  bool started=false;
  static constexpr unsigned maxRepeats=3, maxSpanMs=90;
  template<class Pending>
  static bool budgetOnly(const Pending& p,unsigned textures,bool otherLoss){
    return textures && p.budget && !otherLoss && !p.repeat && !p.depth &&
           !p.decode && !p.image && !p.view && !p.staging && !p.descriptor;
  }
  // A couple of deferred shader draws are common during traversal.
  // Never relax protection for an unready pipeline, a missing shader,
  // an allocation fault or broad shader warmup.
  template<class Pending>
  static bool smallWait(const Pending& p,unsigned textures,unsigned pending,bool otherLoss){
    return pending<=2 && !otherLoss && (textures ? budgetOnly(p,textures,false) :
      pending && !p.repeat && !p.depth && !p.decode && !p.image && !p.view && !p.staging && !p.descriptor);
  }
  bool release(bool repeat,bool shortWait,unsigned run,uint64_t nowMs){
    if(!repeat){started=false;return false;}
    if(!started||run==1){firstMs=nowMs;started=true;}
    return shortWait && (run>maxRepeats || nowMs-firstMs>=maxSpanMs);
  }
};
// All three resolve indexes publish under the guest base. Check the full
// identity (including scale and kind) only for actual retirement candidates.
template<class Key, class Buckets, class Index, class Depth>
inline bool reachable(const Key& key, const Buckets& buckets, const Index& latest, const Depth& depth) {
  const auto at = latest.find(key.address);
  if (at != latest.end() && at->second == key) return true;
  const auto z = depth.find(key.address);
  if (z != depth.end() && z->second == key) return true;
  const auto group = buckets.find(key.address);
  if (group == buckets.end()) return false;
  const auto& keys = group->second;
  return std::find(keys.begin(), keys.end(), key) != keys.end();
}

// Only the 2D descriptor column feeds the size table. Unused slots were
// initialized to null2D. Replicate its current size, even if it changed.
template<class Sizes>
inline void writeDimensions(uint32_t* sc, uint32_t mask, const Sizes& sizes, uint32_t null2D) {
  auto* dst = sc + 192;
  if (mask <= 0xffu) {
    const auto empty = sizes[null2D];
    for (unsigned i = 0; i < 32; ++i) std::memcpy(dst + 2*i, empty.data(), 8);
    for (; mask; mask &= mask - 1) {
      const auto i = std::countr_zero(mask);
      std::memcpy(dst + 2*i, sizes[sc[i]].data(), 8);
    }
  } else {
    for (unsigned i = 0; i < 32; ++i) std::memcpy(dst + 2*i, sizes[sc[i]].data(), 8);
  }
}

struct PendingShader {
  uint64_t hash = 0, frame = 0, generation = 0, completion = 0;
  bool pixel = false, tile = false;
  bool operator==(const PendingShader&) const = default;
};

struct Work {
  unsigned previews=0, promotions=0;
  uint64_t bytes=0;
  bool canPreview(double ms,double budget,bool backlog=false) const {
    return budget>0 && ms>=budget*(backlog ? .45 : .60) && ms<budget && previews<6 && bytes<192*1024;
  }
  bool canPromote(double ms,double budget,uint64_t age,bool backlog=false) const {
    // Leave room for missing maps before sharpening already valid previews.
    // Retain the original starvation escape after 12 frames.
    if(backlog && budget>0 && age<12) return promotions==0 && ms<budget*.25;
    return budget<=0 || (promotions<2 && ms<budget*.5) || (age>=12 && promotions==0);
  }
};
// Keep twice-used entries for at most one extra idle window in moderate
// pressure. They remain eligible when less useful candidates run out.
LS25_UNTRAINED inline uint64_t rank(uint64_t last,uint64_t now,bool reused,bool moderate) {
  return moderate && reused && now>=last && now-last>=30 && now-last<120 ? last+30:last;
}
LS25_UNTRAINED inline uint64_t target(uint64_t limit,bool moderate) {
  return moderate?limit*9/10:limit*4/5;
}
using Entry=std::pair<uint64_t,uint64_t>;
// Lazily order the oldest subset. If the budget needs more than that,
// sort the rest before consuming another entry. Total order = (rank,key).
LS25_UNTRAINED inline size_t oldest(std::vector<Entry>& v,bool allow) {
  size_t n=v.size();
  if(allow && n>=1024) {
    n/=3;
    std::nth_element(v.begin(),v.begin()+n,v.end());
  }
  std::sort(v.begin(),v.begin()+n);
  return n;
}
LS25_UNTRAINED inline void remainder(std::vector<Entry>& v,size_t n) {
  std::sort(v.begin()+n,v.end());
}
} // namespace gtav::stream25
