#pragma once
// Include after gtav_pch.h. Preserve volatile outputs used by generated callers.
// Keep guest address arithmetic 32-bit while preserving full-width PPC register values.
namespace core3 {
#define CORE3_INLINE [[gnu::always_inline]] static inline uint64_t
CORE3_INLINE leaf_82802DE8(PPCContext& __restrict c,uint8_t* base,uint64_t p,uint64_t i) {
  REX_FUNC_PROLOGUE();
  const uint32_t h=p, key=i, flags=REX_LOAD_D_U32(h,4), table=REX_LOAD_D_U32(h,28);
  const uint64_t bit=REX_LOAD_U8(flags+key)&128u;
  const uint64_t neg=0ull-bit, mask=0ull-(bit>>7);
  c.r5.u64=mask; c.r6.u64=neg|bit; c.r7.u64=neg;
  if(table && int32_t(key)>=int32_t(REX_LOAD_D_U32(h,32)) &&
     int32_t(key)<int32_t(REX_LOAD_D_U32(h,8))) {
    const uint32_t start=REX_LOAD_D_U32(h,32);
    const uint64_t delta=i-start;
    const uint32_t offset=uint32_t(delta)<<2;
    c.r8.u64=offset; c.r9.u64=delta; c.r10.u64=start;
    return REX_LOAD_U32(table+offset);
  }
  const int32_t stride=REX_LOAD_D_U32(h,12);
  const uint64_t product=int64_t(stride)*int64_t(int32_t(key));
  const uint64_t ptr=product+REX_LOAD_D_U32(h,0);
  c.r8.u64=ptr; c.r9.u64=~mask; c.r10.u64=product;
  return ptr & ~mask;
}
CORE3_INLINE leaf_82F35DE8(PPCContext& __restrict c,uint8_t* base,uint64_t p,uint64_t target) {
  REX_FUNC_PROLOGUE();
  const uint32_t h=p,k=target;
  uint32_t n=REX_LOAD_D_U16(h,8);
  if(!n) return 0;
  uint64_t begin=REX_LOAD_D_U32(h,4);
  const uint64_t end=begin+8ull*n;
  const uint32_t key=REX_LOAD_D_U32(k,0);
  uint32_t mid,value; uint64_t addr;
  do {
    REX_LOOP_BARRIER();
    mid=n>>1; addr=begin+uint64_t(mid)*8;
    value=REX_LOAD_D_U32(uint32_t(addr),0);
    bool right=value<key;
    begin=right?addr+8:begin;
    n=right?n-mid-1:mid;
  } while(n);
  c.r5.u64=value; c.r6.u64=end; c.r7.u64=key; c.r8.u64=begin; c.r9.u64=addr;
  if(uint32_t(begin)==uint32_t(end)){c.r10.u64=mid; return 0;}
  const uint32_t found=REX_LOAD_D_U32(uint32_t(begin),0);
  const uint32_t last=REX_LOAD_D_U32(k,0);
  c.r10.u64=last;
  return found==last?begin+4:0;
}
CORE3_INLINE leaf_83643D70(PPCContext& __restrict c,uint8_t* base,uint64_t p,uint64_t q) {
  REX_FUNC_PROLOGUE();
  const uint32_t a=p,b=q;
  const uint32_t root=REX_LOAD_D_U32(a,0);
  uint64_t x=c.r8.u64,y=c.r9.u64,z=root;
  auto expired=[&](uint32_t at,uint32_t ref,bool second){
    if(!ref)return true;
    const uint32_t node=REX_LOAD_D_U32(ref,0);
    if(second)y=node;
    if(!node)return true;
    y=REX_LOAD_D_U32(at,4); x=REX_LOAD_D_U32(node,4);
    return int32_t(y)>int32_t(x);
  };
  bool ok=expired(a,root,false) && expired(b,REX_LOAD_D_U32(b,0),true);
  if(!ok && root==REX_LOAD_D_U32(b,0)){
    const uint32_t t=REX_LOAD_D_U32(a,4);
    z=REX_LOAD_D_U32(b,4); ok=t==z;
  }
  c.r8.u64=x;c.r9.u64=y;c.r10.u64=z;
  return ok;
}
CORE3_INLINE leaf_83547030(PPCContext& __restrict c,uint8_t* base,uint64_t p,uint64_t key) {
  REX_FUNC_PROLOGUE();
  const uint32_t h=p, index=REX_LOAD_D_U32(h,8);
  if(index==UINT32_MAX)return 0;
  uint32_t last=(index+5u)<<2;
  uint32_t item=REX_LOAD_U32(last+h);
  uint64_t tag=c.r9.u64;
  while(item){
    REX_LOOP_BARRIER();
    last=REX_LOAD_D_U16(item,28);tag=int64_t(int16_t(last));
    if(uint32_t(tag)==uint32_t(key))break;
    item=REX_LOAD_D_U32(item,16);
  }
  c.r9.u64=tag;c.r10.u64=last;return item;
}
CORE3_INLINE leaf_8352D180(PPCContext& __restrict c,uint8_t* base,uint64_t p,uint64_t k,uint64_t def) {
  REX_FUNC_PROLOGUE();
  const uint32_t h=p,key=k,count=REX_LOAD_D_U16(h,8);
  uint64_t last=p;
  if(count){
    const uint32_t quot=key/count,table=REX_LOAD_D_U32(h,4);
    const uint64_t product=int64_t(int32_t(quot))*int64_t(count);
    const uint64_t rem=k-product;
    c.r6.u64=rem;c.r7.u64=product;c.r8.u64=table;c.r9.u64=quot;
    uint32_t node=REX_LOAD_U32(table+(uint32_t(rem)<<2));
    while(node){
      REX_LOOP_BARRIER();
      last=REX_LOAD_D_U32(node,0);
      if(key==last){
        const uint32_t at=node+4;
        if(!at)break;
        const uint32_t result=REX_LOAD_D_U32(at,0);
        if(result==UINT32_MAX)break;
        last=uint64_t(int64_t(-2082603008));
        const uint32_t mode=REX_LOAD_D_U8(uint32_t(last),-8995);
        c.r9.u64=mode;c.r10.u64=last;
        return mode && int32_t(def)>int32_t(result)?def:result;
      }
      node=REX_LOAD_D_U32(node,8);
    }
  }
  REX_LOOP_BARRIER(); c.r10.u64=last;return def;
}
#undef CORE3_INLINE
}
