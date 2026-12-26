#pragma once
#include <atomic>
#include <cstdint>
namespace core3 {
// Each recorder can only run on one thread and cannot recursively overwrite itself.
class Recording {
  static inline std::atomic_flag claimed = ATOMIC_FLAG_INIT;
  static inline thread_local bool active = false;
  bool admitted;
 public:
  Recording(){
    static thread_local const bool owner = !claimed.test_and_set(std::memory_order_relaxed);
    admitted=owner&&!active;
    if(admitted)active=true;
  }
  Recording(const Recording&)=delete;
  ~Recording(){if(admitted)active=false;}
  explicit operator bool() const{return admitted;}
};
struct Dispatch {
  uint32_t frame, tables[4]{}, current{}, previous{}, firstChange{};
  void record(unsigned i,uint32_t ptr){
    current=ptr;
    if(i<4)tables[i]=ptr;
    else if(tables[i%4]!=ptr&&!firstChange)firstChange=i+1;
  }
  bool fault(unsigned i,uint32_t sp,uint32_t target) {
    if(!target||sp!=frame)return true;
    previous=target;return false;
  }
};
void report(const Dispatch&,unsigned,uint32_t,uint32_t,uint32_t,uint32_t);
}
