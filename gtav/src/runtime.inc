#include "v3_shared.h"
namespace core3 {
[[gnu::cold]] void report(const Dispatch& d,unsigned i,uint32_t sp,uint32_t target,uint32_t owner,uint32_t item){
 static std::atomic_flag once=ATOMIC_FLAG_INIT;
 if(once.test_and_set(std::memory_order_relaxed))return;
 REXLOG_ERROR("[core3:834B1340] step={} slot={} sp={:08X}/{:08X} table={:08X}/{:08X} change={} last={:08X} target={:08X} r30={:08X} r31={:08X}",
   i+1,i<4?24:i<8?32:12,sp,d.frame,d.current,d.tables[i%4],d.firstChange,d.previous,target,owner,item);
}
}
