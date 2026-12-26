#include <utility>
#include "pause_content.h"
#include "switch_layout.h"
#include "gyro_settings.h"
#include "controls_view.h"
extern "C" unsigned gtav_motion_options(){
 if(!(gtav::gyro::settings.load(std::memory_order_relaxed)&3))return 0;
 return gtav::gyro::active(gtav::layout::Now(),gtav::layout::policy.paused.load());
}
extern "C" bool gtav_gameplay_inverted(){
 return gtav::layout::policy.Gameplay(gtav::layout::Now());
}
extern "C" uint32_t gtav_switch_glyph(uint32_t id) noexcept {
 if(id<286 || id>289)return id;
 return gtav::layout::SwapGlyph(id,gtav_gameplay_inverted());
}
#include "pause_graphics_panel.h"

#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xmemory.h>

#include <array>
#include <atomic>
#include <charconv>
#include <cstring>
#include <mutex>

namespace {
using gtav::pause::TextKey;
constexpr uint32_t Hash(std::string_view s) {
  uint32_t x=0;
  for (unsigned char c : s) {
    if(c>='A' && c<='Z') c=static_cast<unsigned char>(c+32);
    x+=c; x+=x<<10; x^=x>>6;
  }
  x+=x<<3; x^=x>>11; x+=x<<15;
  return x;
}
struct Label { uint32_t hash; TextKey key; std::string_view row{}; };
std::mutex graphics_model_lock;
gtav::pause::GraphicsPanel panel;
std::optional<TextKey> status;

// Only a resolved native warning may be confirmed.
std::atomic<bool> warning_resolved=false;
void UpdateStatus(const gtav::pause::GraphicsFrontendFrame& frame,uint32_t language){
 if(frame.prompt.empty())warning_resolved=false;
 status.reset();
 // Save a key rather than the old language's string.
 for(auto key:{TextKey::GraphicsSaved,TextKey::GraphicsSaveFailed,
               TextKey::UnsavedExit}){
   const auto value=gtav::pause::LocalizedText(key,language);
   if(value==frame.prompt || value==frame.notice){status=key;break;}
 }
}
constexpr std::array labels{
 Label{Hash("JJSAVE"),TextKey::Save},
 Label{Hash("JJRESET"),TextKey::Unavailable},Label{Hash("JJFILTER"),TextKey::Unavailable},
 Label{Hash("JJOK"),TextKey::Confirm},
 Label{Hash("JJGFX_TAB"),TextKey::Graphics}, Label{Hash("JJCH_TAB"),TextKey::Cheats},
 Label{Hash("JJGFX_UNSAVED"),TextKey::UnsavedExit},
 Label{Hash("JJMD_TAB"),TextKey::Mods}, Label{Hash("JJMD_BODY"),TextKey::Unavailable},
 Label{Hash("JJAC_TAB"),TextKey::Achievements},
 Label{Hash("JJAC_BODY"),TextKey::Unavailable},
 Label{Hash("JJBTN_LAYOUT"),TextKey::Unavailable},
 Label{Hash("JJGY_MODE"),TextKey::Unavailable},
 Label{Hash("JJGY_SENS"),TextKey::Unavailable},
 Label{Hash("JJGY_INVX"),TextKey::Unavailable},
 Label{Hash("JJGY_INVY"),TextKey::Unavailable},

 Label{Hash("JJGFX_BODY"),TextKey::Graphics},Label{Hash("JJCH_BODY"),TextKey::Cheats}
};
static_assert([]{for(size_t i=0;i<labels.size();++i)for(size_t j=i+1;j<labels.size();++j)
    if(labels[i].hash==labels[j].hash)return false;return true;}());
std::atomic<bool> enabled=false;
std::atomic<int> taggedPage=0;
std::mutex cache_lock;
rex::memory::Memory* owner=nullptr;
// Index 0 is a custom value; supported choice indices start at 1.
constexpr size_t kRenderedChoices=1+static_cast<size_t>(TextKey::Count);
std::array<std::array<std::array<uint32_t,kRenderedChoices>,13>,labels.size()> addresses{};
}

