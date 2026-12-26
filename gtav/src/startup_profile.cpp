#include "graphics11.h"
#ifdef __SWITCH__
#include <lsfg/common/cache_store.hpp>
#endif
#include "startup_strings.h"
#include "startup_profile.h"
#include "pause_menu_models.h"
#include "switch_layout.h"
#include "gyro_settings.h"
#include "mod_state.h"
#include "startup_s01.h"
#include "stage1_perf.h"
#include "stage2_audio.h"
#include "native/frame.h"
#include <rex/cvar.h>
#include <rex/filesystem.h>
#include <rex/logging.h>
#include <toml++/toml.hpp>
#include <algorithm>
#include <charconv>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <cstdio>
#include <system_error>
#include <vector>
REXCVAR_DEFINE_BOOL(gtav_tuned_schedule,false,"GTAV","Use per-frame TU27 budgets and enable 33 ms audio lookahead when requested");
namespace rex::cvar {
bool ValidateProfileText(std::string_view,std::string_view,std::string&);
bool LoadConfigText(std::string_view);
}
namespace gtav::startup {
namespace fs=std::filesystem;
namespace {
constexpr std::string_view kInternal="@S01";
constexpr uint32_t kReviewEvery=20; // show the selector once after 20 automatic launches
constexpr size_t kMaxConfigBytes=256*1024;
struct Preference { std::string file; uint32_t language=9, launches=0; };
std::string g_file,g_mode;
uint32_t g_language=9;
bool SafeName(std::string_view n){
 if(n.empty()||n.size()>240||n=="."||n=="..")return false;
 for(unsigned char c:n)if(c<32||c==127||c=='/'||c=='\\'||c==':')return false;
 return true;
}
bool TomlName(std::string n){
 if(!SafeName(n))return false;
 std::transform(n.begin(),n.end(),n.begin(),[](unsigned char c){return char(std::tolower(c));});
 return n.size()>5&&n.ends_with(".toml");
}
bool ReadBounded(const fs::path& p,std::string& out,size_t cap){
 std::error_code e;auto n=fs::file_size(p,e);if(e||n>cap)return false;
 std::ifstream f(p,std::ios::binary);if(!f)return false;
 out.resize(size_t(n));if(n&&!f.read(out.data(),std::streamsize(n)))return false;
 return f.peek()==std::char_traits<char>::eof();
}
bool U32(std::string_view s,uint32_t& n){
 auto r=std::from_chars(s.data(),s.data()+s.size(),n);
 return !s.empty()&&r.ec==std::errc{}&&r.ptr==s.data()+s.size();
}
size_t LangIndex(uint32_t id){
 for(size_t i=0;i<kLanguages.size();i++)if(kLanguages[i].id==id)return i;
 return kLanguages.size();
}
bool ReadPref(const fs::path& p,Preference& v){
 std::string data;if(!ReadBounded(p,data,512))return false;
 size_t a=data.find('\n'),b=data.find('\n',a==data.npos?a:a+1),c=data.find('\n',b==data.npos?b:b+1),d=data.find('\n',c==data.npos?c:c+1);
 if(a==data.npos||b==data.npos||c==data.npos||d!=data.size()-1||data.substr(0,a)!="GTVP1")return false;
 v.file=data.substr(a+1,b-a-1);
 if(v.file!=kInternal&&!TomlName(v.file))return false;
 return U32(std::string_view(data).substr(b+1,c-b-1),v.language)&&LangIndex(v.language)<kLanguages.size()&&
        U32(std::string_view(data).substr(c+1,d-c-1),v.launches);
}
bool WritePref(const fs::path& p,const Preference& v){
 auto tmp=p;tmp+=".tmp";auto bak=p;bak+=".bak";
 std::error_code e;
 // A previous interrupted replacement may leave the backup as the only valid record.
 if(!fs::exists(p,e)&&!e&&fs::exists(bak,e)&&!e){fs::rename(bak,p,e);if(e)return false;}
 if(e)return false;
 if(fs::exists(bak,e)||e)return false;
 const auto text="GTVP1\n"+v.file+"\n"+std::to_string(v.language)+"\n"+std::to_string(v.launches)+"\n";
 FILE* f=std::fopen(tmp.string().c_str(),"wb");if(!f)return false;
 bool ok=std::fwrite(text.data(),1,text.size(),f)==text.size();
 if(std::fflush(f)!=0)ok=false;
 if(std::fclose(f)!=0)ok=false;
 std::string check;if(!ok||!ReadBounded(tmp,check,512)||check!=text){fs::remove(tmp,e);return false;}
 fs::rename(tmp,p,e);
 if(!e){std::string persisted;return ReadBounded(p,persisted,512)&&persisted==text;}
 e.clear();
 if(!fs::exists(p,e)||e){fs::remove(tmp,e);return false;}
 fs::rename(p,bak,e);if(e){fs::remove(tmp,e);return false;}
 fs::rename(tmp,p,e);
 if(e){std::error_code restore;fs::rename(bak,p,restore);return false;}
 std::string persisted;
 if(!ReadBounded(p,persisted,512)||persisted!=text)return false;
 fs::remove(bak,e);return true;
}
bool ClearPref(const fs::path& p){
 std::error_code e;
 for(const auto& suffix:{"",".tmp",".bak"}){
  auto q=p;q+=suffix;fs::remove(q,e);if(e)return false;
 }
 return true;
}
// Keep old SD profiles usable. Retire only root keys, in memory, after
// parsing so comments and strings containing their names are never edited.
static void DropRetiredProfileEntry(std::string& text){
 if(text.find("touch")==std::string::npos &&
    text.find("gtav_story_loading_min_seconds")==std::string::npos)return;
 try {
  const auto table=toml::parse(text);
  const bool manualSweep=table["gtav_native_touch_sweep"].value_or(false);
  std::vector<size_t> lines;
  for(const auto& [key,node]:table){
   const auto name=key.str();
   const bool retiredPad=name=="input_touch" || name.starts_with("input_touch_") ||
                         name=="gtav_native_touch_sweep" || name=="gtav_touch_controls";
   const bool loading=name=="gtav_story_loading_min_seconds" && node.is_number();
   // A legacy sweep waiting for a tap must never start by itself.
   const bool gated=manualSweep && name=="gtav_native_ab_sweep" && node.is_string();
   if(loading || gated || (retiredPad && (node.is_boolean() || node.is_number()))){
    const auto& src=node.source();
    for(size_t i=src.begin.line;i<=src.end.line;++i)lines.push_back(i);
   }
  }
  if(lines.empty())return;
  std::sort(lines.begin(),lines.end());
  size_t line=1,start=0,write=0,drop=0;
  while(start<text.size()){
   auto end=text.find('\n',start);
   end=end==std::string::npos?text.size():end+1;
   if(drop<lines.size() && lines[drop]==line)++drop;
   else {
    if(write!=start)std::char_traits<char>::move(text.data()+write,text.data()+start,end-start);
    write+=end-start;
   }
   start=end;++line;
  }
  text.resize(write);
 }catch(const toml::parse_error&){
  // Let the normal validator report malformed profiles.
 }
}
bool ReadProfile(const fs::path& dir,std::string_view name,std::string& text,std::string& error){
 if(name==kInternal){text.clear();return true;}
 if(!TomlName(std::string(name))){error="Nome de perfil inválido.";return false;}
 const auto path=dir/std::string(name);
 std::error_code ec;
 if(fs::is_symlink(path,ec)||ec||!fs::is_regular_file(path,ec)||ec||
    !ReadBounded(path,text,kMaxConfigBytes)){error="Arquivo ausente ou ilegível.";return false;}
 DropRetiredProfileEntry(text);
 return rex::cvar::ValidateProfileText(text,kS01,error);
}

bool ApplySelectedProfile(const fs::path& root,const fs::path& dir,
                          std::string_view profile,std::string_view text,uint32_t language){
  if(!rex::cvar::LoadConfigText(kS01)||(!text.empty()&&!rex::cvar::LoadConfigText(text)))return false;
  const bool managed=stage1::Managed(profile,text);
  if(managed && !rex::cvar::LoadConfigText(stage1::defaults))return false;
  if(managed && !rex::cvar::LoadConfigText(audio2::defaults))return false;
  // Only unedited legacy templates need automatic overrides. New templates
  // carry actual values. An edit, rename or comment must not reset the others.
  if(managed && !rex::cvar::LoadConfigText(R"OPT(
gtav_nr_ramp = true
gtav_scope_full_distance = true
gtav_main_cpu_mask = 5
gtav_native_shader_opt_vs_outputs = true
gtav_deko3d_async_variants = true
gtav_nr_d3d_consts = true
gtav_tuned_schedule = true
gtav_shadow_cascade3_every = 2
gtav_early_reflection_every = 2
gtav_reflection_near_m = 25
gtav_reflection_far_m = 300
gtav_nr_expr = true
gtav_nr_physics_octree = true
gtav_deko3d_lean_barriers = true
gtav_deko3d_zcull = true
gtav_deko3d_depth_compression = true
)OPT"))return false;
  const bool tuned=REXCVAR_GET(gtav_tuned_schedule);
  audio2::scheduled.store(tuned && rex::cvar::GetFlagByName("gtav_audio_controller_ms")=="33",
                          std::memory_order_release);
  stage1::active.store(tuned,std::memory_order_release);
  const auto configFile=root/gtav::prefs::filename;
  bool stored=false;
  const auto prefs=gtav::prefs::load(configFile,rex::cvar::GetFlagByName("input_xbox_layout")=="true",&stored);
  unsigned localModes=0;
#ifdef __SWITCH__
  localModes=::lsfg::cache::embedded_mask();
#endif
  gtav::video::start(configFile,prefs,localModes);
  if(!stored)REXLOG_WARN("[settings9] Could not persist lossantos-nx.cfg");
  auto& mods=gtav::mods::config;
  mods.path=configFile;mods.next=gtav::mods::Id(prefs.mod);mods.active.store(mods.next);
  gtav::gyro::file=configFile;gtav::gyro::deadline=0;gtav::gyro::settings=prefs.gyro;
  gtav::layout::file=configFile;gtav::layout::policy.Pause(true);
  gtav::layout::policy.inverted=prefs.swap!=0;
  // Retire the global swap so all frontends use the letters on Switch.
  if(!rex::cvar::SetFlagByName("input_xbox_layout","false"))return false;
  gtav::pause::StartGraphicsProfile(dir,profile);
  if(!rex::cvar::SetFlagByName("user_language",std::to_string(language))||
     !rex::cvar::SetFlagByName("gtav_native_review_toml_only","true"))return false;
  // Keep the port's fixed log and shader locations relative to the actual NRO,
  // rather than the old hard-coded installation directory.
  auto nxpath=[](fs::path p){auto s=p.string();if(!s.empty()&&s[0]=='/')s="sdmc:"+s;return s;};
  if(!rex::cvar::SetFlagByName("content_marketplace_root",nxpath(root/"data"/"users")))return false;
  if(!rex::cvar::SetFlagByName("log_file",nxpath(root/"logs"/"gtav.log"))||
     !rex::cvar::SetFlagByName("gtav_native_spirv_dir",nxpath(root/"shaders")))return false;
  gtav::native::g_arena_growth_pct.store(uint32_t(std::clamp(REXCVAR_QUERY(int32_t,gtav_native_arena_growth_pct),0,50)));
  gtav::native::g_arena_initial_mb.store(uint32_t(std::clamp(REXCVAR_QUERY(int32_t,gtav_native_arena_initial_mb),1,32)));
  gtav::native::g_arena_spare_budget_mb.store(uint32_t(std::clamp(REXCVAR_QUERY(int32_t,gtav_native_arena_spare_budget_mb),0,256)));
  return true;
}

}
bool SelectAndApply(){
 try{
  const auto root=rex::filesystem::GetExecutableFolder();
  const auto dir=root/"perfis";const auto pref=dir/".gtav-startup-default";
  std::error_code ec;fs::create_directories(dir,ec);
  std::vector<Option> options{{std::string(kInternal),"Default","",true}};
  std::string notice;
  if(ec)notice="Pasta de perfis indisponível. Usando a base integrada.";
  else {
   for(fs::directory_iterator it(dir,ec),end;!ec&&it!=end;it.increment(ec)){
    auto name=it->path().filename().string();if(!TomlName(name))continue;
    std::string text,error;const bool valid=ReadProfile(dir,name,text,error);
    options.push_back({name,name=="Equilibrio.toml"?"Equilíbrio":name.substr(0,name.size()-5),valid?"":error,valid});
   }
   std::sort(options.begin()+1,options.end(),[](const Option& a,const Option& b){return a.filename<b.filename;});
   if(ec)notice="Não foi possível listar todos os perfis.";
   else if(options.size()==1)notice="Nenhum TOML encontrado. Default disponível.";
  }
  Choice choice{};
  for(size_t i=1;i<options.size();i++)if(options[i].valid&&options[i].filename=="Equilibrio.toml"){choice.profile=i;break;}
  if(choice.profile==0)for(size_t i=1;i<options.size();i++)if(options[i].valid){choice.profile=i;break;}
  Preference stored;
  bool saved=ReadPref(pref,stored),automatic=false;
  if(!saved){
   auto bak=pref;bak+=".bak";
   std::error_code e;
   if(!fs::exists(pref,e)&&!e&&ReadPref(bak,stored)){fs::rename(bak,pref,e);saved=!e;}
  }
  // Show just the installed profiles when the official set is complete.
  // Keep the internal fallback for previously saved defaults and recovery.
  auto installed=[&](const char* file){
   return std::any_of(options.begin(),options.end(),[&](const Option& o){return o.valid&&o.filename==file;});
  };
  if(!ec&&(!saved||stored.file!=kInternal)&&installed("Equilibrio.toml")&&
     installed("Performance.toml")&&installed("Qualidade.toml")){
   options.erase(options.begin());
   if(choice.profile) --choice.profile;
  }
  const auto last=dir/".gtav-ui-language";
  Preference remembered;
  bool known=ReadPref(last,remembered)||ReadPref(last.string()+".bak",remembered);
  uiLanguage=LangIndex(known?remembered.language:(saved?stored.language:9));
  choice.language=uiLanguage;
  if(saved){
   auto it=std::find_if(options.begin(),options.end(),[&](const Option& o){return o.filename==stored.file;});
   if(it==options.end()||!it->valid){
    notice=it==options.end()?"O perfil padrão foi apagado. Configure um novo perfil padrão.":"O perfil padrão está inválido. Selecione novamente.";
    if(!ClearPref(pref))notice+=" Não foi possível apagar a preferência antiga.";
   }else {
    choice={size_t(it-options.begin()),LangIndex(stored.language)};
    const auto gesture=DetectBootGesture();
    if(gesture==BootGesture::Exit)return false;
    if(gesture==BootGesture::Error)return false;
    if(gesture==BootGesture::Reset){
     bool cleared=ClearPref(pref);choice.language=uiLanguage;
     notice=cleared?"Perfil e idioma padrão removidos. Selecione novamente.":"Falha ao apagar a preferência. Selecione novamente.";
    }else if(stored.launches>=kReviewEvery){
     notice="Revisão periódica do perfil padrão. Confirme ou escolha outro.";
     stored.launches=0;WritePref(pref,stored);
    }else{
     ++stored.launches;automatic=WritePref(pref,stored);
     if(!automatic)notice="Não foi possível atualizar a preferência. Confirme manualmente.";
    }
   }
  }
  auto save=[&](Choice c){
   if(c.profile>=options.size()||c.language>=kLanguages.size()||!options[c.profile].valid)return false;
   std::string text,error;if(!ReadProfile(dir,options[c.profile].filename,text,error))return false;
   return WritePref(pref,{options[c.profile].filename,kLanguages[c.language].id,0});
  };
  std::string text,error;
  for(;;){
   if(!automatic&&!ShowScreen(options,choice,notice,save))return false;
   if(choice.profile>=options.size()||choice.language>=kLanguages.size())return false;
   if(ReadProfile(dir,options[choice.profile].filename,text,error))break;
   options[choice.profile].valid=false;
   if(options.front().filename!=kInternal)options.insert(options.begin(),Option{std::string(kInternal),"Default","",true});
   notice="Perfil indisponível: "+error;choice.profile=0;automatic=false;
  }
  const auto& name=options[choice.profile].filename;
  const uint32_t language=kLanguages[choice.language].id;
  if(!ApplySelectedProfile(root,dir,name,text,language))return false;
  if((!known||remembered.language!=language)&&!WritePref(last,{std::string(kInternal),language,0}))
   REXLOG_WARN("[startup] unable to persist UI language");
  g_file=name;g_language=language;
  g_mode=automatic?"automatic":"manual";
  return true;
 }catch(const std::exception& e){REXLOG_ERROR("[diag:BOOT] startup profile error: {}",e.what());return false;}
}
bool ReapplyCurrentProfileForReload(){
 try{
  if(g_file.empty()||LangIndex(g_language)>=kLanguages.size())return false;
  const auto root=rex::filesystem::GetExecutableFolder();
  const auto dir=root/"perfis";
  std::string text,error;
  if(!ReadProfile(dir,g_file,text,error)){
   REXLOG_WARN("[diag:BOOT] in-process reload profile unavailable: {}",error);
   return false;
  }
  uint32_t language=g_language;
  uint32_t current=0;
  const auto raw=rex::cvar::GetFlagByName("user_language");
  if(U32(raw,current)&&LangIndex(current)<kLanguages.size())language=current;
  if(!ApplySelectedProfile(root,dir,g_file,text,language))return false;
  g_language=language;
  return true;
 }catch(const std::exception& e){
  REXLOG_ERROR("[diag:BOOT] reload profile error: {}",e.what());
  return false;
 }
}
void LogSelection(){
 REXLOG_INFO("[diag:BOOT] startup_profile={} language_id={} mode={} version=2.0.0",g_file,g_language,g_mode);
}
}
