#pragma once
// Budget from the AArch64 caller slices. Default to the original implementation
// where code size or host timings did not support an unconditional substitution.
#ifndef CORE3_FORCE_ALL
#define CORE3_DISABLE_LOCAL
#define CORE3_DISABLE_83234E90
#define CORE3_DISABLE_8356EEA8
#define CORE3_DISABLE_822F35F0
#endif
namespace core3 {
uint64_t shared_82F35DE8(PPCContext&,uint8_t*,uint64_t,uint64_t);
uint64_t shared_83643D70(PPCContext&,uint8_t*,uint64_t,uint64_t);
}
