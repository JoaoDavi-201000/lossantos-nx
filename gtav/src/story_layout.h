#pragma once
#include "story_awards.h"
namespace gtav::pause {
template<class Canvas> void DrawStory(Canvas& c,const StoryFrame& s,std::string_view back,bool focused=true){
 const auto& lang=StoryText(s.lang);
 auto num=[](unsigned v){return std::to_string(v);};
 c.rect(207,160,868,58,2);
 std::string title(lang[0]);
 if(s.filter)title+="  /  "+std::string(lang[1+s.filter]);
 c.text(218,179,title,18,451,-1,false);
 c.text(1064,179,num(s.got)+(s.lang==9?" de ":" / ")+num(s.all)+" "+std::string(lang[7]),17,385,1,false);
 c.progress(218,200,846,8,s.all?float(s.got)/s.all:0.f);
 if(s.rows.empty()){
  c.rect(207,219,868,289,0);
  c.text(640,363,s.all?lang[5]:LocalizedText(TextKey::Unavailable,s.lang),17,826,0,false);
 }
 for(unsigned i=0;i<s.rows.size();++i){
  const auto& item=s.rows[i];auto& a=item.a;
  const float top=219+58*i;
  bool sel=focused&&i+s.first==s.selected,got=a.unlocked_filetime!=0;
  c.rect(207,top,868,57,sel?1:0);
  c.art(218,top+8,item,got,sel);
  c.text(272,top+16,a.name,18,677,-1,sel);
  c.text(272,top+39,got?a.detail:item.locked,15,677,-1,sel);
  c.state(974,top+29,got,sel);
  c.text(1064,top+29,num(a.points)+" G",16,63,1,sel);
 }
 c.rect(207,509,868,25,2);
 c.text(640,521,num(s.total?s.selected+1:0)+" / "+num(s.total),16,260,0,false);
}
}
