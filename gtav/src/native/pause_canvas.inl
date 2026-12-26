#include <cstring>
#include "../pause_layout.h"
#include "../mod_icons.h"
#include "../switch_layout.h"
#include "../gyro_settings.h"
#include "../pause_route.h"
#if defined(__SWITCH__)
#include <switch.h>
#endif
namespace gtav::pause {
static std::vector<std::pair<uint32_t,int>> storySlots;
static void RegisterStoryIcons(ImGuiIO& io){
 auto* atlas=io.Fonts;
 storySlots.clear();
 for(const auto& item:book.Copy())if(item.icon){
  ImFontAtlasRect r;
  int slot=atlas->AddCustomRect(48,48,&r);
  if(slot<0||!atlas->TexData||atlas->TexData->BytesPerPixel!=4)continue;
  for(int y=0;y<48;y++)
   std::memcpy(atlas->TexData->GetPixelsAt(r.x,r.y+y),item.icon->data()+48*y,48*4);
  atlas->TexPixelsUseColors=true;
  storySlots.emplace_back(item.a.id,slot);
 }
}
// The backend uploads the atlas once. Keep IDs, not UVs, across repacks.
static std::array<ImFontAtlasRectId,mods::count> modSlots{};
static void RegisterModIcons(ImGuiIO& io){
 using namespace mods::art;
 auto* atlas=io.Fonts;
 modSlots.fill(-1);
 for(unsigned i=0;i<modSlots.size();++i){
  ImFontAtlasRect r;
  auto slot=atlas->AddCustomRect(side,side,&r);
  if(slot<0||!atlas->TexData||atlas->TexData->BytesPerPixel!=4)continue;
  for(int y=0;y<side;++y)
   std::memcpy(atlas->TexData->GetPixelsAt(r.x,r.y+y),pixels[i]+side*y,side*4);
  atlas->TexPixelsUseColors=atlas->TexData->UseColors=true;
  modSlots[i]=slot;
 }
}
static ImFont* contentFont=nullptr;
static void RegisterContentFont(ImGuiIO& io){
#ifdef __SWITCH__
 // Keep the shared mapping alive while this atlas exists. Rasterize only used glyphs.
 static ImVector<ImWchar> ranges;
 if(!ranges.Size){
  ImFontGlyphRangesBuilder b;
  static const ImWchar latin[]={32,383,0x400,0x45f,0};
  b.AddRanges(latin);
  auto add=[&](std::string_view s){b.AddText(s.data(),s.data()+s.size());};
  for(auto& row:storyUI)for(auto t:row)add(t);
  for(const auto& row:gtav::mods::words)for(auto t:row)add(t);
  for(auto& item:book.Copy()){add(item.a.name);add(item.locked);add(item.a.detail);}
  for(auto& r:kNpcNames)for(auto s:r.names)add(s);
  for(auto& r:cheatLabels)for(auto s:r.names)add(s);
  for(auto s:kSwitchCharacter)add(s);
  for(unsigned l=1;l<=12;l++){
   for(auto word:gtav::gyro::words(l))add(word);
   add(gtav::layout::Label(l,true));add(gtav::layout::Label(l,false));
   for(unsigned k=0;k<unsigned(TextKey::Count);k++)add(LocalizedText(TextKey(k),l));
   for(auto r:GraphicsRows())for(auto c:GraphicsChoices(r.id))add(GraphicsChoiceText(c,l));
  }
  b.BuildRanges(&ranges);
 }
 static const bool mapped=R_SUCCEEDED(plInitialize(PlServiceType_User));
 if(!mapped)return;
 for(auto id:{PlSharedFontType_Standard,PlSharedFontType_KO,PlSharedFontType_ChineseSimplified,PlSharedFontType_ChineseTraditional}){
  PlFontData data{};
  if(R_FAILED(plGetSharedFontByType(&data,id))||!data.address||!data.size)continue;
  ImFontConfig cfg;
  cfg.FontDataOwnedByAtlas=false;
  cfg.MergeMode=contentFont!=nullptr;
  cfg.OversampleH=cfg.OversampleV=1;
  auto* f=io.Fonts->AddFontFromMemoryTTF(data.address,data.size,20,&cfg,ranges.Data);
  if(!contentFont)contentFont=f;
 }
#endif
}
struct PauseCanvas {
 ImDrawList* dl;
 float sx,sy;
 // Only modify vertices appended by this panel. Covers icons and AA fringes too.
 template<class Paint> void layer(bool bright,Paint paint){
  int first=dl->VtxBuffer.Size;
  paint();
  if(bright)return;
  for(int i=first;i<dl->VtxBuffer.Size;++i){
    auto& col=dl->VtxBuffer[i].col;
    unsigned a=(col>>IM_COL32_A_SHIFT)&255;
    col=(col&~IM_COL32_A_MASK)|(((a+1)/2)<<IM_COL32_A_SHIFT);
  }
 }
 void panel(const View& v){layer(v.focused,[&]{DrawContent(*this,v);});}
 ImVec2 pt(float x,float y){return {x*sx,y*sy};}
 ImU32 ink(bool selected){return selected?IM_COL32(14,14,14,255):IM_COL32_WHITE;}
 void rect(float x,float y,float w,float h,int style){
  dl->AddRectFilled(pt(x,y),pt(x+w,y+h),style==1?IM_COL32_WHITE:IM_COL32(0,0,0,style==2?210:176));
 }
 void text(float x,float y,std::string_view s,float px,float limit,int align,bool selected){
  if(s.empty())return;
  auto* font=contentFont?contentFont:ImGui::GetFont();
  auto start=s.data(),end=start+s.size();
  float size=px*sy;
  float width=font->CalcTextSizeA(size,1e6f,0,start,end).x;
  if(width>limit*sx){size*=limit*sx/width;width=limit*sx;}
  dl->AddText(font,size,{x*sx-width*(align+1)*.5f,y*sy-size*.5f},ink(selected),start,end);
 }
#include "story_canvas.inl"
 void modTitle(float x,float y,std::string_view s,bool sel){
  // Shared system fonts have no separate bold face in this backend.
  text(x,y,s,18,475,0,sel);
  text(x+1.f/sx,y,s,18,475,0,sel);
 }
 void modIcon(float x,float y,mods::Id id){
  unsigned index=unsigned(id)-1;
  if(index>=modSlots.size())return;
  auto* atlas=ImGui::GetIO().Fonts;
  ImFontAtlasRect r;
  if(modSlots[index]>=0&&atlas->GetCustomRect(modSlots[index],&r)){
   dl->AddImage(atlas->TexRef,pt(x,y),pt(x+46,y+46),r.uv0,r.uv1,IM_COL32_WHITE);
  }else{
   // Low-memory fallback only. Preserve the source opacity and row budget.
   using namespace mods::art;
   for(int j=0;j<16;j++)for(int i=0;i<16;i++){
    auto rgba=pixels[index][(j*4+2)*side+i*4+2];
    if(rgba>>24)dl->AddRectFilled(pt(x+i*2.875f,y+j*2.875f),pt(x+(i+1)*2.875f,y+(j+1)*2.875f),rgba);
   }
  }
 }
 void toggle(float x,float y,bool on,bool locked,bool selected){
  auto bg=locked?IM_COL32(100,100,100,145):on?IM_COL32(16,143,90,255):IM_COL32(105,105,105,255);
  dl->AddRectFilled(pt(x,y-9),pt(x+52,y+9),bg,9*sy);
  dl->AddCircleFilled(pt(x+(on?42:10),y),7*sy,locked?IM_COL32(170,170,170,255):IM_COL32_WHITE);
  if(selected)dl->AddRect(pt(x-1,y-10),pt(x+53,y+10),ink(true),10*sy);
 }
 void arrow(float x,float y,int sign,bool selected){
  dl->AddTriangleFilled(pt(x+5*sign,y),pt(x-5*sign,y-7),pt(x-5*sign,y+7),ink(selected));
 }
 void key(float right,float y,std::string_view k,std::string_view label,float maxw,bool sel){
  auto* f=contentFont?contentFont:ImGui::GetFont();
  auto w=std::min(maxw-36,f->CalcTextSizeA(14*sy,1e6f,0,label.data(),label.data()+label.size()).x/sx);
  float x=right-w-19;
  float half=k.size()==1?9:14;
  dl->AddRectFilled(pt(x-half,y-9),pt(x+half,y+9),sel?ink(true):IM_COL32(235,235,235,255),9*sy);
  text(x,y,k,12,half*2-4,0,!sel);
  text(right,y,label,14,maxw-36,1,sel);
 }
};
}
