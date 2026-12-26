// Adapted for lossantos-nx, see NOTICE-NX.
// banjo-nx: profile collection for profile-guided optimisation (PGO).
// From sa2-nx (app/src/sa2_pgo.cpp, GPL-3.0, same project family); only the names differ.
//
// pgo12.py generate registers GCC counters. Every two minutes and at normal
// shutdown, write the cumulative session to pgo/lossantos_<tag>_<n>.stream.
// On the build machine, pgo12.py merge checks sessions before pgo12.py use.
#include "profile_capture.h"

#if defined(LSNX_PGO_GENERATE)

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

extern "C" {  // GCC's gcov.h has no C++ guard of its own
#include <gcov.h>
}

#include <rex/filesystem.h>
// Port 701 (Street12-NX v0.91.0, 2026-11-29, GPL-3.0): on the Switch the dump thread is a libnx thread (lowest application
// priority), not a std::thread: a pthread created from the SDK's thread hung the whole console in its first build.
// -DLSNX_PGO_STD_THREAD (a compile definition: this file is only in the instrumented build) takes std::thread back.
#if defined(__SWITCH__) && !defined(LSNX_PGO_STD_THREAD)
#define LSNX_PGO_LIBNX_THREAD 1
#include <switch.h>
#endif

// One pointer per instrumented object, in the section GNU ld brackets with these two symbols.
extern "C" const struct gcov_info* const __start_gcov_info[];
extern "C" const struct gcov_info* const __stop_gcov_info[];

