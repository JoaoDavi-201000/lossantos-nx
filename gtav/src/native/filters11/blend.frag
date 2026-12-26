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
// SMAA pass 3: blend along the strongest axis. Keep original alpha.
#define weights11 sampler2D(uvec2(uint(pc.dims.x)|(pc.samplerId<<20u),0u))
void main(){
 vec2 p=gl_FragCoord.xy*invSize,d=invSize;
 vec4 w=textureLod(weights11,p,0.);
 float a=w.r,b=textureLod(weights11,p+vec2(d.x,0),0.).g;
 float c=w.b,e=textureLod(weights11,p+vec2(0,d.y),0.).a;
 vec4 m=readAt(p);
 vec2 dx=vec2(d.x,0),dy=vec2(0,d.y);
 vec3 col= max(a,b)>max(c,e)? m.rgb*(1.-a-b)+a*readAt(p-dx).rgb+b*readAt(p+dx).rgb:
  m.rgb*(1.-c-e)+c*readAt(p-dy).rgb+e*readAt(p+dy).rgb;
 result11=vec4(col,m.a);
}
