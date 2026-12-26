#pragma once
#include <cstdint>
#include <rex/ppc/context.h>
namespace gtav {
bool FastTree(PPCContext&,uint8_t*,uint64_t,uint64_t,uint64_t,bool,uint64_t&);
bool TryNative834260A0(PPCContext&,uint8_t*);
namespace rates {
using Original=void(*)(PPCContext&,uint8_t*);
void Cascade(PPCContext&,uint8_t*,Original);
void Reflection(PPCContext&,uint8_t*,Original);
bool SkipCube();
bool SkipMap(uint32_t);
void Clamp(uint8_t*,uint32_t);
}
}
namespace gtav {
bool Constants(PPCContext&,uint8_t*,bool);
bool Ramp(PPCContext&,uint8_t*);
}