namespace gtav::pgo {
namespace {

constexpr auto kPeriod = std::chrono::minutes(2);

std::atomic<unsigned> sequence{0};
std::chrono::steady_clock::time_point started{};
std::mutex g_dump_mutex;  // one dump at a time (the thread, focus loss, exit)
std::filesystem::path g_file;
std::mutex g_thread_mutex;
std::condition_variable g_wake;
bool g_stop = false;
std::thread g_thread;
#if defined(LSNX_PGO_LIBNX_THREAD)
Thread *g_libnx_thread = nullptr;  // port 701
#endif

struct Stream {
  std::FILE* file = nullptr;
  bool ok = true;
  std::vector<std::unique_ptr<unsigned char[]>> allocations;  // libgcov's scratch buffers for one dump
};

void Write(const void* data, unsigned length, void* arg) {
  auto* s = static_cast<Stream*>(arg);
  if (s->ok && length && std::fwrite(data, 1, length, s->file) != length) s->ok = false;
}

void Filename(const char* name, void* arg) {
  __gcov_filename_to_gcfn(name, Write, arg);
}

void* Allocate(unsigned length, void* arg) {
  auto* s = static_cast<Stream*>(arg);
  s->allocations.push_back(std::make_unique<unsigned char[]>(length ? length : 1));
  return s->allocations.back().get();
}

}  // namespace

unsigned DumpSequence(){return sequence.load(std::memory_order_relaxed);}
static const char* writeProfile(size_t& units,long& bytes) {
  auto temporary=g_file; temporary+=".tmp";
  Stream stream;
  static std::vector<char> buffer(1 << 20);
  std::unique_ptr<std::FILE,decltype(&std::fclose)> fp(std::fopen(temporary.string().c_str(),"wb"),std::fclose);
  if(!fp)return "open_failed";
  stream.file=fp.get();
  std::setvbuf(stream.file,buffer.data(),_IOFBF,buffer.size());
  const gcov_info* const* info=__start_gcov_info;
  const gcov_info* const* end=__stop_gcov_info;
  __asm__("" : "+r"(info));
  for(;info!=end&&stream.ok;++info)if(*info){
    __gcov_info_to_gcda(*info,Filename,Write,Allocate,&stream);++units;
  }
  bytes=std::ftell(stream.file);
  if(std::fclose(fp.release())||!stream.ok||!units||bytes<=0)return "write_failed";
  std::error_code ec;
  std::filesystem::rename(temporary,g_file,ec);
  if(!ec)return "ok";
  if(!std::filesystem::exists(g_file,ec)||ec)return "rename_failed";
  auto backup=g_file;backup+=".previous";
  std::filesystem::remove(backup,ec);
  std::filesystem::rename(g_file,backup,ec);
  if(ec)return "backup_failed";
  std::filesystem::rename(temporary,g_file,ec);
  if(ec){
    std::filesystem::rename(backup,g_file,ec);
    return ec?"recover_previous":"restored";
  }
  return "ok";
}
static void capture(const char* reason) {
  std::lock_guard<std::mutex> lock(g_dump_mutex);
  if(g_file.empty())return;
  using namespace std::chrono;
  const auto begin=steady_clock::now();
  const unsigned id=sequence.fetch_add(1)+1;
  size_t units=0;long bytes=0;
  const char* status="exception";
  try {status=writeProfile(units,bytes);} catch(...) {}
  try {
   auto log=g_file;log.replace_extension(".csv");
   if(auto f=std::fopen(log.string().c_str(),"a")){
    if(id==1)std::fputs("dump,reason,start_ms,duration_ms,units,bytes,status\n",f);
    std::fprintf(f,"%u,%s,%lld,%lld,%zu,%ld,%s\n",(id+1)/2,reason,
     (long long)duration_cast<milliseconds>(begin-started).count(),
     (long long)duration_cast<milliseconds>(steady_clock::now()-begin).count(),units,bytes,status);
    std::fclose(f);
   }
  }catch(...){}
  sequence.fetch_add(1);
}
void DumpNow(){capture("focus_loss");}

void Loop() {
  std::unique_lock<std::mutex> lock(g_thread_mutex);
  while (!g_wake.wait_for(lock, kPeriod, [] { return g_stop; })) {
    lock.unlock();
    capture("periodic");
    lock.lock();
  }
}

void Start() {
  std::lock_guard<std::mutex> lock(g_dump_mutex);
  if(!g_file.empty())return;
  started=std::chrono::steady_clock::now();
  const std::filesystem::path folder = rex::filesystem::GetExecutableFolder() / "pgo";
  std::error_code ec;
  std::filesystem::create_directories(folder, ec);
  for (int n = 1; n < 100000; ++n) {
    const std::filesystem::path candidate = folder / ("lossantos_" LSNX_PGO_TAG "_" + std::to_string(n) + ".stream");
    std::filesystem::path temporary = candidate;
    temporary += ".tmp";
    auto meta=candidate;meta.replace_extension(".csv");
    if(ec)return;
    if (!std::filesystem::exists(candidate, ec) && !ec && !std::filesystem::exists(temporary, ec) && !ec &&
        !std::filesystem::exists(meta,ec)&&!ec&&!std::filesystem::exists(candidate.string()+".previous",ec)&&!ec) {
      g_file = candidate;
      break;
    }
  }
  if (g_file.empty()) return;
#if defined(LSNX_PGO_LIBNX_THREAD)
  // Low-priority libnx worker. If creation fails, Stop still captures on exit.
  static Thread thread;
  if (R_SUCCEEDED(threadCreate(&thread, [](void *) { Loop(); }, nullptr, nullptr, 0x10000, 0x3B, -2))) {
    if (R_SUCCEEDED(threadStart(&thread))) {
      g_libnx_thread = &thread;
      return;
    }
    threadClose(&thread);
  }
#endif
#if !defined(LSNX_PGO_LIBNX_THREAD)
  g_thread = std::thread(Loop);
#endif
}

void Stop() {
  {
    std::lock_guard<std::mutex> lock(g_thread_mutex);
    g_stop = true;
  }
  g_wake.notify_all();
  if (g_thread.joinable()) g_thread.join();
#if defined(LSNX_PGO_LIBNX_THREAD)
  if (g_libnx_thread) {
    threadWaitForExit(g_libnx_thread);
    threadClose(g_libnx_thread);
    g_libnx_thread = nullptr;
  }
#endif
  capture("exit");
}

}  // namespace gtav::pgo

#endif
