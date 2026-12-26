#include "pause_content.h"
#include "mod_effects.inl"
#include "mod_persistent.inl"
#include "native/portrait_refresh.h"
REX_EXTERN(sub_82D117C0);
REX_EXTERN(sub_82CE6F58);
REX_EXTERN(sub_82CE6FE0);
#include "switch_layout.h"
#include "gyro_settings.h"
// TU27 aim predicates used by LoLrD/gtav-nx (gtav_gyro.cpp).
REX_EXTERN(sub_82C8FF98);
REX_EXTERN(sub_82C770B0);
extern "C" const char* gtav_story_message(uint32_t);
namespace gtav::cheats {
static_assert([]{
 if(std::size(kCodes)!=pause::kCodeCount)return false;
 for(size_t i=0;i<std::size(kCodes);++i)if(kCodes[i].name!=pause::cheatLabels[i].id)return false;
 return true;
}());
#include "story_money.inl"
// Only a script handler can issue game commands. Never call the VM on the renderer.
uint32_t ScriptUpdate(PPCContext& ctx,uint8_t* base,uint32_t ped){
 static std::atomic<bool> tracking=false;
 static std::atomic<int64_t> nextPortrait{0};
 const auto wall=std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count();
 const bool pollPortrait=wall>=nextPortrait.load(std::memory_order_relaxed);
 const auto motionMode=gyro::settings.load(std::memory_order_relaxed)&3;
 const bool probe=layout::policy.inverted.load(std::memory_order_relaxed)||motionMode;
 const bool notify=pause::book.pending.load();
 const auto mod=mods::config.active.load();
 if(!pollPortrait&&(mod==mods::Id::Off || (mod==mods::Id::Tsunami && !mods::water::installed.load())) && !notify && !probe && !tracking.load(std::memory_order_relaxed) && pause::request.load()<0)return ped;
 if(!ped || base[0x839F64F1] || base[0x839F64DB]){
  if(motionMode)gyro::deadline=0;
  return ped;
 }
 static std::atomic_flag inside=ATOMIC_FLAG_INIT;
 if(inside.test_and_set())return ped;
 struct Release {std::atomic_flag& f;~Release(){f.clear();}} release{inside};
 // Do not let a transient script consume the persistent script's poll slot.
 if(pollPortrait&&PersistentScript(ctx,base)){
   static portrait4::Warm warm;
   const auto model=HeroModel(ctx,base,ped);
   const bool safe=model&&!MissionComing()&&!SaveComing()&&
     !(Call(ctx,base,effects::GET_MISSION_FLAG,{})&255)&&
     !(Call(ctx,base,kIsCutscenePlaying,{})&255)&&
     !(Call(ctx,base,kIsPedInjured,{ped})&255)&&
     (Call(ctx,base,kIsPlayerControlOn,{Call(ctx,base,kPlayerId,{})})&255);
   warm.poll(wall,ped,model,safe,
    [&](uint32_t h){return Call(ctx,base,sub_82D117C0,{h});},
    [&](uint32_t h){return Call(ctx,base,sub_82CE6FE0,{h})&255;},
    [&](uint32_t h){
      Call(ctx,base,sub_82CE6F58,{h});
      REXLOG_INFO("[portrait5] release slot={} ped={} attempt={} writes={}",h,ped,warm.attempts,portrait4::goodWrites.load());
    });
   nextPortrait.store(wall+(warm.handle?100:warm.done?1000:250),std::memory_order_relaxed);
 }
 if(g_character.ped)Call(ctx,base,sub_82CE4528,{0,kCharacterWheel,1});
 if(mod==mods::Id::Possession||mod==mods::Id::Bounty||mod==mods::Id::Guards){
  auto& state=effects::persistent::runtime;
  int request=pause::request.load();
  // Queued before activation or submitted through a different entry point.
  if(mod==mods::Id::Possession&&pause::characterAction(request)){
   pause::request.pop(request);request=-1;
  }
  auto updated=state.update({ctx,base},ped,mod,g_character.ped||g_character.want||
    pause::invisible.load()||pause::characterAction(request));
  if(updated!=ped||state.soul.dying)return updated;
 }else effects::Tick(ctx,base,ped,mod);
 static Clock::time_point next{};
 const auto now=Clock::now();
 if(now>=next){
  next=now+std::chrono::milliseconds(25);
  if(probe||notify){
   auto player=Call(ctx,base,kPlayerId,{});
   bool playable=(Call(ctx,base,kIsPlayerControlOn,{player})&255)
     && !(Call(ctx,base,kIsCutscenePlaying,{})&255)
     && !(Call(ctx,base,kIsSystemUiBeingDisplayed,{})&255)
     && !(Call(ctx,base,kIsPauseMenuActive,{})&255)
     && Call(ctx,base,kGetPauseMenuState,{})==0
     && Global(kPhoneState)<=3;
   if(probe)layout::policy.Observe(layout::Now(),playable);
   if(motionMode){
    // ZL also brakes. Use the camera state instead of the trigger.
    bool aiming=playable&&motionMode==1&&
      ((Call(ctx,base,sub_82C8FF98,{})&255)||(Call(ctx,base,sub_82C770B0,{})&255));
    gyro::observe(layout::Now(),playable,aiming);
   }
   static Clock::time_point nextPost{};
   if(notify&&playable&&now>=nextPost){
    const auto id=pause::book.Pop();
    if(auto* key=gtav_story_message(id)){
     Call(ctx,base,kBeginTextCommandThefeedPost,{Text(ctx,base,400,key)});
     Call(ctx,base,kEndTextCommandThefeedPostTicker,{0,1});
     nextPost=now+std::chrono::seconds(4);
     REXLOG_INFO("[story] feed posted id={}",id);
    }else REXLOG_WARN("[story] cannot prepare native message id={}",id);
   }
  }
  TickCodeCheck(base,now);
  static uint32_t hidden=0;
  auto restore=[&]{
   if(hidden && (Call(ctx,base,kDoesEntityExist,{hidden})&255))
    Call(ctx,base,kSetEntityVisible,{hidden,1u});
   hidden=0;
   pause::invisible=false;
  };
  if(hidden && (ped!=hidden || MissionComing() || SaveComing() ||
     (Call(ctx,base,kIsPedInjured,{ped})&255) ||
     (Call(ctx,base,kIsPlayerBeingArrested,{Call(ctx,base,kPlayerId,{}),1})&255) ||
     (Call(ctx,base,kIsCutscenePlaying,{})&255)))restore();
  const auto worn=g_character.ped;
  TickCharacter(ctx,base,ped,now);
  if(worn==ped && !g_character.ped){
    // A return can delete the previously cached ped. Defer other input one poll.
    return CurrentPed(ctx,base);
  }
  if(hidden && g_character.ped==0 && !HeroModel(ctx,base,ped))restore();
  if(!g_character.want && g_code_check.name.empty()){
   int n=pause::request.load();
   if(n>=0 && !(Call(ctx,base,kIsPauseMenuActive,{})&255) && !Call(ctx,base,kGetPauseMenuState,{}) && !((mod==mods::Id::Possession||effects::persistent::runtime.ownBody())&&pause::characterAction(n)))
    n=pause::request.pop(n);
   else n=-1;
   if(n>=1 && n<=int(pause::kCodeCount)){
    // The original game owns time limits, denial, space checks and notifications.
    TypeCode(ctx,base,std::string(kCodes[n-1].name));
   }else if(pause::cashAction(n)){
    if(auto why=Denial(ctx,base,ped,Rule::kMoney,true))Notify(ctx,base,why);
    else if(!CreditStory(ctx,base,ped,pause::cashValues[n-pause::cashBase]))Notify(ctx,base,"CHEAT_NOT_NOW");
   }else if(n==int(pause::kInvisibleRow)){
    if(hidden)restore();
    else if(auto why=Denial(ctx,base,ped,Rule::kCharacter,true))Notify(ctx,base,why);
    else if(Call(ctx,base,sub_82C9BAF0,{ped})&255){
     Call(ctx,base,kSetEntityVisible,{ped,0u});
     if(!(Call(ctx,base,sub_82C9BAF0,{ped})&255)){
      hidden=ped;
      pause::invisible=true;
      MarkCheat(ctx,base);
     }
    }
   }else if(n==int(pause::kHeroRow)){
    if(hidden)restore();
    RequestHero(ctx,base,ped);
    if(worn==ped && !g_character.ped)return CurrentPed(ctx,base);
   }else if(n>int(pause::kHeroRow)){
    if(hidden)restore();
    const unsigned index=unsigned(n)-pause::kHeroRow-1;
    if(index<pause::kNpcModels.size()){
     if(auto why=Denial(ctx,base,ped,Rule::kCharacter,true))Notify(ctx,base,why);
     else RequestCharacter(ctx,base,std::string(pause::kNpcModels[index].asset_id));
    }
   }
  }
 }
 if(g_wear_ready && g_character.want && PersistentScript(ctx,base)){
   g_wear_ready=false;
   if(!WheelBlocked(ctx,base,ped) && !MissionComing() && !SaveComing()){
    const auto previous=g_character.ped;
    Wear(ctx,base,ped);
    if(g_character.ped && previous!=g_character.ped){
      ped=g_character.ped;
      MarkCheat(ctx,base);
    }
   }
 }
 tracking.store(pause::invisible.load() || g_character.want || g_character.ped || !g_code_check.name.empty());
 return ped;
}
}
