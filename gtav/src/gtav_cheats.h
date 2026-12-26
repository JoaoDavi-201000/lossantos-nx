#pragma once
#include <rex/ppc.h>
#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>
namespace gtav::cheats {
uint32_t ScriptUpdate(PPCContext&,uint8_t*,uint32_t);
}
