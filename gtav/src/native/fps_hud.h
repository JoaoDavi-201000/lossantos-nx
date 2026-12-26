#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <imgui.h>
#include "fps_region.h"

namespace gtav::native::hud {

// Tabular numerals, drawn at output resolution. No glyph lookups, extra
// textures or per-language variants. Coordinates are in 720p design units.
struct Readout {
  uint32_t base=0, presented=0;
  bool generation=false;
  bool operator==(const Readout&) const = default;
};
inline void DrawFpsRow(ImDrawList& dl, uint32_t value, uint32_t w, uint32_t h,
                       bool paired, bool generated) {
  if (!w || !h) return;
  const float s = std::min(w / 1280.f, h / 720.f);
  const float edge = std::round(4.f * s);
  const ImU32 green = IM_COL32(83, 232, 147, 255);
  const ImU32 label = IM_COL32(213, 237, 225, 244);
  value = std::min(value, 9999u);
  unsigned divisor = 1, digits = 1;
  while (value / divisor >= 10) { divisor *= 10; ++digits; }

  const float top=edge+(generated?std::round(30.f*s):0);
  const float width = float(rowWidth + (paired?extraWidth:0));
  dl.AddRectFilled({edge,top}, {edge + std::round(width*s),top + std::round(29*s)},
                   IM_COL32(6, 16, 13, 198), 4.f*s);
  // Reserve two slots even at 0-9 FPS. Fit transient three/four-digit
  // samples within those slots without moving either label or plate.
  const float step=14.f*digitSlots/std::max(digitSlots,digits);
  float x=7.f+(digitSlots-std::min(digits,digitSlots))*14.f;
  float widthScale=step/14.f;
  bool rotate = false;
  auto pt = [&](float u, float v) {
    if (rotate) { u = 10-u; v = 15-v; }  // 9 is a rotated 6.
    return ImVec2(edge + (x+u*widthScale)*s, top + (7+v)*s);
  };
  auto line = [&](float u, float v) { dl.PathLineTo(pt(u,v)); };
  const int segments = std::clamp(int(8*s), 8, 24);
  auto curve = [&](float a,float b,float c,float d,float u,float v) {
    dl.PathBezierCubicCurveTo(pt(a,b),pt(c,d),pt(u,v),segments);
  };
  auto ink = [&](bool loop = false) {
    // The last Bezier point of each loop already coincides with its start.
    if (loop) dl._Path.pop_back();
    dl.PathStroke(green, loop ? ImDrawFlags_Closed : ImDrawFlags_None, 2.55f*s);
  };
  for (; divisor; divisor /= 10, x += step) {
    const unsigned digit = (value / divisor) % 10;
    switch (digit) {
      case 0:
        line(5,0); curve(8.6f,0,10,3,10,7.5f); curve(10,12,8.6f,15,5,15);
        curve(1.4f,15,0,12,0,7.5f); curve(0,3,1.4f,0,5,0); break;
      case 1:
        line(1,3.7f); line(5.3f,0.3f); line(6,0.3f); line(6,15); ink();
        line(1.6f,15); line(10,15); break;
      case 2:
        line(0,4.5f); curve(.4f,-1.8f,9.8f,-1.5f,9.8f,4);
        curve(9.8f,7.7f,5,9,0,14.3f); line(0,15); line(10.6f,15); break;
      case 3:
        line(.2f,3.9f); curve(.9f,-1.6f,9.5f,-1.2f,9.5f,3.7f);
        curve(9.5f,6,7.5f,7.1f,5,7.1f); line(3.6f,7.1f); ink();
        line(4.8f,7.1f); curve(8.4f,7.1f,10,8.7f,10,11);
        curve(10,16.4f,.6f,16.5f,-.1f,10.9f); break;
      case 4:
        line(8,16); line(8,0); line(7,0); line(-.3f,10.2f);
        line(-.3f,10.8f); line(11.5f,10.8f); break;
      case 5:
        line(10,.2f); line(1.3f,.2f); line(.6f,7.5f);
        curve(3.4f,4.7f,10,4.7f,10,10.1f); curve(10,16.4f,1.3f,16.7f,0,11.4f); break;
      case 6:
      case 9: {
        rotate = digit == 9;
        line(9.4f,3.3f); curve(7.8f,-2.2f,0,-1.3f,0,8.3f);
        curve(0,13,2,15,5.2f,15); curve(11.7f,15,11.8f,5.8f,5.2f,5.8f);
        curve(2.5f,5.8f,.8f,7.5f,.1f,10);
        rotate = false;
        break;
      }
      case 7:
        line(-.6f,.2f); line(10,.2f); line(10,.8f); line(3.1f,15.6f); break;
      case 8:
        line(5,7); curve(-1,7,-1,0,5,0); curve(11,0,11,7,5,7);
        curve(-1.8f,7,-1.8f,15,5,15); curve(11.8f,15,11.8f,7,5,7); break;
    }
    ink(digit == 0 || digit == 8);
  }

  auto small = [&]() { dl.PathStroke(label, ImDrawFlags_None, 1.55f*s); };
  widthScale=1.f;
  x=9.f+14.f*digitSlots;
  line(0,12); line(0,4); line(5.3f,4); small();
  line(0,7.6f); line(4.4f,7.6f); small();
  x += 7.8f;
  line(0,12); line(0,4); line(2.9f,4); curve(6.3f,4,6.3f,8.6f,2.9f,8.6f);
  line(0,8.6f); small();
  x += 7.8f;
  line(5.3f,5.6f); curve(4.5f,2.7f,0,3.4f,0,5.8f);
  curve(0,8.5f,5.4f,7,5.4f,9.6f); curve(5.4f,12.3f,.7f,12.5f,-.2f,9.8f); small();
  if(generated){
    x+=10.f;
    line(6.1f,5.5f);curve(4.8f,2.8f,0,3.4f,0,8);
    curve(0,12.1f,3.3f,13.1f,6.1f,11.1f);line(6.1f,8.3f);line(3.7f,8.3f);small();
  }
}
inline void DrawFps(ImDrawList& dl,Readout sample,uint32_t w,uint32_t h){
  DrawFpsRow(dl,sample.base,w,h,sample.generation,false);
  if(sample.generation)DrawFpsRow(dl,sample.presented,w,h,true,true);
}
inline void DrawFps(ImDrawList& dl,uint32_t fps,uint32_t w,uint32_t h){
  DrawFps(dl,Readout{fps},w,h);
}

}  // namespace gtav::native::hud
