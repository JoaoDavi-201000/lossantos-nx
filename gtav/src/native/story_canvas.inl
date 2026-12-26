 void progress(float x,float y,float w,float h,float ratio){
  dl->AddRectFilled(pt(x,y),pt(x+w,y+h),IM_COL32(135,135,135,255));
  if(ratio>0)dl->AddRectFilled(pt(x,y),pt(x+w*ratio,y+h),IM_COL32(126,198,232,255));
 }
 void state(float x,float y,bool got,bool sel){
  if(got){
   auto col=IM_COL32(0,166,139,255);
   dl->AddLine(pt(x-10,y),pt(x-3,y+6),col,4*sy);
   dl->AddLine(pt(x-3,y+6),pt(x+10,y-7),col,4*sy);
  }else{
   auto col=sel?ink(true):IM_COL32(190,190,190,255);
   dl->AddRect(pt(x-6,y-11),pt(x+6,y+3),col,6*sy,0,2*sy);
   dl->AddRectFilled(pt(x-9,y-1),pt(x+9,y+12),col,2*sy);
  }
 }
 void art(float x,float y,const StoryItem& item,bool got,bool sel){
  const auto tl=pt(x,y),br=pt(x+41,y+41);
  dl->AddRectFilled(tl,br,IM_COL32(37,37,37,255));
  if(!item.icon){state(x+20,y+20,got,false);return;}
  auto* atlas=ImGui::GetIO().Fonts;
  for(auto [id,slot]:storySlots)if(id==item.a.id){
   ImFontAtlasRect r;
   if(atlas->GetCustomRect(slot,&r)){
    dl->AddImage(atlas->TexRef,tl,br,r.uv0,r.uv1,got?IM_COL32_WHITE:IM_COL32(120,120,120,255));
    return;
   }
  }
  // Early atlas upload or atlas exhaustion. Bound fallback geometry to 24x24 per row.
  for(int j=0;j<24;++j)for(int i=0;i<24;++i){
   auto rgba=(*item.icon)[j*96+i*2];
   if(!got)rgba=((rgba&0xfefefe)>>1)|(rgba&0xff000000);
   dl->AddRectFilled(pt(x+1+1.625f*i,y+1+1.625f*j),pt(x+2.625f+1.625f*i,y+2.625f+1.625f*j),rgba);
  }
 }
