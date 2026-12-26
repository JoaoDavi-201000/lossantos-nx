#pragma once
#include "pause_route.h"
namespace pause2 {
// A guest label request also occurs on the first build of the list, before
// any navigation callback. It confers no permission to edit preferences.
inline std::atomic_bool layoutBuilt{false},bodyBright{false};
inline std::atomic<uint64_t> staticRows{0};
// Closing the pause can leave the old guest page alive for a fade. Only
// suppress drawing. This is never consulted by the input or CFG paths.
inline std::atomic_bool leavingPause{false},settingsHeader{false};
inline uint64_t visibleRows(){
 if(leavingPause.load())return 0;
 const auto live=visualControls();
 return live?live:staticRows.load();
}
inline bool paintRows(uint64_t snapshot){
 return snapshot&&!otherSettings.load()&&!backRequested.load()&&snapshot==visibleRows();
}
}
