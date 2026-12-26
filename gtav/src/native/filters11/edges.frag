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
// SMAA pass 1: west/north edges with local contrast adaptation.
void main(){
 vec2 p=uv11,x=vec2(invSize.x,0),y=vec2(0,invSize.y);
 float c=luma(p),l=luma(p-x),t=luma(p-y);
 vec2 d=abs(c-vec2(l,t));
 float peak=max(max(d.x,d.y),max(abs(c-luma(p+x)),abs(c-luma(p+y))));
 peak=max(peak,max(abs(l-luma(p-2.*x)),abs(t-luma(p-2.*y))));
 result11=vec4(step(vec2(max(.08,.5*peak)),d),0,1);
}
