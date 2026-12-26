#version 460
// banjo-dk ubo=0x20 ssbo=0x1 tex=1
#extension GL_ARB_bindless_texture : require
layout(local_size_x=8,local_size_y=8,local_size_z=1) in;
layout(binding=0,std430) buffer Words { uint words[]; } dest;
layout(std140,binding=5) uniform Push {
 uint textureIndex;uint width;uint height;uint pitch;uint region;
 uint first;uint end;int delta;uint flags;
} p;
uint swapWord(uint v,uint e) {
 if(e==1u||e==2u)v=((v&0x00ff00ffu)<<8u)|((v>>8u)&0x00ff00ffu);
 if(e==2u||e==3u)v=(v<<16u)|(v>>16u);
 return v;
}
// Forward address from upstream resolve_fetch_cs; 8 bytes per FP16x4 texel.
uint tiled(uint x,uint y,uint pitch) {
 const uint shift=9u;
 uint tile=(((x>>5u)+(y>>5u)*((pitch+31u)>>5u))<<shift)&0x1fffffffu;
 uint micro=(((x&7u)+((y<<2u)&24u))<<shift)>>6u;
 uint a=2u*(tile+(micro&~15u))+(micro&15u)+(((y>>3u)&1u)<<shift)+((y&1u)<<4u);
 uint b=((2u*((x>>3u)+((y>>2u)&2u)))&6u)+((y>>4u)&1u);
 return ((b&1u)<<11u)+(((a>>6u)&7u)<<8u)+((b&~1u)<<5u)+((a&~511u)<<3u)+(a&63u);
}
void main(){
 uvec2 xy=gl_GlobalInvocationID.xy;
 if(xy.x>=p.width||xy.y>=p.height)return;
 uint at=(p.flags&1u)!=0u?tiled(xy.x,xy.y,p.pitch):(xy.y*p.pitch+xy.x)*8u;
 if(at<p.first||at+8u>p.end)return;
 int rel=int(at)+p.delta;
 if(rel<0)return;
 uint word=(p.region+uint(rel))>>2u;
 vec4 v=texelFetch(sampler2D(uvec2(p.textureIndex,0u)),ivec2(xy),0);
 uint e=(p.flags>>1u)&3u;
 dest.words[word]=swapWord(packHalf2x16(v.xy),e);
 dest.words[word+1u]=swapWord(packHalf2x16(v.zw),e);
}
