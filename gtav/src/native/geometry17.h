#pragma once
#include "geometry_fix.h"
#include <cstring>
namespace gtav::native {
inline uint32_t Geometry17Vin(uint64_t vs){
 return vs==0xBC8CC712E1FF9E09ull?0xF017u:vs==0x18F91D44E106E26Aull?0xC001u:
 vs==0xF303F5C164D8201Dull?0xE001u:0u;
}
enum class G17Action:uint8_t { Reject, Ignore, Pad };
inline G17Action Geometry17Plan(int mode,uint32_t vin,uint32_t main,uint32_t aux,bool onlyTwo){
 if(mode<4||mode>6||!onlyTwo||!aux||!vin||(main&aux)||(main&0xC001u)!=0xC001u)return G17Action::Reject;
 if(mode!=5 && !(aux&vin))return G17Action::Ignore;
 // Never synthesize a position, skin weight, bone index, normal, tangent or base color.
 if(mode!=4 && !(aux&vin&~0x2000u))return G17Action::Pad;
 return G17Action::Reject;
}
template<class Convert> inline bool Geometry17Upload(uint8_t* out,uint64_t capacity,uint32_t stride,uint32_t count,Convert convert){
 if(!out||!stride||stride>256||count!=195||capacity!=1321ull*stride)return false;
 std::memset(out,0,size_t(capacity));convert(out);return true;
}
}
