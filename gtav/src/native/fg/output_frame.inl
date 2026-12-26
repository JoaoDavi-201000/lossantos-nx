// Preserve the real frame's FPS pixels even if no clean HUD texture was available.
inline void OutputFrame(DkCmdBuf cmd,const DkImage& generated,uint32_t sw,uint32_t sh,
                        const DkImage& real,uint32_t w,uint32_t h,
                        const DkImage& original,unsigned rows) {
 using namespace gtav::native::hud;
 if(!rows){Blit(cmd,generated,sw,sh,real,w,h);return;}
 DkImageView sv,dv;
 dkImageViewDefaults(&sv,&generated);dkImageViewDefaults(&dv,&real);
 auto copy=[&](Box in,Box out){
   const DkImageRect sr{in.x,in.y,0,in.w,in.h,1},dr{out.x,out.y,0,out.w,out.h,1};
   const uint32_t flags=in.w==out.w&&in.h==out.h?0u:uint32_t(DkBlitFlag_FilterLinear);
   dkCmdBufBlitImage(cmd,&sv,&sr,&dv,&dr,flags,0);
 };
 if(aroundCounter(rows,sw,sh,w,h,copy))return;
 // Odd-sized outputs must not change the sampling grid across a split.
 Blit(cmd,generated,sw,sh,real,w,h);
 dkCmdBufBarrier(cmd,DkBarrier_Full,DkInvalidateFlags_Image);
 dkImageViewDefaults(&sv,&original);
 Box tile{0,0,std::min(w,uint32_t((uint64_t(w)*82+1279)/1280+2)),
              std::min(h,uint32_t((uint64_t(h)*66+719)/720+2))};
 copy(tile,tile);
}
