REX_EXTERN(sub_82D2FD90);
REX_EXTERN(sub_82CF0DE0);
REX_EXTERN(sub_82CF0DF0);
REX_EXTERN(sub_82CF0E30);
REX_EXTERN(sub_82D3D070);
REX_EXTERN(sub_82CB2718);
REX_EXTERN(sub_82D0E0C8);
REX_EXTERN(sub_82D11550);
REX_EXTERN(sub_82D57970);
REX_EXTERN(sub_82D0C168);
REX_EXTERN(sub_82C9AB38);
// TU27. This runs only on a persistent script, under ScriptUpdate's guard.
REX_EXTERN(sub_82C9AF98);
REX_EXTERN(sub_82D0F398);
REX_EXTERN(sub_82CE4BB0);
REX_EXTERN(sub_82D5E2A8);
REX_EXTERN(sub_82D3CB88);
REX_EXTERN(sub_82D3CDA8);
REX_EXTERN(sub_82C9C0F0);
REX_EXTERN(sub_82CF0D10);
REX_EXTERN(sub_82D0E310);
REX_EXTERN(sub_82D0E400);
REX_EXTERN(sub_82D0F208);
REX_EXTERN(sub_82D32E88);
REX_EXTERN(sub_82D10890);
REX_EXTERN(sub_82D11980);
REX_EXTERN(sub_82D0F388);
REX_EXTERN(sub_82CEA0B0);
REX_EXTERN(sub_82D0BFC0);
REX_EXTERN(sub_82D576A8);
REX_EXTERN(sub_82D4E168);
REX_EXTERN(sub_82D50A18);
REX_EXTERN(sub_82D0DAC8);
REX_EXTERN(sub_82CE4528);
REX_EXTERN(sub_82C9BB70);
namespace gtav::cheats::effects::persistent {
constexpr auto MAX_HP=sub_82D0E0C8;
constexpr auto MOVE_RATE=sub_82D11550;
constexpr auto SHOT_POINT=sub_82D57970;
constexpr auto MELEE=sub_82D0C168;
constexpr auto DAMAGED_BY=sub_82C9AB38;
constexpr auto HEALTH=sub_82C9AF98;
constexpr auto ALLOW_FALL=sub_82D0F398;
constexpr auto WAITING_WORLD=sub_82C9BB70;
constexpr auto ROAD_NODE=sub_82CE4BB0;
constexpr auto DRIVE_FAR=sub_82D5E2A8;
constexpr auto ENTER_CAR=sub_82D3CB88;
constexpr auto WALK_FAR=sub_82D3CDA8;
constexpr auto LOAD_COLLISION=sub_82C9C0F0;
constexpr auto REQUEST_COLLISION=sub_82CF0D10;
constexpr auto KEEP_TASK=sub_82D0E310;
constexpr auto ENEMY=sub_82D0E400;
constexpr auto ABILITY=sub_82D0F208;
constexpr auto WEAPON_VALID=sub_82D32E88;
constexpr auto SWITCH_WEAPON=sub_82D10890;
constexpr auto PED_LOD=sub_82D11980;
constexpr auto KEEP_DOWN=sub_82D0F388;
constexpr auto GOD_MODE=sub_82CEA0B0;
constexpr auto FATAL=sub_82D0BFC0;
constexpr auto DROPS=sub_82D576A8;
constexpr auto GROUND_CAR=sub_82D4E168;
constexpr auto ENGINE=sub_82D50A18;
constexpr auto KILLER=sub_82D0DAC8;
constexpr auto DISABLE_BUTTON=sub_82CE4528;
using Vec=Session::Vec;
struct Ref {
 U id=0,address=0,model=0;
 static Ref get(Vm v,U h){
  if(!v.exists(h))return {};
  U p=Session::resolved(v,h),m=v(GET_ENTITY_MODEL,{h});
  return p&&m?Ref{h,p,m}:Ref{};
 }
 bool same(Vm v)const{
  return id&&v.exists(id)&&Session::resolved(v,id)==address&&v(GET_ENTITY_MODEL,{id})==model;
 }
};
static float dist(const Vec& a,const Vec& b){return Session::distance2(a,b);}
static void collision(Vm v,const Vec& p){v(REQUEST_COLLISION,{F(p[0]),F(p[1]),F(p[2])});}
static bool reserve(Vm v,U h){
 v(kSetEntityAsMissionEntity,{h,1,0});
 return v(IS_ENTITY_A_MISSION_ENTITY,{h})&255;
}
// GET_CLOSEST_VEHICLE_NODE uses one aligned output vector at index 3,
// not the pedestrian safe-point ABI (index 4).
static bool road(Vm v,Vec& p){
 auto saved=v.ctx;
 U sp=(v.ctx.r1.u32-512)&~15u,c=sp+192,args=c+112;
 std::memset(v.base+c,0,192);
 Store32(v.base,c,c+144);Store32(v.base,c+4,7);Store32(v.base,c+8,args);
 U a[]={F(p[0]),F(p[1]),F(p[2]),c+160,0,F(3.f),F(0.f)};
 for(unsigned i=0;i<7;i++)Store32(v.base,args+4*i,a[i]);
 v.ctx.r1.u32=sp;v.ctx.r3.u64=c;ROAD_NODE(v.ctx,v.base);v.ctx=saved;
 if(!(v.read(c+144)&255)||v.read(c+12)!=1)return false;
 Vec q{};
 for(unsigned i=0;i<3;i++)q[i]=std::bit_cast<float>(v.read(c+32+4*i));
 if(!Session::finite3(q)||std::abs(q[0]-p[0])>260||std::abs(q[1]-p[1])>260||q[2]<-15||q[2]>950)return false;
 p=q;return true;
}
struct Hunter {
 Ref man{},car{},attacker{};
 bool ally=false,waiting=false;
 U group=~0u,respawnAt=0,protectee=0;
 // The bodyguard shares the hunter's actor, road, equipment and movement code.
 // No ambient NPC is ever claimed. Only defend against actual attackers.
 U danger(Vm v,U hero){
  U buf=v.slot(16);
  U count=std::min(16u,v(GET_PED_NEARBY_PEDS,{hero,buf,~0u}));
  std::array<U,16> ids{};
  for(U i=0;i<count;i++)ids[i]=v.read(buf+4+i*4);
  auto hostile=[&](U h){
   return h&&h!=hero&&h!=man.id&&v.exists(h)&&(v(IS_ENTITY_A_PED,{h})&255)&&
     !(v(IS_PED_A_PLAYER,{h})&255)&&!(v(kIsPedInjured,{h})&255)&&
     !(v(IS_ENTITY_A_MISSION_ENTITY,{h})&255)&&
     !(group!=~0u&&(v(IS_PED_GROUP_MEMBER,{h,group})&255))&&
     ((v(IS_PED_IN_COMBAT,{h,hero})&255)||(v(IS_PED_IN_COMBAT,{h,man.id})&255));
  };
  if(attacker.same(v)&&hostile(attacker.id)&&dist(v.pos(attacker.id),v.pos(hero))<60*60)return attacker.id;
  for(U i=0;i<count;i++)if(hostile(ids[i]))return ids[i];
  return 0;
 }
 U ride=0,rideAt=0,walkSince=0;
 Vec walkFrom{};
 void escort(Vm v,U hero,U now,float d){
  const U h=man.id;
  U own=v(kGetVehiclePedIsIn,{hero,0}),a=v(kGetVehiclePedIsIn,{h,0});
  if(a){
   attacker={};walkSince=0;
   if(a==own){mode=8;protectee=hero;return;}
   if((mode!=9||now-order>=4000)&&v.exists(a)&&(v(IS_VEHICLE_STOPPED,{a})&255)){
    v(TASK_LEAVE_VEHICLE,{h,a,0});mode=9;order=now;
   }
   return;
  }
  if(own&&d<=22*22&&v.exists(own)){
   if(mode==10&&ride==own&&now-rideAt<5500)return;
   if((ride!=own||now-rideAt>=8500)&&(v(IS_VEHICLE_STOPPED,{own})&255)){
    U seats=std::min(8u,v(GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS,{own}));
    for(U seat=0;seat<seats;++seat)if(!v(kGetPedInVehicleSeat,{own,seat,0})){
     v(ENTER_CAR,{h,own,5000,seat,F(3.f),1,0});
     mode=10;ride=own;rideAt=now;walkSince=0;attacker={};return;
    }
   }
  }else ride=0;
  const U g=v(GET_PLAYER_GROUP,{v(kPlayerId)});
  if(g!=~0u&&!(v(IS_PED_GROUP_MEMBER,{h,g})&255)){
   group=~0u;
   v(SET_PED_AS_GROUP_MEMBER,{h,g});
  }
  if(g!=~0u&&group!=g&&(v(IS_PED_GROUP_MEMBER,{h,g})&255)){
   group=g;v(SET_PED_NEVER_LEAVES_GROUP,{h,1});
  }
  // Break off pursuit before an attacker leads the guard away from the player.
  U target=d<(mode==6?30*30:22*22)?danger(v,hero):0;
  if(target&&dist(v.pos(target),v.pos(hero))>32*32)target=0;
  if(target){
   if(mode!=6||attacker.id!=target||(!(v(IS_PED_IN_COMBAT,{h,target})&255)&&now-order>=2000)){
    attacker=Ref::get(v,target);
    if(attacker.id){v(TASK_COMBAT_PED,{h,target,0,16});order=now;mode=6;}
   }
   return;
  }
  attacker={};
  auto here=v.pos(h);
  if(d<=5*5||!walkSince||dist(here,walkFrom)>1.5f*1.5f){
   walkFrom=here;walkSince=now;
  }
  bool stuck=d>5*5&&now-walkSince>=3500;
  if(stuck||mode!=7||protectee!=hero||(d>7*7&&now-order>2500&&
      ((v(IS_PED_FLEEING,{h})&255)||v(SCRIPT_STATUS,{h,Joaat("SCRIPT_TASK_FOLLOW_TO_OFFSET_OF_ENTITY")})==7))){
   v(TASK_FOLLOW_TO_OFFSET_OF_ENTITY,{h,hero,F(-1.5f),F(-2.f),F(0.f),F(3.f),~0u,F(1.3f),1});
   order=now;mode=7;protectee=hero;walkFrom=here;walkSince=now;
  }
 }
 Actor icon{};
 Vec lastGoal{},checkpoint{};
 U startChase=0,progressAt=0,stalls=0,backupAt=0;
 bool placed=false;
 bool missing=false;
 U lostAt=0;
 U seed=0,worker=0,wheels=0,requested=0,markerScale=0;
 U order=0,mode=0,tick=0,weapon=0,weaponTime=0,attempt=0,failedCar=0,entering=0;
 // Only affect the tracked hunter. Player-index cheats cannot target a ped.
 bool inCar=false,leaping=false,swimming=false;
 U lastBurst=0,lastPunch=0,priorVital=0,victim=0,swimTick=0;
 struct Burn {U id=~0u,at=0;};
 std::array<Burn,4> fires{};
 void clearFires(Vm v,U now,bool all){
  for(auto& f:fires)if(f.id!=~0u&&(all||now-f.at>=2300)){
   v(REMOVE_SCRIPT_FIRE,{f.id});f={};
  }
 }
 // TU27 82D55B60 returns an impact only on its simulation frame.
 // Keep the first aligned output vector separate from argv.
 bool impactPoint(Vm v,Vec& q){
  auto saved=v.ctx;
  U sp=(v.ctx.r1.u32-512)&~15u,c=sp+192,args=c+112;
  std::memset(v.base+c,0,192);
  Store32(v.base,c,c+144);Store32(v.base,c+4,2);Store32(v.base,c+8,args);
  Store32(v.base,args,man.id);Store32(v.base,args+4,c+160);
  v.ctx.r1.u32=sp;v.ctx.r3.u64=c;SHOT_POINT(v.ctx,v.base);v.ctx=saved;
  if(!(v.read(c+144)&255)||v.read(c+12)!=1)return false;
  for(unsigned i=0;i<3;i++)q[i]=std::bit_cast<float>(v.read(c+32+i*4));
  return Session::finite3(q);
 }
 void powers(Vm v,U player,U now){
  const U protectedPed=ally?player:0;
  if(ally)player=attacker.same(v)&&attacker.id!=protectedPed&&!(v(IS_PED_A_PLAYER,{attacker.id})&255)?attacker.id:0;
  auto safe=[&](const Vec& q){return !ally||(player&&dist(q,v.pos(protectedPed))>12*12);};
  const U h=man.id;
  clearFires(v,now,false);
  Vec point{};
  if((!lastBurst||now-lastBurst>=400)&&impactPoint(v,point)){
   U selected=v(kGetSelectedPedWeapon,{h});
   float range=dist(v.pos(h),point);
   if(safe(point)&&range>16&&range<350*350&&selected!=Joaat("weapon_rpg")&&
      selected!=Joaat("weapon_hominglauncher")&&selected!=Joaat("weapon_grenadelauncher")&&
      selected!=Joaat("weapon_railgun")){
    lastBurst=now;
    v(ADD_EXPLOSION,{F(point[0]),F(point[1]),F(point[2]),0,F(.45f),1,0,F(.08f)});
    for(auto& f:fires)if(f.id==~0u){
     f={v(START_SCRIPT_FIRE,{F(point[0]),F(point[1]),F(point[2]),1,0}),now};break;
    }
   }
  }
  const U vital=player?v(HEALTH,{player})+v(kGetPedArmour,{player}):0;
  const bool injured=victim==player&&vital<priorVital;
  victim=player;priorVital=vital;
  if(v(kIsPedInAnyVehicle,{h,0})&255){leaping=swimming=false;return;}
  if(player&&injured&&(!lastPunch||now-lastPunch>=650)&&(v(MELEE,{h})&255)&&
     (v(DAMAGED_BY,{player,h,1})&255)){
   Vec q=v.pos(player);
   if(Session::finite3(q)&&safe(q)&&dist(v.pos(h),q)<3.5f*3.5f){
    lastPunch=now;
    v(ADD_EXPLOSION,{F(q[0]),F(q[1]),F(q[2]),0,F(.25f),1,0,F(.08f)});
   }
  }
  swimming=(v(SWIMMING,{h})&255)!=0;
  v(MOVE_RATE,{h,F(swimming?1.35f:1.45f)});
  const bool jump=!swimming&&(v(JUMPING,{h})&255);
  if(!jump)leaping=false;
  if(swimming){
   if(now-swimTick<180)return;
   swimTick=now;
   Vec vel=Session::vectorOf(v,VELOCITY,{h});
   const float speed=std::hypot(vel[0],vel[1]);
   if(Session::finite3(vel)&&speed>.45f&&speed<3.6f){
    float scale=std::min(1.13f,3.6f/speed);
    vel[0]*=scale;vel[1]*=scale;Session::velocity(v,h,vel);
   }
   return;
  }
  if(!jump&&!(v(AIRBORNE,{h})&255))return;
  Vec vel=Session::vectorOf(v,VELOCITY,{h});
  if(!Session::finite3(vel))return;
  if(jump&&!leaping&&vel[2]>.6f&&vel[2]<9.f){
   leaping=true;vel[2]=std::min(11.f,vel[2]*1.5f);Session::velocity(v,h,vel);
  }else if(vel[2]<-5.f){
   // Limit descent, never grant global invulnerability or restore damage.
   vel[2]=-5.f;Session::velocity(v,h,vel);
  }
 }
 U rnd(){seed=1664525u*seed+1013904223u;return seed;}
 void dropModels(Vm v){
  for(U h:{worker,wheels})if(h)v(kSetModelAsNoLongerNeeded,{h});
  worker=wheels=0;
 }
 void freeCar(Vm v){
  if(car.same(v)){
   v(LOAD_COLLISION,{car.id,0});
   Session::yieldToWorld(v,car.id);
  }
  car={};
 }
 void stop(Vm v){
  clearFires(v,0,true);
  Session::unmark(v,icon);
  if(man.same(v)&&!(v(IS_PED_A_PLAYER,{man.id})&255)){
   if(ally&&group!=~0u&&(v(IS_PED_GROUP_MEMBER,{man.id,group})&255)){
    v(SET_PED_NEVER_LEAVES_GROUP,{man.id,0});v(REMOVE_PED_FROM_GROUP,{man.id});
   }
   if(!(v(kIsPedInjured,{man.id})&255)){
    v(CLEAR_PED_TASKS,{man.id});v(ENEMY,{man.id,0});
    v(KEEP_TASK,{man.id,0});v(SET_BLOCKING_OF_NON_TEMPORARY_EVENTS,{man.id,0});
    v(PED_LOD,{man.id,F(1.f)});
   }
   v(LOAD_COLLISION,{man.id,0});Session::yieldToWorld(v,man.id);
  }
  freeCar(v);dropModels(v);
  U state=seed;*this={};seed=state;
 }
 void mark(Vm v,bool driving){
  if(ally){icon.ped=man.id;Session::radar(v,icon);return;}
  U& b=icon.guard.marker;
  if(!Session::mapped(v,b)||v(GET_BLIP_INFO_ID_ENTITY_INDEX,{b})!=man.id){
   b=v(ADD_BLIP_FOR_ENTITY,{man.id});markerScale=0;
   if(!Session::mapped(v,b)){b=0;return;}
   icon.ped=man.id;
   v(SET_BLIP_SPRITE,{b,1});v(SET_BLIP_AS_FRIENDLY,{b,0});v(SET_BLIP_COLOUR,{b,1});
   v(SET_BLIP_FLASHES,{b,0});v(SET_BLIP_AS_SHORT_RANGE,{b,0});v(SET_BLIP_DISPLAY,{b,2});
  }
  U size=driving?F(1.05f):F(.69f);
  if(size!=markerScale){v(SET_BLIP_SCALE,{b,size});markerScale=size;}
 }
 // Equipment is local to the new actor. Enumerate mounted DLC too.
 void equip(Vm v){
  auto give=[&](U h){
   if(h&&(v(WEAPON_VALID,{h})&255))v(GIVE_WEAPON_TO_PED,{man.id,h,250,0,0});
  };
  for(auto slot:kWeaponSlots){
   if(slot=="SLOT_UNARMED"||slot=="SLOT_OBJECT"||slot=="SLOT_DIGISCANNER")continue;
   give(Joaat(std::string("WEAPON_")+std::string(slot.substr(5))));
  }
  for(auto name:{"weapon_remotesniper","weapon_ball","weapon_flare","weapon_bzgas","weapon_bottle",
                 "weapon_heavypistol","weapon_marksmanrifle","weapon_hominglauncher","weapon_railgun"})give(Joaat(name));
  if(!g_dlc_weapon_data)g_dlc_weapon_data=rex::system::kernel_memory()->SystemHeapAlloc(kDlcWeaponDataSize);
  if(g_dlc_weapon_data){
   U n=v(kGetNumDlcWeapons);
   for(U i=0;i<n;i++)if(v(kGetDlcWeaponData,{i,g_dlc_weapon_data})&255)give(v.read(g_dlc_weapon_data+4));
  }
  v(SWITCH_WEAPON,{man.id,1});v(DROPS,{man.id,0});
 }
 bool spawn(Vm v,U player,U now,Vec goal){
  if(!worker){
   if(!seed)seed=now^0x1EA7031u;
   worker=ally?Joaat("s_m_m_highsec_01"):Joaat("g_m_y_lost_01");wheels=ally?0:Joaat("sultan");
   if(!(v(kIsModelInCdimage,{worker})&255))worker=Joaat("a_m_y_business_01");
   if(!(v(kIsModelInCdimage,{worker})&255)){worker=wheels=0;return false;}
   if(wheels&&!Session::eligibleVehicle(v,wheels))wheels=0;
   requested=now;v(kRequestModel,{worker});if(wheels)v(kRequestModel,{wheels});
  }
  if(!(v(kHasModelLoaded,{worker})&255)){
   if(now-requested>6000)dropModels(v);
   return false;
  }
  if(wheels&&!(v(kHasModelLoaded,{wheels})&255)&&now-requested<1800)return false;
  // Sample world roads first. If distant nodes are unloaded, use a
  // validated local road. Never relocate an existing pursuer.
  Vec q={float(int(rnd()%6200)-3000),float(int(rnd()%10300)-3200),40};
  if(ally){
   float rad=22+float(rnd()%22),ang=float(rnd()%6283)*.001f;
   q={goal[0]+rad*std::cos(ang),goal[1]+rad*std::sin(ang),goal[2]};
  }else if(attempt++>=3){
   float rad=100+float(rnd()%155),ang=float(rnd()%6283)*.001f;
   q={goal[0]+rad*std::cos(ang),goal[1]+rad*std::sin(ang),goal[2]};
  }
  if(!road(v,q)||dist(q,goal)<(ally?12*12:65*65)||(ally&&dist(q,goal)>80*80)||(v(IS_SPHERE_VISIBLE,{F(q[0]),F(q[1]),F(q[2]),F(5.f)})&255))return false;
  collision(v,q);
  U h=v(kCreatePed,{4,worker,F(q[0]),F(q[1]),F(q[2]+1),0,0,0});
  man=Ref::get(v,h);
  if(!man.id||h==player||man.model!=worker||!(v(IS_ENTITY_A_PED,{h})&255)||!reserve(v,h)){
   if(h&&h!=player&&v.exists(h))Session::yieldToWorld(v,h);
   man={};return false;
  }
  v(LOAD_COLLISION,{h,1});v(PED_LOD,{h,F(2.f)});v(KEEP_TASK,{h,1});
  v(SET_BLOCKING_OF_NON_TEMPORARY_EVENTS,{h,1});v(ENEMY,{h,ally?0u:1u});
  if(ally){
   v(SET_PED_RELATIONSHIP_GROUP_HASH,{h,v(GET_PED_RELATIONSHIP_GROUP_HASH,{player})});
   v(SET_PED_COMBAT_ATTRIBUTES,{h,17,0});
  }
  v(SET_PED_COMBAT_ATTRIBUTES,{h,5,1});v(SET_PED_COMBAT_ATTRIBUTES,{h,46,1});
  v(ABILITY,{h,F(1.f)});equip(v);
  // One grant per spawn, not a regenerative shield.
  v(MAX_HP,{h,450});v(kSetEntityHealth,{h,450});v(kSetPedArmour,{h,100});
  if(wheels&&(v(kHasModelLoaded,{wheels})&255)){
   U a=v(kCreateVehicle,{wheels,F(q[0]),F(q[1]),F(q[2]+.45f),0,0,0});
   Ref r=Ref::get(v,a);
   if(r.id&&r.model==wheels&&reserve(v,a)){
    car=r;v(LOAD_COLLISION,{a,1});v(GROUND_CAR,{a});v(kSetPedIntoVehicle,{h,a,~0u});
   }else if(v.exists(a))Session::yieldToWorld(v,a);
  }
  dropModels(v);return true;
 }
 // Only create a replacement at an off-camera, nearby, unoccupied road node.
 // Never move a live pursuer across the map.
 bool backup(Vm v,Vec pos,U now){
  if(backupAt&&now-backupAt<15000)return false;
  if(!wheels){
   wheels=Joaat("sultan");
   if(wheels&&!Session::eligibleVehicle(v,wheels)){wheels=0;backupAt=now;return false;}
   v(kRequestModel,{wheels});requested=now;return false;
  }
  if(!(v(kHasModelLoaded,{wheels})&255)){
   if(now-requested>=6000){dropModels(v);backupAt=now;}
   return false;
  }
  Vec node=pos;node[0]+=7.f;
  if(!road(v,node)||dist(node,pos)>45*45||dist(node,pos)<4*4||
     (v(IS_SPHERE_VISIBLE,{F(node[0]),F(node[1]),F(node[2]),F(6.f)})&255)){
   dropModels(v);backupAt=now;return false;
  }
  U buf=v.slot(16),n=std::min(16u,v(GET_PED_NEARBY_VEHICLES,{man.id,buf}));
  std::array<U,16> seen{};
  for(U i=0;i<n;i++)seen[i]=v.read(buf+4+i*4);
  for(U i=0;i<n;i++)if(v.exists(seen[i])&&dist(node,v.pos(seen[i]))<36){
   dropModels(v);backupAt=now;return false;
  }
  collision(v,node);
  U a=v(kCreateVehicle,{wheels,F(node[0]),F(node[1]),F(node[2]+.45f),0,0,0});
  auto r=Ref::get(v,a);
  bool ok=r.id&&r.model==wheels&&!v(kGetPedInVehicleSeat,{a,~0u})&&reserve(v,a);
  dropModels(v);backupAt=now;
  if(!ok){if(v.exists(a))Session::yieldToWorld(v,a);return false;}
  v(LOAD_COLLISION,{a,1});v(GROUND_CAR,{a});
  v(kSetPedIntoVehicle,{man.id,a,~0u});
  if(v(kGetPedInVehicleSeat,{a,~0u})!=man.id){
   v(LOAD_COLLISION,{a,0});Session::yieldToWorld(v,a);return false;
  }
  car=r;entering=0;mode=0;stalls=0;progressAt=now;return true;
 }
 U findCar(Vm v,U player,Vec pos){
  U buf=v.slot(16),n=std::min(16u,v(GET_PED_NEARBY_VEHICLES,{man.id,buf}));
  std::array<U,16> refs{};
  for(U i=0;i<n;i++)refs[i]=v.read(buf+4+i*4);
  U best=0,own=v(kGetVehiclePedIsIn,{player,0});float score=45*45;
  for(U i=0;i<n;i++){
   U a=refs[i];
   if(!a||a==own||a==failedCar||!v.exists(a)||(v(IS_ENTITY_A_MISSION_ENTITY,{a})&255)||
      (v(IS_ENTITY_DEAD,{a,0})&255)||v(GET_VEHICLE_CLASS,{a})>12)continue;
   U driver=v(kGetPedInVehicleSeat,{a,~0u});
   if(driver&&(driver==player||(v(IS_ENTITY_A_MISSION_ENTITY,{driver})&255)||(v(IS_PED_A_PLAYER,{driver})&255)))continue;
   float d=dist(v.pos(a),pos);
   if(d<score){score=d;best=a;}
  }
  return best;
 }
 void update(Vm v,U player,U now){
  // Distinguish an observed death from a temporary streaming gap.
  if(man.id&&(!v.exists(man.id)||!Session::resolved(v,man.id))){
   if(!missing){lostAt=now;missing=true;}
   if(now-lostAt<2500)return;
  }
  missing=false;
  // A wounded guard can stand up again. Do not create a second ally.
  if(ally&&man.same(v)&&(v(kIsPedInjured,{man.id})&255)&&!(v(IS_ENTITY_DEAD,{man.id,0})&255)){
   clearFires(v,now,false);mode=0;return;
  }
  if(man.id&&(!man.same(v)||(v(kIsPedInjured,{man.id})&255)||(v(IS_PED_A_PLAYER,{man.id})&255))){
   bool replace=ally;stop(v);
   if(replace){ally=waiting=true;respawnAt=now;return;}
  }
  if(waiting){if(now-respawnAt<4000)return;waiting=false;}
  if(man.id)powers(v,player,now);
  if(tick&&now-tick<250)return;
  tick=now;
  auto goal=v.pos(player);if(!Session::finite3(goal))return;
  if(!man.id&&!spawn(v,player,now,goal))return;
  U h=man.id,a=v(kGetVehiclePedIsIn,{h,0});
  bool driving=a&&v.exists(a)&&v(kGetPedInVehicleSeat,{a,~0u})==h;
  mark(v,driving);
  auto pos=v.pos(h);if(!Session::finite3(pos))return;
  float d=dist(pos,goal);
  if(car.id&&(!car.same(v)||car.id!=a))freeCar(v);
  if(!placed)startChase=now;
  if(!placed||dist(pos,checkpoint)>4*4||d<=85*85){
   checkpoint=pos;progressAt=now;stalls=0;placed=true;
  }else if(now-progressAt>=5500){
   progressAt=now;checkpoint=pos;++stalls;
   collision(v,pos);mode=0;
   if(!driving&&!entering)v(CLEAR_PED_TASKS,{h});
  }
  if((driving||d<=85*85)&&wheels)dropModels(v);
  if(driving&&!car.id&&!(v(IS_ENTITY_A_MISSION_ENTITY,{a})&255)){
   Ref r=Ref::get(v,a);
   if(r.id&&reserve(v,a)){car=r;v(LOAD_COLLISION,{a,1});}
  }
  if(ally&&weapon){
   if(!(v(HAS_PED_GOT_WEAPON,{h,weapon,0})&255))v(GIVE_WEAPON_TO_PED,{h,weapon,250,0,1});
   else if(v(kGetAmmoInPedWeapon,{h,weapon})<12)v(SET_PED_AMMO,{h,weapon,250});
  }
  if(!weapon||inCar!=driving||now-weaponTime>=7000||(d<20*20&&weapon==Joaat("weapon_rpg"))){
   constexpr U guns[]={Joaat("weapon_pistol"),Joaat("weapon_carbinerifle"),Joaat("weapon_pumpshotgun"),
    Joaat("weapon_mg"),Joaat("weapon_sniperrifle"),Joaat("weapon_rpg"),Joaat("weapon_microsmg")};
   const U limit=driving?1u:((ally||d<20*20)?3u:U(std::size(guns)));
   U start=rnd()%limit;
   inCar=driving;weapon=0;
   for(U i=0;i<limit;i++){
    const U g=guns[driving?6:(start+i)%limit];
    if(!(v(HAS_PED_GOT_WEAPON,{h,g,0})&255))continue;
    v(SET_PED_AMMO,{h,g,250});v(kSetCurrentPedWeapon,{h,g,1});
    weapon=g;weaponTime=now;break;
   }
  }
  if(ally&&!driving&&(d<=85*85||a)){entering=0;escort(v,player,now,d);return;}
  if(ally)attacker={};
  if(driving){
   entering=0;
   if(stalls>=3){stalls=0;progressAt=now;mode=0;v(CLEAR_PED_TASKS,{h});}
  }
  if(!driving&&entering&&now-order<8500&&v.exists(entering)&&d>35*35)return;
  if(entering){failedCar=entering;entering=0;}
  if(driving&&((v(IS_ENTITY_DEAD,{a,0})&255)||std::bit_cast<float>(v(ENGINE,{a}))<=0|| (d<25*25&&(!ally||(!v(kGetVehiclePedIsIn,{player,0})&&(v(IS_VEHICLE_STOPPED,{a})&255)))))){
   if(mode!=4||now-order>4000){v(TASK_LEAVE_VEHICLE,{h,a,0});order=now;mode=4;failedCar=a;
    // Walk and look for nearby cars before spawning another one after a forced exit.
    backupAt=now;}
   return;
  }
  if(!driving&&d>85*85&&(wheels||mode!=2||now-order>3000)){
   if(wheels&&backup(v,pos,now))return;
   if(wheels)return;
   entering=ally?0:findCar(v,player,pos);
   if(!entering&&(stalls||now-startChase>=3500)&&backup(v,pos,now))return;
   if(entering){v(ENTER_CAR,{h,entering,8000,~0u,F(2.f),1,0});order=now;mode=3;return;}
  }
  if(!ally&&!driving&&d<=75*75){
   if(mode!=1||(!(v(IS_PED_IN_COMBAT,{h,player})&255)&&now-order>1500)){
    v(TASK_COMBAT_PED,{h,player,0,16});mode=1;order=now;
   }
   return;
  }
  U next=driving?5:2;
  if(mode==next&&now-order<7000&&(now-order<1400||dist(lastGoal,goal)<35*35))return;
  if(d>250*250)collision(v,pos);
  Vec target=goal;
  if(!road(v,target))target[2]=pos[2];
  if(driving)v(DRIVE_FAR,{h,a,F(target[0]),F(target[1]),F(target[2]),F(37.f),786603,F(12.f)});
  else v(WALK_FAR,{h,F(target[0]),F(target[1]),F(target[2]),F(3.f),~0u,F(2.f),0,F(40000.f)});
  order=now;mode=next;lastGoal=goal;
 }
};
// A free-roam story stand-in may survive a possession. Never delete, claim,
// change health, or change the relationship group of a story actor. Hide only a
// verified second protagonist. Restore visibility before handing off to story.
struct StandIn {
 Ref twin{},owner{};
 bool hidden=false;
 U scan=0,holdUntil=0;
 void release(Vm v){
  if(hidden&&twin.same(v)){
   v(kSetEntityVisible,{twin.id,1,0});
   REXLOG_INFO("[body12] released stand-in={}",twin.id);
  }
  *this={};
 }
 void update(Vm v,Ref hero,U current,U now,bool allow){
  if(!allow||!hero.same(v)||!HeroModel(v.ctx,v.base,hero.id)){
   if(twin.id)release(v);
   return;
  }
  auto match=[&](U h){
   return h&&h!=hero.id&&h!=current&&v.exists(h)&&(v(IS_ENTITY_A_PED,{h})&255)&&
     !(v(IS_PED_A_PLAYER,{h})&255)&&(v(IS_ENTITY_A_MISSION_ENTITY,{h})&255)&&
     !(v(IS_ENTITY_DEAD,{h,0})&255)&&v(GET_ENTITY_MODEL,{h})==hero.model&&
     v(GET_PED_TYPE,{h})<=2;
  };
  if(twin.id&&(!owner.same(v)||owner.id!=hero.id||!twin.same(v)||!match(twin.id)))release(v);
  if(!twin.id&&now-scan>=500){
   scan=now;
   for(U center:{hero.id,current}){
    U p=v.slot(16);
    const U n=std::min(16u,v(GET_PED_NEARBY_PEDS,{center,p,~0u}));
    std::array<U,16> seen{};
    for(U i=0;i<n;i++)seen[i]=v.read(p+4+i*4);
    for(U i=0;i<n;i++)if(match(seen[i])&&(v(IS_ENTITY_VISIBLE,{seen[i]})&255)){
     twin=Ref::get(v,seen[i]);owner=hero;
     if(twin.id)break;
    }
    if(twin.id||center==current)break;
   }
  }
  if(!twin.id)return;
  if(v(IS_ENTITY_VISIBLE,{twin.id})&255){
   v(kSetEntityVisible,{twin.id,0,0});
   if(!hidden)REXLOG_INFO("[body12] stand-in={} hero={} visible_after={}",twin.id,hero.id,U(v(IS_ENTITY_VISIBLE,{twin.id})&255));
   hidden=true;
  }
  // Interrupt combat only on the verified hidden double. Never disarm,
  // clear the story task tree or leave a permanent AI override behind.
  if(hidden&&(!holdUntil||int32_t(now-holdUntil)>=0)&&(v(IS_PED_IN_COMBAT,{twin.id,0})&255)){
   v(sub_82D2FD90,{twin.id,350});holdUntil=now+300;
  }
  // One frame only; no persistent changes to collision flags.
  v(sub_82CB2718,{current,twin.id,1});
 }
};
struct Spirit {
 Ref original{},host{},candidate{},vehicleAim{};
 Actor bodyMarker{};
 bool poseRequest=false,poseStarted=false;
 U poseAt=0;
 void settle(Vm v,U now){
  if(!poseRequest){v(sub_82CF0DE0,{v.text("dead")});poseRequest=true;}
  if(!(v(sub_82CF0DF0,{v.text("dead")})&255))return;
  if(poseStarted){
   if(now-poseAt<1500)return;
   poseAt=now;
   if(v(SCRIPT_STATUS,{original.id,Joaat("SCRIPT_TASK_PLAY_ANIM")})!=7)return;
  }
  // Use separate persistent scratch locations for the dictionary and clip.
  U dict=Text(v.ctx,v.base,424,"dead"),clip=Text(v.ctx,v.base,456,"dead_a");
  v(kClearPedTasksImmediately,{original.id});
  v(sub_82D3D070,{original.id,dict,clip,F(8.f),F(-8.f),~0u,1,F(0.f),0,0,0});
  v(kFreezeEntityPosition,{original.id,1});poseStarted=true;poseAt=now;
 }
 void dropPose(Vm v){
  if(poseRequest)v(sub_82CF0E30,{v.text("dead")});
  poseRequest=poseStarted=false;
 }
 void track(Vm v){
  bodyMarker.ped=original.id;
  Session::radar(v,bodyMarker,.53f);
 }
 struct DriverState {
  Ref car{};
 };
 DriverState driver{};
 U lostSince=0,protectionAttempts=0;
 U refused=0,refusal=0,refusalAt=0;
 bool deny(Vm v,U h,U reason){
  const U now=v(GET_GAME_TIMER);
  if((h!=refused||reason!=refusal)&&(!refused||now-refusalAt>=750)){
   refused=h;refusal=reason;refusalAt=now;
   REXLOG_INFO("[body10] rejected={} reason={} type={}",h,reason,v(GET_PED_TYPE,{h}));
  }
  return false;
 }
 U transferAt=0,lossAt=0,bodyScan=0,lastMatch=0,fallAt=0,fallAttempts=0;
 bool controlLost=false,handoffRepaired=false,hadControl=false;
 // Never use the model alone to claim, delete or wake an actor.
 void auditBody(Vm v,U now){
  if(now-bodyScan<2000)return;
  bodyScan=now;
  U p=v.slot(16),match=0;
  U count=std::min(16u,v(GET_PED_NEARBY_PEDS,{host.id,p,~0u}));
  for(U i=0;i<count;i++){
   U other=v.read(p+4+i*4);
   if(other!=original.id&&other!=host.id&&v.exists(other)&&v(GET_ENTITY_MODEL,{other})==original.model){
    match=other;break;
   }
  }
  if(match!=lastMatch){
   REXLOG_INFO("[body10] original={} address={} host={} same_model={} mission={}",
    original.id,original.address,host.id,match,match?U(v(IS_ENTITY_A_MISSION_ENTITY,{match})&255):0u);
   lastMatch=match;
  }
 }
 bool lost=false;
 static bool atWheel(Vm v,U h,const Ref& car){
  return car.same(v)&&v(kGetPedInVehicleSeat,{car.id,~0u,0})==h&&
         v(kGetVehiclePedIsIn,{h,0})==car.id;
 }
 static Ref drivenCar(Vm v,U h){
  U car=v(kGetVehiclePedIsIn,{h,0});
  if(!car||!v.exists(car)||!(v(IS_ENTITY_A_VEHICLE,{car})&255)||
     (v(IS_ENTITY_A_MISSION_ENTITY,{car})&255)||(v(IS_ENTITY_DEAD,{car,0})&255))return {};
  auto r=Ref::get(v,car);
  return atWheel(v,h,r)?r:Ref{};
 }
 Vec home{},eye{},dir{},focus{},look{};
 U group=0,start=0,check=0,query=0,sent=0,ticket=0,observed=0;
 bool god=false,targetable=false,resting=false,returning=false,recovering=false;
 bool changedFall=false,downObserved=false;
 U downAt=0;
 bool dying=false;
 void collapse(Vm v,U h){
  if(!(v(RAGDOLL,{h,60000,60000,0,0,0,0})&255)&&!(v(kIsPedRagdoll,{h})&255))
    v(FORCE_FALL,{h});
 }
 void clearAim(){
  query=0;candidate={};vehicleAim={};mods::bodyButton.clear();
 }
 void reset(Vm v){dropPose(v);Session::unmark(v,bodyMarker);clearAim();*this={};}
 static bool live(Vm v,U h){
  return !(v(kIsPedInjured,{h})&255)&&!(v(FATAL,{h})&255)&&!(v(IS_ENTITY_DEAD,{h,0})&255);
 }
 bool legal(Vm v,U h,U current){
  if(!v.exists(h)||h==current||!(v(IS_ENTITY_A_PED,{h})&255)||!live(v,h))return false;
  if(h==original.id)return original.same(v)&&dist(v.pos(current),v.pos(h))<=5.f*5.f;
  if((v(IS_PED_A_PLAYER,{h})&255)||HeroModel(v.ctx,v.base,h))return deny(v,h,1);
  if(v(IS_ENTITY_A_MISSION_ENTITY,{h})&255)return deny(v,h,2);
  if(v(IS_PED_IN_GROUP,{h})&255)return deny(v,h,3);
  if(incapacitated(v,h))return deny(v,h,4);
  U hp=v(HEALTH,{h});
  if((v(PED_HUMAN,{h})&255)?hp<=105:hp<=1)return deny(v,h,5);
  if(v(kIsPedInAnyVehicle,{h,0})&255)return drivenCar(v,h).id!=0||deny(v,h,6);
  if(!(v(ON_FOOT,{h})&255)||(v(AIRBORNE,{h})&255))return deny(v,h,7);
  if(v(ATTACHED,{h})&255)return false;
  return true;
 }
 void aim(Vm v,U current,U now){
  Vec pos=Session::vectorOf(v,GET_GAMEPLAY_CAM_COORD,{}),rot=Session::vectorOf(v,GET_GAMEPLAY_CAM_ROT,{2});
  if(!Session::finite3(pos)||!Session::finite3(rot)){clearAim();return;}
  float a=rot[2]*.01745329252f,b=rot[0]*.01745329252f;
  Vec d{-std::sin(a)*std::cos(b),std::cos(a)*std::cos(b),std::sin(b)};
  U pressed=mods::bodyButton.request.exchange(0);
  if(candidate.id&&(now-observed>240||dist(d,look)>.0025f||dist(focus,pos)>4||
        !candidate.same(v)||(vehicleAim.id&&!atWheel(v,candidate.id,vehicleAim))||!legal(v,candidate.id,current)||dist(v.pos(current),v.pos(candidate.id))>150*150)){
   candidate={};mods::bodyButton.offer=0;
  }
  if(pressed&&pressed==ticket&&candidate.id){
   U h=candidate.id;clearAim();
   if(h==original.id)returning=true;
   else move(v,current,h,now);
   return;
  }
  if(query){
   bool hit=false;U h=0;float z=0;Vec p{};
   U state=v.result(query,hit,z,&h,&p);
   if(state==1&&now-sent<300)return;
   query=0;
   Ref car{};
   if(hit&&v.exists(h)&&(v(IS_ENTITY_A_VEHICLE,{h})&255)){
    car=Ref::get(v,h);
    h=v(kGetPedInVehicleSeat,{h,~0u,0});
    if(!h||!atWheel(v,h,car))hit=false;
   }
   if(hit&&now-sent<300&&dist(d,dir)<=.0025f&&dist(pos,eye)<=4&&Session::finite3(p)&&
      legal(v,h,current)&&dist(v.pos(current),v.pos(h))<=150*150){
    Ref r=Ref::get(v,h);
    if(!car.id)car=drivenCar(v,h);
    if(car.id!=vehicleAim.id||r.id!=candidate.id||r.address!=candidate.address||r.model!=candidate.model){
     if(!++ticket)++ticket;
    }
    vehicleAim=car;candidate=r;focus=pos;look=d;observed=now;
    mods::bodyButton.returnTicket=h==original.id?ticket:0;
    mods::bodyButton.offer=r.id?ticket:0;
   }else{candidate={};mods::bodyButton.offer=0;}
  }
  eye=pos;dir=d;sent=now;
  // Camera can be several metres behind the controlled actor. Enforce
  // 150 m between actors on both result and actual button edge.
  float length=150.f+std::min(20.f,std::sqrt(dist(pos,v.pos(current))));
  query=v(LOS_PROBE,{F(pos[0]),F(pos[1]),F(pos[2]),F(pos[0]+d[0]*length),
      F(pos[1]+d[1]*length),F(pos[2]+d[2]*length),511,current,7});
 }
 static void wanted(Vm v,U pl,U stars){
  if(stars&&stars<=5&&v(kGetPlayerWantedLevel,{pl})<stars){
   v(SET_PLAYER_WANTED_LEVEL,{pl,stars,0});v(SET_PLAYER_WANTED_LEVEL_NOW,{pl,0});
  }
 }
 // Only dispose of a confirmed former host after control has moved.
 static void discard(Vm v,Ref old){
  if(!old.same(v)||CurrentPed(v.ctx,v.base)==old.id)return;
  v(SET_BLOCKING_OF_NON_TEMPORARY_EVENTS,{old.id,0});
  if(v(HEALTH,{old.id})&&!(v(IS_ENTITY_DEAD,{old.id,0})&255))v(kSetEntityHealth,{old.id,0});
  Session::yieldToWorld(v,old.id);
 }
 void identity(Vm v){
  Character c{};c.ped=host.id;c.hero=original.id;c.group=group;
  ApplyIdentity(v.ctx,v.base,c);
 }
 // GIVE_WEAPON_TO_PED may add ammunition to weapons the recipient owns.
 // Reconcile totals after transfers, including shared ammo pools and DLC.
 static void inventory(Vm v,U from,U to){
  const U armour=v(kGetPedArmour,{to});
  CopyLoadout(v.ctx,v.base,from,to);
  if(v(kGetPedArmour,{to})!=armour)v(kSetPedArmour,{to,armour});
  auto reconcile=[&](U item){
   if(item&&item!=Joaat("WEAPON_UNARMED")&&item!=Joaat("OBJECT")&&
     (v(kHasPedGotWeapon,{from,item,0})&255)&&(v(kHasPedGotWeapon,{to,item,0})&255))
    v(SET_PED_AMMO,{to,item,v(kGetAmmoInPedWeapon,{from,item})});
  };
  for(auto slot:kWeaponSlots)reconcile(v(kGetPedWeapontypeInSlot,{from,Joaat(slot)}));
  if(g_dlc_weapon_data){
   U n=v(kGetNumDlcWeapons);
   for(U i=0;i<n;++i)if(v(kGetDlcWeaponData,{i,g_dlc_weapon_data})&255)reconcile(v.read(g_dlc_weapon_data+4));
  }
 }
 void move(Vm v,U from,U to,U now){
  bool first=!original.id;
  if(CurrentPed(v.ctx,v.base)!=from||!legal(v,to,from)||
     (first?(!HeroModel(v.ctx,v.base,from)||v(kIsPedInAnyVehicle,{from,0})&255):
        (!host.same(v)||!original.same(v)||host.id!=from)))return;
  Ref old=Ref::get(v,from),next=Ref::get(v,to);
  if(!old.id||!next.id)return;
  U pl=v(kPlayerId),stars=v(kGetPlayerWantedLevel,{pl});
  if(first){
   home=v.pos(from);if(!Session::finite3(home))return;
   god=v(GOD_MODE,{pl})&255;targetable=Targetable(v.ctx,v.base,from);
   group=v(kGetPedGroup,{from});
  }
  DriverState nextDriver{drivenCar(v,to)};
  if(!reserve(v,to))return;
  const U hp=v(HEALTH,{to}),armour=v(kGetPedArmour,{to});
  // Commit only after the unhooked player getter confirms the new actor.
  v(kChangePlayerPed,{pl,to,0,0});
  U actual=CurrentPed(v.ctx,v.base);
  wanted(v,pl,stars);
  if(actual!=to||!next.same(v)){
   if(actual!=to&&next.same(v))Session::yieldToWorld(v,to);
   return;
  }
  if(nextDriver.car.id&&!atWheel(v,to,nextDriver.car)){
   // TU27 can detach the newly controlled actor. Never displace another pilot.
   auto& car=nextDriver.car;
   if(car.same(v)&&!v(kGetPedInVehicleSeat,{car.id,~0u,0})&&!v(kGetVehiclePedIsIn,{to,0}))
    v(kSetPedIntoVehicle,{to,car.id,~0u});
   if(!atWheel(v,to,car)){
    v(kChangePlayerPed,{pl,from,0,0});wanted(v,pl,stars);
    if(CurrentPed(v.ctx,v.base)==from){
     Session::yieldToWorld(v,to);return;
    }
    returning=true;
   }
  }
  if(first){
   // TU27's character cheat takes ownership AFTER the switch. A live
   // player need not be a script-owned ped. Never claim it on refusal.
   v(kSetEntityAsMissionEntity,{from,1,1});
   if(!(v(IS_ENTITY_A_MISSION_ENTITY,{from})&255)){
    v(kChangePlayerPed,{pl,from,0,0});wanted(v,pl,stars);
    if(CurrentPed(v.ctx,v.base)==from){
     Session::yieldToWorld(v,to);return;
    }
    // The host is still the player. Keep both alive and retry recovery.
    original=old;host=next;driver=nextDriver;returning=true;return;
   }
   original=old;start=now;resting=false;track(v);
   v(kSetEntityInvincible,{from,1});v(kSetPedTargetable,{from,0});
   v(SET_BLOCKING_OF_NON_TEMPORARY_EVENTS,{from,1});
   v(kClearPedTasksImmediately,{from});
   v(LOAD_COLLISION,{from,1});
   changedFall=!(v(CAN_RAGDOLL,{from})&255);
   if(changedFall)v(ALLOW_FALL,{from,1});
   collapse(v,from);fallAt=now;fallAttempts=1;
  }
  host=next;
  transferAt=now;controlLost=handoffRepaired=hadControl=false;
  // Ambient tasks can survive CHANGE_PLAYER_PED. A hard clear on a pilot
  // unseats the actor, so only clear immediately for an on-foot handoff.
  v(SET_BLOCKING_OF_NON_TEMPORARY_EVENTS,{to,1});
  v(KEEP_TASK,{to,0});
  if(!nextDriver.car.id)v(kClearPedTasksImmediately,{to});
  else if(atWheel(v,to,nextDriver.car))v(CLEAR_PED_TASKS,{to});
  // Each body keeps its own condition, even if the player switch copied vitals.
  if(live(v,to)&&v(HEALTH,{to})){
   if(v(HEALTH,{to})!=hp)v(kSetEntityHealth,{to,hp});
   if(v(kGetPedArmour,{to})!=armour)v(kSetPedArmour,{to,armour});
  }
  identity(v);check=now;
  // The original is the persistent inventory. Animals never receive guns.
  if(!first&&(v(PED_HUMAN,{from})&255))inventory(v,from,original.id);
  if(v(PED_HUMAN,{to})&255)inventory(v,original.id,to);
  if(!first)discard(v,old);
  driver=nextDriver;
  REXLOG_INFO("[body] original={} host={} wanted={}",original.id,host.id,stars);
 }
 void wake(Vm v){
  U h=original.id;
  v(kFreezeEntityPosition,{h,0});v(kClearPedTasksImmediately,{h});
  if(changedFall)v(ALLOW_FALL,{h,0});
  v(SET_BLOCKING_OF_NON_TEMPORARY_EVENTS,{h,0});v(LOAD_COLLISION,{h,0});
  v(kSetPedTargetable,{h,U(targetable)});v(kSetEntityInvincible,{h,U(god)});
 }
 void finishReturn(Vm v){
  // Release the anchor exactly once. Retrying protection must never
  // restart the player's tasks or lock the character wheel indefinitely.
  if(!protectionAttempts)wake(v);
  else if(CurrentPed(v.ctx,v.base)==original.id)
   v(kSetEntityInvincible,{original.id,U(god)});
  if(original.same(v)&&CurrentPed(v.ctx,v.base)==original.id&&
     bool(v(GOD_MODE,{v(kPlayerId)})&255)!=god){
   v(kSetPlayerInvincible,{v(kPlayerId),U(god)});
   if(++protectionAttempts<6){recovering=true;return;}
   REXLOG_INFO("[body] protection unconfirmed for original={} requested={}",original.id,god);
  }
  reset(v);
 }
 // Leave WASTED, hospital location, penalties and respawn timing to the game.
 // Never transfer a dying player to the anchor or force a second death.
 bool hospital(Vm v,U current,bool playable){
  if(!v(HEALTH,{current})||(v(IS_ENTITY_DEAD,{current,0})&255)||(v(FATAL,{current})&255)){
   if(!dying){
    dying=true;returning=false;clearAim();Session::unmark(v,bodyMarker);
    REXLOG_INFO("[body] host died={} original={} awaiting native respawn",current,original.id);
   }
   return true;
  }
  if(!dying)return false;
  if(!playable||!live(v,current)||(v(WAITING_WORLD,{current})&255))return true;
  auto spawn=v.pos(current);
  if(!Session::finite3(spawn))return true;
  const U h=original.id;
  v(kChangePlayerPed,{v(kPlayerId),h,0,0});
  if(CurrentPed(v.ctx,v.base)!=h)return true;
  home=spawn;
  v(kSetEntityCoordsNoOffset,{h,F(spawn[0]),F(spawn[1]),F(spawn[2]),0,0,0});
  // The hospital revived our temporary shell. Removing that shell avoids
  // a second kill or corpse. Never claim a replacement or a story actor.
  if(host.same(v)&&!(v(IS_PED_A_PLAYER,{host.id})&255)&&!HeroModel(v.ctx,v.base,host.id)){
   v(SET_BLOCKING_OF_NON_TEMPORARY_EVENTS,{host.id,0});
   if(v(IS_ENTITY_A_MISSION_ENTITY,{host.id})&255)v(kDeletePed,{v.slot(host.id)});
  }
  host={};driver={};dying=false;
  REXLOG_INFO("[body] native respawn restored original={}",h);
  finishReturn(v);
  return true;
 }
 bool back(Vm v,const char* reason){
  if(!original.same(v))return false;
  if(CurrentPed(v.ctx,v.base)!=host.id)return false;
  REXLOG_INFO("[body12] return={} original={} host={} hp={}",reason,original.id,host.id,host.same(v)?v(HEALTH,{host.id}):0u);
  clearAim();returning=true;
  U pl=v(kPlayerId),stars=v(kGetPlayerWantedLevel,{pl});
  collision(v,home);
  v(kChangePlayerPed,{pl,original.id,0,0});
  wanted(v,pl,stars);
  if(CurrentPed(v.ctx,v.base)!=original.id)return false;
  if(host.same(v)&&(v(PED_HUMAN,{host.id})&255)&&live(v,host.id))
    inventory(v,host.id,original.id);
  U h=original.id;
  v(kFreezeEntityPosition,{h,1});v(kSetEntityInvincible,{h,1});
  v(kSetEntityCoordsNoOffset,{h,F(home[0]),F(home[1]),F(home[2]),0,0,0});
  Session::unmark(v,bodyMarker);discard(v,host);driver={};host={};
  REXLOG_INFO("[body] restored original={} wanted={}",h,stars);
  // Switch immediately, but do not drop the restored actor through an
  // unloaded world. Hard timeout also covers stalled collision requests.
  if(v(WAITING_WORLD,{h})&255){recovering=true;start=v(GET_GAME_TIMER);}
  else finishReturn(v);
  return true;
 }
 void maintain(Vm v,U current,U now,bool exit,bool playable,const char* stopReason="stop"){
  if(original.id){
   if(!original.same(v)){
    // A transient streaming miss must not orphan an invincible protagonist.
    if(!lost){
     lost=true;lostSince=now;clearAim();
     REXLOG_INFO("[body10] original unavailable={} host={}",original.id,host.id);
    }
    if(now-lostSince<2500&&!exit){collision(v,home);return;}
    // A story/script takeover must never kill an unrelated reused handle.
    if(current==host.id&&host.same(v))Store32(v.base,GlobalAddress(kHeroWatch),1);
    reset(v);return;
   }
   lost=false;
   if(recovering){
    if(current==original.id&&!exit&&now-start<3000&&(v(WAITING_WORLD,{original.id})&255)){
     collision(v,home);return;
    }
    finishReturn(v);return;
   }
   if(current!=host.id||!host.same(v)){
    if(current!=host.id&&host.same(v)){
     v(SET_BLOCKING_OF_NON_TEMPORARY_EVENTS,{host.id,0});
     Session::yieldToWorld(v,host.id);
    }
    if(current==original.id){
     host={};driver={};dying=false;finishReturn(v);
    }else{wake(v);reset(v);}
    return;
   }
   if(hospital(v,current,playable))return;
   if(returning||exit){back(v,exit?stopReason:"retry");return;}
   if(!live(v,current)){clearAim();return;}
   // Refresh the existing fall timer, never re-launch a settled body.
   // Only retry a rejected initial collapse and bound that retry window.
   const bool down=v(kIsPedRagdoll,{original.id})&255;
   if(down&&!poseStarted)v(KEEP_DOWN,{original.id});
   if(!resting){
    if(down){
     if(!downObserved){downAt=now;downObserved=true;}
     if(now-downAt>=1100&&!(v(AIRBORNE,{original.id})&255)){
      v(kFreezeEntityPosition,{original.id,1});resting=true;
      REXLOG_INFO("[body10] anchored={}",original.id);
     }
    }else if(!downObserved&&fallAttempts<4&&now-fallAt>=900){
     ++fallAttempts;fallAt=now;collapse(v,original.id);
    }else if(now-start>=4000&&!(v(AIRBORNE,{original.id})&255)){
     // A script or physics may deny ragdoll. Keep a stable return anchor.
     v(kFreezeEntityPosition,{original.id,1});resting=true;
    }
   }
   if(resting)settle(v,now);
   if(now-check>=250){
    check=now;identity(v);auditBody(v,now);track(v);
    v(kSetEntityInvincible,{original.id,1});
    const bool ui=v(kGetPauseMenuState)||(v(kIsPauseMenuActive)&255)||
      (v(kIsSystemUiBeingDisplayed)&255)||Global(kPhoneState)>3;
    const bool seat=driver.car.id&&atWheel(v,current,driver.car);
    const bool ambient=!seat&&((v(IN_SCENARIO,{current})&255)||(v(IS_PED_FLEEING,{current})&255));
    const bool disabled=!(v(kIsPlayerControlOn,{v(kPlayerId)})&255)||!(v(IS_PED_A_PLAYER,{current})&255);
    const bool stuck=!seat&&incapacitated(v,current);
    // An ordinary fall, getting up or a stale flee/scenario flag is not
    // loss of ownership. Do not carry its elapsed time into another state.
    if(ui||stuck){
     controlLost=false;handoffRepaired=false;
    }else if(disabled){
     if(!controlLost){controlLost=true;lossAt=now;handoffRepaired=false;}
     if(!handoffRepaired&&!seat&&now-lossAt>=500&&!(v(kIsPedInAnyVehicle,{current,0})&255)){
      v(kClearPedTasksImmediately,{current});handoffRepaired=true;
      v(SET_BLOCKING_OF_NON_TEMPORARY_EVENTS,{current,1});
     }
     if(now-lossAt>=2000){lossAt=now;handoffRepaired=false;}
    }else{
     controlLost=false;
     if(!ambient||(handoffRepaired&&now-lossAt>=1500))handoffRepaired=false;
     if(ambient&&!handoffRepaired&&now-transferAt>=500&&!(v(kIsPedInAnyVehicle,{current,0})&255)){
      v(kClearPedTasksImmediately,{current});
      v(SET_BLOCKING_OF_NON_TEMPORARY_EVENTS,{current,1});handoffRepaired=true;lossAt=now;
     }
     if(!ui&&!hadControl){
      hadControl=true;
      REXLOG_INFO("[body10] control host={} seat={} age={}",current,seat,now-transferAt);
     }
    }
   }
  }
  if(!playable||exit){clearAim();return;}
  aim(v,current,now);
  if(returning)back(v,"aim-confirm");
 }
};
struct Runtime {
 Spirit soul{};
 StandIn extra{};
 Hunter hunter{};
 StableWorld gate{};
 U frame=~0u;
 U update(Vm v,U ped,Id mod,bool wearing){
  if(mod==Id::Possession||ownBody())v(DISABLE_BUTTON,{0,kCharacterWheel,1});
  if(!mods::menuReady.load())return ped;
  if(!PersistentScript(v.ctx,v.base))return ped;
  U tick=v(GET_FRAME_COUNT);
  if(tick==frame)return ped;
  frame=tick;
  U now=v(GET_GAME_TIMER),pl=v(kPlayerId);
  const char* reason=(v(GET_MISSION_FLAG)&255)||ActiveMissionType()?"mission":
     MissionComing()?"mission-pending":SaveComing()?"save":(v(kIsCutscenePlaying)&255)?"cutscene":
     (v(kIsPlayerBeingArrested,{pl,1})&255)?"arrest":(v(kIsPlayerSwitchInProgress)&255)?"switch":nullptr;
  const bool stop=reason!=nullptr;
  bool playable=!stop&&!v(kGetPauseMenuState)&&(v(kIsPlayerPlaying,{pl})&255)&&(v(kIsPlayerControlOn,{pl})&255)&&
     !(v(kIsPauseMenuActive)&255)&&!(v(kIsSystemUiBeingDisplayed)&255)&&Global(kPhoneState)<=3;
  if(mod!=Id::Possession&&extra.twin.id)extra.release(v);
  if(mod==Id::Possession){
   if(ownBody()){
    extra.update(v,soul.original,ped,now,!stop&&!soul.dying&&
       (ped==soul.host.id||ped==soul.original.id)&&!wearing);
    soul.maintain(v,ped,now,stop,playable,reason);
    U h=CurrentPed(v.ctx,v.base);return h?h:ped;
   }
   if(extra.owner.id)extra.update(v,extra.owner,ped,now,!stop&&!wearing&&
       ped==extra.owner.id&&Spirit::live(v,ped));
   bool valid=!wearing&&HeroModel(v.ctx,v.base,ped)&&Spirit::live(v,ped)&&
     !(v(kIsPedInAnyVehicle,{ped,0})&255)&&playable;
   if(gate.allow(mod,ped,pl,now,valid)){
    soul.maintain(v,ped,now,false,true);
    if(ownBody()){gate={};MarkCheat(v.ctx,v.base);return soul.host.id;}
   }else soul.clearAim();
   return ped;
  }
  bool alive=Spirit::live(v,ped);
  if(stop||!alive){
   if(!alive&&hunter.man.id){
    REXLOG_INFO("[bounty] player down hunter={} killer={}",hunter.man.id,v(KILLER,{ped}));
   }
   hunter.stop(v);gate={};return ped;
  }
  if(!playable||v(GET_INTERIOR_FROM_ENTITY,{ped})){
   // Keep the same escort on foot in reachable interiors. Never spawn a replacement indoors.
   if(playable&&mod==Id::Guards&&hunter.man.same(v)&&
      !(v(kIsPedInjured,{hunter.man.id})&255)&&!(v(IS_PED_A_PLAYER,{hunter.man.id})&255)&&
      now-hunter.tick>=250){
    hunter.tick=now;
    auto h=v.pos(hunter.man.id),p=v.pos(ped);
    if(Session::finite3(h)&&Session::finite3(p))hunter.escort(v,ped,now,dist(h,p));
   }
   if(hunter.man.id)hunter.clearFires(v,now,false);
   return ped;
  }
  bool prior=gate.ready;
  if(gate.allow(mod,ped,pl,now,true)){
   if(!prior)MarkCheat(v.ctx,v.base);
   hunter.ally=mod==Id::Guards;
   hunter.update(v,ped,now);
  }
  return ped;
 }
 bool ownBody()const{return soul.original.id!=0;}
};
inline Runtime runtime;
}
