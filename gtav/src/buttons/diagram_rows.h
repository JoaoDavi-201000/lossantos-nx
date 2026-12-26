#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <atomic>

namespace gtav::diagram {
// The fixed Switch art points at X,A,B,Y. The Xbox text comes in Y,B,A,X order.
// With gameplay inversion active the physical positions already agree.
inline std::atomic<unsigned> drawn{0};
constexpr int source(int row,bool inverted){return inverted?row:3-row;}
struct Grid {
 int left=0,right=0,step=0;
 std::array<int,4> center{};
 explicit operator bool()const{return step>0;}
 bool near(const Grid& b)const{
  if(!step||!b.step||std::abs(left-b.left)>2||std::abs(step-b.step)>1)return false;
  for(int i=0;i<4;i++)if(std::abs(center[i]-b.center[i])>2)return false;
  return true;
 }
 template<class Draw>void compose(bool inverted,Draw draw) const{
  if(!step||inverted)return;
  for(int row=0;row<4;row++){
   int y=center[row];
   // The original leaders have unequal 19/20/21-unit spacing. Use
   // midpoint boundaries so two neighbouring rows never paint a pixel twice.
   int top=row?(center[row-1]+y+1)/2:y-step/2;
   int bottom=row==3?y+(step+1)/2:(y+center[row+1]+1)/2;
   draw(left,top,right,bottom,y-center[source(row,inverted)]);
  }
 }
};
// Find the nine matching ends of the SVG leaders on both sides. Only look
// inside the right panel. No language, glyph shape or screen origin assumed.
inline Grid locate(const uint8_t* pixels,int w,int h){
 if(!pixels||w<480||w>1920||h<270||h>1080)return {};
 auto lum=[&](int x,int y){auto p=pixels+4*(y*w+x);return (p[0]+2*p[1]+p[2])/4;};
 auto edge=[&](int x,int y,int dir){
  if(x<8||x>=w-8||y<1||y>=h-1)return false;
  int l=lum(x-dir,y);
  return l>85 && lum(x-4*dir,y)>80 && l-lum(x+2*dir,y)>35 &&
         std::abs(l-lum(x-3*dir,y))<45;
 };
 constexpr int pos[]={0,20,40,60,81,100,121,141,161};
 for(int x=9*w/10;x>w/2;--x){
  std::array<int,192> ys{};int count=0;
  for(int y=h/10;y<9*h/10;y++){
   if(!edge(x,y,1))continue;
   int first=y;while(y+1<9*h/10&&edge(x,y+1,1))++y;
   if(y-first<=5&&count<int(ys.size()))ys[count++]=(y+first)/2;
  }
  for(int i=0;i+8<count;i++)for(int j=i+8;j<std::min(i+17,count);j++){
   int span=ys[j]-ys[i];if(span<h/8||span>h*3/5)continue;
   int step=int(std::lround(span*20./161));if(step<9)continue;
   std::array<int,9> rows{};
   int hits=0;
   for(int k=0;k<9;k++){
    int y=ys[i]+(span*pos[k]+80)/161;
    for(int t=i;t<=j;t++)if(std::abs(ys[t]-y)<=2){rows[k]=ys[t];++hits;break;}
   }
   if(hits!=9)continue;
   int delta=int(std::lround(span*226./161));
   bool paired=false;
   for(int a=x-delta-5;a<=x-delta+5;a++){
    int n=0;
    for(int y:rows)n+=edge(a,y,-1)||edge(a,y-1,-1)||edge(a,y+1,-1);
    if(n>=8){paired=true;break;}
   }
   if(!paired)continue;
   int start=x+3,stop=std::min((w*1075)/1280,x+(w*174)/1280);
   Grid result{start,stop,step,{}};
   for(int k=0;k<4;k++){
    int y=rows[k+3];result.center[k]=y;
    int ink=0;
    for(int v=y-step/2;v<y+(step+1)/2;v++)
     for(int u=start;u<std::min(start+step*4,stop);u++)ink+=lum(u,v)>135;
    if(ink<4){result={};break;}
   }
   if(result)return result;
  }
 }
 return {};
}
}