namespace gtav::pause {
void SetNativePauseLabelsEnabled(bool ready) {
 std::lock_guard lock(cache_lock);
 gtav::mods::menuReady.store(ready);
 enabled.store(ready,std::memory_order_release);
 owner=nullptr;
 addresses={};
}
}

// Keep a distinct guest string for each unlock. Cached feed entries must not
// change when the next award arrives. This path works outside the pause menu.
namespace {
std::array<std::atomic<uint32_t>,32> feedAddresses{};
std::atomic<bool> feedStarted=false;
std::string FeedKey(unsigned index){return "JJACN"+std::to_string(index);}
constexpr auto FeedHashes=[]{
 std::array<uint32_t,32> result{};
 for(unsigned i=0;i<32;++i){
  char buf[]="JJACN00";
  buf[5]=char('0'+(i<10?i:i/10));
  buf[6]=i<10?0:char('0'+i%10);
  result[i]=Hash(buf);
 }
 return result;
}();
}
extern "C" const char* gtav_story_message(uint32_t id){
 using namespace gtav::pause;
 static thread_local std::string key;
 auto* k=rex::system::kernel_state();
 if(!k || !k->memory())return nullptr;
 unsigned l=1;
 auto raw=rex::cvar::GetFlagByName("user_language");
 std::from_chars(raw.data(),raw.data()+raw.size(),l);
 std::lock_guard lock(book.lock);
 for(unsigned i=0;i<book.items.size()&&i<feedAddresses.size();i++){
  auto& a=book.items[i].a;
  if(a.id!=id||!a.unlocked_filetime)continue;
  if(!feedAddresses[i]){
   auto text=std::string(StoryText(l)[6])+"~n~"+a.name+" (+"+std::to_string(a.points)+" G)";
   auto addr=k->memory()->SystemHeapAlloc(uint32_t(text.size()+1));
   if(!addr)return nullptr;
   std::memcpy(k->memory()->TranslateVirtual<char*>(addr),text.c_str(),text.size()+1);
   feedAddresses[i]=addr;
   feedStarted=true;
  }
  key=FeedKey(i);return key.c_str();
 }
 return nullptr;
}
extern "C" uint32_t gtav_native_pause_label(uint32_t hash) noexcept {
 if(feedStarted.load(std::memory_order_relaxed))
  for(unsigned i=0;i<FeedHashes.size();++i)if(hash==FeedHashes[i])return feedAddresses[i].load();
 if(!enabled.load(std::memory_order_acquire))return 0;
 size_t label=0;
 for(;label<labels.size() && labels[label].hash!=hash;++label){}
 if(label==labels.size())return 0;  // untouched game labels take the original path
 auto* kernel=rex::system::kernel_state();
 if(!kernel || !kernel->memory())return 0;
 auto* memory=kernel->memory();
 const auto raw=rex::cvar::GetFlagByName("user_language");
 uint32_t language=1;
 const auto parsed=std::from_chars(raw.data(),raw.data()+raw.size(),language);
 if(parsed.ec!=std::errc{} || parsed.ptr!=raw.data()+raw.size() || language<1 || language>12)language=1;
 const std::lock_guard model_guard(graphics_model_lock);
 TextKey key=labels[label].key;
 std::lock_guard lock(cache_lock);
 if(!enabled.load(std::memory_order_relaxed))return 0;
 if(owner!=memory){owner=memory;addresses={};}
 const bool controls=hash==Hash("JJBTN_LAYOUT");
 if(controls||hash==Hash("JJGY_MODE"))pause2::layoutBuilt=true;
 const bool inverted=gtav::layout::policy.inverted.load();
 auto& address=addresses[label][language][controls&&inverted?1:0];
 if(panel.confirming() && (key==TextKey::UnsavedExit)) warning_resolved=true;
 if(address)return address;
 std::string localized=controls?gtav::layout::Label(language,inverted):(hash==Hash("JJMD_BODY")||hash==Hash("JJAC_BODY")||hash==Hash("JJGFX_BODY")||hash==Hash("JJCH_BODY"))?" ":std::string(gtav::pause::LocalizedText(key,language));
 if(controls)localized.resize(localized.rfind(": "));
 if(hash==Hash("JJGY_MODE"))localized=gtav::gyro::words(language)[0];
 if(hash==Hash("JJGY_SENS"))localized=gtav::gyro::words(language)[1];
 if(hash==Hash("JJGY_INVX"))localized=gtav::gyro::words(language)[2];
 if(hash==Hash("JJGY_INVY"))localized=gtav::gyro::words(language)[3];

 if(hash==Hash("JJRESET"))localized=std::string("ZR  ")+std::string(gtav::pause::CheatLabelAt(35,language));
 if(hash==Hash("JJFILTER"))localized=std::string(gtav::pause::StoryText(language)[4]);
 const auto alloc=memory->SystemHeapAlloc(static_cast<uint32_t>(localized.size()+1));
 if(!alloc)return 0;
 auto* dest=memory->TranslateVirtual<char*>(alloc);
 if(!dest)return 0;
 std::memcpy(dest,localized.data(),localized.size());
 dest[localized.size()]='\0';
 address=alloc;return address;
}

