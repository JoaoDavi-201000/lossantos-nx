#version 460
// banjo-dk ubo=0x20 ssbo=0x0 tex=1
#extension GL_ARB_bindless_texture : require
layout(std140,binding=5) uniform FilterPush { vec4 rect; vec4 dims; uint imageId; uint samplerId; } pc;
#define dk_src sampler2D(uvec2(pc.imageId|(pc.samplerId<<20u),0u))
#define invSize pc.dims.zw
#define uv11 (gl_FragCoord.xy*pc.dims.xy*invSize)
layout(location=0) out vec4 result11;

vec4 readAt(vec2 p){return textureLod(dk_src,p,0.0);}
float luma(vec2 p){return dot(readAt(p).rgb,vec3(.299,.587,.114));}
// SMAA pass 2: bounded line searches, analytic area weights (no external lookup texture).
float area(vec2 p,int axis){
 vec2 n=axis==0?vec2(invSize.x,0):vec2(0,invSize.y);
 vec2 t=axis==0?vec2(0,invSize.y):vec2(invSize.x,0);
 vec2 lengthLR=vec2(0),ends=vec2(0);
 for(int dir=0;dir<2;dir++){
  float signD=dir==0?-1.:1.;
  vec2 q=p;
  for(int i=0;i<8;i++){
   vec2 endUV=dir==0?q:q+t;
   vec2 corner=vec2(readAt(endUV)[1-axis],readAt(endUV-n)[1-axis]);
   if(max(corner.x,corner.y)>.5){ends[dir]=corner.x-corner.y;break;}
   q+=signD*t;
   if(readAt(q)[axis]<.5)break;
   lengthLR[dir]+=1.;
  }
 }
 float span=lengthLR.x+lengthLR.y+1.;
 float area=.5*mix(ends.x,ends.y,(lengthLR.x+.5)/span);
 return clamp(area,-.45,.45);
}
void main(){
 vec2 e=readAt(uv11).rg;
 float x=e.x>.5?area(uv11,0):0.,y=e.y>.5?area(uv11,1):0.;
 result11=max(vec4(x,-x,y,-y),vec4(0));
}
