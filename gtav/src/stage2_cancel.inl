// Adapted from LoLrD/gtav-nx v0.3.0, gtav_sound_lookahead.cpp (GPL-3.0).
// The direct fast call passes its local guest stack pointer separately.
REX_EXTERN(sub_831EB5E8);
REXCVAR_DECLARE(bool,gtav_audio_diag);
void LsnxCancelSound(PPCContext& ctx,uint8_t* base,uint32_t sound,uint32_t now,uint64_t stack) {
  using namespace gtav::audio2;
  if(!sound || sound>0xffffff30u)return;
  static thread_local unsigned poll=0;
  if((++poll&1023u)==0 && REXCVAR_GET(gtav_audio_diag)) {
    REXLOG_INFO("[audio2] starts={} late={} max_late_ms={} cancelled={}",
                timing.ready,timing.late,timing.worst,timing.cancelled);
    timing={};
  }
  if(!Stopping(base[sound+109],base[sound+206]))return;
  const auto requested=Read(base,sound+56);
  const uint32_t elapsed=(requested&0x80000000u)?0u:now-requested;
  const uint32_t period=Read(base,sound+144);
  uint32_t first=0,earliest=0,dropped=0;
  for(uint32_t i=0;i<8;++i){
    const auto index=base[sound+92+i];
    if(index==255)continue;
    const auto when=Read(base,sound+172+4*i);
    if(when<=elapsed || when-elapsed<=delay)continue;
    const auto pools=Read(base,0x83D10D3Cu),stride=Read(base,0x83D10D14u);
    const uint64_t table=uint64_t(pools)+12064ull*base[sound+70]+12052;
    if(!pools || table>0xfffffffcu || stride<113)continue;
    const auto bank=Read(base,uint32_t(table));
    const uint64_t entry=uint64_t(bank)+uint64_t(stride)*index;
    if(!bank || entry>0xffffff8fu || entry==sound)continue;
    const auto child=uint32_t(entry);
    const uint32_t state=base[child+112];
    const bool playing=(state&3u)==2;
    uint32_t stop=0;
    if(playing){
      const uint32_t type=state&~3u;
      if(!type)continue;
      stop=Read(base,0x8398D450u+type-4);
      if((stop&3u) || stop-0x82210000u>=0x016a60f4u)continue;
    }
    // Dispatch on a private context so early cancellation cannot overwrite
    // the caller's register state. The original slot destructor owns release.
    PPCContext local=ctx;
    local.r1.u64=stack;
    if(playing){
      local.r3.u64=child;
      gtav::guest::CallGuest(local,base,stop);
      base[child+112]|=3;
      gtav::MarkCards(base,child+112,1);
    }
    local.r1.u64=stack;
    local.r3.u64=sound;
    local.r4.u64=i;
    sub_831EB5E8(local,base);
    base[sound+204]&=uint8_t(~(1u<<i));
    if(!dropped || when<earliest){earliest=when;first=i;}
    ++dropped;
  }
  if(!dropped)return;
  timing.cancelled+=dropped;
  // Snapshot the earliest timestamp before freeing its child. The arithmetic
  // is intentionally modulo 2^32, matching the guest's beat cursor.
  gtav::guest::Put(base+sound+140,earliest-delay-period);
  base[sound+205]=uint8_t(first);
  const auto left=Read(base,sound+148);
  if(left!=UINT32_MAX)gtav::guest::Put(base+sound+148,left+dropped);
  gtav::MarkCards(base,sound+92,114);
}
