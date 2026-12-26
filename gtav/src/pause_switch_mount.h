#pragma once
#include <string_view>
namespace rex { class Runtime; }
namespace gtav::pause {
inline constexpr std::string_view kLoosePauseMenuPath = "game:\\jjmenu\\pausemenu.xml";
// Check the staged XML on the existing game: mount.
// Does not redirect any original game asset by itself.
bool MountPauseMenuCopy(rex::Runtime& runtime);
// Explicit native TU27 test path. Only a completed, separately staged UI XML
// should be placed here; a diagnostic XML must never use this filename.
void SetNativePauseLabelsEnabled(bool ready);
bool RedirectVerifiedPauseMenu(rex::Runtime& runtime);
}
