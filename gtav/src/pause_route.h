#pragma once
#include <atomic>
#include <cstdint>
#include <cstring>
// TU27 sub_822DCB10 advances the header's MenuItems index here, independently
// of the 16-byte content stack (which is cleared during header transitions).
namespace pause2 {
constexpr unsigned railAddress=0x839F64F4;
constexpr int pageFor(uint32_t slot){return slot>=5&&slot<=8 ? int(slot)-4 : 0;}
inline uint32_t rail(const uint8_t* base){
 uint32_t x;std::memcpy(&x,base+railAddress,4);return __builtin_bswap32(x);
}
struct Toggle {
 std::atomic<bool> selected=false,ready=false;
 // Each physical press can issue one command. No clock or tick window.
 std::atomic<unsigned> serial=0,used=0,pending=0;
 void press(){serial.fetch_add(1);}
 bool request(){
   unsigned n=serial.load();
   if(used.exchange(n)==n)return false;
   pending.fetch_add(1);return true;
 }
 void leave(){selected=false;ready=false;used=serial.load();pending=0;}
};
inline Toggle toggle;
inline std::atomic<unsigned> rowVisual{0};
inline uint32_t currentSelection(const uint8_t* base){
 // TU27 sub_822D0288 stores previous, current, payload at 839F4FA8.
 uint32_t x;std::memcpy(&x,base+0x839F4FAC,4);return __builtin_bswap32(x);
}
inline std::atomic<unsigned> controlsLanguage{0};
inline std::atomic<bool> diagramShown{false}, localFocus{false};
}

