#pragma once
#include <cmath>
#include <cstdint>
namespace gtav::tuning {
constexpr unsigned affinity(unsigned requested,uint64_t allowed,bool main){
 // 7 leaves the SDK's three-core default alone. Never widen a narrower OS mask.
 return main&&allowed==7&&(requested==3||requested==5||requested==6)?requested:0;
}
struct View {
 unsigned frame=0;
 bool valid=false,aim=false;
 float zoom=1;
 template<class Aim,class Fov>
 float scale(float requested,bool protect,bool enabled,bool movie,unsigned next,Aim active,Fov fov){
  if(!enabled||!(requested>0&&requested<1)){valid=aim=false;return requested;}
  if(movie){valid=aim=false;return 1;}
  if(!valid||frame!=next){
   frame=next;valid=true;aim=active();zoom=1;
   if(aim&&!protect){
    float d=fov();
    if(d>=1&&d<45)zoom=0.41421357f/std::tan(0.00872664626f*d);
   }
  }
  return aim?zoom:requested;
 }
};
}
