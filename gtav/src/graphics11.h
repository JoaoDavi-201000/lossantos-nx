#pragma once
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <string>
#include "nx_settings.h"
namespace gtav::video {
struct Access {
 unsigned subtitle=0,radar=0,rumble=10;
 bool operator==(const Access&)const=default;
};
inline std::atomic<unsigned> subtitle{0},radar{0},rumble{10},cacheMask{0},activeFG{0};
inline std::atomic<bool> dock{false},paused{true},refreshRadar{false};
inline std::filesystem::path file;
// Captured on the render thread and consumed by the ordered submission task.
inline thread_local const void* worldImage=nullptr;
inline std::atomic<unsigned> presentedRate{0};
// Called by the submission thread after a swapchain presentation.
// Count the actual submissions, not a multiple of the emulation rate.
struct PresentationWindow {
 uint64_t since=0;
 unsigned count=0;
 bool primed=false;
 void reset(){*this={};presentedRate=0;}
 void present(uint64_t now,uint64_t frequency){
  if(!primed||now<since||now-since>frequency){
   reset();since=now;primed=true;return;
  }
  ++count;
  uint64_t elapsed=now-since;
  if(elapsed && elapsed>=frequency/5){
   presentedRate=unsigned((uint64_t(count)*frequency+elapsed/2)/elapsed);
   since=now;count=0;
  }
 }
};

inline Access saved,edit;
inline unsigned profileMask=0;
inline void preview(Access a){
 edit=a;subtitle.store(a.subtitle);
 if(radar.exchange(a.radar)!=a.radar)refreshRadar=true;
 rumble.store(a.rumble);
}
inline bool available(unsigned mode){return !mode||(mode<=2&&(cacheMask.load()&(1u<<mode)));}
inline const char* cache(unsigned mode){
 return mode==1?"sdmc:/config/lsfg/Cache/Deko3D/Performance":"sdmc:/config/lsfg/Cache/Deko3D/Quality";
}
inline void start(const std::filesystem::path& f,const prefs::Values& p,unsigned embedded=0){
 profileMask=0;file=f;preview(saved={p.subtitle,p.radar,p.rumble});
 unsigned mask=embedded&6u;
 for(unsigned i:{1u,2u}){
  if(mask&(1u<<i))continue;
  std::error_code ec;std::filesystem::path path=cache(i);
  if(std::filesystem::is_regular_file(path/"manifest.bin",ec)&&std::filesystem::is_regular_file(path/"00.dksh",ec))mask|=1u<<i;
 }
 cacheMask=mask;
}
inline bool commit(Access a){
 if(a==saved)return true;
 if(profileMask!=7&&!prefs::change(file,[&](prefs::Values& p){
  if(!(profileMask&1))p.subtitle=a.subtitle;
  if(!(profileMask&2))p.radar=a.radar;
  if(!(profileMask&4))p.rumble=a.rumble;
 }))return false;
 saved=a;return true;
}
inline double subtitleScale(){return 1.+.30*subtitle.load();}
inline double radarScale(){return 1.+.25*radar.load();}
inline int realLimit(int requested){return activeFG.load()&&(requested<=0||requested>30)?30:requested;}
}
