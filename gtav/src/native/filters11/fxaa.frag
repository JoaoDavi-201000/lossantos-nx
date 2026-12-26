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
// Directional contrast search on scene luminance.
void main(){
 vec2 p=uv11,d=invSize;
 vec4 m=readAt(p);
 float nw=luma(p-d),ne=luma(p+vec2(d.x,-d.y)),sw=luma(p+vec2(-d.x,d.y)),se=luma(p+d);
 float c=dot(m.rgb,vec3(.299,.587,.114));
 float lo=min(c,min(min(nw,ne),min(sw,se))),hi=max(c,max(max(nw,ne),max(sw,se)));
 if(hi-lo<max(.05,hi*.125)){result11=m;return;}
 vec2 e=vec2(sw+se-nw-ne,nw+sw-ne-se);
 float red=max((nw+ne+sw+se)*.03125,.0078125);
 e=clamp(e/(min(abs(e.x),abs(e.y))+red),vec2(-8),vec2(8))*d;
 vec3 a=.5*(readAt(p-e/6.).rgb+readAt(p+e/6.).rgb);
 vec3 b=.5*a+.25*(readAt(p-.5*e).rgb+readAt(p+.5*e).rgb);
 float k=dot(b,vec3(.299,.587,.114));
 result11=vec4((k<lo||k>hi)?a:b,m.a);
}
