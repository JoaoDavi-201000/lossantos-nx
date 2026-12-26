#include "graphics11.h"
#include "pause_confirmed_close.h"
#include "pause_menu_models.h"
#include "pause_cheat_labels.h"
#include <rex/cvar.h>
#include <rex/system/kernel_state.h>
#include "story_awards.h"
#include <rex/ui/image_decode.h>
#include <rex/logging.h>
#include <cstring>
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <fstream>
#include <map>
#include <system_error>
#include <utility>

REXCVAR_DEFINE_INT32(gtav_subtitle_size,-1,"GTAV","Subtitle size 0..2, -1 inherits user preference");
REXCVAR_DEFINE_INT32(gtav_radar_size,-1,"GTAV","Radar size 0..2, -1 inherits user preference");
REXCVAR_DEFINE_INT32(gtav_rumble_strength,-1,"GTAV","Rumble strength 0..10, -1 inherits user preference");
REXCVAR_DEFINE_INT32(gtav_tv_height,720,"GTAV","TV scene height");
REXCVAR_DEFINE_INT32(gtav_post_aa,0,"GTAV","Post-process AA");
REXCVAR_DEFINE_INT32(gtav_lsfg_mode,0,"GTAV","LSFG generation mode");
REXCVAR_DEFINE_BOOL(gtav_mako,false,"GTAV","MAKO scaling");
namespace gtav::pause {
static bool liveSave=false;
namespace fs = std::filesystem;
namespace {
constexpr std::array<GraphicRow,20> kRows{{
 {"resolution","gtav_native_render_scale",TextKey::Portable},
 {"resolution_tv","gtav_tv_height",TextKey::Television},
 {"image_mode","gtav_native_fsr",TextKey::ImageMode},
 {"antialiasing","gtav_post_aa",TextKey::Antialiasing},
 {"dynamic_resolution","gtav_native_dynamic_resolution",TextKey::DynamicResolution},
 {"fps_limit","gtav_fps_limit",TextKey::FpsLimit},
 {"lsfg","gtav_lsfg_mode",TextKey::Generation},
 {"subtitles","",TextKey::SubtitleSize},
 {"radar","",TextKey::RadarSize},
 {"rumble","",TextKey::Rumble},
 {"pedestrians","gtav_ped_density",TextKey::Pedestrians},
 {"traffic","gtav_ambient_traffic",TextKey::Traffic},
 {"vehicle_density","gtav_vehicle_density",TextKey::VehicleDensity},
 {"population_range","gtav_ped_pop_range",TextKey::PopulationRange},
 {"draw_distance","gtav_lod_scale",TextKey::DrawDistance},
 {"distant_vehicles","gtav_distant_cars",TextKey::DistantVehicles},
 {"grass","gtav_grass",TextKey::Grass},
 {"terrain_detail","gtav_procobj",TextKey::TerrainDetail},
 {"local_shadows","gtav_light_shadows",TextKey::LocalShadows},
 {"reflections","gtav_reflection_draws",TextKey::Reflections},
 }};
constexpr std::array<std::string_view,25> kKeys={{
 "gtav_subtitle_size","gtav_radar_size","gtav_rumble_strength",
 "gtav_native_render_scale","gtav_native_fsr","gtav_native_fsr_bilinear",
 "gtav_native_fsr_sharpness","gtav_fps_limit","gtav_ped_density",
 "gtav_ambient_traffic","gtav_lod_scale","gtav_grass","gtav_light_shadows",
 "gtav_reflection_draws","gtav_native_msaa_2x","gtav_vehicle_density","gtav_ped_pop_range","gtav_vehicle_pop_range",
 "gtav_native_dynamic_resolution","gtav_procobj","gtav_distant_cars",
 "gtav_tv_height","gtav_post_aa","gtav_lsfg_mode","gtav_mako"
}};
static_assert([]{
 for(auto row:kRows)if(!row.cvar.empty()&&std::find(kKeys.begin(),kKeys.end(),row.cvar)==kKeys.end())return false;
 return true;
}());
using Values = std::map<std::string,std::string,std::less<>>;
constexpr const char* accessKeys[]={"gtav_subtitle_size","gtav_radar_size","gtav_rumble_strength"};
struct GraphicsState {
 video::Access defaults{};
 fs::path file;
 std::string profile;
 Values base, persisted, working;
};
GraphicsState gfx;
ReloadSession graphics_reload;
ReloadOps graphics_reload_ops{};
std::vector<CheatEntry> catalog;
BeginCheat dispatch = nullptr;
uint64_t next_ticket = 0;
CheatFeedback feedback{CheatState::Unavailable,0,0};
bool SafeFileName(std::string_view s) {
 return !s.empty() && s.size() <= 240 && s.ends_with(".toml") &&
  std::all_of(s.begin(),s.end(),[](unsigned char c){return c>=32 && c!=127 && c!='/' && c!='\\' && c!=':';});
}
bool ParseNumber(std::string_view s,double& val) {
 if(s.empty())return false;
 const auto r=std::from_chars(s.data(),s.data()+s.size(),val,std::chars_format::general);
 return r.ec==std::errc{} && r.ptr==s.data()+s.size() && std::isfinite(val);
}
bool Valid(std::string_view k,std::string_view v) {
 if (std::find(kKeys.begin(),kKeys.end(),k)==kKeys.end() || v.empty() || v.size()>32) return false;
 if(k=="gtav_subtitle_size"||k=="gtav_radar_size")return v=="0"||v=="1"||v=="2";
 if(k=="gtav_rumble_strength")return (v.size()==1&&v[0]>='0'&&v[0]<='9')||v=="10";
 if(k=="gtav_tv_height")return v=="504"||v=="648"||v=="720"||v=="900"||v=="1080";
 if(k=="gtav_lsfg_mode"||k=="gtav_post_aa")return v=="0"||v=="1"||v=="2";
 if(k=="gtav_native_dynamic_resolution")return v=="0"||v=="1"||v=="2";
 if(k=="gtav_vehicle_density")return v=="0.25"||v=="0.5"||v=="0.75"||v=="1";
 if(k=="gtav_ped_pop_range"||k=="gtav_vehicle_pop_range")
  return v=="0.5"||v=="0.65"||v=="0.8"||v=="1";
 if (k=="gtav_fps_limit") {
  int n{};const auto r=std::from_chars(v.data(),v.data()+v.size(),n);
  return r.ec==std::errc{} && r.ptr==v.data()+v.size() && n>=0 && n<=60;
 }
 if (k=="gtav_native_render_scale" || k=="gtav_lod_scale" || k=="gtav_ped_density" || k=="gtav_native_fsr_sharpness") {
  double n{};if (!ParseNumber(v,n)) return false;
  if(k=="gtav_native_render_scale") return n>=0.35 && n<=1.0;
  if(k=="gtav_ped_density") return n>=-1.0 && n<=1.0;
  if(k=="gtav_lod_scale") return n>=0.0 && n<=2.0;
  return n>=-1.0 && n<=2.0;
 }
 return v=="true" || v=="false";
}
std::optional<Values> ReadOverrides(const fs::path& f) {
 std::error_code ec;
 if (fs::is_symlink(f,ec) || ec || !fs::is_regular_file(f,ec) || ec) return std::nullopt;
 const auto size=fs::file_size(f,ec);if (ec || size>8192) return std::nullopt;
 std::ifstream in(f,std::ios::binary);if(!in)return std::nullopt;
 Values values; std::string line;
 while(std::getline(in,line)) {
  const auto pos=line.find(" = ");
  if(pos==std::string::npos) return std::nullopt;
  auto k=line.substr(0,pos);auto v=line.substr(pos+3);
  if(!Valid(k,v) || !values.emplace(std::move(k),std::move(v)).second) return std::nullopt;
 }
 if(!in.eof())return std::nullopt;
 return values;
}
bool WriteOverrides(const fs::path& f,const Values& v) {
 if(f.empty())return false;
 std::error_code ec;
 fs::create_directories(f.parent_path(),ec);if(ec)return false;
 fs::path tmp=f;tmp+=".tmp";
 fs::path bak=f;bak+=".bak";
 if(!fs::is_directory(fs::symlink_status(f.parent_path(),ec)) || ec)return false;
 for(const auto& path:{f,tmp,bak}){
  const auto status=fs::symlink_status(path,ec);
  if(status.type()==fs::file_type::not_found){ec.clear();continue;}
  if(ec||!fs::is_regular_file(status))return false;
 }
 if (fs::exists(bak,ec)) {
  if(ec)return false;
  const auto existing=ReadOverrides(f);
  if(!existing) {
   if(fs::exists(f,ec)||ec)return false;
   fs::rename(bak,f,ec);if(ec)return false;
  } else {fs::remove(bak,ec);if(ec)return false;}
 }
 if(fs::is_symlink(tmp,ec))return false;
 ec.clear();
 {
  std::ofstream out(tmp,std::ios::binary|std::ios::trunc);
  for(auto& [k,x]:v)out<<k<<" = "<<x<<'\n';
  out.close();if(!out)return false;
 }
 if(ReadOverrides(tmp)!=v)return false;
 const bool existed=fs::exists(f,ec);
 if(ec)return false;
 if(existed){
  if(!ReadOverrides(f))return false;
  fs::rename(f,bak,ec);
  if(ec)return false;
 }
 fs::rename(tmp,f,ec);
 if(ec || ReadOverrides(f)!=v){
  // A failed rollback leaves .bak readable on the next launch.
  std::error_code restore;
  if(!ec)fs::remove(f,restore);
  if(existed)fs::rename(bak,f,restore);
  return false;
 }
 if(existed)fs::remove(bak,ec);
 return true;
}
}  // namespace

TabAction RouteRailSelection(std::span<const Tab> native,uint32_t engine_id){
 const Tab* found=nullptr;
 for(const auto& tab:native){
  if(tab.engine_id!=engine_id)continue;
  if(found)return TabAction::Block; // Do not route ambiguous engine slots.
  found=&tab;
 }
 if(!found)return TabAction::Block;
 switch(found->role){
 case Page::Online: case Page::Graphics: return TabAction::OpenGraphics;
 case Page::Gallery: case Page::Cheats: return TabAction::OpenCheats;
 case Page::XboxStore: case Page::Achievements: return TabAction::OpenAchievements;
 case Page::Friends: case Page::Mods: return TabAction::OpenMods;
 default: return TabAction::UseNative;
 }
}
std::vector<Tab> AdaptNativeRail(std::span<const Tab> native) {
 std::vector<Tab> out;out.reserve(native.size());
 for (auto tab : native) {
  switch(tab.role) {
   case Page::Online: tab.role=Page::Graphics;break;
   case Page::Friends: tab.role=Page::Mods;break;
   case Page::Gallery: tab.role=Page::Cheats;break;
   case Page::XboxStore: tab.role=Page::Achievements;break;
   default: break;
  }
  out.push_back(tab);
 }
 return out;
}
std::span<const GraphicRow> GraphicsRows(){return kRows;}
std::span<const GraphicsChoice> GraphicsChoices(std::string_view row_id){
 using L=GraphicsChoiceLabel;
 static constexpr GraphicsChoice resolution[]={
  {"0.35","448 × 252",L::Literal},{"0.5","640 × 360",L::Literal},{"0.55","704 × 396",L::Literal},
  {"0.6","768 × 432",L::Literal},{"0.7","896 × 504",L::Literal},{"0.75","960 × 540",L::Literal},
  {"0.8","1024 × 576",L::Literal},{"0.9","1152 × 648",L::Literal},{"1","1280 × 720",L::Literal},
 };
 static constexpr GraphicsChoice image[]={
  {"native","",L::Native},{"light","",L::FsrLight},{"medium","",L::FsrMedium},{"full","",L::FsrFull},
  {"bilinear_light","",L::BilinearLight},{"bilinear_medium","",L::BilinearMedium},{"bilinear_full","",L::BilinearFull},{"mako","MAKO",L::Literal},
 };
 static constexpr GraphicsChoice fps[]={
  {"10","10 FPS",L::Literal},{"15","15 FPS",L::Literal},{"20","20 FPS",L::Literal},{"25","25 FPS",L::Literal},{"30","30 FPS",L::Literal},{"35","35 FPS",L::Literal},{"40","40 FPS",L::Literal},{"45","45 FPS",L::Literal},{"50","50 FPS",L::Literal},{"55","55 FPS",L::Literal},{"60","60 FPS",L::Literal},
 };
 static constexpr GraphicsChoice pedestrians[]={
  {"-1","",L::Original},{"0.1","10%",L::Literal},{"0.25","25%",L::Literal},{"0.4","40%",L::Literal},
  {"0.5","50%",L::Literal},{"0.75","75%",L::Literal},{"0.8","80%",L::Literal},{"1","100%",L::Literal},
 };
 static constexpr GraphicsChoice distance[]={
  {"0","",L::Original},{"0.35","35%",L::Literal},{"0.5","50%",L::Literal},
  {"0.75","75%",L::Literal},{"1","100%",L::Literal},
 };
 static constexpr GraphicsChoice toggle[]={{"false","",L::Off},{"true","",L::On}};
 static constexpr GraphicsChoice vehicles[]={
  {"0.25","25%",L::Literal},{"0.5","50%",L::Literal},{"0.75","75%",L::Literal},{"1","100%",L::Literal}};
 static constexpr GraphicsChoice population[]={
  {"0.5","50%",L::Literal},{"0.65","65%",L::Literal},{"0.8","80%",L::Literal},{"1","100%",L::Literal}};
 static constexpr GraphicsChoice dynamic[]={
  {"0","",L::DynamicOff},{"1","",L::Conservative},{"2","",L::Aggressive}};
 static constexpr GraphicsChoice terrain[]={{"false","",L::Low},{"true","",L::High}};
 static constexpr GraphicsChoice tv[]={{"504","896 × 504",L::Literal},{"648","1152 × 648",L::Literal},{"720","1280 × 720",L::Literal},{"900","1600 × 900",L::Literal},{"1080","1920 × 1080",L::Literal}};
 static constexpr GraphicsChoice aa[]={{"0","",L::Off},{"1","FXAA",L::Literal},{"2","SMAA",L::Literal},{"3","MSAA 2×",L::Literal}};
 static constexpr GraphicsChoice fg[]={{"0","",L::Off},{"1","",L::Performance},{"2","",L::Quality}};
 static constexpr GraphicsChoice sizes[]={{"0","",L::Normal},{"1","",L::Large},{"2","",L::Extra}};
 static constexpr GraphicsChoice gain[]={{"0","",L::Off},{"1","10%",L::Literal},{"2","20%",L::Literal},{"3","30%",L::Literal},{"4","40%",L::Literal},{"5","50%",L::Literal},{"6","60%",L::Literal},{"7","70%",L::Literal},{"8","80%",L::Literal},{"9","90%",L::Literal},{"10","100%",L::Literal}};
 if(row_id=="resolution_tv")return tv;
 if(row_id=="antialiasing")return aa;
 if(row_id=="lsfg")return fg;
 if(row_id=="rumble")return gain;
 if(row_id=="subtitles"||row_id=="radar")return sizes;
 if(row_id=="vehicle_density")return vehicles;
 if(row_id=="population_range")return population;
 if(row_id=="dynamic_resolution")return dynamic;
 if(row_id=="terrain_detail")return terrain;
 if(row_id=="distant_vehicles")return toggle;
 if(row_id=="resolution")return resolution;
 if(row_id=="image_mode")return image;
 if(row_id=="fps_limit")return std::span<const GraphicsChoice>(fps).first(CurrentGraphicsChoice("lsfg").value_or(0)?5:11);
 if(row_id=="pedestrians")return pedestrians;
 if(row_id=="draw_distance")return distance;
 if(row_id=="traffic"||row_id=="grass"||row_id=="local_shadows"||
    row_id=="reflections"||row_id=="antialiasing")return toggle;
 return {};
}
std::string_view GraphicsChoiceText(const GraphicsChoice& choice,uint32_t game_language){
 if(choice.label==GraphicsChoiceLabel::Literal)return choice.display;
 struct Locale { uint32_t id; std::array<std::string_view,8> labels; };
 static constexpr Locale table[]={
  {9, {"Do perfil", "Desligado", "Ligado", "Nativo", "FSR leve", "FSR médio", "FSR completo", "Personalizado"}},
  {1, {"Profile default", "Off", "On", "Native", "FSR Light", "FSR Medium", "FSR Full", "Custom"}},
  {2, {"プロファイル既定", "オフ", "オン", "ネイティブ", "FSR ライト", "FSR 中", "FSR フル", "カスタム"}},
  {3, {"Profilstandard", "Aus", "Ein", "Nativ", "FSR Leicht", "FSR Mittel", "FSR Voll", "Benutzerdefiniert"}},
  {4, {"Par défaut du profil", "Non", "Oui", "Natif", "FSR léger", "FSR moyen", "FSR complet", "Personnalisé"}},
  {5, {"Predeterminado del perfil", "Desactivado", "Activado", "Nativo", "FSR ligero", "FSR medio", "FSR completo", "Personalizado"}},
  {6, {"Predefinito del profilo", "No", "Sì", "Nativa", "FSR leggero", "FSR medio", "FSR completo", "Personalizzato"}},
  {7, {"프로필 기본값", "끄기", "켜기", "네이티브", "FSR 낮음", "FSR 중간", "FSR 전체", "사용자 지정"}},
  {8, {"設定檔預設值", "關閉", "開啟", "原生", "FSR 輕量", "FSR 中等", "FSR 完整", "自訂"}},
  {10, {"配置预设值", "关闭", "开启", "原生", "FSR 轻量", "FSR 中等", "FSR 完整", "自定义"}},
  {11, {"Domyślne dla profilu", "Wył.", "Wł.", "Natywny", "FSR lekki", "FSR średni", "FSR pełny", "Własne"}},
  {12, {"По умолчанию для профиля", "Выкл.", "Вкл.", "Нативный", "FSR лёгкий", "FSR средний", "FSR полный", "Пользовательский"}},
 };
 if(choice.label>=GraphicsChoiceLabel::Normal)
  return LocalizedText(TextKey(unsigned(TextKey::Normal)+unsigned(choice.label)-unsigned(GraphicsChoiceLabel::Normal)),game_language);
 const auto index=std::size_t(choice.label)-1;
 if(index>=8 && index<11){
  static const auto bilinear=[]{
   std::array<std::array<std::string,3>,12> result{};
   for(auto& locale:table) for(unsigned i=0;i<3;++i){
    auto& text=result[locale.id-1][i];
    text=locale.labels[4+i];
    text.replace(text.find("FSR"),3,CheatLabelAt(33,locale.id));
   }
   return result;
  }();
  return bilinear[CharacterLanguage(game_language)][index-8];
 }
 if(choice.label>=GraphicsChoiceLabel::DynamicOff && choice.label<=GraphicsChoiceLabel::High)
  return LocalizedText(TextKey(unsigned(TextKey::DynamicOff)+unsigned(choice.label)-
                               unsigned(GraphicsChoiceLabel::DynamicOff)),game_language);
 if(index>=8)return {};
 for(const auto& locale:table)if(locale.id==game_language)return locale.labels[index];
 return table[1].labels[index];
}
std::optional<std::size_t> CurrentGraphicsChoice(std::string_view id){
 const auto items=GraphicsChoices(id);
 const auto row=std::find_if(kRows.begin(),kRows.end(),[&](const auto& r){return r.id==id;});
 if(row==kRows.end())return std::nullopt;
 if(id=="subtitles")return video::edit.subtitle;
 if(id=="radar")return video::edit.radar;
 if(id=="rumble")return video::edit.rumble;
 if(id=="antialiasing"&&GraphicValue("gtav_native_msaa_2x")=="true")return 3;
 if(id=="lsfg"){
  auto x=GraphicValue("gtav_lsfg_mode");
  if(x=="1"||x=="2")return video::available(x[0]-'0')?x[0]-'0':0;
  return 0;
 }
 if(id=="image_mode"){
  const auto mode=CurrentImageMode();
  return mode?std::optional<std::size_t>(static_cast<std::size_t>(*mode)):std::nullopt;
 }
 // Compare the effective inherited values. Mixed profile radii stay custom until edited.
 auto effective=[](std::string_view key,std::string_view parent){
  auto raw=GraphicValue(key);
  double n{};
  return ParseNumber(raw,n)&&n<0 ? GraphicValue(parent) : raw;
 };
 auto raw=GraphicValue(row->cvar);
 // Cap the displayed value without destroying a higher saved non-FG preference.
 if(id=="fps_limit"&&items.size()==5){
  double limit{};
  if(ParseNumber(raw,limit)&&(limit<=0||limit>30))return 4;
 }
 if(id=="vehicle_density")raw=effective(row->cvar,"gtav_density");
 if(id=="population_range"){
  raw=effective(row->cvar,"gtav_pop_range");
  double ped{},car{};
  if(!ParseNumber(raw,ped)||!ParseNumber(effective("gtav_vehicle_pop_range","gtav_pop_range"),car)
     ||std::abs(ped-car)>0.000001)return std::nullopt;
 }
 if(id=="grass"&&GraphicValue("gtav_procobj")=="false")return 0;
 for(std::size_t i=0;i<items.size();++i){
  if(raw==items[i].value)return i;
  double actual{}, option{};
  if(ParseNumber(raw,actual)&&ParseNumber(items[i].value,option)&&std::abs(actual-option)<0.000001)
   return i;
 }
 return std::nullopt; // Custom TOML stays untouched until the player picks a value.
}
bool SelectGraphicsChoice(std::string_view id,std::size_t choice){
 const auto items=GraphicsChoices(id);
 if(choice>=items.size())return false;
 if(id=="lsfg"&&!video::available(choice)){
  if(!video::cacheMask.load())return false;
  auto old=CurrentGraphicsChoice(id).value_or(0);
  choice=old==0?(video::available(1)?1:2):0;
 }
 if(id=="rumble"||id=="subtitles"||id=="radar"){
  const auto k=accessKeys[id=="subtitles"?0:id=="radar"?1:2];
  if(Valid(k,gfx.base[k])&&!EditGraphics(k,std::to_string(choice)))return false;
  auto v=video::edit;
  (id=="rumble"?v.rumble:id=="subtitles"?v.subtitle:v.radar)=unsigned(choice);
  video::preview(v);return true;
 }
 if(id=="antialiasing"){
  const auto before=gfx.working;
  if(EditGraphics("gtav_native_msaa_2x",choice==3?"true":"false")&&
     EditGraphics("gtav_post_aa",choice==3?"0":items[choice].value))return true;
  gfx.working=before;return false;
 }
 if(id=="image_mode")return SetImageMode(static_cast<ImageMode>(choice));
 const auto row=std::find_if(kRows.begin(),kRows.end(),[&](const auto& r){return r.id==id;});
 if(row==kRows.end())return false;
 const auto value=items[choice].value;
 if(id=="population_range" || (id=="grass"&&value=="true")){
  // Low detail suppresses all procedural grass. Enabling grass must re-enable its parent.
  const auto prior=gfx.working;
  if(EditGraphics(row->cvar,value) &&
     EditGraphics(id=="population_range"?"gtav_vehicle_pop_range":"gtav_procobj",value))return true;
  gfx.working=prior;
  return false;
 }
 return EditGraphics(row->cvar,value);
}
void StartGraphicsProfile(const fs::path& profiles,std::string_view filename) {
 gfx={};
 if(filename!="@S01"&&!SafeFileName(filename))return;
 gfx.profile=(filename=="@S01"||filename=="Equilibrio.toml")?"Equilíbrio":std::string(filename.substr(0,filename.size()-5));
 gfx.file=profiles/".pause-overrides"/(filename=="@S01"?"@S01.toml":std::string(filename));
 for(auto k:kKeys)gfx.base.emplace(k,rex::cvar::GetFlagByName(k));
 // Inheritance only. Never allow overrides of these global values from the pause menu.
 for(auto k:{"gtav_density","gtav_pop_range"})gfx.base.emplace(k,rex::cvar::GetFlagByName(k));
 std::error_code err;
 if(fs::is_symlink(gfx.file.parent_path(),err)){gfx.file.clear();return;}
 auto v=ReadOverrides(gfx.file);
 if(!v) {
  auto backup=gfx.file;backup+=".bak";v=ReadOverrides(backup);
 }
 if(v) {
  bool ok=std::all_of(v->begin(),v->end(),[](auto& row){return rex::cvar::GetFlagInfo(row.first)!=nullptr;});
  if(ok)for(auto& [k,x]:*v)if(!rex::cvar::SetFlagByName(k,x)){ok=false;break;}
  if(ok)gfx.persisted=std::move(*v);
  else for(auto& [k,x]:gfx.base)if(!x.empty())rex::cvar::SetFlagByName(k,x);
 }
 gfx.working=gfx.persisted;
 // -1 keeps the existing global CFG path. Explicit TOML values and pause
 // overrides belong only to this profile and never overwrite another one.
 auto user=video::saved;
 auto select=[&](const char* k,unsigned fallback,bool base){
  if(!Valid(k,gfx.base[k])){gfx.working.erase(k);gfx.persisted.erase(k);return fallback;}
  auto text=base?gfx.base[k]:GraphicValue(k);
  unsigned n=0;
  return Valid(k,text)&&std::from_chars(text.data(),text.data()+text.size(),n).ec==std::errc{}?n:fallback;
 };
 auto values=[&](bool base){return video::Access{select(accessKeys[0],user.subtitle,base),
   select(accessKeys[1],user.radar,base),select(accessKeys[2],user.rumble,base)};};
 gfx.defaults=values(true);
 video::profileMask=0;
 for(unsigned i=0;i<3;++i)if(Valid(accessKeys[i],gfx.base[accessKeys[i]]))video::profileMask|=1u<<i;
 video::preview(video::saved=values(false));
}
std::string_view ActiveProfile(){return gfx.profile;}
std::string GraphicValue(std::string_view k){
 if(auto it=gfx.working.find(k);it!=gfx.working.end())return it->second;
 if(auto it=gfx.base.find(k);it!=gfx.base.end())return it->second;
 return {};
}
bool EditGraphics(std::string_view k,std::string_view v){
 if(gfx.file.empty() || !Valid(k,v) || !rex::cvar::GetFlagInfo(k))return false;
 const auto it=gfx.base.find(k);
 double a{},b{};
 if(it!=gfx.base.end() && (it->second==v ||
    (ParseNumber(it->second,a)&&ParseNumber(v,b)&&std::abs(a-b)<0.000001)))
   gfx.working.erase(std::string(k));
 else gfx.working.insert_or_assign(std::string(k),std::string(v));
 return true;
}
std::optional<ImageMode> CurrentImageMode(){
 if(GraphicValue("gtav_mako")=="true")return ImageMode::Mako;
 const auto enabled=GraphicValue("gtav_native_fsr");
 if(enabled=="false")return ImageMode::Native;
 if(enabled!="true")return std::nullopt;
 const auto bilinear=GraphicValue("gtav_native_fsr_bilinear");
 double sharpening{};
 if(!ParseNumber(GraphicValue("gtav_native_fsr_sharpness"),sharpening))return std::nullopt;
 if(bilinear!="true" && bilinear!="false")return std::nullopt;
 const int grade=sharpening<0?0:std::abs(sharpening-1.)<1e-5?1:std::abs(sharpening-0.35)<1e-5?2:-1;
 if(grade<0)return std::nullopt;
 return static_cast<ImageMode>((bilinear=="true"?4:1)+grade);
}
bool SetImageMode(ImageMode mode) {
 const auto n=static_cast<unsigned>(mode);
 if(n>7)return false;
 const auto prior=gfx.working;
 const auto rollback=[&](){gfx.working=prior;return false;};
 constexpr const char* stops[]={"-1","1.0","0.35"};
 if(!EditGraphics("gtav_mako",n==7?"true":"false")||!EditGraphics("gtav_native_fsr",n?"true":"false") ||
    !EditGraphics("gtav_native_fsr_bilinear",n>=4&&n<=6?"true":"false") ||
    !EditGraphics("gtav_native_fsr_sharpness",n?stops[(n-1)%3]:"-1"))return rollback();
 return true;
}
void DiscardUnsaved(){gfx.working=gfx.persisted;video::preview(video::saved);}
bool RestoreOriginalAfterHold(uint32_t held_ms){if(held_ms<700||gfx.file.empty())return false;gfx.working.clear();
 auto a=video::saved;
 if(video::profileMask&1)a.subtitle=gfx.defaults.subtitle;
 if(video::profileMask&2)a.radar=gfx.defaults.radar;
 if(video::profileMask&4)a.rumble=gfx.defaults.rumble;
 video::preview(a);return true;}
ExitDecision RequestLeaveGraphics(){return gfx.working==gfx.persisted&&video::saved==video::edit?ExitDecision::Allow:ExitDecision::AskSaveOrDiscard;}
SaveStatus SaveGraphics(){
 if(gfx.file.empty())return SaveStatus::WriteFailed;
 liveSave=gfx.working==gfx.persisted;
 const auto before=video::saved;
 if(!video::commit(video::edit))return SaveStatus::WriteFailed;
 if(!liveSave){
  if(!WriteOverrides(gfx.file,gfx.working)){
   if(!video::commit(before))REXLOG_ERROR("[video] rollback failed");
   return SaveStatus::WriteFailed;
  }
  gfx.persisted=gfx.working;
 }
 return SaveStatus::Saved;
}

GraphicsReply HandleGraphicsCommand(GraphicsCommand action,uint32_t held_ms){
 switch(action){
 case GraphicsCommand::SaveY:
  return {GraphicsFlow::Refresh,SaveGraphics()};
 case GraphicsCommand::RestoreZR:
  return {RestoreOriginalAfterHold(held_ms)?GraphicsFlow::Refresh:GraphicsFlow::Stay,std::nullopt};
 case GraphicsCommand::Leave:
  return {RequestLeaveGraphics()==ExitDecision::Allow?GraphicsFlow::AllowLeave:GraphicsFlow::ConfirmLeave,
          std::nullopt};
 case GraphicsCommand::ConfirmDiscard:
  DiscardUnsaved();
  return {GraphicsFlow::AllowLeave,std::nullopt};
 case GraphicsCommand::CancelLeave:
  return {GraphicsFlow::Stay,std::nullopt};
 }
 return {GraphicsFlow::Stay,std::nullopt};
}

bool BindGraphicsReloadOperations(const ReloadOps& ops){
 if(graphics_reload.phase()!=ReloadPhase::Idle ||
    !ops.can_restart || !ops.show_black || !ops.begin_stop || !ops.poll_stop ||
    !ops.start_saved_profile || !ops.finish_black)return false;
 graphics_reload_ops=ops;
 return true;
}
GraphicsReply HandleNativeGraphicsCommand(GraphicsCommand action,uint32_t held_ms){
 if(graphics_reload.phase()!=ReloadPhase::Idle)
  return {GraphicsFlow::Stay,std::nullopt};
 return HandleGraphicsCommand(action,held_ms);
}
void TickGraphicsReloadOnUiThread(){graphics_reload.Tick();}

void BindCheatCatalog(std::vector<CheatEntry> entries,BeginCheat begin) {
 catalog=std::move(entries);dispatch=begin;feedback={CheatState::Unavailable,0,0};
}
std::span<const CheatEntry> CheatCatalog(){return catalog;}
CheatFeedback ActivateCheat(uint32_t id) {
 if(feedback.state==CheatState::Pending)return feedback;
 if(!dispatch || std::none_of(catalog.begin(),catalog.end(),[id](const CheatEntry& c){return c.engine_id==id;}))
   return feedback={CheatState::Unavailable,id,0};
 const auto ticket=++next_ticket;
 feedback={CheatState::Pending,id,ticket};
 const auto returned=dispatch(id,ticket);
 // Preserve a synchronous callback result; otherwise keep waiting or consume the native return value.
 if(feedback.state==CheatState::Pending && returned!=CheatState::Pending) ResolveCheat(ticket,returned);
 return feedback;
}
bool ResolveCheat(uint64_t ticket,CheatState result) {
 if(feedback.ticket!=ticket||feedback.state!=CheatState::Pending||result==CheatState::Pending)return false;
 feedback.state=result;
 return true;
}
CheatFeedback CurrentCheatFeedback(){return feedback;}
#include "story_live.inl"
std::vector<Achievement> ReadAchievements(uint32_t){
 std::vector<Achievement> result;
 for(auto& r:book.Copy()){
  if(!r.a.unlocked_filetime)r.a.detail=r.locked;
  result.push_back(std::move(r.a));
 }
 return result;
}
std::string_view LocalizedText(TextKey text, uint32_t game_language) {
 using Labels = std::array<std::string_view,static_cast<size_t>(TextKey::Count)>;
 struct Locale { uint32_t id; Labels labels; };
 static constexpr Locale locales[] = {
  {9, {"Gráficos", "Mods", "Cheats", "Conquistas", "Perfil em uso", "Resolução interna", "Modo de imagem", "Limite de FPS", "Pedestres", "Tráfego", "Distância de visão", "Grama", "Sombras de luzes", "Reflexos", "Suavização de bordas", "Salvar", "Salvar e fechar", "Restaurar padrão", "Sair sem salvar?", "Cheat ativado", "Sem espaço para o veículo", "Cheat recusado", "Aguardando o jogo", "Indisponível", "Salvo. Aplica na próxima abertura.", "Não foi possível salvar.", "Salvo, mas não foi possível fechar o jogo.", "Salvar as configurações e fechar o GTA? As mudanças entram quando você abrir o jogo de novo.", "Confirmar", "Cancelar", "Segure ZR para restaurar os ajustes do perfil", "Densidade de veículos", "Distância da população", "Resolução dinâmica", "Detalhes do terreno", "Veículos distantes", "Desligada", "Conservadora", "Agressiva", "Baixo", "Alto", "Resolução portátil", "Resolução na TV", "Geração de quadros", "Tamanho das legendas", "Tamanho do radar", "Vibração HD", "Normal", "Grande", "Extra grande", "Desempenho", "Qualidade", "Arquivos LSFG ausentes", "TV", "Portátil", "Ajustes salvos"}},
  {1, {"Graphics", "Mods", "Cheats", "Achievements", "Current profile", "Internal resolution", "Image mode", "FPS limit", "Pedestrians", "Traffic", "Draw distance", "Grass", "Local light shadows", "Reflections", "Antialiasing", "Save", "Save and close", "Restore defaults", "Leave without saving?", "Cheat activated", "Not enough room for the vehicle", "Cheat rejected", "Waiting for the game", "Unavailable", "Saved. Applies next time you start the game.", "Could not save.", "Saved, but the game could not be closed.", "Save settings and close GTA? Changes apply the next time you open the game.", "Confirm", "Cancel", "Hold ZR to restore profile settings", "Vehicle density", "Population distance", "Dynamic resolution", "Terrain detail", "Distant vehicles", "Off", "Conservative", "Aggressive", "Low", "High", "Handheld resolution", "TV resolution", "Frame generation", "Subtitle size", "Radar size", "HD rumble", "Normal", "Large", "Extra large", "Performance", "Quality", "Missing LSFG files", "TV", "Handheld", "Settings saved"}},
  {2, {"グラフィック", "MOD", "チート", "実績", "使用中のプロファイル", "内部解像度", "画質モード", "FPS上限", "歩行者", "交通量", "描画距離", "草", "光源の影", "反射", "アンチエイリアス", "保存", "保存して終了", "初期値に戻す", "保存せずに終了しますか？", "チートを有効化しました", "車両を出すスペースがありません", "チートを実行できません", "ゲームの応答を待っています", "利用できません", "保存しました。次回起動時に適用されます。", "保存できませんでした。", "保存しましたが、ゲームを終了できませんでした。", "設定を保存してGTAを終了しますか？変更は次回起動時に適用されます。", "決定", "キャンセル", "ZR長押しでプロファイルの設定に戻す", "車両の密度", "歩行者と車両の出現距離", "動的解像度", "地形の詳細度", "遠くの車両", "オフ", "控えめ", "積極的", "低", "高", "携帯モード解像度", "TVモード解像度", "フレーム生成", "字幕サイズ", "レーダーサイズ", "HD振動", "標準", "大", "特大", "パフォーマンス", "画質", "LSFGファイルなし", "TV", "携帯", "設定を保存しました"}},
  {3, {"Grafik", "Mods", "Cheats", "Erfolge", "Aktives Profil", "Interne Auflösung", "Bildmodus", "FPS-Limit", "Fußgänger", "Verkehr", "Sichtweite", "Gras", "Lichtschatten", "Reflexionen", "Kantenglättung", "Speichern", "Speichern und beenden", "Standard wiederherstellen", "Ohne Speichern verlassen?", "Cheat aktiviert", "Nicht genug Platz für das Fahrzeug", "Cheat abgelehnt", "Warte auf das Spiel", "Nicht verfügbar", "Gespeichert. Gilt ab dem nächsten Start.", "Speichern fehlgeschlagen.", "Gespeichert, aber das Spiel konnte nicht beendet werden.", "Einstellungen speichern und GTA beenden? Änderungen gelten ab dem nächsten Start.", "Bestätigen", "Abbrechen", "ZR halten, um die Profileinstellungen wiederherzustellen", "Fahrzeugdichte", "Reichweite von Passanten und Fahrzeugen", "Dynamische Auflösung", "Geländedetails", "Entfernte Fahrzeuge", "Aus", "Moderat", "Aggressiv", "Niedrig", "Hoch", "Handheld-Auflösung", "TV-Auflösung", "Frame-Generierung", "Untertitelgröße", "Radargröße", "HD-Vibration", "Normal", "Groß", "Sehr groß", "Leistung", "Qualität", "LSFG-Dateien fehlen", "TV", "Handheld", "Einstellungen gespeichert"}},
  {4, {"Graphismes", "Mods", "Codes de triche", "Succès", "Profil actif", "Résolution interne", "Mode d’affichage", "Limite d’IPS", "Piétons", "Circulation", "Distance d’affichage", "Herbe", "Ombres des lumières", "Reflets", "Anticrénelage", "Enregistrer", "Enregistrer et quitter", "Rétablir les réglages", "Quitter sans enregistrer ?", "Code activé", "Pas assez de place pour le véhicule", "Code refusé", "En attente du jeu", "Indisponible", "Enregistré. S’appliquera au prochain lancement.", "Impossible d’enregistrer.", "Enregistré, mais impossible de quitter le jeu.", "Enregistrer les réglages et quitter GTA ? Les changements seront appliqués au prochain lancement.", "Confirmer", "Annuler", "Maintenir ZR pour rétablir les réglages du profil", "Densité des véhicules", "Distance des piétons et véhicules", "Résolution dynamique", "Détails du terrain", "Véhicules lointains", "Désactivée", "Modérée", "Agressive", "Faible", "Élevé", "Résolution portable", "Résolution TV", "Génération d’images", "Taille des sous-titres", "Taille du radar", "Vibrations HD", "Normale", "Grande", "Très grande", "Performances", "Qualité", "Fichiers LSFG absents", "TV", "Portable", "Réglages enregistrés"}},
  {5, {"Gráficos", "Mods", "Trucos", "Logros", "Perfil activo", "Resolución interna", "Modo de imagen", "Límite de FPS", "Peatones", "Tráfico", "Distancia de dibujado", "Hierba", "Sombras de luces", "Reflejos", "Suavizado de bordes", "Guardar", "Guardar y cerrar", "Restaurar valores", "¿Salir sin guardar?", "Truco activado", "No hay espacio para el vehículo", "Truco rechazado", "Esperando al juego", "No disponible", "Guardado. Se aplicará al iniciar el juego de nuevo.", "No se pudo guardar.", "Guardado, pero no se pudo cerrar el juego.", "¿Guardar los ajustes y cerrar GTA? Los cambios se aplicarán la próxima vez que abras el juego.", "Confirmar", "Cancelar", "Mantén ZR para restaurar los ajustes del perfil", "Densidad de vehículos", "Distancia de peatones y vehículos", "Resolución dinámica", "Detalle del terreno", "Vehículos lejanos", "Desactivada", "Conservadora", "Agresiva", "Bajo", "Alto", "Resolución portátil", "Resolución en TV", "Generación de fotogramas", "Tamaño de subtítulos", "Tamaño del radar", "Vibración HD", "Normal", "Grande", "Muy grande", "Rendimiento", "Calidad", "Faltan archivos LSFG", "TV", "Portátil", "Ajustes guardados"}},
  {6, {"Grafica", "Mod", "Trucchi", "Obiettivi", "Profilo attivo", "Risoluzione interna", "Modalità immagine", "Limite FPS", "Pedoni", "Traffico", "Distanza di visualizzazione", "Erba", "Ombre delle luci", "Riflessi", "Antialiasing", "Salva", "Salva e chiudi", "Ripristina impostazioni", "Uscire senza salvare?", "Trucco attivato", "Spazio insufficiente per il veicolo", "Trucco rifiutato", "In attesa del gioco", "Non disponibile", "Salvato. Verrà applicato al prossimo avvio.", "Impossibile salvare.", "Salvato, ma non è stato possibile chiudere il gioco.", "Salvare le impostazioni e chiudere GTA? Le modifiche verranno applicate al prossimo avvio.", "Conferma", "Annulla", "Tieni premuto ZR per ripristinare il profilo", "Densità dei veicoli", "Distanza di pedoni e veicoli", "Risoluzione dinamica", "Dettagli del terreno", "Veicoli lontani", "Disattivata", "Moderata", "Aggressiva", "Bassi", "Alti", "Risoluzione portatile", "Risoluzione TV", "Generazione fotogrammi", "Dimensioni sottotitoli", "Dimensioni radar", "Rumble HD", "Normale", "Grande", "Molto grande", "Prestazioni", "Qualità", "File LSFG mancanti", "TV", "Portatile", "Impostazioni salvate"}},
  {7, {"그래픽", "모드", "치트", "업적", "현재 프로필", "내부 해상도", "이미지 모드", "FPS 제한", "보행자", "교통량", "표시 거리", "잔디", "광원 그림자", "반사", "안티앨리어싱", "저장", "저장 후 종료", "기본값 복원", "저장하지 않고 나갈까요?", "치트를 활성화했습니다", "차량이 나타날 공간이 부족합니다", "치트가 거부되었습니다", "게임 응답 대기 중", "사용할 수 없음", "저장했습니다. 다음에 게임을 시작할 때 적용됩니다.", "저장할 수 없습니다.", "저장했지만 게임을 종료할 수 없습니다.", "설정을 저장하고 GTA를 종료할까요? 변경 사항은 다음 실행부터 적용됩니다.", "확인", "취소", "ZR을 길게 눌러 프로필 설정 복원", "차량 밀도", "보행자 및 차량 생성 거리", "동적 해상도", "지형 세부 묘사", "원거리 차량", "끄기", "보수적", "적극적", "낮음", "높음", "휴대 모드 해상도", "TV 해상도", "프레임 생성", "자막 크기", "레이더 크기", "HD 진동", "보통", "크게", "매우 크게", "성능", "품질", "LSFG 파일 없음", "TV", "휴대", "설정 저장 완료"}},
  {8, {"畫面", "模組", "作弊碼", "成就", "目前設定檔", "內部解析度", "畫面模式", "FPS 上限", "行人", "車流", "繪製距離", "草地", "光源陰影", "反射", "反鋸齒", "儲存", "儲存並關閉", "還原預設值", "不儲存就離開嗎？", "作弊碼已啟用", "沒有足夠空間生成載具", "作弊碼遭拒", "等待遊戲回應", "無法使用", "已儲存。下次啟動遊戲時套用。", "無法儲存。", "已儲存，但無法關閉遊戲。", "儲存設定並關閉 GTA？變更將在下次啟動時套用。", "確認", "取消", "按住 ZR 還原設定檔的設定", "車輛密度", "行人與車輛生成距離", "動態解析度", "地形細節", "遠處車輛", "關閉", "保守", "積極", "低", "高", "掌機解析度", "電視解析度", "畫格生成", "字幕大小", "雷達大小", "HD震動", "一般", "大", "特大", "效能", "畫質", "缺少LSFG檔案", "電視", "掌機", "設定已儲存"}},
  {10, {"画面", "模组", "作弊码", "成就", "当前配置", "内部渲染分辨率", "画面模式", "FPS 上限", "行人", "车流", "绘制距离", "草地", "光源阴影", "反射", "抗锯齿", "保存", "保存并关闭", "恢复默认值", "不保存就退出吗？", "作弊码已启用", "没有足够空间生成载具", "作弊码被拒绝", "等待游戏响应", "不可用", "已保存。下次启动游戏时应用。", "无法保存。", "已保存，但无法关闭游戏。", "保存设置并关闭 GTA？更改将在下次启动时应用。", "确认", "取消", "按住 ZR 恢复配置文件设置", "车辆密度", "行人与车辆生成距离", "动态分辨率", "地形细节", "远处车辆", "关闭", "保守", "积极", "低", "高", "掌机分辨率", "电视分辨率", "帧生成", "字幕大小", "雷达大小", "HD振动", "普通", "大", "特大", "性能", "画质", "缺少LSFG文件", "电视", "掌机", "设置已保存"}},
  {11, {"Grafika", "Mody", "Kody", "Osiągnięcia", "Aktywny profil", "Rozdzielczość wewnętrzna", "Tryb obrazu", "Limit FPS", "Piesi", "Ruch uliczny", "Zasięg rysowania", "Trawa", "Cienie świateł", "Odbicia", "Wygładzanie krawędzi", "Zapisz", "Zapisz i zamknij", "Przywróć ustawienia", "Wyjść bez zapisywania?", "Kod aktywowany", "Za mało miejsca na pojazd", "Kod odrzucony", "Oczekiwanie na grę", "Niedostępne", "Zapisano. Zmiany wejdą w życie przy następnym uruchomieniu.", "Nie udało się zapisać.", "Zapisano, ale nie udało się zamknąć gry.", "Zapisać ustawienia i zamknąć GTA? Zmiany zostaną zastosowane przy następnym uruchomieniu.", "Potwierdź", "Anuluj", "Przytrzymaj ZR, aby przywrócić ustawienia profilu", "Zagęszczenie pojazdów", "Zasięg pieszych i pojazdów", "Dynamiczna rozdzielczość", "Szczegóły terenu", "Odległe pojazdy", "Wyłączona", "Zachowawcza", "Agresywna", "Niskie", "Wysokie", "Rozdzielczość przenośna", "Rozdzielczość TV", "Generowanie klatek", "Rozmiar napisów", "Rozmiar radaru", "Wibracje HD", "Normalny", "Duży", "Bardzo duży", "Wydajność", "Jakość", "Brak plików LSFG", "TV", "Przenośny", "Zapisano ustawienia"}},
  {12, {"Графика", "Моды", "Читы", "Достижения", "Активный профиль", "Внутреннее разрешение", "Режим изображения", "Лимит FPS", "Пешеходы", "Дорожное движение", "Дальность прорисовки", "Трава", "Тени от источников света", "Отражения", "Сглаживание", "Сохранить", "Сохранить и выйти", "Восстановить настройки", "Выйти без сохранения?", "Чит активирован", "Недостаточно места для транспорта", "Чит отклонён", "Ожидание ответа игры", "Недоступно", "Сохранено. Изменения вступят в силу при следующем запуске.", "Не удалось сохранить.", "Сохранено, но не удалось закрыть игру.", "Сохранить настройки и закрыть GTA? Изменения вступят в силу при следующем запуске.", "Подтвердить", "Отмена", "Удерживайте ZR, чтобы восстановить настройки профиля", "Плотность транспорта", "Дальность появления людей и машин", "Динамическое разрешение", "Детализация местности", "Дальний транспорт", "Выкл.", "Умеренное", "Агрессивное", "Низкая", "Высокая", "Разрешение в портативе", "Разрешение на ТВ", "Генерация кадров", "Размер субтитров", "Размер радара", "HD-вибрация", "Обычный", "Большой", "Очень большой", "Производительность", "Качество", "Нет файлов LSFG", "ТВ", "Портативный", "Настройки сохранены"}},
 };
 static_assert([]{
   std::array<bool,13> seen{};
   for(auto& l:locales){
    if(!l.id || l.id>12 || seen[l.id])return false;
    seen[l.id]=true;
    for(auto v:l.labels)if(v.empty())return false;
   }
   return std::size(locales)==12;
 }());
 const auto idx=static_cast<size_t>(text);
 if(idx>=static_cast<size_t>(TextKey::Count))return {};
 for(const auto& locale:locales)if(locale.id==game_language)return locale.labels[idx];
 return locales[1].labels[idx]; // English fallback for an unknown game code.
}
std::optional<TextKey> GraphicsSaveTextKey(SaveStatus status){
 switch(status){
 case SaveStatus::Saved:return liveSave?TextKey::SavedLive:TextKey::GraphicsSaved;
 case SaveStatus::WriteFailed:return TextKey::GraphicsSaveFailed;
 case SaveStatus::CloseUnavailable:return TextKey::GraphicsCloseUnavailable;
 case SaveStatus::CloseRequested:return std::nullopt;
 }
 return std::nullopt;
}
TextKey CheatTextKey(CheatState state){
 switch(state){
 case CheatState::Activated:return TextKey::CheatActivated;
 case CheatState::NoSpace:return TextKey::CheatNoSpace;
 case CheatState::Rejected:return TextKey::CheatRejected;
 case CheatState::Pending:return TextKey::CheatPending;
 default:return TextKey::Unavailable;
 }
}
AchievementSummary SummarizeAchievements(std::span<const Achievement> rows){
 uint32_t unlocked=0;
 for(const auto& row:rows)if(row.unlocked_filetime!=0)++unlocked;
 return {unlocked,static_cast<uint32_t>(rows.size())};
}
}  // namespace gtav::pause
