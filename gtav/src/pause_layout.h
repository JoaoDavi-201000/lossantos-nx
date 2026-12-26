#pragma once
#include "pause_content.h"
#include "story_layout.h"
namespace gtav::pause {
// Logical 1280x720. The rail and warning dialogs belong to the stock frontend.
template<class Canvas> void DrawContent(Canvas& c,const View& v){
 if(v.page==Page::Other)return;
 if(v.page==Page::Mods){v.modsPanel.Draw(c,v.back,v.confirm,v.focused);return;}
 if(v.page==Page::Achievements){
  if constexpr(requires {c.progress(0,0,0,0,0);})DrawStory(c,v.story,v.back,v.focused);
  return;
 }
 bool cheat=v.page==Page::Cheats;
 const float y=160,h=30;
 if(!cheat){
  c.rect(207,y,868,h,2);
  c.text(640,y+15,v.title,16,842,0,0);
 }
 for(unsigned i=0;i<v.rows.size();++i){
  const auto& r=v.rows[i];
  float top=y+(i+!cheat)*h;
  bool sel=v.focused&&i+v.first==v.selected;
  c.rect(207,top,868,h-1,sel?1:0);
  c.text(218,top+14.5f,r.label,16,cheat?(r.arrows?305:634):407,-1,sel);
  if(r.arrows){
   const float l=cheat?540:666,rt=cheat?871:1059;
   c.arrow(l,top+14.5f,-1,sel);c.arrow(rt,top+14.5f,1,sel);
   c.text((l+rt)/2,top+14.5f,r.value,16,rt-l-35,0,sel);
  }
  if(!cheat&&!r.arrows)c.text(862,top+14.5f,r.value,16,358,0,sel);
  if(cheat&&r.locked)c.text(1058,top+14.5f,r.value,16,220,1,sel);
  else if(cheat)c.key(1065,top+14.5f,"A",v.confirm,177,sel);
 }
 if(cheat || v.total>v.rows.size()){
  c.rect(207,490,868,26,2);
  c.text(640,503,std::to_string(v.selected+1)+" / "+std::to_string(v.total),16,260,0,0);
 }
 if(!v.notice.empty()){
  c.rect(207,518,868,29,2);
  c.text(640,532,v.notice,17,840,0,0);
 }
}
}
