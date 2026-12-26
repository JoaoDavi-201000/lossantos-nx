#pragma once
#include <cstdint>
extern float LodThreshold(unsigned site, uint32_t object, uint32_t offset, float factor,
                          float units, float margin, float native);
extern void LodCapture(uint64_t frame);
extern void LodRecordState(const uint8_t* state, uint32_t before_flags);
extern void LodTransition(unsigned site, uint32_t object, uint32_t table_offset,
                          float native, float adjusted, float metric);
