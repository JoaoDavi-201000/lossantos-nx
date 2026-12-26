#include "mod_panel.h"
#include "graphics11.h"
#pragma once
#include "pause_character_picker.h"
#include "story_awards.h"
#include "pause_cheat_labels.h"
#include <algorithm>
#include <atomic>
#include <mutex>
namespace gtav::pause {
struct Cursor {
 unsigned row=0, first=0;
 void move(int delta,unsigned size,unsigned visible){
   row=(row+size+delta)%size;
   if(row<first)first=row;
   if(row>=first+visible)first=row+1-visible;
 }
};
struct Entry {std::string label,value;bool arrows=false,locked=false;};
struct View {
 bool focused=false;
 mods::Panel modsPanel;
 StoryFrame story;
 Page page=Page::Other;
 std::string title,notice,back,confirm,save,reset;
 std::vector<Entry> rows;
 unsigned selected=0,first=0,total=0;
};
inline std::atomic<bool> visible=false,invisible=false;
inline std::mutex viewLock;
inline View screen;
inline void Publish(View v){
 std::lock_guard lock(viewLock);
 screen=std::move(v);
 visible.store(screen.page!=Page::Other);
}
inline View Snapshot(){std::lock_guard lock(viewLock);return screen;}
constexpr unsigned kVisible=11, kGraphicsVisible=10;
// Display order is independent of the script IDs. Keep all older commands stable.
inline constexpr unsigned kMoneyRow=2, kCheatRows=kHeroRow+2;
inline constexpr std::array<int,5> cashValues{100,1000,10000,100000,1000000};
inline constexpr int cashBase=int(kHeroRow+1+kNpcModels.size());
inline bool blockedRow(unsigned row){return row<2&&mods::config.active.load()==mods::Id::Possession;}
constexpr bool characterAction(int id){return id>=int(kHeroRow)&&id<cashBase;}
constexpr bool cashAction(int id){return id>=cashBase&&id<cashBase+int(cashValues.size());}
constexpr unsigned command(unsigned row){return row==1?kHeroRow:row>=3?row-2:0;}
inline std::string moneyText(unsigned i,uint32_t lang){
 auto digits=std::to_string(cashValues[i]);
 char sep=(lang==3||lang==5||lang==6||lang==9)?'.':(lang==4||lang==11||lang==12)?' ':',';
 for(int j=int(digits.size())-3;j>0;j-=3)digits.insert(j,1,sep);
 return "$ "+digits;
}
struct Selection {
 unsigned cash=0;
 Cursor graphics,cheats;
 CharacterPicker picker;
 void Step(bool cheat,int vertical,int horizontal,bool accept){
  if(cheat){
   if(vertical)cheats.move(vertical,kCheatRows,kVisible);
   else if(cheats.row==kMoneyRow && horizontal){
    cash=(cash+(horizontal<0?4:1))%cashValues.size();
   }else if(!cheats.row&&!blockedRow(cheats.row)){
    if(horizontal<0)picker.MoveLeft();
    if(horizontal>0)picker.MoveRight();
   }
  }else{
   if(vertical)graphics.move(vertical,GraphicsRows().size(),kGraphicsVisible);
   else if(horizontal || accept){
    auto id=GraphicsRows()[graphics.row].id;
    auto n=GraphicsChoices(id).size();
    auto i=CurrentGraphicsChoice(id);
    if(id=="fps_limit"&&i&&horizontal&&
       ((horizontal<0&&!*i)||(horizontal>0&&*i+1==n)))return;
    if(n)SelectGraphicsChoice(id,i?(*i+(horizontal<0?n-1:1))%n:(horizontal<0?n-1:0));
   }
  }
 }
 View Make(bool cheat,uint32_t l)const{
  View v;
  v.page=cheat?Page::Cheats:Page::Graphics;
  v.back=CheatLabelAt(32,l);
  v.confirm=LocalizedText(TextKey::Confirm,l);
  if(cheat){
   v.selected=cheats.row;v.first=cheats.first;v.total=kCheatRows;
   for(unsigned i=v.first;i<std::min(v.total,v.first+kVisible);++i){
    if(blockedRow(i)){
     const auto& words=mods::words[l>=1&&l<=12?l-1:0];
     v.rows.push_back({i==0?std::string(picker.Row(l).label):std::string(CheatLabelAt(kCodeCount,l)),std::string(words[3]),false,true});
    }else if(i==0){
     auto r=picker.Row(l);
     v.rows.push_back({std::string(r.label),std::string(r.value),true});
    }else if(i==kMoneyRow){
     v.rows.push_back({std::string(CheatLabelAt(38,l)),moneyText(cash,l),true});
    }else{
     unsigned id=command(i);
     unsigned label=id==kInvisibleRow?(invisible?37:36):id==kHeroRow?kCodeCount:id-1;
     v.rows.push_back({std::string(CheatLabelAt(label,l)),{},false});
    }
   }
  }else{
   v.title=std::string(LocalizedText(TextKey::CurrentProfile,l))+": "+std::string(ActiveProfile());
   if(v.title.ends_with(".toml"))v.title.resize(v.title.size()-5);
   v.title+=" | ";v.title+=LocalizedText(video::dock?TextKey::TvMode:TextKey::HandMode,l);
   v.selected=graphics.row;v.first=graphics.first;v.total=GraphicsRows().size();
   v.save=LocalizedText(TextKey::Save,l);
   v.reset=CheatLabelAt(35,l);

   for(unsigned n=v.first;n<std::min(v.total,v.first+kGraphicsVisible);++n){
    const auto& r=GraphicsRows()[n];

    auto a=GraphicsChoices(r.id);
    auto i=CurrentGraphicsChoice(r.id);
    auto c=i && *i<a.size()?a[*i]:GraphicsChoice{"","",GraphicsChoiceLabel::Custom};
    bool locked=r.id=="lsfg"&&!video::cacheMask.load();
    if(locked)c={"","",GraphicsChoiceLabel::Missing};
    v.rows.push_back({std::string(LocalizedText(r.label,l)),std::string(GraphicsChoiceText(c,l)),!locked});
   }
  }
  return v;
 }
};
struct Request {
 unsigned row;
 std::string_view model;
 unsigned cash=0;
};
// The pad produces requests in pause, the game consumes one per ready script poll.
class PendingCheats {
 std::array<int,64> ids{};
 mutable std::mutex lock;
 unsigned start=0;
 std::atomic<unsigned> count=0;
public:
 unsigned size()const{return count.load();}
 bool push(int n){
  std::lock_guard guard(lock);
  if(count==ids.size())return false;
  ids[(start+count)%ids.size()]=n;++count;return true;
 }
 int load()const{
  if(!count)return -1;
  std::lock_guard guard(lock);return count?ids[start]:-1;
 }
 int pop(int expected){
  std::lock_guard guard(lock);
  if(!count||ids[start]!=expected)return -1;
  start=(start+1)%ids.size();--count;return expected;
 }
};
inline PendingCheats request;
inline bool Submit(Request r){
 if(r.row>=kCheatRows||blockedRow(r.row))return false;
 if(r.row==kMoneyRow)return r.cash<cashValues.size()&&request.push(cashBase+int(r.cash));
 int id=int(command(r.row));
 if(!id){
  auto it=std::find_if(kNpcModels.begin(),kNpcModels.end(),[&](auto& m){return m.asset_id==r.model;});
  if(it==kNpcModels.end())return false;
  id=int(kHeroRow+1+(it-kNpcModels.begin()));
 }
 return request.push(id);
}
}
