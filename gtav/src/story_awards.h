#pragma once
#include "pause_menu_models.h"
#include <array>
#include <algorithm>
#include <atomic>
#include <deque>
#include <mutex>
#include <memory>
namespace gtav::pause {
inline constexpr std::array<std::array<std::string_view,8>,12> storyUI{{
 {"Story Mode", "All", "Unlocked", "Locked", "Filter", "No achievements here", "Achievement unlocked", "unlocked"},
 {"ストーリーモード", "すべて", "解除済み", "未解除", "絞り込み", "該当する実績はありません", "実績を解除しました", "解除済み"},
 {"Story-Modus", "Alle", "Freigeschaltet", "Gesperrt", "Filtern", "Keine Erfolge gefunden", "Erfolg freigeschaltet", "freigeschaltet"},
 {"Mode Histoire", "Tous", "Débloqués", "Verrouillés", "Filtrer", "Aucun succès", "Succès débloqué", "débloqués"},
 {"Modo Historia", "Todos", "Desbloqueados", "Bloqueados", "Filtrar", "No hay logros", "Logro desbloqueado", "desbloqueados"},
 {"Modalità Storia", "Tutti", "Sbloccati", "Bloccati", "Filtra", "Nessun obiettivo", "Obiettivo sbloccato", "sbloccati"},
 {"스토리 모드", "전체", "달성", "미달성", "필터", "도전 과제 없음", "도전 과제 달성", "달성"},
 {"故事模式", "全部", "已解鎖", "未解鎖", "篩選", "沒有符合的成就", "成就已解鎖", "已解鎖"},
 {"Modo História", "Todas", "Desbloqueadas", "Bloqueadas", "Filtrar", "Nenhuma conquista neste filtro", "Conquista desbloqueada", "desbloqueadas"},
 {"故事模式", "全部", "已解锁", "未解锁", "筛选", "没有符合的成就", "成就已解锁", "已解锁"},
 {"Tryb fabularny", "Wszystkie", "Odblokowane", "Zablokowane", "Filtruj", "Brak osiągnięć", "Odblokowano osiągnięcie", "odblokowane"},
 {"Сюжетный режим", "Все", "Открытые", "Закрытые", "Фильтр", "Нет достижений", "Достижение открыто", "открыто"},
}};
inline auto& StoryText(unsigned l){return storyUI[l>=1&&l<=12?l-1:0];}
// Match the invariant English XDBF title, never the active language or ordinal.
inline std::string StoryKey(std::string_view title){
 std::string key;
 for(unsigned char c:title){
  if(c>='A'&&c<='Z')c+=32;
  if((c>='a'&&c<='z')||(c>='0'&&c<='9'))key+=c;
 }
 return key;
}
inline constexpr std::string_view campaignKeys[]={
 "welcometolossantos","afriendshipresurrected","afairdayspay","themomentoftruth","toliveordieinlossantos",
 "diamondhard","subversive","blitzed","smalltownbigjob","thegovernmentgimps","thebigone",
 "solidgoldbaby","careercriminal","sanandreassightseer","multidisciplined","frombeyondthestars",
 "amysterysolved","wastemanagement","redmist","showoff","kifflom","threemanarmy",
 "outofyourdepth","alotofcheddar","tradingpurealpha","pimpmysidearm","wantedaliveoralive",
 "lossantoscustoms","closeshave","altruistacolyte","allsfareinloveandwar","tpindustriesarmsrace"
};
static_assert(std::size(campaignKeys)==32);
inline bool CampaignName(std::string_view name){
 auto key=StoryKey(name);
 return std::find(std::begin(campaignKeys),std::end(campaignKeys),key)!=std::end(campaignKeys);
}
using Art=std::array<uint32_t,48*48>;
struct StoryItem{
 Achievement a;
 std::string locked;
 std::shared_ptr<const Art> icon;
};
struct StoryBook{
 std::mutex lock;
 std::vector<StoryItem> items;
 std::deque<uint32_t> notices;
 std::atomic<bool> pending=false;
 std::atomic<unsigned> version=0;
 void Load(std::vector<StoryItem> rows){
  std::lock_guard guard(lock);
  items=std::move(rows);notices.clear();pending=false;++version;
 }
 bool Earn(uint32_t id,uint64_t time){
  std::lock_guard guard(lock);
  for(auto& r:items)if(r.a.id==id){
   if(!r.a.unlocked_filetime && time){
    r.a.unlocked_filetime=time;notices.push_back(id);pending=true;++version;
   }
   return true;
  }
  return false;
 }
 std::vector<StoryItem> Copy(){std::lock_guard guard(lock);return items;}
 uint32_t Pop(){
  std::lock_guard guard(lock);
  if(notices.empty())return 0;
  auto id=notices.front();notices.pop_front();pending=!notices.empty();return id;
 }
};
inline StoryBook book;
struct StoryFrame{
 std::vector<StoryItem> rows;
 unsigned all=0,got=0,total=0,selected=0,first=0,filter=0,lang=1;
};
struct StoryPanel{
 unsigned filter=0,row=0,first=0,rev=~0u;
 std::vector<StoryItem> list;
 int dir=0;
 uint64_t repeat=0;
 void Reset(){filter=row=first=0;dir=0;}
 StoryFrame Make(unsigned lang,bool cycle,int edge,int hold,uint64_t ms){
  auto v=book.version.load();
  if(rev!=v){list=book.Copy();rev=v;}
  if(cycle){filter=(filter+1)%3;row=first=0;dir=0;hold=edge=0;}
  StoryFrame out;out.lang=lang;out.filter=filter;out.all=list.size();
  auto match=[&](const auto& r){return !filter||((filter==1)==bool(r.a.unlocked_filetime));};
  for(auto& r:list){out.got+=!!r.a.unlocked_filetime;out.total+=match(r);}
  if(!out.total){row=first=0;dir=0;return out;}
  row=std::min(row,out.total-1);
  if(hold!=dir||edge){dir=hold;repeat=ms+370;}
  else if(hold&&ms>=repeat){edge=hold;repeat=ms+105;}
  row=unsigned(std::clamp(int(row)+edge,0,int(out.total)-1));
  first=std::min(first,out.total>5?out.total-5:0u);
  if(row<first)first=row;
  if(row>=first+5)first=row-4;
  out.selected=row;out.first=first;
  unsigned n=0;
  for(auto& r:list)if(match(r)&&n++>=first){
   out.rows.push_back(r);if(out.rows.size()==5)break;
  }
  return out;
 }
};
}
