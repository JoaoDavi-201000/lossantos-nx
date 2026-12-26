#pragma once
#include "nx_settings.h"
#include <atomic>
#include <array>
#include <filesystem>
#include <fstream>
#include <string_view>

namespace gtav::mods {
enum class Id : unsigned { Off, Winter, Moon, Super, Blackout, Guards, Meteors, War, Tsunami, CorruptPolice, RoadRage, ExplosiveVehicles, VehicleRain, AnimalCity, Telekinesis, Bounty, Possession };
constexpr unsigned count=unsigned(Id::Possession);
static_assert(unsigned(Id::Tsunami)==8 && unsigned(Id::CorruptPolice)==9 && count<=99, "Keep MODS1 ids stable");
// Keep the old asset/serialization space. Only these IDs can be selected.
inline constexpr std::array selectable{
 Id::Winter,Id::Moon,Id::Super,Id::Blackout,Id::Guards,Id::Meteors,Id::War,
 Id::Tsunami,Id::CorruptPolice,Id::ExplosiveVehicles,Id::VehicleRain,
 Id::Telekinesis,Id::Bounty,Id::Possession};
constexpr bool available(Id id){
 for(auto item:selectable)if(id==item)return true;
 return false;
}
enum class Result { Saved, Locked, Error };
struct Config {
 std::filesystem::path path;
 Id next=Id::Off;
 std::atomic<Id> active{Id::Off};
 static int Read(const std::filesystem::path& p){
  prefs::Values v;return prefs::decode(p,v)?int(v.mod):-1;
 }
 void Load(const std::filesystem::path& root){
  path=root/prefs::filename;
  next=Id(prefs::load(path).mod);active.store(next);
 }
 Result Toggle(Id id){
  if(path.empty()||!available(id))return Result::Error;
  if(next!=Id::Off&&id!=next)return Result::Locked;
  auto value=id==next?Id::Off:id;
  if(!prefs::change(path,[&](auto& v){v.mod=unsigned(value);}))return Result::Error;
  next=value;
  return Result::Saved;
 }
};
inline Config config;
// The physical trigger edge is captured before XInput translation. Never
// eat a menu press, and never pass a held throw through as a second shot.
struct LiftControls {
 std::atomic<bool> aim{false},holding{false},launch{false};
 bool last=false,consumed=false;
 bool input(bool play,bool zl,bool zr){
  aim.store(play&&zl);
  if(!play){last=zr;consumed=false;launch=false;return false;}
  if(!zr)consumed=false;
  if(zr&&zl&&holding.load()){consumed=true;if(!last)launch=true;}
  last=zr;
  return consumed;
 }
 void reset(){holding=false;launch=false;}
};
inline LiftControls lift;
// Only the input thread touches the edge state. The VM publishes one
// validated candidate, and consumes the ticket on a persistent script.
struct BodyButton {
 std::atomic<unsigned> offer{0},request{0},returnTicket{0};
 bool last=false,eaten=false;
 void clear(){offer=0;request=0;returnTicket=0;}
 bool input(bool play,bool a,bool aiming=false){
  if(!play){clear();last=a;eaten=false;return false;}
  if(!a)eaten=false;
  if(a&&!last){
   unsigned ticket=offer.exchange(0);
   if(ticket&&(ticket!=returnTicket.load()||aiming)){request=ticket;eaten=true;}
  }
  last=a;return eaten;
 }
};
inline BodyButton bodyButton;
inline std::atomic<bool> menuReady{false};
}
