#include "gtav_guest.h"
#include <rex/cvar.h>
#include <rex/hook.h>
#include <zstd.h>
#include <cstring>
#include <memory>
#include <mutex>
#include <unordered_map>

REXCVAR_DEFINE_BOOL(gtav_archive_zstd, true, "GTAV", "Read Zstandard-packed archives alongside the original LZX path");
REX_EXTERN(__imp__sub_8378FB58);
REX_EXTERN(__imp__sub_8378FB80);
REX_EXTERN(__imp__sub_8378FBA8);
REX_EXTERN(__imp__sub_8378FBD8);
REX_EXTERN(__imp__sub_8378FC28);

namespace {
constexpr uint32_t kBad = 0x80004005u;
constexpr unsigned char kMagic[]{0x28, 0xb5, 0x2f, 0xfd};
bool Span(uint32_t addr, uint32_t len) {
  return !len || (addr >= 0x10000u && uint64_t(addr) + len <= 0xe0000000ull);
}
struct DecoderDelete { void operator()(ZSTD_DCtx* p) const { ZSTD_freeDCtx(p); } };
struct Stream {
  std::unique_ptr<ZSTD_DCtx, DecoderDelete> dc;
  bool done=false, bad=false;
};
std::mutex lock;
std::unordered_map<uint32_t, Stream> streams;
void reset(uint32_t id) { std::scoped_lock hold(lock); streams.erase(id); }

bool decode(PPCContext& c, uint8_t* base) {
  using gtav::guest::Get; using gtav::guest::Put; using gtav::guest::Mark;
  const uint32_t id=c.r3.u32, dst=c.r4.u32, pn=c.r5.u32, src=c.r6.u32, pm=c.r7.u32;
  if (!Span(pn,4) || !Span(pm,4)) return false;
  const uint32_t capacity=Get(base+pn), bytes=Get(base+pm);
  std::scoped_lock hold(lock);
  auto it=streams.find(id);
  if(it==streams.end()) {
    if(!REXCVAR_GET(gtav_archive_zstd) || bytes<4 || !Span(src,bytes) ||
       std::memcmp(base+src,kMagic,4)!=0) return false;
    if(streams.size()>=64) { c.r3.s64=int32_t(kBad); return true; }
    Stream s; s.dc.reset(ZSTD_createDCtx());
    if(!s.dc || ZSTD_isError(ZSTD_DCtx_setParameter(s.dc.get(),ZSTD_d_windowLogMax,17))) {
      c.r3.s64=int32_t(kBad); return true;
    }
    it=streams.emplace(id,std::move(s)).first;
  }
  Stream& s=it->second;
  uint32_t produced=0, consumed=0;
  if (!s.done && !s.bad) {
    if (!Span(dst,capacity) || !Span(src,bytes)) s.bad=true;
    else {
      ZSTD_outBuffer out{capacity?base+dst:nullptr,capacity,0};
      ZSTD_inBuffer in{bytes?base+src:nullptr,bytes,0};
      for (;;) {
        const auto prev_in=in.pos, prev_out=out.pos;
        const size_t rc=ZSTD_decompressStream(s.dc.get(),&out,&in);
        if(ZSTD_isError(rc)) { s.bad=true; break; }
        if(!rc) { s.done=true; s.dc.reset(); break; }
        if(in.pos==in.size || out.pos==out.size || (in.pos==prev_in && out.pos==prev_out)) break;
      }
      produced=static_cast<uint32_t>(out.pos);
      consumed=static_cast<uint32_t>(in.pos);
    }
  }
  if(produced) Mark(base,dst,produced);
  Put(base+pn,produced); Mark(base,pn,4);
  Put(base+pm,consumed); Mark(base,pm,4);
  c.r3.s64=s.bad?int32_t(kBad):0;
  return true;
}
}
REX_HOOK_RAW(sub_8378FB80) { if(!decode(ctx,base)) __imp__sub_8378FB80(ctx,base); }
REX_HOOK_RAW(sub_8378FB58) { reset(ctx.r3.u32); __imp__sub_8378FB58(ctx,base); }
REX_HOOK_RAW(sub_8378FBA8) { reset(ctx.r6.u32); __imp__sub_8378FBA8(ctx,base); }
REX_HOOK_RAW(sub_8378FBD8) { reset(ctx.r3.u32); __imp__sub_8378FBD8(ctx,base); }
REX_HOOK_RAW(sub_8378FC28) {
  const uint32_t out=ctx.r6.u32;
  __imp__sub_8378FC28(ctx,base);
  if(ctx.r3.s32>=0 && Span(out,4)) reset(gtav::guest::Get(base+out));
}

extern "C" uint64_t __real___fast_sub_8378FB80(PPCContext&,uint8_t*,uint64_t,uint64_t);
extern "C" uint64_t __real___fast_sub_8378FB58(PPCContext&,uint8_t*,uint64_t,uint64_t);
extern "C" uint64_t __real___fast_sub_8378FBD8(PPCContext&,uint8_t*,uint64_t,uint64_t);
extern "C" uint64_t __real___fast_sub_8378FBA8(PPCContext&,uint8_t*,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t);
extern "C" uint64_t __real___fast_sub_8378FC28(PPCContext&,uint8_t*,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t);
extern "C" uint64_t __wrap___fast_sub_8378FB80(PPCContext& c,uint8_t* b,uint64_t id,uint64_t sp) {
  const uint64_t previous=c.r3.u64;
  c.r3.u64=id;
  if(decode(c,b)) return c.r3.u64;
  c.r3.u64=previous;
  return __real___fast_sub_8378FB80(c,b,id,sp);
}
extern "C" uint64_t __wrap___fast_sub_8378FB58(PPCContext& c,uint8_t* b,uint64_t id,uint64_t sp) {
  reset(uint32_t(id)); return __real___fast_sub_8378FB58(c,b,id,sp);
}
extern "C" uint64_t __wrap___fast_sub_8378FBD8(PPCContext& c,uint8_t* b,uint64_t id,uint64_t sp) {
  reset(uint32_t(id)); return __real___fast_sub_8378FBD8(c,b,id,sp);
}
extern "C" uint64_t __wrap___fast_sub_8378FBA8(PPCContext& c,uint8_t* b,uint64_t a,uint64_t d,uint64_t e,uint64_t id,uint64_t g,uint64_t sp) {
  reset(uint32_t(id)); return __real___fast_sub_8378FBA8(c,b,a,d,e,id,g,sp);
}
extern "C" uint64_t __wrap___fast_sub_8378FC28(PPCContext& c,uint8_t* b,uint64_t a,uint64_t d,uint64_t e,uint64_t out,uint64_t sp) {
  const auto result=__real___fast_sub_8378FC28(c,b,a,d,e,out,sp);
  if(int32_t(result)>=0 && Span(uint32_t(out),4)) reset(gtav::guest::Get(b+uint32_t(out)));
  return result;
}

extern "C" __attribute__((noipa)) bool gtav_zstd_try_fast(PPCContext& c,uint8_t* b,uint64_t id,uint64_t* result) {
 const uint64_t previous=c.r3.u64;
 c.r3.u64=id;
 if (decode(c,b)) { *result=c.r3.u64; return true; }
 c.r3.u64=previous;
 return false;
}
extern "C" __attribute__((noipa)) void gtav_zstd_fast_reset(uint32_t id) { reset(id); }
extern "C" __attribute__((noipa)) void gtav_zstd_fast_created(uint8_t* b,uint32_t out,uint64_t result) {
 if (int32_t(result)>=0 && Span(out,4)) reset(gtav::guest::Get(b+out));
}
