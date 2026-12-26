#pragma once
#include <array>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string_view>
namespace gtav::prefs {
namespace fs=std::filesystem;
inline constexpr char filename[]="lossantos-nx.cfg";
struct Values {
 unsigned mod=0,swap=0,gyro=20,subtitle=0,radar=0,rumble=10;
 bool operator==(const Values&)const=default;
};
inline std::mutex lock;
inline bool motionValid(unsigned v){
 unsigned sensitivity=(v>>2)&15;
 return v<=255&&(v&3)<3&&sensitivity>=1&&sensitivity<=10;
}
inline unsigned sanitize(unsigned id){return id<=16&&id!=10&&id!=13?id:0;}
inline int kind(const fs::path& p){
 std::error_code ec;auto s=fs::symlink_status(p,ec);
 if(s.type()==fs::file_type::not_found)return 0;
 return !ec&&fs::is_regular_file(s)?1:-1;
}
inline std::string bytes(const fs::path& p){
 if(kind(p)!=1)return {};
 char b[19]{};std::ifstream f(p,std::ios::binary);
 f.read(b,sizeof b);
 if(!f.eof()||f.bad())return {};
 return {b,size_t(f.gcount())};
}
inline bool decode(const fs::path& path,Values& v){
 auto b=bytes(path);
 const bool old=b.size()==12&&!b.compare(0,6,"LSNX1:");
 if(!old&&(b.size()!=18||b.compare(0,6,"LSNX2:")))return false;
 const int n=old?3:6;
 for(int i=6;i<6+n;i++)if((unsigned char)(b[i]^b[i+n])!=255)return false;
 Values next{(unsigned char)b[6],(unsigned char)b[7],(unsigned char)b[8]};
 if(!old){next.subtitle=(unsigned char)b[9];next.radar=(unsigned char)b[10];next.rumble=(unsigned char)b[11];}
 if(next.subtitle>2||next.radar>2||next.rumble>10)return false;
 if(next.mod>16||next.swap>1||!motionValid(next.gyro))return false;
 next.mod=sanitize(next.mod);v=next;return true;
}
inline Values importLegacy(const fs::path& dir,bool fallback){
 Values v{0,unsigned(fallback),20};
 for(auto name:{"mods.cfg","mods.cfg.bak"}){
  auto b=bytes(dir/name);
  if((b.size()!=7&&b.size()!=8)||b.compare(0,6,"MODS1=")||
      (b.size()==8&&b[6]=='0')||b.find_first_not_of("0123456789",6)!=std::string::npos)continue;
  unsigned id=b.size()==7?b[6]-'0':10*(b[6]-'0')+b[7]-'0';
  if(id<=16){v.mod=sanitize(id);break;}
 }
 for(auto name:{"switch-buttons.cfg","switch-buttons.cfg.bak"}){
  auto b=bytes(dir/name);
  if(b=="SWPAD1:1"||b=="SWPAD1:0"){v.swap=b[7]-'0';break;}
 }
 for(auto name:{"switch-gyro.cfg","switch-gyro.cfg.bak"}){
  auto b=bytes(dir/name);
  if(b.size()==8&&!b.compare(0,6,"NXGY1:")&&(unsigned char)(b[6]^b[7])==255&&
      motionValid((unsigned char)b[6])){v.gyro=(unsigned char)b[6];break;}
 }
 return v;
}
inline bool eraseRegular(const fs::path& path){
 int type=kind(path);std::error_code ec;
 return !type||(type==1&&fs::remove(path,ec)&&!ec);
}
// All disk transactions are serialized. Legacy inputs are never modified.
inline bool write(const fs::path& path,const Values& v){
 if(path.empty()||v.subtitle>2||v.radar>2||v.rumble>10||v.swap>1||sanitize(v.mod)!=v.mod||!motionValid(v.gyro))return false;
 auto tmp=path,bak=path;tmp+=".tmp";bak+=".bak";
 int old=kind(path);
 if(old<0||kind(bak)!=0||!eraseRegular(tmp))return false;
 std::ofstream f(tmp,std::ios::binary|std::ios::trunc);
 f.write("LSNX2:",6);
 for(unsigned mask:{0u,255u})for(unsigned x:{v.mod,v.swap,v.gyro,v.subtitle,v.radar,v.rumble})f.put(char(x^mask));
 f.close();Values check;
 if(!f||!decode(tmp,check)||check!=v){eraseRegular(tmp);return false;}
 std::error_code ec;
 if(old){fs::rename(path,bak,ec);if(ec){eraseRegular(tmp);return false;}}
 fs::rename(tmp,path,ec);
 if(ec||!decode(path,check)||check!=v){
  if(!ec)eraseRegular(path);
  if(old)fs::rename(bak,path,ec);
  eraseRegular(tmp);return false;
 }
 if(old)eraseRegular(bak);
 return true;
}
inline bool recover(const fs::path& path,Values& v){
 auto bak=path,tmp=path;bak+=".bak";tmp+=".tmp";
 if(decode(path,v)){
  eraseRegular(bak);eraseRegular(tmp);return true;
 }
 for(const auto& p:{bak,tmp}){
  Values candidate;
  if(!decode(p,candidate))continue;
  v=candidate;
  std::error_code ec;
  if(eraseRegular(path)){
   fs::rename(p,path,ec);
   if(!ec){Values verify;if(decode(path,verify)&&verify==v)eraseRegular(p==bak?tmp:bak);}
  }
  return true;
 }
 return false;
}
inline Values load(const fs::path& path,bool fallback=false,bool* persisted=nullptr){
 std::lock_guard guard(lock);Values v;
 if(!recover(path,v)){
  v=importLegacy(path.parent_path(),fallback);
  if(kind(path)>=0&&eraseRegular(fs::path(path).concat(".bak")))write(path,v);
 }
 if(persisted){Values check;*persisted=decode(path,check)&&check==v;}
 return v;
}
template<class Fn> inline bool change(const fs::path& path,Fn edit){
 if(path.empty())return false;
 std::lock_guard guard(lock);Values v,verify;
 if(!recover(path,v)||!decode(path,verify)||verify!=v)return false;
 edit(v);return verify==v||write(path,v);
}
}
