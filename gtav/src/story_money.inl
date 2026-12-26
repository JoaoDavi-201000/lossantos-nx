// Script thread only. Resolve the story owner before touching the save stat.
bool CreditStory(PPCContext& ctx,uint8_t* base,uint32_t ped,int amount){
 if(amount<=0||MissionComing()||SaveComing()||ActiveMissionType()||
    (Call(ctx,base,effects::GET_MISSION_FLAG,{})&255)||CurrentPed(ctx,base)!=ped)return false;
 auto& state=effects::persistent::runtime;
 uint32_t owner=ped;
 if(state.ownBody()){
  auto& soul=state.soul;
  effects::Vm vm{ctx,base};
  if(g_character.ped||soul.host.id!=ped||!soul.host.same(vm)||!soul.original.same(vm)||soul.recovering)return false;
  owner=soul.original.id;
 }else if(g_character.ped){
  if(g_character.ped!=ped||!g_character.hero)return false;
  owner=g_character.hero;
 }
 if(!(Call(ctx,base,kDoesEntityExist,{owner})&255))return false;
 auto hero=HeroModel(ctx,base,owner);
 const char* key=hero==Joaat("player_zero")?"SP0_TOTAL_CASH":
                 hero==Joaat("player_one")?"SP1_TOTAL_CASH":
                 hero==Joaat("player_two")?"SP2_TOTAL_CASH":nullptr;
 if(!key)return false;
 auto stat=Joaat(key),addr=Scratch(ctx);
 auto read=[&]()->int64_t{
  Store32(base,addr,~0u);
  if(!(Call(ctx,base,kStatGetInt,{stat,addr,~0u})&255))return -1;
  return int32_t(Load32(base,addr));
 };
 const auto before=read();
 if(before<0||before>=INT32_MAX)return false;
 const auto after=uint32_t(std::min<int64_t>(before+amount,INT32_MAX));
 if(!(Call(ctx,base,kStatSetInt,{stat,after,1})&255))return false;
 MarkCheat(ctx,base);
 const bool ok=read()==after;
 REXLOG_INFO("[cash] owner={} credit={} verified={}",key,after-before,ok);
 return ok; // Never retry an uncertain write.
}
