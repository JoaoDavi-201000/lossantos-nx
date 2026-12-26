#pragma once
#include "nx_settings.h"
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <array>
namespace gtav::layout {
using Clock=std::chrono::steady_clock;
inline uint64_t Now(){return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count();}
struct Policy {
 std::atomic<bool> inverted=false,paused=true;
 std::atomic<uint64_t> validUntil=0;
 void Pause(bool value){
  paused.store(value);
  if(value)validUntil.store(0);
 }
 void Observe(uint64_t now,bool playable){
  validUntil.store(playable&&!paused.load()?now+250:0);
 }
 bool Gameplay(uint64_t now)const{
  return inverted.load()&&!paused.load()&&now<validUntil.load();
 }
};
constexpr uint32_t SwapGlyph(uint32_t id,bool swap){
 // TU27 control prompt identifiers are 256 + the Scaleform export index.
 return swap && id>=286 && id<=289 ? (id^1u) : id;
}
inline Policy policy;
inline std::filesystem::path file;
inline bool Save(bool inverted){
 if(!prefs::change(file,[&](auto& v){v.swap=inverted;}))return false;
 policy.inverted.store(inverted);policy.validUntil=0;
 return true;
}
inline void Load(const std::filesystem::path& root,bool fallback){
 policy.Pause(true);file=root/prefs::filename;
 policy.inverted=prefs::load(file,fallback).swap!=0;
}
inline std::string Label(unsigned lang,bool inverted){
 static constexpr std::array<std::array<std::string_view,3>,12> names{{
  {"Swap A/B and X/Y", "Normal", "Swapped"},
  {"ボタン配置を入れ替える", "標準", "入れ替え"},
  {"Tastenbelegung tauschen", "Normal", "Vertauscht"},
  {"Inverser les commandes", "Normales", "Inversées"},
  {"Invertir controles", "Normal", "Invertido"},
  {"Inverti comandi", "Normali", "Invertiti"},
  {"버튼 배치 바꾸기", "기본", "반전"},
  {"互換按鈕配置", "正常", "互換"},
  {"Inverter controles", "Normal", "Invertido"},
  {"互换按键布局", "正常", "互换"},
  {"Zamień przyciski", "Normalne", "Zamienione"},
  {"Поменять кнопки местами", "Обычно", "Инверсия"},
 }};
 auto& row=names[lang>=1 && lang<=12 ? lang-1 : 0];
 return std::string(row[0])+": "+std::string(row[inverted?2:1]);
}
}
