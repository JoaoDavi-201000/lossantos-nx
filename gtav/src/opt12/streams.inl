// TU27 ABI, adapted from gtav-nx (GPL-3.0). See NOTICE-NX.
#include <arm_neon.h>
REXCVAR_DECLARE(bool,gtav_nr_d3d_consts);
REXCVAR_DECLARE(bool,gtav_native_rewrites);
REXCVAR_DEFINE_BOOL(gtav_nr_ramp,false,"GTAV","Use native 64 sample mono to quad gain ramp");
namespace gtav {
static inline bool DirectSpan(uint32_t start,unsigned length){
 return start>=0x10000u&&start<=0x9fffffffu-length;
}
bool Constants(PPCContext& ctx,uint8_t* base,bool pixel){
 if(!REXCVAR_GET(gtav_nr_d3d_consts)||!REXCVAR_GET(gtav_native_rewrites))return false;
 const unsigned first=ctx.r4.u32,dev=ctx.r3.u32,src=ctx.r5.u32;
 if(first>=256||ctx.r6.u64>256-first||!ctx.r6.u64||(dev&15u)||!DirectSpan(dev,632*16))return false;
 const unsigned count=ctx.r6.u32,bytes=count*16;
 const unsigned offset=(first+(pixel?376u:120u))*16u, dst=dev+offset;
 if(!DirectSpan(src,bytes)||(src<dst+bytes&&dst<src+bytes))return false;
 std::memcpy(base+dst,base+src,bytes);
 MarkCards(base,dst,bytes);
 uint64_t bits;
 const auto flag=dev+(pixel?8u:0u);
 std::memcpy(&bits,base+flag,8);
 bits|=__builtin_bswap64(ctx.r7.u64);
 std::memcpy(base+flag,&bits,8);
 MarkCards(base,flag,8);
 // Unlike the generic implementation, these registers are live on exit.
 ctx.r5.u64=16;ctx.r9.u64=count%4;
 ctx.r8.u64=count<4?128:48;
 if(count>=4){ctx.r4.u64=64;ctx.r6.u64=32;}
 if(pixel)ctx.r10.u64=ctx.r3.u64+offset+bytes;
 return true;
}
bool Ramp(PPCContext& ctx,uint8_t* base){
 if(!REXCVAR_GET(gtav_nr_ramp)||!REXCVAR_GET(gtav_native_rewrites))return false;
 const auto src=ctx.r3.u32,dst=ctx.r4.u32;
 if(((src|dst)&15u)||!DirectSpan(src,256)||!DirectSpan(dst,1024)||(src<dst+1024&&dst<src+256))return false;
 ctx.fpscr.enableFlushMode();
 auto reverse=[](float32x4_t v){v=vrev64q_f32(v);return vextq_f32(v,v,2);};
 auto read=[](const uint8_t* p){return vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(p)));};
 auto gain=reverse(vld1q_f32(ctx.v1.f32)), step=reverse(vld1q_f32(ctx.v2.f32));
 for(unsigned i=0;i<64;i+=4){
  const auto x=read(base+src+i*4);
  auto sample=[&]<int lane>(){
   auto* p=base+dst+(i+lane)*16;
   const auto y=vaddq_f32(read(p),vmulq_laneq_f32(gain,x,lane));
   vst1q_u8(p,vrev32q_u8(vreinterpretq_u8_f32(y)));
   gain=vaddq_f32(gain,step);
  };
  sample.template operator()<0>();sample.template operator()<1>();
  sample.template operator()<2>();sample.template operator()<3>();
 }
 MarkCards(base,dst,1024);
 return true;
}
}
