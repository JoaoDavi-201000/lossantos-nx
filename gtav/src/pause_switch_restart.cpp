#include "pause_switch_restart.h"
#include <switch.h>

namespace gtav::pause {
bool RequestOwnedApplicationRestart(std::uint64_t expected_program_id) {
  if (!expected_program_id || !hosversionAtLeast(5,0,0))
    return false;
  if (appletGetAppletType() != AppletType_Application)
    return false;  // Never return a live GTA runtime to hbloader.
  u64 current_program_id = 0;
  if (R_FAILED(svcGetInfo(&current_program_id,InfoType_ProgramId,CUR_PROCESS_HANDLE,0)) ||
      current_program_id != expected_program_id)
    return false;  // Also rejects title takeover or another host application.
  return R_SUCCEEDED(appletRestartProgram(nullptr,0));
}
}  // namespace gtav::pause
