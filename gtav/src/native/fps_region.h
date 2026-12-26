#pragma once
#include <algorithm>
#include <cstdint>

namespace gtav::native::hud {
// Set by the same ImGui frame that produced the vertices, including cache hits.
// The queue receives a copy, never live settings or another thread's TLS.
inline thread_local unsigned drawnRows=0;
inline constexpr unsigned digitSlots=2, rowWidth=37+14*digitSlots, extraWidth=12;
struct Box {uint32_t x,y,w,h;};

// Split only the final write. Leave the existing native-resolution counter
// untouched in the display image. Keep each blit at the full-frame scale.
// 82x66 includes the margin, second row and anti-alias fringe at 720p.
template<class Copy>
inline bool aroundCounter(unsigned rows,uint32_t sw,uint32_t sh,uint32_t w,uint32_t h,Copy copy){
  if(!rows||!sw||!sh||!w||!h)return false;
  const uint32_t x=rows==1?72:82,y=rows==1?36:66;
  auto exact=[](uint32_t v,uint32_t d,uint32_t unit){return uint64_t(v)*d%unit==0;};
  if(!exact(x,sw,1280)||!exact(x,w,1280)||!exact(y,sh,720)||!exact(y,h,720))return false;
  const uint32_t sx=uint64_t(x)*sw/1280, sy=uint64_t(y)*sh/720;
  const uint32_t dx=uint64_t(x)*w/1280, dy=uint64_t(y)*h/720;
  copy(Box{sx,0,sw-sx,sy}, Box{dx,0,w-dx,dy});
  copy(Box{0,sy,sw,sh-sy}, Box{0,dy,w,h-dy});
  return true;
}
}
