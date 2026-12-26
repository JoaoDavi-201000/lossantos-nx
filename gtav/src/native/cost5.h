#pragma once
#include "cost4.h"
#include <cstdio>
#include <filesystem>
#include <memory>

namespace gtav::cost5 {
// One unbroken trial, armed by pause. No writes, sorting or GPU queries in the sample loop.
// Keep benchmark selection outside the byte-identified shipping profiles.
inline bool enabled(const std::filesystem::path& marker) {
  std::error_code ec;
  return std::filesystem::is_regular_file(marker,ec)&&!ec;
}
struct Mode {
  unsigned w,h,fg,tv;
  int limit;
  bool operator==(const Mode&)const=default;
};
struct Sample { uint64_t ticks,used; };
struct Trial {
  Mode mode;
  uint64_t hz,start,last,memTick;
  unsigned n;
  Sample data[8192]; // includes initial memory at delta zero
  bool write(const std::filesystem::path& file) const {
    namespace fs=std::filesystem;
    auto temp=file;temp+=".part";
    std::error_code ec;
    fs::create_directories(file.parent_path(),ec);
    if(ec||fs::exists(file,ec)||ec||fs::exists(temp,ec)||ec)return false;
    auto fp=std::fopen(temp.string().c_str(),"wb");
    if(!fp)return false;
    using U=unsigned long long;
    bool ok=std::fprintf(fp,"NX5,%llu,%llu,%u,%u,%u,%u,%d,%u\n",U(hz),U(start),
      mode.w,mode.h,mode.fg,mode.tv,mode.limit,n)>0;
    for(unsigned i=0;ok&&i<n;i++)
      ok=std::fprintf(fp,"%llu,%llu\n",U(data[i].ticks),U(data[i].used))>0;
    if(std::fclose(fp)!=0||!ok)return false;
    fs::rename(temp,file,ec);
    return !ec;
  }
};
static_assert(sizeof(Trial)<132*1024);
enum class Result { idle, started, aborted, ready, noMemory };
class Capture {
  bool armed=false;
  std::shared_ptr<Trial> run;
public:
  bool active() const{return bool(run);}
  bool waiting() const{return armed;}
  bool cancel(){bool was=active();run.reset();armed=false;return was;}
  Result pause(){
    bool was=cancel();armed=true;
    return was?Result::aborted:Result::idle;
  }
  template<class Memory,class Emit>
  Result observe(const cost4::Frame& f,uint64_t hz,int limit,unsigned requested,Memory memory,Emit emit){
    if(!armed&&!run)return Result::idle;
    auto fail=[&]{cancel();return Result::aborted;};
    if(f.cut||!hz||hz>UINT64_MAX/100)return fail();
    if(!f.world)return Result::idle;
    Mode m{f.width,f.height,f.fg,unsigned(f.tv),limit};
    if(!m.w||!m.h||m.fg!=requested)return run?fail():Result::idle;
    if(!run){
      armed=false;
      try {run=std::make_shared_for_overwrite<Trial>();}
      catch(...){return Result::noMemory;}
      run->mode=m;run->hz=hz;run->start=run->last=run->memTick=f.tick;
      run->n=1;
      const uint64_t bytes=memory();
      if(!bytes)return fail();
      run->data[0]={0,bytes};
      return Result::started;
    }
    auto& t=*run;
    if(t.mode!=m||hz!=t.hz||f.tick<=t.last||f.tick-t.last>2*hz||t.n>=std::size(t.data))return fail();
    bool end=f.tick-t.start>=90*hz;
    uint64_t bytes=0;
    if(end||f.tick-t.memTick>=hz){
      bytes=memory();if(!bytes)return fail();t.memTick=f.tick;
    }
    t.data[t.n++]={f.tick-t.last,bytes};
    t.last=f.tick;
    if(!end)return Result::idle;
    emit(std::exchange(run,{}));
    return Result::ready;
  }
};
}

