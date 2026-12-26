#pragma once
#include <cstdint>
#include <simde/arm/neon.h>
namespace gtav::v102 {
inline bool RampEligible(uint32_t s,uint32_t d) {
 return s && d && !((s|d)&15u) && uint64_t(s)+256<=0x100000000ull &&
   uint64_t(d)+1024<=0x100000000ull &&
   (uint64_t(s)+256<=d || uint64_t(d)+1024<=s);
}
inline simde_float32x4_t ReverseLanes(simde_float32x4_t v) {
 auto p=simde_vrev64q_f32(v);
 return simde_vextq_f32(p,p,2);
}
inline simde_float32x4_t ReadBE(const uint8_t* p) {
 return simde_vreinterpretq_f32_u8(simde_vrev32q_u8(simde_vld1q_u8(p)));
}
inline void WriteBE(uint8_t* p,simde_float32x4_t x) {
 simde_vst1q_u8(p,simde_vrev32q_u8(simde_vreinterpretq_u8_f32(x)));
}
template<int Lane> inline void Sample(uint8_t* p,simde_float32x4_t x,
                      simde_float32x4_t& gain,simde_float32x4_t step) {
 auto product=simde_vmulq_f32(simde_vdupq_laneq_f32(x,Lane),gain);
 WriteBE(p,simde_vaddq_f32(product,ReadBE(p)));
 gain=simde_vaddq_f32(gain,step);
}
// Guest input registers are in reversed lane order. The base generated function
// uses local registers for its temporaries; do not change the caller's PPC context.
inline void Ramp(const uint8_t* in,uint8_t* out,const float* g,const float* delta) {
 auto gain=ReverseLanes(simde_vld1q_f32(g)),step=ReverseLanes(simde_vld1q_f32(delta));
 for(unsigned j=0;j<16;++j) {
   auto x=ReadBE(in+16*j);
   Sample<0>(out+64*j,x,gain,step);Sample<1>(out+64*j+16,x,gain,step);
   Sample<2>(out+64*j+32,x,gain,step);Sample<3>(out+64*j+48,x,gain,step);
 }
}
}
