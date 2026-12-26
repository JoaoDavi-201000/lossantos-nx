// TU27 only. Execute from PLAYER_PED_ID's script hook, never from the UI.
// VM scratch at [400,512) shares the Call frame. Consume output immediately.
#include "mod_water.h"
#include "winter_shade.h"
#include "mod_natives.inl"
#include <array>
#include <cmath>
namespace gtav::cheats::effects {
using mods::Id;
using U=uint32_t;
struct Vm {
 PPCContext& ctx;
 uint8_t* base;
 U operator()(script::Handler fn,std::initializer_list<U> args={})const{
  return Call(ctx,base,fn,args);
 }
 // TU27 sub_83524808 returns aligned temporaries at call+32 and call+48.
 // The ordinary scalar Call uses call+32 for argv. Keep both arrays separate.
 float extent(U model,float* bottom=nullptr)const{
  auto saved=ctx;
  U sp=(ctx.r1.u32-512)&~15u,call=sp+192,args=call+112;
  std::memset(base+call,0,192);
  Store32(base,call,call+128);Store32(base,call+4,3);Store32(base,call+8,args);
  Store32(base,args,model);Store32(base,args+4,call+144);Store32(base,args+8,call+160);
  ctx.r1.u32=sp;ctx.r3.u64=call;
  GET_MODEL_DIMENSIONS(ctx,base);
  ctx=saved;
  if(Load32(base,call+12)!=2)return 0;
  float width=0;
  for(int i=0;i<3;++i){
    float d=std::bit_cast<float>(Load32(base,call+48+i*4))-std::bit_cast<float>(Load32(base,call+32+i*4));
    if(!std::isfinite(d)||d<0)return 0;
    width=std::max(width,d);
  }
  if(bottom)*bottom=std::bit_cast<float>(Load32(base,call+40));
  return width;
 }
 // TU27 GET_SHAPE_TEST_RESULT takes two padded vector outputs.
 // Keep argv out of the vector temporary area used by sub_83524808.
 U result(U handle,bool& hit,float& z,U* entity=nullptr,std::array<float,3>* point=nullptr,float* normalZ=nullptr)const{
  auto saved=ctx;
  const U sp=(ctx.r1.u32-512)&~15u,c=sp+192,args=c+112;
  std::memset(base+c,0,224);
  Store32(base,c,c+144);Store32(base,c+4,5);Store32(base,c+8,args);
  const U a[]={handle,c+148,c+160,c+176,c+192};
  for(unsigned i=0;i<5;i++)Store32(base,args+4*i,a[i]);
  ctx.r1.u32=sp;ctx.r3.u64=c;
  SWEEP_RESULT(ctx,base);
  ctx=saved;
  const U state=read(c+144);
  hit=state==2&&read(c+148)&&read(c+12)==2;
  if(entity)*entity=hit?read(c+192):0;
  if(point)for(int i=0;i<3;i++)(*point)[i]=std::bit_cast<float>(read(c+32+i*4));
  if(normalZ)*normalZ=std::bit_cast<float>(read(c+56));
  z=std::bit_cast<float>(read(c+40));
  return state;
 }
 // GET_SAFE_COORD_FOR_PED (82CE4BA0 -> 82CD7DE0) writes one aligned
 // vector into the call frame. Ordinary scalar argv overlaps that vector.
 bool safePed(const std::array<float,3>& nearPoint,std::array<float,3>& q)const{
  for(float x:nearPoint)if(!std::isfinite(x))return false;
  auto saved=ctx;
  U sp=(ctx.r1.u32-512)&~15u,c=sp+192,args=c+112;
  std::memset(base+c,0,192);
  Store32(base,c,c+144);Store32(base,c+4,6);Store32(base,c+8,args);
  const U a[]={F(nearPoint[0]),F(nearPoint[1]),F(nearPoint[2]),1,c+160,0};
  for(unsigned i=0;i<6;++i)Store32(base,args+4*i,a[i]);
  ctx.r1.u32=sp;ctx.r3.u64=c;
  GET_SAFE_COORD_FOR_PED(ctx,base);
  ctx=saved;
  if(!(read(c+144)&255)||read(c+12)!=1)return false;
  for(unsigned i=0;i<3;++i){
   q[i]=std::bit_cast<float>(read(c+32+4*i));
   if(!std::isfinite(q[i]))return false;
  }
  return true;
 }
 U slot(U value=0)const{
  U p=((ctx.r1.u32-512)&~15u)+400;
  std::memset(base+p,0,112);
  Store32(base,p,value);
  return p;
 }
 U text(std::string_view v)const{return Text(ctx,base,480,v);}
 U read(U p)const{return Load32(base,p);}
 bool exists(U h)const{return h&&((*this)(kDoesEntityExist,{h})&255);}
 std::array<float,3> pos(U h)const{
  U a[3]={};
  Call(ctx,base,kGetEntityCoords,{h,1},a);
  return std::bit_cast<std::array<float,3>>(a);
 }
};
inline bool incapacitated(Vm v,U h){
 return (v(kIsPedRagdoll,{h})&255)||(v(PED_FALLING,{h})&255)||
        (v(PED_RECOVERING,{h})&255)||(v(PED_STUNNED,{h,0})&255);
}
struct GuardState {U marker=0;};
struct Actor {U ped=0,model=0,group=0,weapon=0,order=0;GuardState guard{};};
struct Rock {
 U obj=0,model=0,born=0,fx=0,last=0;
 float x=0,y=0,top=0,z=0,radius=1,floor=0;
 U ray=0,query=0;
 bool grounded=false;
 U sector=0,identity=0;
 float sx=0,sy=0,tx=0,ty=0,turns=1,tilt=1,flight=4;
 float trailX=0,trailY=0;
 bool fallback=false,wall=false;
};
struct Ember { U fx=0,at=0; };
struct Debris { Rock rock{};U fire=~0u; };
struct Driver {U ped=0,model=0,car=0,at=0;};
// Mission, cutscene, player loss and real interiors are hard stops.
// A soft blocker can delay cold start but must not revoke active water.
struct WorldPolicy {
 U lostAt=0;bool lost=false;
 bool eligible(U hard,U soft,bool active,U now){
   if(hard){lost=false;return false;}
   if(!active){lost=false;return !soft;}
   if(!(soft&1)){lost=false;return true;}
   if(!lost){lostAt=now;lost=true;}
   return now-lostAt<1500;
 }
};
struct StableWorld {
 U ped=0,player=0,since=0,last=0;
 Id id=Id::Off;
 bool ready=false;
 bool allow(Id next,U h,U pl,U now,bool eligible){
  if(!eligible||!h||next==Id::Off){*this={};return false;}
  if(next!=id||ped!=h||player!=pl||int32_t(now-last)<0||(!ready&&now-last>750)){
   *this={h,pl,now,now,next,false};return false;
  }
  last=now;
  if(now-since>=2200)ready=true;
  return ready;
 }
};
struct Session {
 U player=0,hero=0,seed=0xC517AB23,stamp=0,aim=0,since=0,model=0,requested=0,spawn=0;
 bool wasJump=false,boosted=false;
 U lastBoost=0;
 void moon(Vm v,U now){
   const bool jump=(v(JUMPING,{hero})&255)!=0;
   if(!jump){wasJump=boosted=false;return;}
   if(!wasJump){wasJump=true;boosted=first;}
   if(boosted||(lastBoost&&now-lastBoost<650)||!(v(ON_FOOT,{hero})&255)||
      (v(SWIMMING,{hero})&255)||(v(kIsPedInAnyVehicle,{hero,0})&255)||
      (v(kIsPedRagdoll,{hero})&255)||(v(kIsPedInParachuteFreeFall,{hero})&255))return;
   U raw[3]{};
   Call(v.ctx,v.base,VELOCITY,{hero},raw);
   auto vel=std::bit_cast<std::array<float,3>>(raw);
   for(float x:vel)if(!std::isfinite(x)||std::abs(x)>60.f)return;
   if(vel[2]<.6f||vel[2]>9.f)return;
   // TU27 returns world-space velocity. Never reset sideways momentum.
   v(SET_ENTITY_VELOCITY,{hero,raw[0],raw[1],F(vel[2]+std::min(.85f,vel[2]*.12f))});
   boosted=true;lastBoost=now;
 }
 U fxRequest=0;
 bool ptfxRequested=false;
 unsigned rockLogs=0,choice=0;
 static bool show(Vm v,U h){
  v(kSetEntityVisible,{h,1,0});
  v(RESET_ENTITY_ALPHA,{h});
  return (v(IS_ENTITY_VISIBLE,{h})&255)&&v(GET_ENTITY_ALPHA,{h})>0;
 }
 static U flame(Vm v,U h,float z=0){
  if(!(v(HAS_PTFX_ASSET_LOADED)&255))return 0;
  U fx=v(START_PARTICLE_FX_LOOPED_ON_ENTITY,{v.text("ent_amb_fire_small"),h,0,0,F(z),0,0,0,F(3.f),0,0,0});
  // A newly allocated effect need not be visible until the next render tick.
  if(!fx)fx=v(START_PARTICLE_FX_LOOPED_ON_ENTITY,{v.text("fire_wrecked_car"),h,0,0,F(z),0,0,0,F(1.4f),0,0,0});
  return fx;
 }
 U hour=0,minute=0,second=0,started=0;
 bool first=true,god=false;
 std::array<Actor,12> actors{};
 std::array<U,3> factions{};
 static constexpr U sectors=8,perSector=4,maxGround=200,hotLimit=16;
 std::array<Rock,sectors*perSector> rocks{};
 U nextSector=3,burst=0,review=0,trailCursor=0;
 static float sectorAngle(U sector,U sample){
  return ((float(sector)+float(sample%1000)/1000.f)/float(sectors)-.5f)*3.14159265f;
 }
 U pickSector()const{
  std::array<U,sectors> occupancy{};
  for(auto& r:rocks)if(r.obj)++occupancy[r.sector];
  U best=sectors;
  for(U k=0;k<sectors;++k){
   U idx=(nextSector+k)%sectors;
   if(occupancy[idx]<perSector&&(best==sectors||occupancy[idx]<occupancy[best]))best=idx;
  }
  return best;
 }
 std::array<Ember,32> trail{};
 std::array<Debris,maxGround> debris{};
 std::array<Driver,16> drivers{};
 unsigned events=0;
 U wait=0,contact=0,lastFire=0;bool heroFire=false;
 U rng(){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
 bool civilian(Vm v,U h){
  if(h==hero||!v.exists(h)||!(v(IS_ENTITY_A_PED,{h})&255))return false;
  U type=v(GET_PED_TYPE,{h});
  return (type==4||type==5)&&!(v(IS_PED_A_PLAYER,{h})&255)&&
   !(v(IS_ENTITY_A_MISSION_ENTITY,{h})&255)&&!(v(kIsPedInjured,{h})&255)&&
   !(v(IS_PED_IN_GROUP,{h})&255)&&!(v(kIsPedInAnyVehicle,{h,0})&255);
 }
 bool owns(Vm v,const Actor& a){
  return v.exists(a.ped)&&(v(IS_ENTITY_A_PED,{a.ped})&255)&&
   v(GET_ENTITY_MODEL,{a.ped})==a.model&&!(v(IS_ENTITY_A_MISSION_ENTITY,{a.ped})&255)&&
   !(v(IS_PED_A_PLAYER,{a.ped})&255);
 }
 static U intelligenceOf(Vm v,U ped){
  // Same validated ped handle resolver as TU27 sub_82D09888. Read only.
  // The two attributes are in the first combat word at intelligence + 532*4.
  auto scratch=v.ctx;
  const U p=U(__fast_sub_8352A738(scratch,v.base,ped,scratch.r1.u64));
  if(p<0x10000u||p>0xfffff000u||(p&3))return 0;
  U ai=v.read(p+3020);
  return ai>=0x10000u&&ai<=0xfffff000u&&!(ai&3)?ai:0;
 }
 static bool mapped(Vm v,U id){
  return id&&id!=~0u&&(v(kDoesBlipExist,{id})&255);
 }
 static void radar(Vm v,Actor& a,float scale=.72f){
  auto& b=a.guard.marker;
  if(mapped(v,b)&&v(GET_BLIP_INFO_ID_ENTITY_INDEX,{b})==a.ped)return;
  b=0;
  // Never modify an existing mission, story or other script's marker.
  if(mapped(v,v(GET_BLIP_FROM_ENTITY,{a.ped})))return;
  U own=v(ADD_BLIP_FOR_ENTITY,{a.ped});
  if(!mapped(v,own))return;
  b=own;
  v(SET_BLIP_SPRITE,{b,1});
  v(SET_BLIP_AS_FRIENDLY,{b,1});
  v(SET_BLIP_COLOUR,{b,3});
  v(SET_BLIP_SCALE,{b,F(scale)});
  v(SET_BLIP_FLASHES,{b,0});
  v(SHOW_HEIGHT_ON_BLIP,{b,0});
  v(SET_BLIP_AS_SHORT_RANGE,{b,0});
  v(SET_BLIP_DISPLAY,{b,2});
 }
 static void unmark(Vm v,Actor& a){
  U b=a.guard.marker;
  if(mapped(v,b)&&v(GET_BLIP_INFO_ID_ENTITY_INDEX,{b})==a.ped)
   v(REMOVE_BLIP,{v.slot(b)});
  a.guard.marker=0;
 }
 void release(Vm v,Actor& a){
  if(owns(v,a)){
   v(SET_PED_RELATIONSHIP_GROUP_HASH,{a.ped,a.group});
   if(a.weapon)v(REMOVE_WEAPON_FROM_PED,{a.ped,a.weapon});
  }
  a={};
 }
 void arm(Vm v,Actor& a,U w){
  if(v(HAS_PED_GOT_WEAPON,{a.ped,w,0})&255)return;
  a.weapon=w;
  v(GIVE_WEAPON_TO_PED,{a.ped,w,120,0,1});
 }
 U nearby(Vm v,std::array<U,16>& list){
  U p=v.slot(list.size());
  U n=std::min<U>(list.size(),v(GET_PED_NEARBY_PEDS,{hero,p,~0u}));
  for(U i=0;i<n;i++)list[i]=v.read(p+4+i*4);
  return n;
 }
 bool groups(Vm v){
  constexpr const char* names[]={"LSP_FREE_A","LSP_FREE_B","LSP_FREE_C"};
  if(factions.back())return true;
  for(unsigned i=0;i<3;i++){
   if(factions[i])continue;
   U p=v.slot();
   v(ADD_RELATIONSHIP_GROUP,{v.text(names[i]),p});
   factions[i]=v.read(p);
   if(!factions[i])return false;
  }
  for(auto a:factions){
   for(auto b:factions)if(a!=b)v(SET_RELATIONSHIP_BETWEEN_GROUPS,{5,a,b});
   v(SET_RELATIONSHIP_BETWEEN_GROUPS,{5,a,Joaat("COP")});
   v(SET_RELATIONSHIP_BETWEEN_GROUPS,{5,Joaat("COP"),a});
  }
  return true;
 }
 void crowd(Vm v,bool war){
  if(war){
   if(!groups(v))return;
   auto p=v.pos(hero);
   for(auto& a:actors)if(a.ped){
    if(!owns(v,a)){a={};continue;}
    auto q=v.pos(a.ped);
    float x=p[0]-q[0],y=p[1]-q[1];
    if(x*x+y*y>14400||(v(kIsPedInjured,{a.ped})&255))release(v,a);
   }
  }
  std::array<U,16> list{};
  U n=nearby(v,list);
  U changed=0;
  for(U i=0;i<n&&changed<3;i++){
   auto h=list[i];
   if(!h||std::any_of(actors.begin(),actors.end(),[&](auto& a){return a.ped==h;})||!civilian(v,h))continue;
   if(!war){
    if(v(IS_PED_FLEEING,{h})&255)continue;
    v(TASK_SMART_FLEE_PED,{h,hero,F(90.f),7000,0,0});
   }else{
    auto a=std::find_if(actors.begin(),actors.end(),[](auto& e){return !e.ped;});
    if(a==actors.end())break;
    *a={h,v(GET_ENTITY_MODEL,{h}),v(GET_PED_RELATIONSHIP_GROUP_HASH,{h})};
    v(SET_PED_RELATIONSHIP_GROUP_HASH,{h,factions[(a-actors.begin())%3]});
    constexpr U weapons[]={Joaat("weapon_pistol"),Joaat("weapon_microsmg"),Joaat("weapon_pumpshotgun"),Joaat("weapon_assaultrifle"),Joaat("weapon_smg"),Joaat("weapon_combatpistol"),Joaat("weapon_rpg")};
    arm(v,*a,weapons[rng()%std::size(weapons)]);
    v(TASK_COMBAT_HATED_TARGETS_AROUND_PED,{h,F(95.f),0});
   }
   ++changed;
  }
 }
 // Keep exit orders separate from flight. Issuing both on the same frame
 // replaces the exit animation before a passenger has left the vehicle.
 struct Escape { U ped=0,model=0,car=0,at=0; };
 std::array<Escape,16> exits{};
 bool civilianOccupant(Vm v,U h,bool assigned=false){
  if(!h||h==hero||!v.exists(h)||!(v(IS_ENTITY_A_PED,{h})&255))return false;
  U type=v(GET_PED_TYPE,{h});
  return (type==4||type==5)&&!(v(IS_PED_A_PLAYER,{h})&255)&&
   !(v(IS_ENTITY_A_MISSION_ENTITY,{h})&255)&&!(v(kIsPedInjured,{h})&255)&&
   !(v(IS_PED_IN_GROUP,{h})&255)&&(assigned||!(v(IS_PED_IN_COMBAT,{h,0})&255));
 }
 bool exitCar(Vm v,U ped,U car,U now){
  if(std::any_of(exits.begin(),exits.end(),[&](auto& e){return e.ped==ped;}))return true;
  for(auto& e:exits)if(!e.ped){
   e={ped,v(GET_ENTITY_MODEL,{ped}),car,now};
   v(TASK_LEAVE_VEHICLE,{ped,car,0});
   return true;
  }
  return false;
 }
 void finishExits(Vm v,U own,U now){
  for(auto& e:exits)if(e.ped){
   if(now-e.at>7500||own==e.car||!civilianOccupant(v,e.ped)||
      v(GET_ENTITY_MODEL,{e.ped})!=e.model){e={};continue;}
   if(v(kIsPedInAnyVehicle,{e.ped,0})&255){
    if(v(kGetVehiclePedIsIn,{e.ped,0})!=e.car)e={};
    continue;
   }
   if(!(v(ON_FOOT,{e.ped})&255))continue;
   if(!(v(IS_PED_FLEEING,{e.ped})&255))
    v(TASK_SMART_FLEE_PED,{e.ped,hero,F(95.f),8000,0,0});
   e={};
  }
 }
 bool sameDriver(Vm v,const Driver& d){
  return d.car&&v.exists(d.car)&&(v(IS_ENTITY_A_VEHICLE,{d.car})&255)&&
   !(v(IS_ENTITY_A_MISSION_ENTITY,{d.car})&255)&&
   v(kGetPedInVehicleSeat,{d.car,~0u,0})==d.ped&&civilianOccupant(v,d.ped,true)&&
   v(GET_ENTITY_MODEL,{d.ped})==d.model;
 }
 template<std::size_t N> U vehicles(Vm v,std::array<U,N>& cars){
  static_assert((N+1)*sizeof(U)<=112);
  U ptr=v.slot(cars.size());
  U n=std::min<U>(cars.size(),v(GET_PED_NEARBY_VEHICLES,{hero,ptr}));
  for(U i=0;i<n;++i)cars[i]=v.read(ptr+4+i*4);
  return n;
 }
 bool ambientCar(Vm v,U car,U own){
  if(!car||car==own||!v.exists(car)||!(v(IS_ENTITY_A_VEHICLE,{car})&255)||
     (v(IS_ENTITY_A_MISSION_ENTITY,{car})&255))return false;
  U cls=v(GET_VEHICLE_CLASS,{car});
  return cls<=13||cls==17||cls==20; // no boats, aircraft, emergency, military or trains
 }
 unsigned trafficStart=0;
 void traffic(Vm v,U now,bool cleanup){
  const U own=v(kGetVehiclePedIsIn,{hero,0});
  if(!cleanup)finishExits(v,own,now);
  for(auto& d:drivers)if(d.ped){
   bool valid=own!=d.car&&sameDriver(v,d);
   if(valid&&!cleanup&&now-d.at>=1500&&now-d.at<7500&&!(v(IS_PED_FLEEING,{d.ped})&255)){
    // A stopped driver may dismount safely. Moving drivers get a vehicle escape order.
    if((v(IS_VEHICLE_STOPPED,{d.car})&255)&&exitCar(v,d.ped,d.car,now)){d={};continue;}
    if(now-d.at<2250)v(TASK_VEHICLE_MISSION_PED_TARGET,{d.ped,d.car,hero,8,F(32.f),1074528293u&~63u,F(5.f),0,1});
   }
   if(cleanup||!valid||now-d.at>=7500){
    if(valid)v(TASK_VEHICLE_DRIVE_WANDER,{d.ped,d.car,F(13.f),786603});
    d={};
   }
  }
  if(cleanup)return;
  std::array<U,12> cars{};
  U n=vehicles(v,cars);
  unsigned changed=0;
  for(U i=0;i<n&&changed<6;i++){
   U car=cars[(trafficStart+i)%n];
   if(!ambientCar(v,car,own))continue;
   U h=v(kGetPedInVehicleSeat,{car,~0u,0});
   if(h&&!civilianOccupant(v,h))continue;
   bool moving=!(v(IS_VEHICLE_STOPPED,{car})&255);
   bool driving=std::any_of(drivers.begin(),drivers.end(),[&](auto& d){return car==d.car;});
   bool exiting=std::any_of(exits.begin(),exits.end(),[&](auto& e){return e.ped&&e.ped==h;});
   if(h&&!driving&&!exiting&&!(v(IS_PED_FLEEING,{h})&255)){
    if(!moving)exiting=exitCar(v,h,car,now);
    if(!exiting){
     for(auto& d:drivers)if(!d.ped){
      d={h,v(GET_ENTITY_MODEL,{h}),car,now};
      // Issue a true escape task. A wander task can keep obeying traffic lights.
      v(CLEAR_PED_TASKS,{h});
      v(TASK_SMART_FLEE_PED,{h,hero,F(180.f),7500,0,0});
      driving=true;break;
     }
    }
    if(exiting||driving)++changed;
   }
   // Occupants ride out with a fleeing driver. Never ask a rider to jump
   // from a moving car or to leave as the driver is accelerating away.
   if(moving||driving||(!exiting&&h))continue;
   U seats=v(GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS,{car});
   if(seats>16)continue;
   for(U seat=0;seat<seats;++seat){
    U rider=v(kGetPedInVehicleSeat,{car,seat,0});
    if(civilianOccupant(v,rider)&&!(v(IS_PED_FLEEING,{rider})&255))
     exitCar(v,rider,car,now);
   }
  }
  trafficStart=n?(trafficStart+3)%n:0;
 }
 // Corrupt Police. Give individual orders, never change city-wide
 // relationship tables, police dispatch switches or a real wanted level.
 struct Officer {U ped=0,model=0,target=0,order=0;bool recruited=false;};
 std::array<Officer,16> officers{};
 U wantedAt=0,patrolAt=0,patrolModel=0,requestAt=0;
 unsigned victimIndex=0;
 static bool due(U now,U deadline){return int32_t(now-deadline)>=0;}
 static float distance2(const std::array<float,3>& a,const std::array<float,3>& b){
  float x=a[0]-b[0],y=a[1]-b[1],z=a[2]-b[2];
  return x*x+y*y+z*z;
 }
 bool isCop(Vm v,U h,bool recruited){
  return h&&h!=hero&&v.exists(h)&&(v(IS_ENTITY_A_PED,{h})&255)&&
   v(GET_PED_TYPE,{h})==6&&!(v(IS_PED_A_PLAYER,{h})&255)&&
   (recruited||!(v(IS_ENTITY_A_MISSION_ENTITY,{h})&255))&&
   !(v(IS_PED_IN_GROUP,{h})&255)&&!(v(kIsPedInjured,{h})&255);
 }
 void endAttack(Vm v,Officer& a){
  if(a.target&&v.exists(a.target)&&(v(IS_ENTITY_A_PED,{a.target})&255)&&
     (v(IS_PED_IN_COMBAT,{a.ped,a.target})&255)&&!(v(IS_PED_IN_COMBAT,{a.ped,hero})&255))
   v(CLEAR_PED_TASKS,{a.ped});
  a.target=0;
 }
 void dismiss(Vm v,Officer& a){
  if(v.exists(a.ped)&&(v(IS_ENTITY_A_PED,{a.ped})&255)&&
     v(GET_ENTITY_MODEL,{a.ped})==a.model&&!(v(IS_PED_A_PLAYER,{a.ped})&255)){
   if(isCop(v,a.ped,a.recruited))endAttack(v,a);
   if(a.recruited)v(SET_ENTITY_AS_NO_LONGER_NEEDED,{v.slot(a.ped)});
  }
  a={};
 }
 void cancelRequest(Vm v){
  if(patrolModel)v(kSetModelAsNoLongerNeeded,{patrolModel});
  patrolModel=0;
 }
 void reinforce(Vm v,U now,const std::array<float,3>& p,Officer& slot){
  if(!patrolModel){
   if(!due(now,patrolAt))return;
   patrolAt=now+9000;
   U m=rng()%2?Joaat("s_m_y_cop_01"):Joaat("s_f_y_cop_01");
   if(!(v(kIsModelInCdimage,{m})&255))return;
   v(kRequestModel,{m});
   patrolModel=m;requestAt=now;return;
  }
  if(now-requestAt>6000){cancelRequest(v);return;}
  if(!(v(kHasModelLoaded,{patrolModel})&255))return;
  float angle=float(rng()%6283)*.001f;
  std::array<float,3> q{};
  if(!v.safePed({p[0]+38.f*std::cos(angle),p[1]+38.f*std::sin(angle),p[2]},q))return;
  float d=distance2(p,q);
  if(!(d>=22*22&&d<=60*60)||std::abs(p[2]-q[2])>8.f||
     (v(IS_SPHERE_VISIBLE,{F(q[0]),F(q[1]),F(q[2]),F(2.f)})&255))return;
  U h=v(kCreatePed,{6,patrolModel,F(q[0]),F(q[1]),F(q[2]),0,0,0});
  U m=patrolModel;
  cancelRequest(v);
  if(!v.exists(h))return;
  if(!isCop(v,h,true)||v(GET_ENTITY_MODEL,{h})!=m){
   v(SET_ENTITY_AS_NO_LONGER_NEEDED,{v.slot(h)});return;
  }
  slot={h,m,0,now,true};
  v(TASK_WANDER_STANDARD,{h,F(10.f),10});
 }
 void police(Vm v,U now){
  if(first){wantedAt=now+45000+rng()%75001;patrolAt=now;}
  U stars=v(kGetPlayerWantedLevel,{player});
  if(due(now,wantedAt)){
   wantedAt=now+45000+rng()%75001;
   if(!stars&&v(GET_MAX_WANTED_LEVEL)>=2){
    v(SET_PLAYER_WANTED_LEVEL,{player,2,0});
    v(SET_PLAYER_WANTED_LEVEL_NOW,{player,0});
    stars=v(kGetPlayerWantedLevel,{player});
   }
  }
  auto p=v.pos(hero);
  for(auto& a:officers)if(a.ped){
   if(!isCop(v,a.ped,a.recruited)||v(GET_ENTITY_MODEL,{a.ped})!=a.model||
      !(distance2(v.pos(a.ped),p)<120.f*120.f))dismiss(v,a);
  }
  std::array<U,16> list{},victims{};
  U n=nearby(v,list),count=0;
  auto enlist=[&](U h){
   if(!isCop(v,h,false))return;
   for(auto& a:officers)if(a.ped==h)return;
   for(auto& a:officers)if(!a.ped){
    a={h,v(GET_ENTITY_MODEL,{h})};break;
   }
  };
  for(U i=0;i<n;i++){
   U h=list[i];
   if(civilian(v,h))victims[count++]=h;
   else enlist(h);
  }
  // The pedestrian query can omit the officers inside a patrol car.
  std::array<U,12> cars{};
  U nc=vehicles(v,cars),own=v(kGetVehiclePedIsIn,{hero,0});
  for(U i=0;i<nc;i++){
   U car=cars[i];
   if(car==own||!v.exists(car)||!(v(IS_ENTITY_A_VEHICLE,{car})&255)||
      (v(IS_ENTITY_A_MISSION_ENTITY,{car})&255)||v(GET_VEHICLE_CLASS,{car})!=18)continue;
   enlist(v(kGetPedInVehicleSeat,{car,~0u,0}));
   U seats=std::min(3u,v(GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS,{car}));
   for(U j=0;j<seats;++j)enlist(v(kGetPedInVehicleSeat,{car,j,0}));
  }
  Officer* free=nullptr;
  unsigned present=0,added=0;
  for(auto& a:officers){
   if(!a.ped){free=&a;continue;}
   ++present;
   added+=a.recruited;
   if(v(IS_PED_IN_COMBAT,{a.ped,hero})&255){a.target=0;continue;}
   if(a.target){
    if(!civilian(v,a.target))endAttack(v,a);
    else if((v(IS_PED_IN_COMBAT,{a.ped,a.target})&255)||now-a.order<4500)continue;
   }
   if(!count||(v(IS_PED_IN_COMBAT,{a.ped,0})&255))continue;
   U h=victims[victimIndex++%count];
   a.target=h;a.order=now;
   v(TASK_COMBAT_PED,{a.ped,h,0,16});
  }
  if(count&&free&&present<3&&added<2&&!stars)reinforce(v,now,p,*free);
  else cancelRequest(v);
 }
 bool rockOk(Vm v,const Rock& r){
  return v.exists(r.obj)&&(!r.identity||resolved(v,r.obj)==r.identity)&&v(GET_ENTITY_MODEL,{r.obj})==r.model;
 }
 void drop(Vm v,Rock& r){
  if(r.fx)v(STOP_PARTICLE_FX_LOOPED,{r.fx,0});
  if(rockOk(v,r)){
   v(STOP_ENTITY_FIRE,{r.obj});
   auto out=v.slot(r.obj);
   v(DELETE_OBJECT,{out});
   if(v.read(out))v(SET_ENTITY_AS_NO_LONGER_NEEDED,{out});
  }
  r={};
 }
 void cool(Vm v,Debris& d){
  if(d.fire!=~0u){v(REMOVE_SCRIPT_FIRE,{d.fire});d.fire=~0u;}
  if(d.rock.fx){v(STOP_PARTICLE_FX_LOOPED,{d.rock.fx,0});d.rock.fx=0;}
 }
 static float range2(const Rock& r,const std::array<float,3>& p){
  float x=r.x-p[0],y=r.y-p[1],z=r.z-p[2];return x*x+y*y+z*z;
 }
 void erase(Vm v,Debris& d){
  if(d.fire!=~0u)v(REMOVE_SCRIPT_FIRE,{d.fire});
  drop(v,d.rock);d={};
 }
 void impact(Vm v,Rock& r,U now){
  // The guest transform may still contain the previous simulation tick.
  std::array<float,3> p{r.x,r.y,r.z};
  v(kSetEntityCollision,{r.obj,1,1});
  if(events++<12)REXLOG_INFO("[mods5] impact obj={} age={} z={} fx={}",r.obj,now-r.born,r.z,r.fx);
  if(r.wall){
   v(ADD_EXPLOSION,{F(p[0]),F(p[1]),F(p[2]),0,F(1.f),1,0,F(.35f)});
   drop(v,r);return;
  }
  auto d=std::find_if(debris.begin(),debris.end(),[](auto& e){return !e.rock.obj;});
  if(d==debris.end()){
   const auto origin=v.pos(hero);
   d=std::max_element(debris.begin(),debris.end(),[&](auto& a,auto& b){
    float x=range2(a.rock,origin),y=range2(b.rock,origin);
    return x==y ? now-a.rock.born<now-b.rock.born : x<y;
   });
   erase(v,*d);
  }
  v(kSetEntityInvincible,{r.obj,1});
  v(SET_ENTITY_VELOCITY,{r.obj,0,0,0});
  v(SET_ENTITY_HAS_GRAVITY,{r.obj,0});
  v(SET_ENTITY_DYNAMIC,{r.obj,0});
  v(ADD_EXPLOSION,{F(p[0]),F(p[1]),F(p[2]),0,F(1.f),1,0,F(.35f)});
  // Keep the physical rock after the blast. Recover a deleted prop once.
  if(!rockOk(v,r)){
   if(r.fx)v(STOP_PARTICLE_FX_LOOPED,{r.fx,0});
   r.fx=0;
   r.obj=v(CREATE_OBJECT_NO_OFFSET,{r.model,F(p[0]),F(p[1]),F(p[2]),0,1,0});
   r.identity=r.obj?resolved(v,r.obj):0;
   if(!rockOk(v,r)){r={};return;}
  }
  v(kSetEntityInvincible,{r.obj,1});
  v(SET_ENTITY_DYNAMIC,{r.obj,0});
  v(SET_ENTITY_HAS_GRAVITY,{r.obj,0});
  v(kSetEntityCoordsNoOffset,{r.obj,F(p[0]),F(p[1]),F(p[2]),0,0,0});
  v(ROTATE_ROCK,{r.obj,0,0,0,2,0});
  v(kFreezeEntityPosition,{r.obj,1});
  show(v,r.obj);
  U hot=0;Debris* far=nullptr;
  const auto here=v.pos(hero);
  for(auto& item:debris)if(item.rock.obj&&(item.rock.fx||item.fire!=~0u)){
   ++hot;
   if(!far||range2(item.rock,here)>range2(far->rock,here))far=&item;
  }
  if(hot>=hotLimit&&far)cool(v,*far);
  if(!r.fx||!(v(DOES_PARTICLE_FX_LOOPED_EXIST,{r.fx})&255))r.fx=flame(v,r.obj);
  d->rock=r;d->rock.born=now;
  d->fire=v(START_SCRIPT_FIRE,{F(p[0]),F(p[1]),F(r.floor+.1f),1,0});
  r={};
 }
 void traces(Vm v,U now,bool clear){
  for(auto& e:trail)if(e.fx){
   U age=now-e.at;
   if(clear||age>=800){v(STOP_PARTICLE_FX_LOOPED,{e.fx,0});e={};}
   else v(SET_PARTICLE_FX_LOOPED_ALPHA,{e.fx,F(1.f-age/800.f)});
  }
 }
 void cleanup(Vm v,U now){
  traces(v,now,true);
  for(auto& r:rocks)if(r.obj)drop(v,r);
  for(auto& d:debris)if(d.rock.obj)erase(v,d);
  if(heroFire&&v.exists(hero))v(STOP_ENTITY_FIRE,{hero});
  heroFire=false;
  if(ptfxRequested){v(REMOVE_PTFX_ASSET);ptfxRequested=false;}
  if(model)v(kSetModelAsNoLongerNeeded,{model});
  model=0;
 }
 static void probe(Vm v,Rock& r,U now){
  // Sweep the entire fixed diagonal once. TU27 returns a padded contact
  // vector and normal. A pending probe must never be treated as a miss.
  r.query=now;
  r.ray=v(SWEEP,{F(r.sx),F(r.sy),F(r.top),F(r.tx),F(r.ty),F(r.floor),
                 F(.32f),17,r.obj,7});
 }
 void descend(Vm v,Rock& r,U now){
  if(!r.grounded){
   if(now-r.born>1100){drop(v,r);return;}
   if(!r.ray){if(now-r.query>=180)probe(v,r,now);return;}
   bool hit=false;float z=0,nz=0;std::array<float,3> p{};
   U state=v.result(r.ray,hit,z,nullptr,&p,&nz);
   if(state==1)return;
   r.ray=0;
   if(state!=2)return;
   if(hit){
    const float span=r.top-r.floor;
    const float t=(r.top-z)/span;
    if(!finite3(p)||!std::isfinite(nz)||!(t>=0&&t<=1.02f)||
       std::hypot(p[0]-std::lerp(r.sx,r.tx,t),p[1]-std::lerp(r.sy,r.ty,t))>2.f){
     drop(v,r);return;
    }
    r.floor=z;r.tx=p[0];r.ty=p[1];r.wall=nz<.35f;
   }else if(!r.fallback){drop(v,r);return;}
   r.grounded=true;
   // Flight time scales with the actual contact distance (a roof may be higher).
   r.flight=std::clamp(4.f*std::sqrt(std::max(0.f,(r.top-r.floor)/100.f)),.35f,5.5f);
  }
  const float u=std::min(1.f,float(now-r.born)*.001f/r.flight);
  const float t=u*(.38f+.62f*u);
  r.x=std::lerp(r.sx,r.tx,t);r.y=std::lerp(r.sy,r.ty,t);
  r.z=std::lerp(r.top,r.floor+(r.wall?0.f:r.radius),t);
  const float spin=360.f*r.turns*u;
  // Integer turns on each axis leave the model upright at impact.
  v(ROTATE_ROCK,{r.obj,F(spin),F(spin*r.tilt),F(360.f*u),2,0});
  v(kSetEntityCoordsNoOffset,{r.obj,F(r.x),F(r.y),F(r.z),0,0,0});
  if(u>=1.f)impact(v,r,now);
 }
 void shower(Vm v,U now){
  if(v(GET_INTERIOR_FROM_PRIMARY_VIEW))return;
  if(!ptfxRequested||(now-fxRequest>=1000&&!(v(HAS_PTFX_ASSET_LOADED)&255))){v(REQUEST_PTFX_ASSET);ptfxRequested=true;fxRequest=now;}
  const bool fxReady=v(HAS_PTFX_ASSET_LOADED)&255;
  traces(v,now,false);
  if(heroFire&&now-lastFire>2800){v(STOP_ENTITY_FIRE,{hero});heroFire=false;}
  if(now-contact>=200){
   contact=now;
   auto p=v.pos(hero);
   // Check one lane per pass plus any stone in contact range.
   U lane=review++%8;
   for(U i=0;i<debris.size();i++){
    auto& d=debris[i];if(!d.rock.obj)continue;
    const float dist=range2(d.rock,p);
    if(i%8!=lane&&dist>=4.f)continue;
    if(dist>180.f*180.f||!rockOk(v,d.rock)){erase(v,d);continue;}
    if((d.rock.fx||d.fire!=~0u)&&now-d.rock.born>=14000)cool(v,d);
    if(dist<4.f&&!heroFire&&now-lastFire>=4000&&d.rock.fx&&
       (v(DOES_PARTICLE_FX_LOOPED_EXIST,{d.rock.fx})&255)){
      v(START_ENTITY_FIRE,{hero});heroFire=true;lastFire=now;
    }
   }
  }
  Rock* free=nullptr;U trailsLeft=3;
  const U startAt=trailCursor++%rocks.size();
  for(U k=0;k<rocks.size();k++){
   auto& r=rocks[(k+startAt)%rocks.size()];
   if(r.obj){
    if(!rockOk(v,r)||now-r.born>10000){
     if(events++<12)REXLOG_INFO("[mods5] cleanup obj={} age={} z={} surface={}",r.obj,now-r.born,r.z,r.grounded);
     drop(v,r);
    }else{
     descend(v,r,now);
     if(r.obj&&r.grounded&&fxReady&&now-r.last>=120){
      if(r.fx&&now-r.born>350&&!(v(DOES_PARTICLE_FX_LOOPED_EXIST,{r.fx})&255))r.fx=0;
      if(!r.fx)r.fx=flame(v,r.obj);
      r.last=now;
      auto e=std::find_if(trail.begin(),trail.end(),[](auto& t){return !t.fx;});
      if(trailsLeft&&e!=trail.end()){
        --trailsLeft;
       e->at=now;
       e->fx=v(START_PARTICLE_FX_LOOPED_AT_COORD,{v.text("ent_amb_fire_small"),F(r.x+r.trailX),F(r.y+r.trailY),F(r.z+.6f),0,0,0,F(2.2f),0,0,0,0});
       if(!e->fx)e->fx=v(START_PARTICLE_FX_LOOPED_AT_COORD,{v.text("fire_wrecked_car"),F(r.x+r.trailX),F(r.y+r.trailY),F(r.z+.6f),0,0,0,F(.9f),0,0,0,0});
      }
     }
    }
   }
   if(!r.obj)free=&r;
  }
  if(model&&now-requested>5000){v(kSetModelAsNoLongerNeeded,{model});model=0;}
  if(!free||now-spawn<wait)return;
  if(!model){
   constexpr U models[]={Joaat("prop_rock_4_big2"),Joaat("prop_rock_4_big")};
   const U start=choice++%std::size(models);
   U m=0;
   for(unsigned i=0;i<std::size(models);i++){
    U candidate=models[(start+i)%std::size(models)];
    if(v(kIsModelInCdimage,{candidate})&255){m=candidate;break;}
   }
   if(!m){spawn=now;wait=1000;return;}
   model=m;requested=now;
   v(kRequestModel,{m});
   return;
  }
  if(!(v(kHasModelLoaded,{model})&255))return;
  auto target=v.pos(hero);
  float yaw=vectorOf(v,GET_GAMEPLAY_CAM_ROT,{2})[2]*.01745329252f;
  if(!std::isfinite(yaw)||!finite3(target))return;
  U sector=pickSector();
  if(sector==sectors)return;
  yaw+=sectorAngle(sector,rng());
  float dx=-std::sin(yaw),dy=std::cos(yaw);
  if(v(kIsPedInAnyVehicle,{hero,0})&255){
   const auto speed=vectorOf(v,VELOCITY,{hero});
   if(finite3(speed)){
    float lead=std::min(1.2f,32.f/std::max(1.f,std::hypot(speed[0],speed[1])));
    target[0]+=lead*speed[0];target[1]+=lead*speed[1];
   }
  }
  const float ahead=(rng()%3)?8.f+float(rng()%11):20.f+float(rng()%26);
  const float tx=target[0]+dx*ahead,ty=target[1]+dy*ahead;
  const float high=80.f+float(rng()%41);
  U q=v.slot();
  bool ground=v(GROUND_Z,{F(tx),F(ty),F(target[2]+130.f),q,0})&255;
  float floor=std::bit_cast<float>(v.read(q));
  ground=ground&&std::isfinite(floor)&&std::abs(floor-target[2])<100.f;
  const float z=(ground?floor:target[2])+high;
  const float offset=high*(.50f+.01f*float(rng()%31))*((rng()&1)?1.f:-1.f);
  const float x=tx+dy*offset,y=ty-dx*offset;
  float bottom=0;float extent=v.extent(model,&bottom);
  U h=extent>=1.3f&&extent<=24.f?v(CREATE_OBJECT_NO_OFFSET,{model,F(x),F(y),F(z),0,1,0}):0;
  spawn=now;wait=200;
  if(v.exists(h)){
   *free={h,model,now,0};
   free->sector=sector;free->identity=resolved(v,h);nextSector=(sector+3)%sectors;
   wait=(++burst%3)?130:650+rng()%301;
   free->sx=free->x=x;free->sy=free->y=y;free->z=free->top=z;
   free->tx=tx;free->ty=ty;free->fallback=ground;
   free->floor=ground?floor:target[2]-65.f;
   free->turns=1.f+float(rng()%2);free->tilt=rng()%2?1.f:-1.f;
   free->trailX=.6f*(x-tx)/(z-free->floor);free->trailY=.6f*(y-ty)/(z-free->floor);
   v(ROCK_LOD,{h,230});
   free->radius=std::isfinite(bottom)&&std::abs(bottom)<=extent?-bottom:0.f;
   v(SET_ENTITY_DYNAMIC,{h,0});
   v(SET_ENTITY_HAS_GRAVITY,{h,0});
   v(kSetEntityCollision,{h,0,1});
   v(kSetEntityInvincible,{h,1});
   if(!show(v,h)||!rockOk(v,*free))drop(v,*free);
   else{
    probe(v,*free,now);
    free->fx=flame(v,h);
    if(!free->fx)v(START_ENTITY_FIRE,{h});
   }
  }
  if(rockLogs++<8)REXLOG_INFO("[mods5] meteor model={:08X} size={} object={} altitude={} fx={}",model,extent,free->obj,high,free->fx);
  v(kSetModelAsNoLongerNeeded,{model});model=0;
 }
 // TU27 82D04BD0 stores aggression at ped->intelligence + 2012.
 // Preserve the original value, including for drivers who leave their car.
 static U resolved(Vm v,U h){
  auto c=v.ctx;
  U p=U(__fast_sub_8352A738(c,v.base,h,c.r1.u64));
  return p>=0x10000&&p<=0xfffff000&&!(p&3)?p:0;
 }
 struct Rager {
  Driver driver{};
  U brain=0,original=0,target=0,choice=0;
  bool vehicle=false;
  U seen=0;
  std::array<float,3> origin{};
 };
 std::array<Rager,32> angry{};
 U turn=0;
 void calm(Vm v,Rager& a,U own){
  const auto& d=a.driver;
  if(v.exists(d.ped)&&(v(IS_ENTITY_A_PED,{d.ped})&255)&&
     v(GET_ENTITY_MODEL,{d.ped})==d.model&&intelligenceOf(v,d.ped)==a.brain&&
     !(v(IS_PED_A_PLAYER,{d.ped})&255)){
   if(v.read(a.brain+2012)==F(1.f))v(SET_DRIVER_AGGRESSIVENESS,{d.ped,a.original});
   if(own!=d.car&&sameDriver(v,d))
    v(TASK_VEHICLE_DRIVE_WANDER,{d.ped,d.car,F(13.f),786603});
  }
  a={};
 }
 void rage(Vm v,U now,bool cleanup){
  U own=v(kGetVehiclePedIsIn,{hero,0});
  std::array<U,24> cars{};
  U n=cleanup?0:vehicles(v,cars);
  auto end=cars.begin()+n;
  for(auto& a:angry)if(a.driver.ped){
   auto& d=a.driver;
   if(std::find(cars.begin(),end,d.car)!=end)a.seen=now;
   if(cleanup||d.car==own||now-a.seen>=1500||
      !sameDriver(v,d)||intelligenceOf(v,d.ped)!=a.brain)calm(v,a,own);
  }
  if(!n)return;
  std::array<U,16> people{};
  U np=nearby(v,people),walkers=0;
  for(U i=0;i<np;++i)if(civilian(v,people[i]))people[walkers++]=people[i];
  for(U i=0;i<n;++i){
   U car=cars[i];
   if(!ambientCar(v,car,own))continue;
   U ped=v(kGetPedInVehicleSeat,{car,~0u,0});
   if(!civilianOccupant(v,ped))continue;
   auto a=std::find_if(angry.begin(),angry.end(),[&](auto& r){return r.driver.ped==ped;});
   if(a!=angry.end())continue;
   a=std::find_if(angry.begin(),angry.end(),[](auto& r){return !r.driver.ped;});
   if(a==angry.end())break;
   U ai=intelligenceOf(v,ped);
   if(!ai)continue;
   U old=v.read(ai+2012);
   float ag=std::bit_cast<float>(old);
   if(!(ag>=0&&ag<=1))continue;
   *a={{ped,v(GET_ENTITY_MODEL,{ped}),car,now},ai,old,0,turn++%3};
   a->seen=now;
   v(CLEAR_PED_TASKS,{ped});
   v(SET_DRIVER_AGGRESSIVENESS,{ped,F(1.f)});
  }
  // Rotate between the player, bystanders and other traffic. Avoid using
  // the horn or shots as a trigger. Do not restart a manoeuvre every tick.
  for(auto& a:angry)if(a.driver.ped){
   auto& d=a.driver;
   const bool stalled=a.target&&now-d.at>=1500&&distance2(v.pos(d.car),a.origin)<2.25f;
   if(a.target&&!stalled&&now-d.at<4800&&v.exists(a.target)&&
      (a.target==hero||a.target==own||
       (a.vehicle?std::any_of(angry.begin(),angry.end(),[&](auto& b){return b.driver.car==a.target;}):
        civilian(v,a.target))))continue;
   if(stalled){
    v(CLEAR_PED_TASKS,{d.ped});
    v(SET_DRIVER_AGGRESSIVENESS,{d.ped,F(1.f)});
   }
   a.origin=v.pos(d.car);
   U which=a.choice;
   a.choice=(which+1)%3;
   U target=own?own:hero;
   bool carTarget=own!=0;
   if(which==1&&walkers){target=people[rng()%walkers];carTarget=false;}
   else if(which){
    U start=rng()%angry.size();
    for(unsigned j=0;j<angry.size();j++){
     U other=angry[(start+j)%angry.size()].driver.car;
     if(other&&other!=d.car){target=other;carTarget=true;break;}
    }
   }
   // RAM, aggressive speed, no traffic-light or pedestrian stopping flags.
   constexpr U style=1074528293u & ~63u;
   v(carTarget?TASK_VEHICLE_MISSION:TASK_VEHICLE_MISSION_PED_TARGET,
     {d.ped,d.car,target,2,F(36.f),style,F(.1f),F(0.f),1});
   d.at=now;a.target=target;a.vehicle=carTarget;
  }
 }
 // 82C9C1D8 sets the recording byte at vehicle+419. Read it before
 // enabling contacts so a system already recording them keeps doing so.
 struct Fuse {
  U car=0,entity=0,model=0;
  bool recording=false,spent=false;
 };
 std::array<Fuse,56> fuses{};
 bool currentCar(Vm v,const Fuse& f){
  return f.car&&v.exists(f.car)&&(v(IS_ENTITY_A_VEHICLE,{f.car})&255)&&
    resolved(v,f.car)==f.entity&&v(GET_ENTITY_MODEL,{f.car})==f.model;
 }
 void disarm(Vm v,Fuse& f,bool same){
  if(same&&!f.recording&&v.base[f.entity+419])v(SET_ENTITY_RECORDS_COLLISIONS,{f.car,0});
  f={};
 }
 bool hit(Vm v,U car){
  if(!(v(HAS_ENTITY_COLLIDED_WITH_ANYTHING,{car})&255))return false;
  U raw[3]{};
  Call(v.ctx,v.base,GET_COLLISION_NORMAL,{car},raw);
  auto normal=std::bit_cast<std::array<float,3>>(raw);
  for(float x:normal)if(!std::isfinite(x))return false;
  float side=normal[0]*normal[0]+normal[1]*normal[1];
  float vertical=normal[2]*normal[2];
  // A near-vertical normal with the wheels planted is road support.
  // A side scrape needs neither body damage nor a minimum speed.
  if(side+vertical<.0001f)return false;
  if(side<=.25f*vertical){
   if(v(ALL_WHEELS,{car})&255)return false;
   const U kind=v(GET_VEHICLE_CLASS,{car});
   if(kind>=13&&kind<=16){
    U rawSpeed[3]{};
    Call(v.ctx,v.base,VELOCITY,{car},rawSpeed);
    const float vz=std::bit_cast<float>(rawSpeed[2]);
    if(!std::isfinite(vz)||std::abs(vz)<4.f)return false;
   }
  }
  return true;
 }
 void explosives(Vm v,U,bool cleanup){
  if(cleanup){
   for(auto& f:fuses)if(f.car)disarm(v,f,currentCar(v,f));
   return;
  }
  std::array<U,24> cars{};
  U n=vehicles(v,cars),own=v(kGetVehiclePedIsIn,{hero,0});
  auto allowed=[&](U h){
   if(h==own)return true;
   if(v(IS_ENTITY_A_MISSION_ENTITY,{h})&255)return false;
   U ped=v(kGetPedInVehicleSeat,{h,~0u,0});
   return !ped||ped==hero||(v.exists(ped)&&!(v(IS_ENTITY_A_MISSION_ENTITY,{ped})&255));
  };
  for(auto& f:fuses)if(f.car){
   const bool same=currentCar(v,f);
   if(!same||(v(IS_ENTITY_DEAD,{f.car})&255)||!allowed(f.car)||
     (f.car!=own&&std::find(cars.begin(),cars.begin()+n,f.car)==cars.begin()+n))disarm(v,f,same);
  }
  auto track=[&](U h){
   if(!h||std::any_of(fuses.begin(),fuses.end(),[&](auto& f){return f.car==h;}))return;
   if(!v.exists(h)||!(v(IS_ENTITY_A_VEHICLE,{h})&255)||(v(IS_ENTITY_DEAD,{h})&255)||!allowed(h))return;
   U p=resolved(v,h);
   if(!p)return;
   for(auto& f:fuses)if(!f.car){
    f={h,p,v(GET_ENTITY_MODEL,{h})};f.recording=v.base[p+419]!=0;
    if(!f.recording)v(SET_ENTITY_RECORDS_COLLISIONS,{h,1});
    break;
   }
  };
  track(own);
  for(U i=0;i<n;i++)track(cars[i]);
  for(auto& f:fuses)if(f.car&&!f.spent&&currentCar(v,f)&&!(v(IS_ENTITY_DEAD,{f.car})&255)&&hit(v,f.car)){
   f.spent=true;
   if(v(GET_VEHICLE_CLASS,{f.car})==13){
    auto q=v.pos(f.car);
    if(finite3(q))v(ADD_EXPLOSION,{F(q[0]),F(q[1]),F(q[2]),0,F(1.f),1,0,F(.25f)});
   }else v(EXPLODE_VEHICLE,{f.car,1,0});
  }
 }
 using Vec=std::array<float,3>;
 static bool finite3(const Vec& a){
  return std::isfinite(a[0])&&std::isfinite(a[1])&&std::isfinite(a[2]);
 }
 static Vec vectorOf(Vm v,script::Handler fn,std::initializer_list<U> args){
  U raw[3]{};Call(v.ctx,v.base,fn,args,raw);
  return std::bit_cast<Vec>(raw);
 }
 static bool eligibleVehicle(Vm v,U hash){
  return hash&&(v(kIsModelInCdimage,{hash})&255)&&(v(IS_MODEL_A_VEHICLE,{hash})&255)&&
         !(v(IS_TRAIN,{hash})&255);
 }
 // 835611B8, TU27. Sample the mounted model hash buckets, including DLC.
 // Never retain a guest pointer between calls or walk an unbounded chain.
 static constexpr U registry=0x839c89dc;
 U pickVehicle(Vm v){
  U buckets=v.read(registry+16),count=v.read(registry+20)>>16;
  if(count&&buckets>=65536&&!(buckets&3)&&buckets<=0xffffffffu-count*4){
   for(unsigned i=0;i<8;++i){
    U node=v.read(buckets+4*(rng()%count));
    U candidate=0,num=0;
    for(int j=0;j<24&&node>=65536&&node<0xfffffff0&&!(node&3);j++){
     U hash=v.read(node);
     if(eligibleVehicle(v,hash)&&rng()%++num==0)candidate=hash;
     U next=v.read(node+8);
     if(next==node)break;
     node=next;
    }
    if(candidate)return candidate;
   }
  }
  // Keep broad coverage even while the registry is sparse or being mounted.
  constexpr U fallback[]={Joaat("adder"),Joaat("bati"),Joaat("bmx"),Joaat("phantom"),
    Joaat("benson"),Joaat("duster"),Joaat("jet"),Joaat("lazer"),Joaat("maverick"),
    Joaat("buzzard"),Joaat("dinghy"),Joaat("seashark"),Joaat("rhino"),Joaat("bus"),
    Joaat("blazer"),Joaat("tanker"),Joaat("taxi"),Joaat("police"),Joaat("sanchez")};
  U h=fallback[rng()%std::size(fallback)];
  return eligibleVehicle(v,h)?h:0;
 }
 struct Drop {U h=0,ptr=0,hash=0,at=0;};
 std::array<Drop,8> drops{};
 static void yieldToWorld(Vm v,U h){v(SET_ENTITY_AS_NO_LONGER_NEEDED,{v.slot(h)});}
 void unload(Vm v){
  if(model)v(kSetModelAsNoLongerNeeded,{model});
  model=0;
 }
 void rain(Vm v,U now,bool cleanup){
  Drop* free=nullptr;
  for(auto& a:drops){
   if(a.h){
    if(!v.exists(a.h)||resolved(v,a.h)!=a.ptr||v(GET_ENTITY_MODEL,{a.h})!=a.hash)a={};
    else if(cleanup||now-a.at>=8500||v(kGetPedInVehicleSeat,{a.h,~0u,0})||
            (now-a.at>=900&&!(v(AIRBORNE,{a.h})&255))){
     // Relinquish our script reference. No deletion, repairs or forced explosion.
     yieldToWorld(v,a.h);a={};
    }
   }
   if(!a.h)free=&a;
  }
  if(cleanup){unload(v);return;}
  if(!free||now-spawn<wait)return;
  if(!model){
   model=pickVehicle(v);
   if(!model){spawn=now;wait=180;return;}
   requested=now;v(kRequestModel,{model});return;
  }
  if(now-requested>4800){unload(v);spawn=now;wait=200;return;}
  if(!(v(kHasModelLoaded,{model})&255))return;
  auto p=v.pos(hero);
  float width=v.extent(model);
  spawn=now;wait=200;
  if(finite3(p)&&width>.1f&&width<200&&eligibleVehicle(v,model)){
   float angle=float(rng()%6283)*.001f;
   float radius=rng()%8==0?0.f:float(6+rng()%35);
   float z=p[2]+float(13+rng()%44)+width*.7f;
   U h=v(kCreateVehicle,{model,F(p[0]+std::cos(angle)*radius),F(p[1]+std::sin(angle)*radius),
                        F(z),F(float(rng()%360)),0,0});
   if(v.exists(h)){
    U ptr=resolved(v,h);
    if(ptr&&(v(IS_ENTITY_A_VEHICLE,{h})&255)&&v(GET_ENTITY_MODEL,{h})==model){
     *free={h,ptr,model,now};
     v(SET_ENTITY_DYNAMIC,{h,1});v(SET_ENTITY_HAS_GRAVITY,{h,1});
     v(ACTIVATE_PHYSICS,{h});
     v(SET_ENTITY_VELOCITY,{h,0,0,F(-float(2+rng()%11))});
     wait=950+rng()%751;
    }else yieldToWorld(v,h);
   }
  }
  unload(v);
 }
 struct Resident {U ped=0,ptr=0,hash=0,seen=0;bool replace=false;};
 std::array<Resident,128> residents{};
 unsigned decision=0,keep=0,scan=0;
 U counted=0,converted=0,failures=0;
 // No pointers to session members are kept across assignment/reset.
 int pendingResident=-1;
 bool eligiblePed(Vm v,U h){
  if(!civilian(v,h)||!(v(PED_HUMAN,{h})&255)||(v(IS_PED_IN_COMBAT,{h,0})&255)||
     (v(GET_INTERIOR_FROM_ENTITY,{h})))return false;
  U kind=v(POPULATION,{h});
  return kind==4||kind==5;
 }
 bool stillResident(Vm v,const Resident& r){
  return r.ped&&v.exists(r.ped)&&resolved(v,r.ped)==r.ptr&&v(GET_ENTITY_MODEL,{r.ped})==r.hash;
 }
 void registerResident(Vm v,U h,U now){
  if(!eligiblePed(v,h))return;
  U ptr=resolved(v,h),hash=v(GET_ENTITY_MODEL,{h});
  if(!ptr||!hash)return;
  Resident* available=nullptr;
  for(auto& r:residents){
   if(r.ped==h&&r.ptr==ptr&&r.hash==hash){r.seen=now;return;}
   if(!available&&!r.ped)available=&r;
  }
  if(!available)return;
  if(!decision)keep=rng()%4;
  *available={h,ptr,hash,now,decision!=keep};
  decision=(decision+1)%4;++counted;
 }
 static bool deepWater(Vm v,const Vec& p,float& surface){
  U out=v.slot();
  if(!(v(WATER_HEIGHT,{F(p[0]),F(p[1]),F(p[2]+2),out})&255))return false;
  surface=std::bit_cast<float>(v.read(out));
  return std::isfinite(surface)&&surface-p[2]>.85f;
 }
 bool aquatic=false;
 U species(Vm v,bool water){
  constexpr U land[]={Joaat("a_c_boar"),Joaat("a_c_cat_01"),Joaat("a_c_chickenhawk"),
   Joaat("a_c_chimp"),Joaat("a_c_chop"),Joaat("a_c_cormorant"),Joaat("a_c_cow"),
   Joaat("a_c_coyote"),Joaat("a_c_crow"),Joaat("a_c_deer"),Joaat("a_c_hen"),
   Joaat("a_c_husky"),Joaat("a_c_mtlion"),Joaat("a_c_pig"),Joaat("a_c_pigeon"),
   Joaat("a_c_poodle"),Joaat("a_c_pug"),Joaat("a_c_rabbit_01"),Joaat("a_c_rat"),
   Joaat("a_c_retriever"),Joaat("a_c_rhesus"),Joaat("a_c_rottweiler"),Joaat("a_c_seagull"),
   Joaat("a_c_shepherd"),Joaat("a_c_westy")};
  constexpr U sea[]={Joaat("a_c_dolphin"),Joaat("a_c_fish"),Joaat("a_c_humpback"),
   Joaat("a_c_killerwhale"),Joaat("a_c_sharkhammer"),Joaat("a_c_sharktiger"),Joaat("a_c_stingray")};
  const U* pool=water?sea:land;
  U size=water?std::size(sea):std::size(land),start=rng()%size;
  for(U i=0;i<size;i++){
   U h=pool[(start+i)%size];
   if(v(kIsModelInCdimage,{h})&255)return h;
  }
  return 0;
 }
 struct AnimalRef {U id=0,ptr=0,hash=0,since=0;
  bool same(Vm v)const{return id&&v.exists(id)&&resolved(v,id)==ptr&&v(GET_ENTITY_MODEL,{id})==hash;}
 };
 std::array<AnimalRef,24> wildlife{};
 AnimalRef staged{};
 void discardStaged(Vm v){
  if(staged.same(v)&&staged.id!=hero&&!(v(IS_PED_A_PLAYER,{staged.id})&255))
   v(kDeletePed,{v.slot(staged.id)});
  staged={};
 }
 bool replaceResident(Vm v,Resident& r,U now){
  if(!stillResident(v,r)||!eligiblePed(v,r.ped))return false;
  auto p=v.pos(r.ped);float z=0;
  if(!finite3(p)||deepWater(v,p,z)!=aquatic||distance2(p,v.pos(hero))>120*120)return false;
  if(aquatic)p[2]=z-1;
  U h=v(kCreatePed,{28,model,F(p[0]),F(p[1]),F(p[2]),v(kGetEntityHeading,{r.ped}),0,0});
  if(!v.exists(h)||h==r.ped||h==hero)return false;
  // A failed create or ownership transfer must leave the original actor intact.
  bool ok=(v(IS_ENTITY_A_PED,{h})&255)&&!(v(PED_HUMAN,{h})&255)&&
          !(v(kIsPedInjured,{h})&255)&&v(GET_ENTITY_MODEL,{h})==model;
  if(ok&&resolved(v,h)){
   v(kSetEntityVisible,{h,1,0});v(RESET_ENTITY_ALPHA,{h});
   staged={h,resolved(v,h),model,now};return true;
  }
  v(kDeletePed,{v.slot(h)});
  if(v.exists(h))yieldToWorld(v,h);
  return false;
 }
 void animals(Vm v,U now,bool cleanup){
  for(auto& a:wildlife)if(a.id){
   if(!a.same(v)){a={};continue;}
   if(cleanup||now-a.since>=30000||distance2(v.pos(hero),v.pos(a.id))>150*150){
    if(!(v(IS_PED_A_PLAYER,{a.id})&255))yieldToWorld(v,a.id);
    a={};
   }
  }
  if(cleanup){discardStaged(v);unload(v);pendingResident=-1;return;}
  if(first||now-since>=400){
   since=now;
   // Keep an in-flight request tied to its original pedestrian even if a slot goes stale.
   for(auto& r:residents)if(r.ped&&now-r.seen>=3000&&
      (pendingResident<0||&r!=&residents[pendingResident])&&!stillResident(v,r))r={};
   std::array<U,16> list{};
   U n=nearby(v,list);
   for(U i=0;i<n;i++)registerResident(v,list[i],now);
  }
  if(pendingResident>=0){
   auto& r=residents[pendingResident];
   bool valid=stillResident(v,r)&&eligiblePed(v,r.ped)&&now-requested<4000;
   if(valid&&!(v(kHasModelLoaded,{model})&255))return;
   if(valid&&!staged.id&&replaceResident(v,r,now))return;
   bool committed=false;
   if(valid&&staged.same(v)&&!(v(kIsPedInjured,{staged.id})&255)){
    if(now-staged.since<200)return;
    auto slot=std::find_if(wildlife.begin(),wildlife.end(),[](auto& a){return !a.id;});
    if(slot!=wildlife.end()&&!(v(IS_PED_A_PLAYER,{staged.id})&255)&&
       show(v,staged.id)&&distance2(v.pos(staged.id),v.pos(r.ped))<100){
     v(kSetEntityAsMissionEntity,{r.ped,1,0});
     if(v(IS_ENTITY_A_MISSION_ENTITY,{r.ped})&255){
      U ptr=v.slot(r.ped);v(kDeletePed,{ptr});
      if(!stillResident(v,r)){
       *slot=staged;staged={};v(TASK_WANDER_STANDARD,{slot->id,F(10.f),10});
       ++converted;r={};committed=true;
      }else yieldToWorld(v,r.ped);
     }
    }
   }
   if(!committed){discardStaged(v);++failures;}
   unload(v);pendingResident=-1;
  }
  if(std::none_of(wildlife.begin(),wildlife.end(),[](auto& a){return !a.id;}))return;
  for(unsigned i=0;i<residents.size();i++){
   unsigned k=scan++%residents.size();
   auto& r=residents[k];
   if(!r.replace||now-r.seen>1000||!stillResident(v,r)||!eligiblePed(v,r.ped))continue;
   Vec p=v.pos(r.ped);float z=0;
   if(!finite3(p))continue;
   aquatic=deepWater(v,p,z);
   model=species(v,aquatic);
   if(!model)continue;
   pendingResident=int(k);requested=now;
   v(kRequestModel,{model});break;
  }
 }
 // ZL acquisition and ZR release. All movement is through physics. No
 // frozen transforms, gravity overrides or collision disabling to undo.
 struct Hold {
  U query=0,queryTime=0,h=0,ptr=0,model=0,type=0,at=0,rag=0;
  bool lifted=false,latch=false;
  float reach=5;
  Vec origin{},direction{};
 } hold{};
 void releaseLift(bool latch){
  hold={};hold.latch=latch;mods::lift.reset();
 }
 static void velocity(Vm v,U h,Vec a){
  v(SET_ENTITY_VELOCITY,{h,F(a[0]),F(a[1]),F(a[2])});
 }
 bool selectable(Vm v,U h,U type){
  if(!h||h==hero||!v.exists(h)||!type||type>3||
     (v(IS_ENTITY_A_MISSION_ENTITY,{h})&255)||(v(ATTACHED,{h})&255)||
     !(v(PHYSICAL,{h})&255))return false;
  if(type==1)return !(v(IS_PED_A_PLAYER,{h})&255)&&!(v(IS_PED_IN_GROUP,{h})&255)&&
      !(v(kIsPedInAnyVehicle,{h,0})&255)&&!(v(kIsPedInjured,{h})&255);
  if(type==2)return h!=v(kGetVehiclePedIsIn,{hero,0})&&!(v(IS_TRAIN,{v(GET_ENTITY_MODEL,{h})})&255);
  return true;
 }
 bool acquire(Vm v,U now,const Vec& eye,const Vec& dir){
  if(!hold.query){
   Vec dst{};
   for(int j=0;j<3;j++)dst[j]=eye[j]+dir[j]*250.f;
   hold.query=v(LOS_PROBE,{F(eye[0]),F(eye[1]),F(eye[2]),F(dst[0]),F(dst[1]),F(dst[2]),511,hero,7});
   hold.origin=eye;hold.direction=dir;hold.queryTime=now;
   return false;
  }
  bool hit=false;U h=0;Vec point{};float z=0;
  U state=v.result(hold.query,hit,z,&h,&point);
  if(state==1&&now-hold.queryTime<350)return false;
  hold.query=0;
  if(!hit||!h||!finite3(point)||now-hold.queryTime>=350||
     distance2(eye,hold.origin)>9||distance2(dir,hold.direction)>.01f||
     distance2(eye,point)>250*250||!v.exists(h))return false;
  U type=v(ENTITY_TYPE,{h});
  if(!selectable(v,h,type))return false;
  U ptr=resolved(v,h),hash=v(GET_ENTITY_MODEL,{h});
  if(!ptr||!hash)return false;
  if(type==1&&!(v(CAN_RAGDOLL,{h})&255))return false;
  float width=type==1?1.f:v.extent(hash);
  if(!(width>0&&width<120))return false;
  if(type==3&&(v(STATIC_BODY,{h})&255)){
   // Let the engine break a physical prop. Never guess a fragment index.
   v(ACTIVATE_PHYSICS,{h});
   v(APPLY_FORCE,{h,1,F(-dir[0]*4),F(-dir[1]*4),F(7),0,0,0,0,0,1,1,0,1});
  }
  hold.h=h;hold.type=type;hold.ptr=ptr;hold.model=hash;hold.at=now;
  hold.reach=std::max(5.f,width*.55f+3.5f);
  mods::lift.holding=true;
  return true;
 }
 void tele(Vm v,U now){
  if(!mods::lift.aim.load()){releaseLift(false);return;}
  if(hold.latch)return;
  if(!(v(ARMED,{hero,6})&255)||(v(kIsPedInAnyVehicle,{hero,0})&255)||
     !(v(kIsPlayerControlOn,{player})&255)){releaseLift(false);return;}
  auto eye=vectorOf(v,GET_GAMEPLAY_CAM_COORD,{}),rot=vectorOf(v,GET_GAMEPLAY_CAM_ROT,{2});
  if(!finite3(eye)||!finite3(rot)){releaseLift(false);return;}
  float yaw=rot[2]*.01745329252f,pitch=rot[0]*.01745329252f;
  Vec dir{-std::sin(yaw)*std::cos(pitch),std::cos(yaw)*std::cos(pitch),std::sin(pitch)};
  if(!hold.h&&!acquire(v,now,eye,dir))return;
  U h=hold.h;
  if(!selectable(v,h,hold.type)||resolved(v,h)!=hold.ptr||v(GET_ENTITY_MODEL,{h})!=hold.model){
   releaseLift(false);return;
  }
  v(BLOCK_SHOT,{player,1});
  if(hold.type==3&&(v(STATIC_BODY,{h})&255)){
   if(now-hold.at>350)releaseLift(false);
   return;
  }
  auto p=v.pos(h),speed=vectorOf(v,VELOCITY,{h});
  if(!finite3(p)||!finite3(speed)||distance2(p,eye)>270.f*270.f){releaseLift(false);return;}
  if(hold.type==1&&(!hold.rag||now-hold.rag>=250)){
   if(v(kIsPedRagdoll,{h})&255)v(RESET_FALL_TIMER,{h});
   else{
    v(CLEAR_PED_TASKS,{h});
    if(!(v(RAGDOLL,{h,1400,1700,0,0,0,0})&255)&&!(v(kIsPedRagdoll,{h})&255))
      v(FORCE_FALL,{h});
   }
   hold.rag=now;
  }
  if(mods::lift.launch.exchange(false)){
   for(float& x:dir)x*=48.f;
   velocity(v,h,dir);releaseLift(true);return;
  }
  if(v(AIRBORNE,{h})&255)hold.lifted=true;
  else if(hold.type!=1&&hold.lifted&&distance2(speed,Vec{})<2.25f){
   releaseLift(false);return;
  }
  // Closed-loop velocity with bounded acceleration. Keep the contact
  // solver active, so solid walls and ground can stop the target.
  float dt=std::clamp(float(now-hold.at)*.001f,.016f,.1f);
  hold.at=now;
  Vec delta{};
  for(int j=0;j<3;j++)delta[j]=eye[j]+dir[j]*hold.reach-p[j];
  if(!hold.lifted)delta[2]=std::max(delta[2],1.1f);
  float gain=std::min(5.f,52.f/std::max(.01f,std::sqrt(distance2(delta,Vec{}))));
  for(int j=0;j<3;j++){
   float desired=delta[j]*gain+(j==2?.5f:0.f);
   speed[j]+=std::clamp((desired-speed[j])*std::min(1.f,dt*11.f),-dt*125.f,dt*125.f);
  }
  velocity(v,h,speed);
 }
 void stop(Vm v,Id id,U now){
  if(!hero)return;
  switch(id){
   case Id::Tsunami:mods::water::Activate(false);break;
   case Id::Winter:winter::outdoors=false;v(kClearWeatherTypePersist);break;
   case Id::Moon:v(SET_GRAVITY_LEVEL,{0});break;
   case Id::Super:
    v(kSetPlayerInvincible,{player,U(god)});
    v(SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER,{player,F(1)});
    v(SET_SWIM_MULTIPLIER_FOR_PLAYER,{player,F(1)});
    v(SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER,{player,F(1)});
    break;
   case Id::Blackout:{
    traffic(v,now,true);v(SET_ARTIFICIAL_LIGHTS_STATE,{0});
    U elapsed=int32_t(now-started)<0?0:now-started;
    U secs=hour*3600+minute*60+second+elapsed/1000*30;
    v(kSetClockTime,{secs/3600%24,secs/60%60,secs%60});
    break;
   }
   case Id::VehicleRain:rain(v,now,true);break;
   case Id::AnimalCity:animals(v,now,true);break;
   case Id::Telekinesis:releaseLift(false);break;
   case Id::RoadRage:rage(v,now,true);break;
   case Id::ExplosiveVehicles:explosives(v,now,true);break;
   case Id::CorruptPolice:
    cancelRequest(v);
    for(auto& a:officers)if(a.ped)dismiss(v,a);
    break;
   case Id::War:
    for(auto& a:actors)if(a.ped)release(v,a);
    for(auto g:factions)if(g)v(REMOVE_RELATIONSHIP_GROUP,{g});
    break;
   case Id::Meteors:
    cleanup(v,now);
    break;
   default:break;
  }
  *this={};
 }
 void update(Vm v,Id id,U ped,U pl,U now,bool allowed){
  if(hero&&(!allowed||hero!=ped||player!=pl||int32_t(now-started)<0))stop(v,id,now);
  if(!allowed||!ped||id==Id::Off)return;
  if(first){
   hero=ped;player=pl;started=now;seed^=now;
   if(id==Id::Super)god=v(GET_PLAYER_INVINCIBLE,{player})&255;
   if(id==Id::Blackout){hour=v(GET_CLOCK_HOURS);minute=v(GET_CLOCK_MINUTES);second=v(GET_CLOCK_SECONDS);}
  }
  if(id==Id::Super){
   v(SET_SUPER_JUMP_THIS_FRAME,{player});
   v(SET_EXPLOSIVE_MELEE_THIS_FRAME,{player});
  }
  if(id==Id::Moon)moon(v,now);
  if(id==Id::Winter){
   const bool refresh=first||now-stamp>=1500;
   if(refresh){
    v(SET_WEATHER_TYPE_NOW_PERSIST,{v.text("BLIZZARD")});
    winter::outdoors=!v(GET_INTERIOR_FROM_ENTITY,{ped})&&!v(GET_INTERIOR_FROM_PRIMARY_VIEW);
   }
   // TU27 sub_82C6CE98 writes both lookup results without checking -1.
   // Validate the weather manager just like sub_82503C88 before blending.
   // OVERCAST supplies storm clouds without selecting a rain preset
   // or deliberately driving the road-wetness and rain particle systems.
   constexpr U table=0x83A70F20u,snow=Joaat("BLIZZARD"),cloud=Joaat("OVERCAST"),fog=Joaat("FOGGY");
   const U count=Load32(v.base,table);
   U secondary=0;
   if(count>=2&&count<=16){
    auto hash=[&](U i){return Load32(v.base,table+4+196*i);};
    bool hasSnow=false;
    for(U i=0;i<count;i++){
     const auto h=hash(i);
     hasSnow|=h==snow;
     if(h==cloud||(!secondary&&h==fog))secondary=h;
    }
    const U a=Load32(v.base,table+3300),b=Load32(v.base,table+3304);
    const U ratio=F(secondary==cloud?.45f:.30f);
    if(hasSnow&&secondary&&(refresh||a>=count||b>=count||hash(a)!=snow||
                             hash(b)!=secondary||Load32(v.base,table+3308)!=ratio)){
     v(SET_WEATHER_BLEND,{snow,secondary,ratio});
    }
   }
   if(first)REXLOG_INFO("[winter] blizzard overcast={} fogFallback={} count={} outdoors={}",
     secondary==cloud,secondary==fog,count,winter::outdoors.load());
  }
  U period=id==Id::Telekinesis?0:id==Id::VehicleRain?75:id==Id::AnimalCity?100:id==Id::ExplosiveVehicles?0:id==Id::RoadRage?500:id==Id::Meteors?0:id==Id::CorruptPolice?1000:id==Id::War?1100:id==Id::Super?250:1500;
  if(!first&&now-stamp<period)return;
  stamp=now;
  switch(id){
   case Id::Tsunami:break;
   case Id::Winter:break; // Weather state checked before the periodic gate.
   case Id::Moon:v(SET_GRAVITY_LEVEL,{1});break;
   case Id::Super:
    v(kSetPlayerInvincible,{player,1});
    v(SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER,{player,F(1.45f)});
    v(SET_SWIM_MULTIPLIER_FOR_PLAYER,{player,F(1.45f)});
    v(SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER,{player,F(8)});
    break;
   case Id::Blackout:
    if(first||v(GET_CLOCK_HOURS)!=0)v(kSetClockTime,{0,0,0});
    v(SET_ARTIFICIAL_LIGHTS_STATE,{1});crowd(v,false);traffic(v,now,false);break;

   case Id::Meteors:shower(v,now);break;
   case Id::VehicleRain:rain(v,now,false);break;
   case Id::AnimalCity:animals(v,now,false);break;
   case Id::Telekinesis:tele(v,now);break;
   case Id::RoadRage:rage(v,now,false);break;
   case Id::ExplosiveVehicles:explosives(v,now,false);break;
   case Id::CorruptPolice:police(v,now);break;
   case Id::War:crowd(v,true);break;
   default:break;
  }
  first=false;
 }
};
inline void Tick(PPCContext& ctx,uint8_t* base,U ped,Id id){
 if(!mods::available(id)||!mods::menuReady.load())return;
 if(id==Id::Tsunami&&!mods::water::installed.load())return;
 Vm v{ctx,base};
 static U frame=~0u;
 U current=v(GET_FRAME_COUNT);
 if(current==frame)return;
 // Keep script-owned streaming requests and objects on a long-lived thread.
 const bool high=id==Id::VehicleRain||id==Id::AnimalCity||id==Id::Telekinesis;
 if((high||id==Id::Blackout||id==Id::Meteors||id==Id::CorruptPolice||id==Id::ExplosiveVehicles||id==Id::RoadRage)&&!PersistentScript(ctx,base))return;
 frame=current;
 static Session session;
 U pl=v(kPlayerId);
 const U now=v(GET_GAME_TIMER);
 static StableWorld gate;
 static WorldPolicy policy;
 const bool prior=gate.ready;
 const bool active=prior&&session.hero==ped&&session.player==pl&&gate.id==id;
 const bool outsideOnly=high||id==Id::Tsunami||id==Id::Meteors||id==Id::CorruptPolice||id==Id::RoadRage||id==Id::ExplosiveVehicles;
 U hard=0,soft=0;
 if(v(GET_MISSION_FLAG)&255)hard|=1;
 if(ActiveMissionType())hard|=2;
 if(v(kIsCutscenePlaying)&255)hard|=4;
 if(v(kIsPedInjured,{ped})&255)hard|=8;
 if(v(kIsPlayerBeingArrested,{pl,1})&255)hard|=16;
 if(outsideOnly&&v(GET_INTERIOR_FROM_ENTITY,{ped}))hard|=32;
 if(!(v(kIsPlayerPlaying,{pl})&255))soft|=1;
 if(!active){
   if(SaveComing())soft|=2;
   if(MissionComing())soft|=4;
   if(outsideOnly&&v(GET_INTERIOR_FROM_PRIMARY_VIEW))soft|=8;
   if(!(v(kIsPlayerControlOn,{pl})&255))soft|=16;
 }
 if((v(kIsPauseMenuActive)&255)||(v(kIsSystemUiBeingDisplayed)&255))soft|=32;
 const bool eligible=policy.eligible(hard,soft,active,now);
 const bool allowed=gate.allow(id,ped,pl,now,eligible);
 static U lastHard=0;
 if(prior!=allowed||hard!=lastHard)
  REXLOG_INFO("[mods5] stable={} id={} ped={} time={} hard={} soft={}",allowed,unsigned(id),ped,now,hard,soft);
 lastHard=hard;
 if(id==Id::Tsunami&&((mods::water::live.load()!=0)!=allowed))mods::water::Activate(allowed);
 // Suspend simulation without destroying session resources during short UI transitions.
 if(active&&allowed&&(soft&33)){
  if(id==Id::Telekinesis)session.releaseLift(false);
  return;
 }
 if(!session.hero&&allowed){
  MarkCheat(ctx,base);
  REXLOG_INFO("[mods] free roam start id={} ped={}",unsigned(id),ped);
 }
 session.update(v,id,ped,pl,now,allowed);
}
}
