// Render-thread only. Read the unchanged target after its normal fence, at
// most six times on entry. Only pixel coordinates survive calibration.
struct DiagramView {
 std::unique_ptr<plume::RenderBuffer> read;
 int slot=-1;
 unsigned epoch=0,pending=0,tries=0,age=0,style=0,w=0,h=0;
 gtav::diagram::Grid last{},grid{};
 void reset(unsigned next,unsigned width,unsigned height){
  style=next;w=width;h=height;++epoch;last={};grid={};age=tries=0;
 }
 void finish(unsigned retired){
  if(slot!=int(retired))return;
  slot=-1;
  if(pending==epoch){
   auto* p=static_cast<const uint8_t*>(read->map());
   if(p){
    auto g=gtav::diagram::locate(p,int(w),int(h));
    read->unmap();
    if(g.near(last)){
     grid=g;
     REXLOG_INFO("[controls] labels locked style={} x={} y={} step={}",style,g.left,g.center[0],g.step);
    }
    last=g;
   }
   if(!grid && tries==6)REXLOG_WARN("[controls] diagram not confirmed, keeping native labels");
  }
  read.reset();
 }
} diagram_;
void DiagramRows(unsigned slot,unsigned image,plume::RenderTexture* target,uint32_t w,uint32_t h){
 using namespace plume;
 auto& d=diagram_;
 unsigned style=gtav::diagram::drawn.exchange(0);
 if(!gtav::layout::policy.paused.load()||style>3||w>1920||h>1080||!target)style=0;
 pause2::diagramShown.store(style!=0);
 if(style!=d.style||d.w!=w||d.h!=h)d.reset(style,w,h);
 if(!style)return;
 if(d.grid){
  if(gtav::layout::policy.inverted.load())return;
  // Blit left the native full-screen triangle and the unmodified front
  // texture bound. Always sample that original, never an already shifted row.
  d.grid.compose(false,[&](int l,int t,int r,int b,int dy){
   list_->setViewports(RenderViewport(0,float(dy),float(w),float(h)));
   list_->setScissors(RenderRect(l,t,r,b));
   list_->drawInstanced(3,1,0,0);
  });
  list_->setViewports(RenderViewport(0,0,float(w),float(h)));
  list_->setScissors(RenderRect(0,0,int(w),int(h)));
  return;
 }
 // The native order already matches position-based input. Delay
 // calibration until the letter-based layout actually needs composition.
 if(gtav::layout::policy.inverted.load()||++d.age<3||d.slot!=-1||d.tries>=6)return;
 ++d.tries;
 try{d.read=device_->createBuffer(RenderBufferDesc::ReadbackBuffer(uint64_t(w)*h*4,RenderBufferFlag::HOST_CACHED));}
 catch(...){return;}
 if(!d.read||!d.read->getDeviceAddress()
#ifdef PLUME_DEKO3D
    ||!static_cast<const Deko3DBuffer*>(d.read.get())->block
#endif
 ){d.read.reset();return;}
 d.slot=int(slot);d.pending=d.epoch;
 list_->setFramebuffer(nullptr);
 list_->barriers(RenderBarrierStage::COPY,RenderTextureBarrier(target,RenderTextureLayout::COPY_SOURCE));
 list_->copyTextureRegion(RenderTextureCopyLocation::PlacedFootprint(d.read.get(),kSwapchainFormat,w,h,1,w),
                          RenderTextureCopyLocation::Subresource(target));
 list_->barriers(RenderBarrierStage::GRAPHICS,RenderTextureBarrier(target,RenderTextureLayout::COLOR_WRITE));
 list_->setFramebuffer(framebuffers_[image].get());
 list_->setViewports(RenderViewport(0,0,float(w),float(h)));
 list_->setScissors(RenderRect(0,0,int(w),int(h)));
}
