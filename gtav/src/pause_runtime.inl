// Included by pause_native_labels.cpp. Only the guest main thread calls TU27.
#include <switch.h>
#include <chrono>
extern "C" uint64_t __fast_sub_82255868(PPCContext&,uint8_t*,uint64_t);
extern "C" uint64_t __fast_sub_82C7FAE8(PPCContext&,uint8_t*,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t);
namespace {
// TU27 context stack. Only add private keys, never change native navigation.
extern "C" uint64_t __fast_sub_8227C1F8(PPCContext&,uint8_t*,uint64_t,uint64_t);
extern "C" uint64_t __fast_sub_82255818(PPCContext&,uint8_t*,uint64_t,uint64_t);
extern "C" uint64_t __fast_sub_822AA800(PPCContext&,uint8_t*,uint64_t,uint64_t,uint64_t);
void UpdateHints(PPCContext& ctx,uint8_t* base,int page,bool focus){
 static constexpr uint32_t ids[]={Hash("JJ4PRE"),Hash("JJ4GFX"),Hash("JJ4CH"),Hash("JJ4AC"),Hash("JJ4MD")};
 static int previous=-1;
 const int target=page>0&&page<=4?(focus?page:0):-1;
 pause2::footer.store(target);
 if(target<0&&previous<0)return;
 static pause2::HintRefresh refresh;
 uint32_t manager=0;
 std::memcpy(&manager,base+0x839F6514,4);
 manager=__builtin_bswap32(manager);
 const bool ready=manager && !(manager&3) && manager<0xffff9000u;
 PPCContext c=ctx;
 // Reserve an ABI caller area, including the parameter home slots.
 const auto sp=(ctx.r1.u32-256)&~15u;
 c.r1.u64=sp;
 for(int i=0;i<5;++i)if(i!=target&&(__fast_sub_82255868(c,base,ids[i])&255))
   __fast_sub_82255818(c,base,ids[i],sp);
 if(target>=0&&!(__fast_sub_82255868(c,base,ids[target])&255))
   __fast_sub_8227C1F8(c,base,ids[target],sp);
 // The local A press bypasses the stock content event. Commit through
 // the same TU27 collector, cache and Scaleform movie as the original game.
 if(refresh.due(target,ready)){
   PPCContext draw=ctx;
   draw.r1.u64=sp;
   pause2::drawnHints=-1;
   pause2::forceHints=true;
   __fast_sub_822AA800(draw,base,pause2::defaultHints,0,sp);
   pause2::forceHints=false;
   REXLOG_INFO("[pause6] footer target={} emitted={} pass={}",target,pause2::drawnHints,refresh.age);
 }
 if(previous!=target){
  REXLOG_INFO("[pause4] footer page={} mode={} applied={}",page,target,target<0||(__fast_sub_82255868(c,base,ids[target])&255));
  previous=target;
 }
}
constexpr uint64_t leaveKeys=HidNpadButton_L|HidNpadButton_R|HidNpadButton_Plus|HidNpadButton_B;
constexpr uint64_t shortcuts=HidNpadButton_Y|HidNpadButton_ZR;
struct PadMailbox {
 std::mutex mutex;
 uint64_t held=0,edges=0,last=0,replay=0,swallowed=0;
 bool active=false,modal=false,local=false;
 int preview=0;
 bool enter=false;
 // Accumulate edges on the input thread. File I/O belongs to the guest tick.
 std::optional<gtav::gyro::Settings> motion;
} mailbox;
void ShowNativeWarning(PPCContext& ctx,uint8_t* base){
 // Same argument order as SET_WARNING_MESSAGE, shard 115. Supply a GXT
 // key, not translated bytes. Reserve our own 16-byte aligned PPC frame.
 PPCContext scratch=ctx;
 const uint32_t sp=ctx.r1.u32-256;
 const char* key="JJGFX_UNSAVED";
 std::memcpy(base+sp+128,key,std::strlen(key)+1);
 scratch.r1.u64=sp;
 __fast_sub_82C7FAE8(scratch,base,sp+128,3,0,0,0,0,0,0,sp);
}
}
constexpr uint64_t up=HidNpadButton_Up|HidNpadButton_StickLUp;
constexpr uint64_t down=HidNpadButton_Down|HidNpadButton_StickLDown;
constexpr uint64_t leftward=HidNpadButton_Left|HidNpadButton_StickLLeft;
constexpr uint64_t rightward=HidNpadButton_Right|HidNpadButton_StickLRight;
extern "C" uint64_t gtav_pause_pad(uint64_t held,bool* freeze){
 if(!enabled.load())return held;
 auto& p=mailbox;
 std::lock_guard lock(p.mutex);
 if(gtav::mods::config.active.load()==gtav::mods::Id::Possession){
  const bool play=!p.active&&!p.preview&&!gtav::layout::policy.paused.load();
  if(gtav::mods::bodyButton.input(play,held&HidNpadButton_A,held&HidNpadButton_ZL))held&=~uint64_t(HidNpadButton_A);
 }
 if(gtav::mods::config.active.load()==gtav::mods::Id::Telekinesis){
  const bool play=!p.active&&!p.preview&&!gtav::layout::policy.paused.load();
  if(gtav::mods::lift.input(play,held&HidNpadButton_ZL,held&HidNpadButton_ZR))
   held&=~uint64_t(HidNpadButton_ZR);
 }
 p.swallowed&=held;
 // L/R belong to the tab rail only. Keep a consumed shoulder down until release.
 constexpr uint64_t rail=HidNpadButton_L|HidNpadButton_R;
 if(p.preview==1&&(p.active||p.enter||(held&HidNpadButton_A))){
  p.swallowed|=held&rail;
  p.edges&=~rail;p.replay&=~rail;
 }
 held&=~(p.swallowed&rail);
 p.held=held;
 // Own the hide key before switching focus. Do not let a held Y leak on exit.
 const auto pressed=held&~p.last;
 // B in the Controls list is navigation. Only B on the header or + exits.
 if((pressed&HidNpadButton_Plus)||
     ((pressed&HidNpadButton_B)&&pause2::settingsHeader.load()&&!pause2::inControlList.load())){
  if(pause2::controlsLanguage.load())pause2::leavingPause=true;
 }else if(pressed&(up|down|leftward|rightward|HidNpadButton_A)){
  // A cancelled close can keep the same header alive.
  pause2::leavingPause=false;
 }
 if((pressed&leaveKeys)&&(pause2::controlsVisible.load()||pause2::inControlList.load())){
   pause2::backRequested=true;pause2::controlFrame=0;
 }
 const auto control=pause2::controlFrame.load();
 const bool interactive=!p.preview&&pause2::actionable(control)&&!(held&leaveKeys);
 const unsigned row=(control>>3)&31;
 if(row&&interactive){
  constexpr uint64_t keys=leftward|rightward|HidNpadButton_A;
  const bool accept=pressed&HidNpadButton_A;
  const int direction=int(bool(pressed&rightward))-int(bool(pressed&leftward));
  if((accept||direction)&&!(held&(up|down|leaveKeys))){
   if(!p.motion)p.motion=gtav::gyro::Settings::unpack(gtav::gyro::settings.load());
   p.motion->step(row,accept?1:direction,accept);
  }
  p.swallowed|=held&keys;
 }
 if(p.preview){
  p.swallowed|=held&HidNpadButton_Y;
  if(p.preview==1)p.swallowed|=held&HidNpadButton_X;
  const auto quick=(p.preview==1?shortcuts:p.preview==3?uint64_t(HidNpadButton_X):0);
  if(!p.active&&(pressed&quick)){
   p.enter=true;p.edges|=pressed&quick;p.swallowed|=held&quick;
  }
 }
 if(p.active)p.edges|=pressed;
 if((held&~p.last)&HidNpadButton_A){
   // Opening Controls is a distinct A edge from activating the first option.
   const bool entering=interactive&&!(control&4)&&!row&&!(control&0xff00)&&
      !pause2::inControlList.load();
   if(entering)pause2::enterRequested=true;
   // Reopening after B is a navigation edge only. The guest must confirm
   // the current Controls table and row before accepting another edit.
   if(!control&&!p.preview&&!(held&(leaveKeys|up|down)))
    pause2::reopenRequested=true;
   if(p.preview&&!p.active){
    p.enter=true;
    p.swallowed|=HidNpadButton_A;
   }else if(interactive&&(control&4)&&!(held&(up|down))){
    pause2::toggle.press();
    pause2::toggle.request();
    p.swallowed|=HidNpadButton_A;
   }
 }
 p.last=held;
 if(p.active){
  *freeze=true;
  p.swallowed|=held;
 }
 auto replay=std::exchange(p.replay,uint64_t{0});

 return (held&~p.swallowed)|replay;
}
extern "C" void gtav_pause_tick(PPCContext& ctx,uint8_t* base){
 gtav::layout::policy.Pause(base[0x839F64F1]||base[0x839F64DB]);
 if(gtav::layout::policy.paused.load())gtav::gyro::deadline=0;
 if(!enabled.load()){pause2::footer=-1;return;}
 namespace ui=gtav::pause;
 using namespace std::chrono;
 static ui::Selection selection;
 static ui::StoryPanel story;
 static uint64_t pending=0;
 static int previous=0;
 int page=0;
 bool focus=false;
 static bool priorSettings=false;
 const bool paused=base[0x839F64F1]||base[0x839F64DB];
 gtav::video::paused=paused;
 if(gtav::video::refreshRadar.exchange(false))gtav::hud::ApplyRadarScale(base);
 // TU27 preferences, vibration index 1. Preserve the game's vibrationToggle outside our panel.
 static unsigned lastGain=~0u, lastPositive=10;
 static int priorVibration=-1;
 auto gain=gtav::video::rumble.load();
 auto* vib=base+0x839F6138u+4;
 const auto vibrationToggle=gtav::hud::Be32(vib);
 if(paused&&vibrationToggle<=1){
  if(gain!=lastGain){
   if(gain)lastPositive=gain;
   gtav::hud::StoreBe32(vib,gain?1:0);
   lastGain=gain;priorVibration=gain?1:0;
  }else if(priorVibration>=0&&int(vibrationToggle)!=priorVibration&&gtav::video::edit==gtav::video::saved){
   auto a=gtav::video::saved;a.rumble=vibrationToggle?lastPositive:0;
   if(gtav::video::commit(a)){gtav::video::preview(a);lastGain=a.rumble;priorVibration=vibrationToggle;}
  }
 }
 const uint32_t slot=paused?pause2::rail(base):~0u;
 if(paused){
  page=pause2::pageFor(slot);
  focus=base[0x839F38A3]!=0;
  if(!focus){
   PPCContext scratch=ctx;
   focus=bool(__fast_sub_82255868(scratch,base,Hash("NAVIGATING_CONTENT"))&255);
  }
 }
 // Finish an already accepted A press even if the guest closed in this tick.
 if(pause2::toggle.pending.exchange(0)&1)ToggleLayout();
 if(slot!=3&&(paused||priorSettings))pause2::toggle.leave();
 priorSettings=slot==3;
 // Compare the accepted tuple, including payload: two consecutive stock
 // preferences can have exactly the same unique id. The guest is the sole
 // writer of navigation state. Input only requests a transition.
 {
  using namespace pause2;
  const bool back=backRequested.exchange(false);
  const bool enter=enterRequested.exchange(false);
  const auto now=selectionRecord(base);
  bool waitingPreview=false;
  static bool controlsPage=false;
  static uint32_t buildingFor=0;
  static bool confirmedLayout=false;
  const bool labels=layoutBuilt.exchange(false);
  const unsigned discovered=controlsIdentity(base,slot==3,labels);
  if(discovered!=tableControls){
   tableControls=discovered;seen={};clearControls();staticRows=0;
   controlsPage=confirmedLayout=false;waitingForPage=false;otherSettings=false;
   if(discovered)REXLOG_INFO("[controls-table] id={}",discovered);
  }
  const bool wasControls=controlsPage||inControlList||previewVerified;
  if(slot!=3){controlsPage=false;staticRows=0;}
  static unsigned waitingTop=0;
  if(slot!=3){
   if(inControlList||controlFrame||delayedDraw||unknownPreference||waitingForPage||otherSettings||previewVerified)clearControls();
   waitingForPage=false;otherSettings=false;seen={};reopenRequested=false;
  }else{
   if(back){
    if(!waitingForPage)waitingTop=scrollTop.load();
    clearControls();waitingForPage=true;
    // A pane already accepted in the same frame is a valid acknowledgement.
    if(registeredControls(now.current)||registeredForeign(now.current))accept(ctx,base,now);
   }
   // Some TU27 transitions leave the last row in the mailbox and skip
   // the parent event. Keep a read-only preview, never an input
   // target, until A and the actual guest table confirm re-entry.
   if(waitingForPage&&!back&&!otherSettings&&diagramShown&&
      (now.current==key("JJBTN_SWAP")||motionIndex(now.current)||
       prefItem(now.current)||now.current==key("RESTORE_DEFAULTS_CONTROLS"))){
    const bool pref=prefItem(now.current);
    auto visible=[&](uint32_t p){
     PPCContext scratch=ctx;
     return bool(__fast_sub_822558D8(scratch,base,p,ctx.r1.u32)&255);
    };
    waitingPreview=preferenceRow(base,pref?now.value:0,readableTable,visible,!pref)>=0;
    if(waitingPreview&&focus&&reopenRequested.load()){
     // The same row can still be scrolled. Keep the last known viewport
     // until a pane reset or a new selection moves it.
     scrollTop=waitingTop;
     waitingForPage=false;waitingPreview=false;reopenRequested=false;
     accept(ctx,base,now);
    }
   }
   if(now!=seen)accept(ctx,base,now);
   else if(unknownPreference&&prefItem(now.current)&&diagramShown){
    // The native page can be created after the selection notification.
    // Retry sparse late loads after the initial burst, even without a pad edge.
    if(retryTable<=6){if(retryTable)--retryTable;else retryTable=14;
     accept(ctx,base,now,false);
    }else --retryTable;
   }
   // A valid native Controls table and a freshly drawn diagram suffice for
   // preview before the first selection callback. Never infer a row for edits.
   if(!back&&!otherSettings&&diagramShown&&!inControlList&&!previewVerified&&
      (!waitingForPage||registeredControls(now.current))){
    previewVerified=registeredControls(now.current)||preferenceRow(base,0,readableTable,
      [](uint32_t){return false;},true)==0;
   }
   if(enter&&focus&&!back&&!inControlList&&!otherSettings&&!waitingForPage&&
      !unknownPreference&&diagramShown)selectRow(0);
  }
  const bool preview=previewVerified&&(!inControlList||
    (!focus&&!unknownPreference&&!scrollTop.load()));
  const bool shown=slot==3&&!otherSettings&&diagramShown.load()&&
     (preview||(!waitingForPage&&!unknownPreference&&(focus||!inControlList)));
  const unsigned top=scrollTop.load();
  const bool active=shown&&focus&&!back&&!unknownPreference&&!waitingForPage;
  const auto row=motionRow.load();
  const bool invert=active&&!row&&toggle.selected.load();
  controlsVisible=shown;rowOnScreen=shown&&!top;toggle.ready=active&&top<=4;
  rowVisual=active?(invert?2u:1u):0u;
  settingsHeader.store(slot==3&&!focus);
  if(slot!=3)leavingPause=false;
  controlsLanguage.store(slot==3?CurrentPauseLanguage():0);
  const bool verified=!shown&&slot==3&&!back&&!otherSettings&&!waitingForPage&&
      !unknownPreference&&previewVerified&&(registeredControls(now.current)||inControlList);
  const bool highlight=verified&&focus&&inControlList;
  const auto pendingDraw=packControls(verified||waitingPreview,highlight,highlight&&toggle.selected,row,waitingPreview?waitingTop:top);
  if(uint32_t(delayedDraw.load())!=pendingDraw)
    delayedDraw.store(pendingDraw?((uint64_t(++publication)<<32)|pendingDraw):0);
  // The parent Settings list may have replaced the detail table on B.
  // Keep its viewport for presentation alone. The normal input gate still
  // requires a live diagram, matching selection and native focus.
  const bool custom=now.current==key("JJBTN_SWAP")||motionIndex(now.current);
  const bool empty=!now.current;
  const bool known=custom||empty||registeredControls(now.current)||prefItem(now.current)||
      now.current==key("RESTORE_DEFAULTS_CONTROLS");
  // The left-hand labels can arrive while the mailbox still contains
  // the parent ID. Hold only for that ID, and invalidate on a pane change.
  if(slot!=3||otherSettings||registeredForeign(now.current)||prefItem(now.current))
    confirmedLayout=false;
  else if(labels){buildingFor=now.current;confirmedLayout=true;}
  else if(now.current!=buildingFor)confirmedLayout=false;
  // During a focus handoff the selection may momentarily be a container
  // ID. Keep the old values only for the verified Controls stack. A known
  // foreign pane or an unresolved stock preference always wins. This path
  // cannot select a row, handle a button or change any preference.
  bool holdView=false;
  if(slot==3&&wasControls&&!known&&!otherSettings&&!registeredForeign(now.current)&&
     tableControls&&diagramShown.load()){
   constexpr uint32_t stack=0x839FE324;
   const auto count=half(base,stack+4);
   const auto items=word(base,stack);
   holdView=count&&count<=64&&readableTable(items,count*16)&&
            word(base,items+(count-1)*16+4)==tableControls;
  }
  if(slot!=3||otherSettings||(!known&&!confirmedLayout&&!holdView))controlsPage=false;
  else if(confirmedLayout||previewVerified||inControlList||registeredControls(now.current)||custom||
          (empty&&(labels||diagramShown.load()))||(back&&wasControls))controlsPage=true;
  const bool fallback=controlsPage&&!shown&&!pendingDraw&&
      (holdView||confirmedLayout||empty||custom||registeredControls(now.current)||(!unknownPreference&&inControlList)||
       (waitingForPage&&wasControls&&!prefItem(now.current)));
  bodyBright=slot==3&&focus&&!otherSettings&&!back&&!waitingForPage;
  const unsigned origin=waitingForPage?waitingTop:top;
  const uint32_t extra=packControls(fallback,false,false,0,origin);
  if(uint32_t(staticRows.load())!=extra)
    staticRows.store(extra?((uint64_t(++publication)<<32)|extra):0);
  publish(packControls(shown,active,invert,row,top));
  static unsigned lastView=~0u;
  const unsigned view=slot==3?(unsigned(controlsPage)|unsigned(waitingForPage)<<1|
    unsigned(otherSettings)<<2|unsigned(inControlList)<<3):0;
  if(view!=lastView){
   if(slot==3)REXLOG_INFO("[controls-view] id={} flags={} top={} shown={} deferred={} extra={} retained={}",now.current,view,origin,shown,pendingDraw,extra,holdView);
   lastView=view;
  }
 }
 static unsigned prior=~0u;
 static bool priorFocus=false,priorToggle=false;
 bool selected=pause2::toggle.selected.load();
 if(slot!=prior||priorFocus!=focus||priorToggle!=selected){
   REXLOG_INFO("[pause] rail={} page={} focus={} switch_row={} header_items={}",slot,page,focus,selected,(unsigned(base[0x839F7804])<<8)|base[0x839F7805]);
   prior=slot;priorFocus=focus;priorToggle=selected;
 }
 auto& p=mailbox;
 uint64_t held,edges;
 bool modal;
 std::optional<gtav::gyro::Settings> motion;
 {
  std::lock_guard lock(p.mutex);
  motion=std::exchange(p.motion,std::nullopt);
  if(!page||p.preview!=page){p.local=false;p.enter=false;}
  if(p.enter){p.local=true;p.enter=false;}
  p.preview=page;
  focus=focus||p.local;
  modal=p.modal;
  if(modal&&previous==1&&(base[0x839F64F1]||base[0x839F64DB]))page=1;
  if(modal && page==1)focus=true;
  p.active=page && focus;
  pause2::localFocus.store(p.active && p.local && !modal);
  held=p.held;
  edges=p.active && page==previous?p.edges:0;
  if(page==1&&p.active)edges&=~uint64_t(HidNpadButton_L|HidNpadButton_R);
  p.edges=0;
  if(!p.active){p.modal=false;p.replay=0;}
 }
 if(motion&&!gtav::gyro::commit(*motion))REXLOG_WARN("[controls] gyro write failed");
 UpdateHints(ctx,base,modal?0:page,focus);
 if(page!=previous || !focus){
  if(previous==3 && page!=3)story.Reset();
  if(previous==1)ui::UpdateGraphicsPanel(ui::Page::Other,{},0,false);
  if(!focus || previous)taggedPage=0;
  pending=0;
  previous=page;
 }
 if(!page){
  if(ui::visible.load())ui::Publish({});
  return;
 }
 const auto now=duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
 const auto lang=CurrentPauseLanguage();
 if(page==3||page==4){
  ui::View view;
  view.focused=focus&&!(edges&leaveKeys);
  view.page=page==4?ui::Page::Mods:ui::Page::Achievements;
  view.back=ui::CheatLabelAt(32,lang);
  auto vertical=[](uint64_t h){return int(bool(h&down))-int(bool(h&up));};
  if(page==4){
   static gtav::mods::Panel panel;
   const bool input=focus&&!(edges&leaveKeys);
   panel.Update(lang,input?vertical(edges):0,input?int(bool(edges&rightward))-int(bool(edges&leftward)):0,input&&(edges&HidNpadButton_A));
   view.modsPanel=panel;
   view.confirm=ui::LocalizedText(ui::TextKey::Confirm,lang);
  }else view.story=story.Make(lang,focus&&(edges&HidNpadButton_X),vertical(edges),focus?vertical(held):0,now);
  ui::Publish(std::move(view));
  if(focus&&(edges&leaveKeys)){
   std::lock_guard lock(p.mutex);
   const auto nav=edges&leaveKeys;
   p.replay=(p.local&&(nav&HidNpadButton_B))?0:nav&(~nav+1);
   p.local=false;p.active=false;
   taggedPage=0;
  }
  return;
 }
 const bool cheat=page==2;
 if(focus && !modal && (edges&leaveKeys) && (cheat || !((held|edges)&shortcuts))){
  const auto nav=edges&leaveKeys;
  pending=nav&(~nav+1);
 }
 if(!modal && !pending && !((held|edges)&shortcuts)){
  int v=bool(edges&down)-bool(edges&up);
  int h=bool(edges&rightward)-bool(edges&leftward);
  const bool a=edges&HidNpadButton_A;
  if(v||h||a){
   std::lock_guard guard(graphics_model_lock);
   selection.Step(cheat,v,h,a);
   status.reset();
   if(cheat && a && !v && !h && !ui::blockedRow(selection.cheats.row))
    if(!ui::Submit({selection.cheats.row,selection.picker.Selected().asset_id,selection.cash}))
     REXLOG_WARN("[pause6] cheat queue full or invalid");
  }
 }
 ui::GraphicsFrontendFrame frame{};
 if(!cheat && focus){
  auto keys=(held&~HidNpadButton_A)|edges;
  ui::GraphicsButtons buttons{bool(keys&HidNpadButton_Y),
     bool(held&HidNpadButton_ZR),bool(keys&HidNpadButton_A),bool(keys&HidNpadButton_B)};
  frame=ui::UpdateGraphicsPanel(ui::Page::Graphics,buttons,now,pending&&!modal);
 }
 bool dialog=!frame.prompt.empty();
 if(dialog)ShowNativeWarning(ctx,base);
 if(dialog)pause2::footer=-1;
 if(!dialog){
  std::lock_guard guard(graphics_model_lock);
  auto view=selection.Make(cheat,lang);
  view.focused=focus&&!(pending&&frame.allow_leave);
  if(cheat && ui::request.size())view.notice=std::string(ui::CheatLabelAt(34,lang))+" ("+std::to_string(ui::request.size())+"/64)";
  if(!cheat && status)view.notice=ui::LocalizedText(*status,lang);
  ui::Publish(std::move(view));
 }else {pause2::localFocus=false;ui::Publish({});}
 {
  std::lock_guard lock(p.mutex);
  p.modal=dialog;
  if(pending && (cheat||frame.allow_leave)){
    p.replay=(p.local&&pending==HidNpadButton_B)?0:pending;
    p.local=false;p.active=false;
    taggedPage=0;
  }
 }
 if(!dialog)pending=0;
}
