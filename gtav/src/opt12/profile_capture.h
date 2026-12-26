// Adapted for lossantos-nx, see NOTICE-NX.
// banjo-nx: profile collection of the PGO-instrumented Switch build (LSNX_PGO=generate), see profile_capture.cpp.
// From sa2-nx (app/src/sa2_pgo.h, GPL-3.0, same project family). In every other build these do nothing.

#pragma once

namespace gtav::pgo {

#if !defined(LSNX_PGO_GENERATE)
inline unsigned DumpSequence(){return 0;}

inline void Start() {}
inline void DumpNow() {}
inline void Stop() {}
#else
// Odd while a dump is active. Changes even for a failed write.
unsigned DumpSequence();
// Picks this session's file (pgo/lossantos_<tag>_<N>.stream next to the executable) and starts the 2-minute dumps.
void Start();
// Writes every count so far to this session's file (the whole session each time, replacing the previous dump).
void DumpNow();
// The last dump, then the dump thread ends.
void Stop();
#endif

}  // namespace gtav::pgo