// TU27 pause-only prompt selection, shared with the final Scaleform collector.
namespace pause2 {
inline std::atomic<int> footer{-1};
// The native callback and our explicit redraw both run on the guest main thread.
inline thread_local bool forceHints=false;
inline thread_local int drawnHints=-1;
inline constexpr uint32_t defaultHints=0x839F74D4u;
struct HintRefresh {
 int mode=-1;
 unsigned age=0;
 bool due(int target,bool ready){
  if(target!=mode){mode=target;age=0;}
  if(target<0||!ready)return false;
  // The movie is asynchronous. Repeat after initial load, then only on transitions.
  if(age>12)return false;
  ++age;
  return age==1||age==4||age==12;
 }
};
constexpr uint32_t key(const char* s){
 uint32_t x=0;
 while(*s){unsigned c=unsigned(*s++);if(c>=65&&c<=90)c+=32;
  x+=c;x+=x<<10;x^=x>>6;}
 x+=x<<3;x^=x>>11;return x+(x<<15);
}
struct Prompts {
 uint32_t ids[4]={};unsigned count=0;
 constexpr explicit Prompts(int mode){
   switch(mode){
    case 0:ids[0]=key("HUD_INPUT1C");ids[1]=key("IB_BACK");ids[2]=key("IB_SELECT");count=3;break;
    case 1:ids[0]=key("JJRESET");ids[1]=key("JJSAVE");ids[2]=key("IB_BACK");count=3;break;
    case 2:case 4:ids[0]=key("JJOK");ids[1]=key("IB_BACK");count=2;break;
    case 3:ids[0]=key("JJFILTER");ids[1]=key("IB_BACK");count=2;break;
   }
 }
 // Use parser-owned input ids, hash labels and the game's renderer.
 // Only the temporary list of references is reordered.
 template<class Read> bool gather(uint32_t start,unsigned n,Read read,uint32_t (&out)[4])const{
   if(!count||!start||n<count||n>128||start>0xffffffffu-16*n)return false;
   for(unsigned i=0;i<count;i++){
    unsigned j=0;
    for(;j<n;j++)if(read(start+16*j+12)==ids[i]){out[i]=start+16*j;break;}
    if(j==n)return false;
   }
   return true;
 }
};
inline std::atomic<bool> rowOnScreen{false};
inline std::atomic<unsigned> scrollTop{0};
inline std::atomic<bool> inControlList{false};
inline std::atomic<unsigned> motionRow{0};
inline std::atomic<bool> controlsVisible{false};
constexpr unsigned motionIndex(uint32_t id){
 constexpr uint32_t ids[]={key("JJGY_ACT1"),key("JJGY_ACT2"),key("JJGY_ACT3"),key("JJGY_ACT4")};
 for(unsigned i=0;i<4;i++)if(ids[i]==id)return i+1;
 return 0;
}
// The guest owns navigation. Readers use one immutable publication. The
// serial prevents accepting a snapshot after leaving and re-entering a row.
inline std::atomic<uint64_t> controlFrame{0};
inline std::atomic<bool> otherSettings{false},backRequested{false},enterRequested{false};
inline uint32_t publication=0;
inline bool waitingForPage=false,unknownPreference=false;
inline bool previewVerified=false;
inline std::atomic<bool> reopenRequested{false};
constexpr uint32_t packControls(bool visible,bool active,bool swap,unsigned row,unsigned top){
 return !visible||top>4 ? 0 : 1u|(unsigned(active)<<1)|(unsigned(swap)<<2)|(row<<3)|(top<<8);
}
inline void publish(uint32_t payload){
 if(uint32_t(controlFrame.load())==payload)return;
 controlFrame.store(payload?((uint64_t(++publication)<<32)|payload):0);
}
// The renderer may identify a new control diagram *after* the guest tick.
 // Keep verified row geometry for that draw only. Never consume input from it.
inline std::atomic<uint64_t> delayedDraw{0};
inline uint64_t visualControls(){
 const auto live=controlFrame.load();
 return live?live:delayedDraw.load();
}
inline bool renderVisualControls(uint64_t snapshot){
 return snapshot&&diagramShown.load()&&!otherSettings.load()&&!backRequested.load()
    &&snapshot==visualControls();
}
inline void invalidate(){
 delayedDraw=0;
 controlFrame=0;controlsVisible=false;rowOnScreen=false;toggle.ready=false;
}
constexpr bool controlPane(uint32_t id){
 return id==25||id==key("MENU_UNIQUE_ID_SETTINGS_CONTROLS");
}
constexpr bool foreignPane(uint32_t id){
 return id==23||id==24||id==26||id==46||
        id==key("MENU_UNIQUE_ID_SETTINGS_DISPLAY")||id==key("MENU_UNIQUE_ID_SETTINGS_AUDIO")||
        id==key("MENU_UNIQUE_ID_SETTINGS_FEED")||id==key("MENU_UNIQUE_ID_SETTINGS_SAVEGAME")||
        id==key("MENU_UNIQUE_ID_SETTINGS_FACEBOOK")||id==key("MENU_UNIQUE_ID_SETTINGS_SIXAXIS");
}
constexpr bool prefItem(uint32_t id){
 return id==51||id==key("MENU_UNIQUE_ID_SETTINGS_LIST");
}
inline void clearControls(){
 invalidate();inControlList=false;toggle.selected=false;motionRow=0;
 scrollTop=0;rowVisual=0;previewVerified=false;unknownPreference=false;enterRequested=false;reopenRequested=false;
}
inline bool renderControls(uint64_t snapshot){
 return snapshot&&diagramShown.load()&&!otherSettings.load()&&!backRequested.load()
   &&snapshot==controlFrame.load();
}
inline bool actionable(uint64_t snapshot){
 return (snapshot&2)&&renderControls(snapshot);
}
inline void selectRow(unsigned n){
 const unsigned old=scrollTop.load();
 const unsigned next=n<old?n:(n>=old+8?n-7:old);
 const unsigned motion=n>=1&&n<=4?n:0;
 if(!inControlList||motion!=motionRow||toggle.selected!=(n==0)||old!=next)invalidate();
 scrollTop=next;motionRow=motion;toggle.selected=n==0;
 otherSettings=false;waitingForPage=false;unknownPreference=false;previewVerified=true;inControlList=true;reopenRequested=false;
}
inline uint32_t word(const uint8_t* b,uint32_t a){
 uint32_t n;std::memcpy(&n,b+a,4);return __builtin_bswap32(n);
}
inline unsigned half(const uint8_t* b,uint32_t a){
 return (unsigned(b[a])<<8)|b[a+1];
}
// TU27 82254750 and 82244878: active screen stack and sorted page table.
// TU27 82270F70: for event 51 payload is MenuPref (+16), NOT row index.
// Require the custom first/last actions, count only visible items (82264AB8).
template<class Valid,class Context>
int preferenceRow(const uint8_t* b,uint32_t pref,Valid readable,Context context,bool preview=false){
 constexpr uint32_t stack=0x839FE324,table=0x839F74B4;
 const unsigned depth=half(b,stack+4),count=half(b,table+12);
 const auto entries=word(b,stack),pages=word(b,table+8);
 if((!preview&&pref>255)||!depth||depth>64||!count||count>1024||
    !readable(entries,depth*16)||!readable(pages,count*44))return -1;
 const auto page=word(b,entries+(depth-1)*16+4);
 unsigned lo=0,hi=count;
 while(lo<hi){
  unsigned mid=(hi+lo)/2;
  if(int32_t(word(b,pages+mid*44+32))<int32_t(page))lo=mid+1;
  else hi=mid;
 }
 if(lo>=count||word(b,pages+lo*44+32)!=page)return -1;
 const auto record=pages+lo*44,items=word(b,record+4);
 const unsigned n=half(b,record+8);
 if((n!=14&&n!=15)||!readable(items,n*20)||
    word(b,items)!=key("JJBTN_SWAP")||
    word(b,items+(n-1)*20)!=key("RESTORE_DEFAULTS_CONTROLS"))return -1;
 int visual=0,found=-1;
 for(unsigned i=0;i<n;i++){
  const auto item=items+i*20;
  const unsigned type=b[item+18],nc=half(b,item+12);
  if(i>0&&i<=4&&motionIndex(word(b,item))!=i)return -1;
  if(preview)continue;
  if(nc&&(type==1||type==2||type==3||type==6)){
   if(nc>64||!readable(word(b,item+8),nc*4))return -1;
   if(!context(item+8))continue;
  }
  if(type==2&&b[item+16]==pref){
   if(found>=0)return -1;
   found=visual;
  }
  ++visual;
 }
 if(preview)return 0;
 return visual==14&&found>=5&&found<13?found:-1;
}
}
