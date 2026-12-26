#include "pause_switch_mount.h"
#include <rex/runtime.h>
#include <rex/filesystem/vfs.h>
#include <rex/system/xmemory.h>
#include <rex/logging.h>
#include <cstring>
#include <fstream>
#include <filesystem>
#include <memory>
#include <string>
#include <system_error>
#include <utility>

namespace gtav::pause {
bool MountPauseMenuCopy(rex::Runtime& runtime) {
  namespace fs = std::filesystem;
  // game: is registered by Runtime. The XML and the guest literal must use
  // that same device. Reject partial, stale or rail-only candidates.
  const auto folder=runtime.game_data_root()/"jjmenu";
  const auto file=folder/"pausemenu.xml";
  auto* vfs=runtime.file_system();
  std::error_code ec;
  if(!vfs || runtime.game_data_root().empty() ||
     !fs::is_directory(fs::symlink_status(folder,ec)) || ec ||
     !fs::is_regular_file(fs::symlink_status(file,ec)) || ec)return false;
  const auto size=fs::file_size(file,ec);
  if(ec || !size || size>4*1024*1024)return false;
  const auto* entry=vfs->ResolvePath(kLoosePauseMenuPath);
  if(!entry || entry->size()!=size)return false;
  std::ifstream f(file,std::ios::binary);
  std::string xml(size,0);
  if(!f.read(xml.data(),size))return false;
  for(auto id:{"JJGFX_TAB","JJGFX_BODY","JJGFX_FOCUS","JJCH_TAB","JJCH_BODY","JJCH_FOCUS","JJBTN_LAYOUT","JJBTN_SWAP","JJGY_MODE","JJGY_ACT1","JJGY_SENS","JJGY_ACT2","JJGY_INVX","JJGY_ACT3","JJGY_INVY","JJGY_ACT4","JJAC_TAB","JJAC_BODY","JJAC_FOCUS","JJMD_TAB","JJMD_BODY","JJMD_FOCUS"}){
    const auto token=std::string(">")+id+"<";
    const auto pos=xml.find(token);
    if(pos==std::string::npos || xml.find(token,pos+1)!=std::string::npos)return false;
  }
  for(auto id:{"JJRESET","JJSAVE","JJOK","JJFILTER","IB_BACK","IB_SELECT","HUD_INPUT1C"}){
    auto key=std::string("<hButtonHash>")+id+"</hButtonHash>";
    if(xml.find(key)==std::string::npos)return false;
  }
  return true;
}
bool RedirectVerifiedPauseMenu(rex::Runtime& runtime) {
  if(!MountPauseMenuCopy(runtime))return false;
  // The TU27 reference points here. Check the complete original literal and
  // the resolved replacement before writing anything to the mapped image.
  constexpr uint32_t addr = 0x820096E4;
  constexpr uint32_t page = 0x82009000;
  constexpr char original[] = "common:/data/ui/pausemenu.xml";
  constexpr char replacement[] = "game:/jjmenu/pausemenu.xml";
  static_assert(sizeof(replacement) <= sizeof(original));
  auto* vfs = runtime.file_system();
  auto* memory = runtime.memory();
  if (!vfs || !memory) return false;
  const auto* entry = vfs->ResolvePath("game:\\jjmenu\\pausemenu.xml");
  if (!entry || entry->size() == 0 || entry->size() > 4 * 1024 * 1024) return false;
  auto* heap = memory->LookupHeap(addr);
  uint32_t rights = 0;
  if (!heap || !heap->QueryProtect(addr,&rights) ||
      !(rights & rex::memory::kMemoryProtectRead)) return false;
  auto* bytes = memory->TranslateVirtual<char*>(addr);
  if (!bytes || std::memcmp(bytes,original,sizeof(original)) != 0) return false;
  if (!heap->Protect(page,0x1000,rex::memory::kMemoryProtectRead |
                                   rex::memory::kMemoryProtectWrite)) return false;
  std::memset(bytes,0,sizeof(original));
  std::memcpy(bytes,replacement,sizeof(replacement));
  if (!heap->Protect(page,0x1000,rights)) {
    std::memcpy(bytes,original,sizeof(original));
    (void)heap->Protect(page,0x1000,rights);
    REXLOG_WARN("[pause] could not restore the menu path page protection");
    return false;
  }
  return true;
}
}  // namespace gtav::pause
