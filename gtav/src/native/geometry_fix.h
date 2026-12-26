#pragma once
#include "geometry_bounds.h"
namespace gtav::native {
struct GeometryStats {
 uint32_t lo=65535,hi=0,bad=0,first_bad=UINT32_MAX,bad_value=0,good=0,reverse_bad=0,submitted=0;
};
inline bool GeometryShape(uint64_t vs,uint64_t ps,uint32_t count,uint32_t size,uint32_t stride){
 return stride==44 && ((count==5523 && size==58124)||(count==5832 && size==69432)) &&
 ((vs==0xBC8CC712E1FF9E09ull&&ps==0x2D2C260B2A2AB13Cull)||
 (vs==0x18F91D44E106E26Aull&&ps==0xA18E664C19FF6D62ull)||
 (vs==0xF303F5C164D8201Dull&&!ps));
}
inline GeometryStats GeometryInspect(uint8_t* data,uint64_t bytes,uint32_t count,int32_t base,uint32_t first,uint32_t limit,int mode){
 GeometryStats r;
 if(!data||!count||count%3||count>bytes/2||!limit||limit==UINT32_MAX)return r;
 auto read=[&](uint32_t i){auto p=data+2ull*i;return uint32_t(p[0])+(uint32_t(p[1])<<8);};
 for(uint32_t t=0;t<count;t+=3){
  bool keep=true;
  for(uint32_t j=t;j<t+3;++j){
   uint32_t v=read(j);
   r.lo=std::min(r.lo,v);r.hi=std::max(r.hi,v);
   if(!RebasedVertex(v,base,first,limit)){
    if(!r.bad){r.first_bad=j;r.bad_value=v;}
    ++r.bad;keep=false;
   }
   if(!RebasedVertex((v>>8)|((v&255)<<8),base,first,limit))++r.reverse_bad;
  }
  if(keep){
   if(mode==2 && r.good!=t)for(unsigned j=0;j<6;++j)data[2ull*r.good+j]=data[2ull*t+j];
   r.good+=3;
  }
 }
 if(!r.bad || mode==2)r.submitted=r.good;
 else if(mode==3 && !base && !first && r.lo>0 && r.hi-r.lo+1==limit){
  // Only a complete span can define an unambiguous origin. Never enlarge a stream.
  for(uint32_t i=0;i<count;++i){
   auto v=read(i)-r.lo;data[2ull*i]=uint8_t(v);data[2ull*i+1]=uint8_t(v>>8);
  }
  r.submitted=count;
 }
 return r;
}
}

