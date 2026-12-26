// Called once after the runtime has restored this user's unlock timestamps.
extern "C" void gtav_story_ready(rex::system::KernelState* kernel,unsigned language){
 using namespace rex::system;
 const auto db=kernel->title_xdbf();
 std::vector<StoryItem> rows;
 if(!db.is_valid()){book.Load({});return;}
 auto lang=db.GetExistingLanguage(static_cast<XLanguage>(language>=1&&language<=12?language:1));
 auto lookup=[&](uint16_t id){
   auto t=db.GetStringTableEntry(lang,id);
   if(t.empty())t=db.GetStringTableEntry(XLanguage::kEnglish,id);
   return t;
 };
 unsigned points=0,art=0;
 for(const auto& e:db.GetAchievements()){
   const auto name=db.GetStringTableEntry(XLanguage::kEnglish,e.label_id);
   const uint32_t id=e.id;
   if(!id||!CampaignName(name)||std::any_of(rows.begin(),rows.end(),[&](auto& r){return r.a.id==id;}))continue;
   StoryItem item;
   item.a={id,lookup(e.label_id),lookup(e.description_id),kernel->GetAchievementUnlockTime(id),e.gamerscore,e.image_id};
   item.locked=lookup(e.unachieved_id);
   if(item.a.image){
    const auto block=db.GetEntry(rex::system::util::XdbfSection::kImage,item.a.image);
    if(block && block.size<=1024*1024){
     int w=0,h=0;
     const auto bytes=rex::ui::DecodeImageRGBA(block.buffer,block.size,w,h);
     if(w>0&&h>0&&w<=1024&&h<=1024&&bytes.size()==size_t(w*h*4)){
      auto pixels=std::make_shared<Art>();
      for(int y=0;y<48;y++)for(int x=0;x<48;x++){
       auto index=((y*h/48)*w+x*w/48)*4;
       std::memcpy(&(*pixels)[y*48+x],bytes.data()+index,4);
      }
      item.icon=pixels;++art;
     }
    }
   }
   points+=item.a.points;
   rows.push_back(std::move(item));
 }
 REXLOG_INFO("[story] {} campaign achievements, {} G, {} icons",rows.size(),points,art);
 if(rows.size()!=32||points!=665)REXLOG_WARN("[story] verify TU27 campaign catalog against 32 / 665 G");
 book.Load(std::move(rows));
}
extern "C" bool gtav_story_handles(uint32_t id){
 std::lock_guard lock(book.lock);
 return std::any_of(book.items.begin(),book.items.end(),[&](auto& r){return r.a.id==id;});
}
extern "C" void gtav_story_earned(uint32_t id,uint64_t time){book.Earn(id,time);}
