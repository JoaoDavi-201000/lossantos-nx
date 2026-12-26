#version 460
// banjo-dk ubo=0x20 ssbo=0x0 tex=1
#extension GL_ARB_bindless_texture : require
layout(std140,binding=5) uniform Push { uint TextureIndex; uint Divisor; ivec2 Unused; float Scale; uint Mode; } p;
layout(location=0) out float result;
void main(){ ivec2 xy=ivec2(gl_FragCoord.xy)*int(p.Divisor)+ivec2(int(p.Divisor/2u));
vec4 v=texelFetch(sampler2D(uvec2(p.TextureIndex,0u)),xy,0); result=v.x; }
