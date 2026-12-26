#pragma once
#include <array>
#include <cstdint>
namespace gtav::native {
// Known GPU-written FP16 state maps observed in the original port logs.
// Guest texture 29=16_16_16_16_EXPAND, 32=16_16_16_16_FLOAT.
constexpr bool V103StateShape(uint32_t w,uint32_t h,uint32_t format) {
 return (format==29||format==32)&&((w==80&&h==45)||(w==32&&(h==512||h==32)));
}
constexpr uint32_t V103StorageEndian(bool state,uint32_t texture_endian,uint32_t fetch_endian) {
 return (state?texture_endian:fetch_endian)&3u;
}
struct V103ResolveNote {uint32_t base=0;uint64_t serial=0,extent=0;};
struct V103ResolveNotes {
 std::array<V103ResolveNote,32> notes{};
 uint32_t next=0;
 void Publish(uint32_t base,uint64_t serial,uint64_t extent) {
   for(auto& note:notes)if(note.base==base){note.serial=serial;note.extent=extent;return;}
   notes[next]={base,serial,extent};next=(next+1)%notes.size();
 }
};
}
