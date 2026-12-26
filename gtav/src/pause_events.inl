#include "controls_view.h"
extern "C" uint64_t __fast_sub_822558D8(PPCContext&,uint8_t*,uint64_t,uint64_t);
namespace pause2 {
inline bool readableTable(uint32_t address,uint32_t bytes){
 if(!bytes||address<0x10000||(address&3)||address>0xffffffffu-bytes)return false;
 auto* state=rex::system::kernel_state();
 auto* memory=state?state->memory():nullptr;
 if(!memory)return false;
 const uint32_t end=address+bytes-1;
 for(uint32_t a=address;;){
  auto* heap=memory->LookupHeap(a);
  uint32_t flags=0;
  if(!heap||!heap->QueryProtect(a,&flags)||!(flags&rex::memory::kMemoryProtectRead))return false;
  if((a>>12)==(end>>12))return true;
  a=(a&~4095u)+4096;
 }
}
// TU27 registers numeric page IDs independently of the XML comments.
// Resolve only the unique list with all five custom rows and the native
// restore row. The detail stack need not exist yet in the parent preview.
inline unsigned locateControls(const uint8_t* b){
 constexpr uint32_t table=0x839F74B4;
 const unsigned count=half(b,table+12);
 const auto pages=word(b,table+8);
 if(!count||count>1024||!readableTable(pages,count*44))return 0;
 uint32_t found=0;
 for(unsigned i=0;i<count;i++){
  const auto rec=pages+44*i;
  const unsigned n=half(b,rec+8);
  if(n!=14&&n!=15)continue;
  const auto entries=word(b,rec+4);
  if(!readableTable(entries,n*20)||word(b,entries)!=key("JJBTN_SWAP")||
    word(b,entries+20*(n-1))!=key("RESTORE_DEFAULTS_CONTROLS")) continue;
  bool valid=true;
  for(unsigned x=1;x<5;x++)if(motionIndex(word(b,entries+x*20))!=x)valid=false;
  if(!valid)continue;
  if(found||!word(b,rec+32))return 0;
  found=word(b,rec+32);
 }
 return found;
}
// Guest-thread cache. Never keep a record pointer or grant edit permission
// from this lookup. Row selection still requires the live native view.
inline uint32_t tableControls=0;
inline unsigned controlsIdentity(const uint8_t* b,bool settings,bool refresh){
 static uint32_t lastPages=0;
 static unsigned lastCount=0,misses=0;
 if(!settings){lastPages=lastCount=misses=0;return 0;}
 const auto pages=word(b,0x839F74B4+8);
 const unsigned count=half(b,0x839F74B4+12);
 const bool changed=lastPages!=pages||lastCount!=count;
 lastPages=pages;lastCount=count;
 if(changed)misses=0;
 if(!changed&&refresh&&tableControls){
  // A rebuilt list can reuse the same allocation. Keep the last verified
  // parent during B if the detail table was just dropped.
  const auto rebuilt=locateControls(b);
  if(rebuilt)return rebuilt;
 }
 if(!changed&&tableControls)return tableControls;
 if(!pages||!count)return 0;
 // Handle the first build without user input. Back off on unsupported layouts.
 if(misses++>=64&&(misses&7))return 0;
 return locateControls(b);
}
inline bool registeredControls(uint32_t id){
 return (tableControls&&id==tableControls)||id==key("MENU_UNIQUE_ID_SETTINGS_CONTROLS");
}
inline bool registeredForeign(uint32_t id){
 return !registeredControls(id)&&(id==22||id==25||id==45||foreignPane(id));
}
struct SelectionRecord {
 uint32_t current=0,previous=0,value=0;
 bool operator==(const SelectionRecord&)const=default;
};
inline SelectionRecord seen{};
inline unsigned retryTable=0;
inline SelectionRecord selectionRecord(const uint8_t* b){
 return {currentSelection(b),word(b,0x839F4FA8),word(b,0x839F4FB0)};
}
inline void accept(PPCContext& ctx,uint8_t* base,SelectionRecord event,bool fresh=true){
 const auto id=event.current;
 staticRows=0;
 const bool pane=registeredForeign(id)||registeredControls(id);
 // A rejected callback is not an acknowledgement. In particular the same
 // row can be published again without a parent event after pressing B.
 if(!pane&&(backRequested.load()||waitingForPage))return;
 if(fresh)retryTable=6;
 seen=event;
 if(pane){
  const bool foreign=!registeredControls(id);
  if(unknownPreference||waitingForPage||inControlList||otherSettings!=foreign)clearControls();
  otherSettings=foreign;previewVerified=!foreign;waitingForPage=false;return;
 }
 if(id==key("JJBTN_SWAP")){selectRow(0);return;}
 if(auto row=motionIndex(id)){selectRow(row);return;}
 if(id==key("RESTORE_DEFAULTS_CONTROLS")){selectRow(13);return;}
 if(prefItem(id)){
  auto visible=[&](uint32_t p){
   PPCContext scratch=ctx;
   return bool(__fast_sub_822558D8(scratch,base,p,ctx.r1.u32)&255);
  };
  const int line=preferenceRow(base,event.value,readableTable,visible);
  if(line>=0){selectRow(unsigned(line));return;}
 }
 // An unresolved preference, foreign list or unrecognized subpage cannot
 // inherit the previous controller's actions. Keep the last scroll origin.
 invalidate();previewVerified=false;unknownPreference=true;motionRow=0;toggle.selected=false;
}
}
// The native call can reject an event. Never advance selection on a mismatch.
extern "C" void gtav_pause_selection(PPCContext& ctx,uint8_t* base,uint32_t next,uint32_t old,uint32_t value){
 if(!enabled.load()||pause2::rail(base)!=3)return;
 const auto event=pause2::selectionRecord(base);
 if(event!=pause2::SelectionRecord{next,old,value})return;
 pause2::accept(ctx,base,event);
}
extern "C" bool gtav_pause_trigger(uint32_t id,uint32_t value,uint32_t parent){
 if(!enabled.load())return false;
 // The pad mailbox already owns the A edge on motion rows.
 if(pause2::motionIndex(id))return true;
 if(id==Hash("RESTORE_DEFAULTS_CONTROLS")){
  if(gtav::gyro::file==gtav::layout::file&&gtav::prefs::change(gtav::gyro::file,[](auto& v){
     v.gyro=gtav::gyro::Settings{}.pack();v.swap=0;
  })){
   gtav::gyro::deadline=0;gtav::gyro::settings=gtav::gyro::Settings{}.pack();
   gtav::layout::policy.validUntil=0;gtav::layout::policy.inverted=false;
  }else REXLOG_WARN("[controls] reset failed");
 }
 // Only a physical A edge on the already selected row may toggle it.
 // The delayed native trigger can also belong to the A that opened the list.
 if(id==Hash("JJBTN_SWAP"))return true;
 return false;
}
static void ToggleLayout(){
 const bool next=!gtav::layout::policy.inverted.load();
 if(gtav::layout::Save(next)){
  // The controller row reads the committed state on every presentation.
  REXLOG_INFO("[controls] gameplay swap={}",next);
 }else REXLOG_WARN("[controls] layout write failed");
}