// Only tagged actions from our native XML are routed here. All original
// actions (including Restore Controls) run exactly as before.
#include <rex/hook.h>

namespace {
uint32_t CurrentPauseLanguage(){
  const auto raw=rex::cvar::GetFlagByName("user_language");
  uint32_t code=0;
  const auto parsed=std::from_chars(raw.data(),raw.data()+raw.size(),code);
  return parsed.ec==std::errc{} && parsed.ptr==raw.data()+raw.size() &&
      code>=1 && code<=12 ? code : 1;
}

}

gtav::pause::GraphicsFrontendFrame gtav::pause::UpdateGraphicsPanel(
    Page selected,const GraphicsButtons& held,uint64_t ms,bool leave_requested){
  if(!enabled.load(std::memory_order_acquire))return {};
  const auto language=CurrentPauseLanguage();
  std::lock_guard lock(graphics_model_lock);
  static bool require_release=false;
  auto buttons=held;
  if(!held.a)require_release=false;
  if(panel.confirming() && !warning_resolved.load() && held.a)require_release=true;
  if(require_release)buttons.a=false;
  auto frame=panel.Input(selected,buttons,ms,leave_requested,language);
  if(frame.consumed || selected!=Page::Graphics)UpdateStatus(frame,language);
  return frame;
}

#include "native/menu.h"
#include "pause_events.inl"
REX_EXTERN(__imp__sub_822CD8D8);
REX_HOOK_RAW(sub_822CD8D8) {
  if(enabled.load()){
    // Selection is committed once, after the TU27 dispatcher has accepted it.
    if(pause2::motionIndex(ctx.r5.u32)||ctx.r5.u32==Hash("JJBTN_SWAP"))return;
    if(ctx.r5.u32==Hash("JJGFX_FOCUS")){taggedPage=1;return;}
    if(ctx.r5.u32==Hash("JJMD_FOCUS")){taggedPage=4;return;}
    if(ctx.r5.u32==Hash("JJAC_FOCUS")){taggedPage=3;return;}
    if(ctx.r5.u32==Hash("JJCH_FOCUS")){taggedPage=2;return;}
  }
  __imp__sub_822CD8D8(ctx,base);
}

#ifdef __SWITCH__
#include "hud11.inl"
extern "C" unsigned gtav_rumble_gain(){return gtav::video::rumble.load();}
#include "pause_runtime.inl"
#endif
