// lossantos-nx, Deko3D. See NOTICE-NX. One ordered queue owns the whole graph.
// Commands are CPU-written. Each region needs its own completion fence.
// Uniforms, descriptor tables and shader code are immutable during presentation.
// All writes to history, HUD, scratch images and original are GPU-only, ordered
// by full barriers on this same queue. Never put these on a second queue without
// separate display images and read-completion fences.
class SubmitRing {
  static constexpr unsigned Capacity=4, Bytes=512*1024, Marks=4;
  static_assert(Bytes%DK_CMDMEM_ALIGNMENT==0);
  struct Slice {
    DkFence done{};
    bool pending=false;
    unsigned marks=0;
  };
  std::array<Slice,Capacity> slices{};
  unsigned count=0, cursor=0, current=0;
  std::unique_ptr<Block> memory, reports;
  DkQueue queue=nullptr;
  DkCmdBuf cmd=nullptr;
  struct Counters {
    uint64_t waits=0,waitTicks=0,peakTicks=0,submitTicks=0,acquireTicks=0,presentTicks=0;
    uint64_t batches=0,acquires=0,presents=0,pairs=0,misses=0,bad=0,stalls=0;
    uint64_t input=0,compute=0,overlay=0,copy=0,chains=0,copies=0;
  } stats;
  bool sample=false;
  uint64_t frames=0, lastPair=0;
  uint64_t resets=0,errors=0;
  // Count submitted pairs separately from actual scanout on the display.
  uint64_t pairTicks=0,pairIntervals=0,longestPair=0;
  // A window spans 600 batches at most before the next successful pair.
  // Each pair takes two batches. Track intervals between pair submissions.
  std::array<uint64_t,300> intervals{};
  static double meanUs(uint64_t ticks,uint64_t n) {
    return n ? (double(ticks)*1.e6/double(armGetSystemTickFreq()))/double(n) : 0.;
  }
  void collect(unsigned slot) {
    auto& s=slices[slot];
    if(!s.marks)return;
    const auto* data=static_cast<volatile uint64_t*>(reports->cpu())+slot*Marks*2;
    uint64_t t[Marks]{};
    unsigned n=s.marks;s.marks=0;
    if(n!=Marks&&n!=2){++stats.bad;return;}
    for(unsigned i=0;i<n;++i){
      t[i]=data[i*2+1];
      if(!t[i]||(i&&t[i]<t[i-1])){++stats.bad;return;}
    }
    if(n==2){
      stats.copy+=dkTimestampToNs(t[1]-t[0]);++stats.copies;
    }else{
      stats.input+=dkTimestampToNs(t[1]-t[0]);
      stats.compute+=dkTimestampToNs(t[2]-t[1]);
      stats.overlay+=dkTimestampToNs(t[3]-t[2]);++stats.chains;
    }
  }
  void retire(unsigned i) {
    auto& slot=slices[i];
    if(!slot.pending)return;
    const auto start=armGetSystemTick();
    auto status=dkFenceWait(&slot.done,0);
    if(status==DkResult_Timeout){
      ++stats.stalls;
      status=dkFenceWait(&slot.done,2'000'000'000LL);
    }
    if(status!=DkResult_Success) Fail("LSFG slice did not complete");
    const uint64_t ticks=armGetSystemTick()-start;
    stats.waitTicks+=ticks;stats.peakTicks=std::max(stats.peakTicks,ticks);++stats.waits;
    slot.pending=false;
    collect(i);
  }
public:
  ~SubmitRing(){close();}
  void open(DkDevice device,DkQueue q) {
    queue=q;
    constexpr auto flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached;
    for(unsigned n=Capacity;n;n/=2){
      try {memory=std::make_unique<Block>(device,n*Bytes,flags);count=n;break;}
      catch(const std::exception&){if(n==1)throw;}
    }
    DkCmdBufMaker maker;dkCmdBufMakerDefaults(&maker,device);
    cmd=dkCmdBufCreate(&maker);
    if(!cmd)Fail("LSFG command buffer allocation failed");
    // Timestamps are optional. One 4 KiB block, sampled once per 30 inputs.
    try { reports=std::make_unique<Block>(device,Capacity*Marks*16,flags); }
    catch(const std::exception&){REXLOG_WARN("[lsfg] GPU timestamps unavailable");}
    REXLOG_INFO("[lsfg] command slots={} KiB={} gpu_sampling={}",count,count*Bytes/1024,bool(reports));
  }
  void historyReset() {++resets;lastPair=0;}
  void close() {
    // Shutdown, resizing, mode changes or failed submissions only.
    if(queue && cmd){
      dkQueueWaitIdle(queue);
      REXLOG_INFO("[lsfg] close pending_batches={} history_resets={} misses={}",stats.batches,resets,stats.misses);
    }
    if(cmd)dkCmdBufDestroy(cmd);
    cmd=nullptr;queue=nullptr;reports.reset();memory.reset();
    slices={};stats={};lastPair=pairTicks=pairIntervals=longestPair=resets=errors=0;count=cursor=current=0;frames=0;sample=false;
  }
  void mark() {
    if(!sample)return;
    auto& n=slices[current].marks;
    if(n>=Marks)Fail("LSFG timestamp overflow");
    const unsigned i=current*Marks+n++;
    static_cast<volatile uint64_t*>(reports->cpu())[2*i+1]=0;
    dkCmdBufReportCounter(cmd,DkCounter_Timestamp,reports->gpu()+16*i);
  }
  // Resolve a possible timeout before taking ownership of the next display image.
  void prepareCopy(){retire(cursor);}
  DkCmdBuf begin(bool copy) {
    if(!copy)sample=reports && (frames++%30==0);
    current=cursor;
    retire(current);
    dkCmdBufClear(cmd);
    dkCmdBufAddMemory(cmd,memory->block,current*Bytes,Bytes);
    dkCmdBufBarrier(cmd,DkBarrier_Full,DkInvalidateFlags_Image|DkInvalidateFlags_Descriptors);
    mark();
    return cmd;
  }
  void submit(plume::Deko3DCommandFence* sceneFence=nullptr) {
    const auto start=armGetSystemTick();
    auto& s=slices[current];
    dkCmdBufBarrier(cmd,DkBarrier_Full,DkInvalidateFlags_Image|DkInvalidateFlags_Descriptors);
    mark();
    const auto list=dkCmdBufFinishList(cmd);
    if(!list)Fail("empty LSFG list");
    dkQueueSubmitCommands(queue,list);
    dkQueueSignalFence(queue,&s.done,s.marks!=0);
    s.pending=true;
    // The pass that reads the borrowed frame must finish before Plume can
    // recycle it. No extra serial or queue flush on the successful path.
    if(sceneFence){
      dkQueueSignalFence(queue,&sceneFence->fence,true);
      sceneFence->pending=true;
    }
    dkQueueFlush(queue);
    cursor=(cursor+1)%count;
    ++stats.batches;stats.submitTicks+=armGetSystemTick()-start;
    if(dkQueueIsInErrorState(queue))Fail("LSFG queue error");
  }
  void acquire(uint64_t ticks,bool ok) {
    stats.acquireTicks+=ticks;++stats.acquires;
    if(!ok){
      ++stats.misses;
      if(++errors==1||errors%60==0)REXLOG_WARN("[lsfg] original image unavailable failures={}",errors);
    }
  }
  void present(uint64_t ticks,bool pair) {
    stats.presentTicks+=ticks;++stats.presents;
    if(pair){
      ++stats.pairs;
      const uint64_t now=armGetSystemTick();
      if(lastPair && now>lastPair){
        const auto delta=now-lastPair;
        if(pairIntervals<intervals.size()){
          intervals[pairIntervals++]=delta;pairTicks+=delta;
        }
        longestPair=std::max(longestPair,delta);
      }
      lastPair=now;
    }
    if(stats.batches<600||!pair)return;
    std::sort(intervals.begin(),intervals.begin()+pairIntervals);
    auto percentile=[&](unsigned pct){
      return pairIntervals?meanUs(intervals[(pct*pairIntervals+99)/100-1],1):0.;
    };
    const double chains=stats.chains ? double(stats.chains)*1000. : 1.;
    const double copies=stats.copies ? double(stats.copies)*1000. : 1.;
    REXLOG_INFO("[diag:LSFG] batches={} pairs={} history_resets={} pair_us={:.1f} peak_pair_us={:.1f} acquire_fail={} reuse={} blocked={} CPU_us wait={:.2f} max_wait={:.2f} submit={:.2f} acquire={:.2f} present={:.2f} GPU_us samples={}/{} invalid={} input={:.2f} compute={:.2f} mix={:.2f} copy={:.2f} pair_us_p50_p95_p99={:.1f}/{:.1f}/{:.1f}",
      stats.batches,stats.pairs,resets,meanUs(pairTicks,pairIntervals),meanUs(longestPair,1),
      stats.misses,stats.waits,stats.stalls,
      meanUs(stats.waitTicks,stats.waits),meanUs(stats.peakTicks,1),
      meanUs(stats.submitTicks,stats.batches),meanUs(stats.acquireTicks,stats.acquires),
      meanUs(stats.presentTicks,stats.presents),stats.chains,stats.copies,stats.bad,
      stats.input/chains,stats.compute/chains,stats.overlay/chains,stats.copy/copies,percentile(50),percentile(95),percentile(99));
    stats={};resets=pairTicks=pairIntervals=longestPair=0;
  }
};
