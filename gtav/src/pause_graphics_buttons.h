#pragma once
#include <cstdint>
#include <optional>
#include "pause_graphics_frontend.h"
namespace gtav::pause {
struct GraphicsButtons { bool y=false, zr=false, a=false, b=false; };

// Pass only the actual selected graphics panel, not "pause is active".
// Signals are physical Switch positions, before any guest/Xbox remapping.
class GraphicsButtonRoutes{
 public:
  std::optional<GraphicsFrontendEvent> Update(bool selected,bool confirming,
      const GraphicsButtons& held,uint64_t now_ms){
    using Event=GraphicsFrontendEvent;
    if(!selected || !active_){
      const bool leaving=active_ && !selected;
      active_=selected;
      previous_=held;
      zr_since_.reset();
      zr_used_=held.zr;
      return leaving?std::optional(Event::PageClosed):std::nullopt;
    }
    const auto old=previous_;
    previous_=held;
    if(confirming){
      zr_since_.reset();
      zr_used_=held.zr;
      if(held.b && !old.b)return Event::Back;
      if(held.a && !old.a)return Event::Confirm;
      return std::nullopt;
    }
    if(held.b && !old.b)return Event::Back;
    if(held.y && !old.y)return Event::PressY;
    if(!held.zr){zr_since_.reset();zr_used_=false;}
    if(held.zr && !old.zr && !zr_used_)zr_since_=now_ms;
    if(held.zr && !zr_used_ && zr_since_ && now_ms>=*zr_since_ &&
        now_ms-*zr_since_>=700){
      zr_used_=true;
      return Event::HoldZR;
    }
    return std::nullopt;
  }
 private:
  bool active_=false;
  bool zr_used_=false;
  GraphicsButtons previous_{};
  std::optional<uint64_t> zr_since_;
};
}
