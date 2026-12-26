#pragma once
#include "pause_graphics_buttons.h"
namespace gtav::pause {
// Called before native navigation. A page change is committed only on allow_leave.
class GraphicsPanel {
 GraphicsButtonRoutes buttons;
 GraphicsFrontend frontend;
 public:
 bool confirming() const { return frontend.confirming(); }
 GraphicsFrontendFrame Action(GraphicsFrontendEvent e,uint32_t lang,uint32_t duration=0){
   return frontend.Route(Page::Graphics,e,lang,duration);
 }
 GraphicsFrontendFrame Input(Page selected,const GraphicsButtons& held,uint64_t ms,
                             bool leave_requested,uint32_t lang){
   using E=GraphicsFrontendEvent;
   const bool active=selected==Page::Graphics;
   auto event=buttons.Update(active,confirming(),held,ms);
   if(!active)return frontend.Route(selected,E::PageClosed,lang);
   if(event)return Action(*event,lang,*event==E::HoldZR?700:0);
   if(leave_requested)return Action(E::Leave,lang);
   return {confirming(),false,frontend.Prompt(lang)};
 }
};
GraphicsFrontendFrame UpdateGraphicsPanel(Page selected,const GraphicsButtons& held,
                                         uint64_t ms,bool leave_requested);
}
