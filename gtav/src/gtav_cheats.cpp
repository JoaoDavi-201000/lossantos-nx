// Adapted from LoLrD/gtav-nx 1fe678f, GPLv3. See NOTICE-NX. Original game codes and NPCs only.
#include "gtav_cheats.h"

#include "gtav_script_call.h"

#include <rex/logging.h>
#include <rex/system/kernel_state.h>

#include <algorithm>
#include <atomic>
#include <bit>
#include <cmath>
#include <cstring>
#include <iterator>
#include <limits>
#include <sstream>
#include <string_view>
#include <utility>

REX_EXTERN(sub_82CE4528);
REX_EXTERN(sub_824F5DF8);
REX_EXTERN(sub_82C9BAF0);
REX_EXTERN(sub_82C6DB48);
REX_EXTERN(sub_82C76970);
REX_EXTERN(sub_82C77D10);
REX_EXTERN(sub_82C77D60);
REX_EXTERN(sub_82C78AA0);
REX_EXTERN(sub_82C7A988);
REX_EXTERN(sub_82C7B318);
REX_EXTERN(sub_82C80038);
REX_EXTERN(sub_82C80458);
REX_EXTERN(sub_82C808C8);
REX_EXTERN(sub_82C816E0);
REX_EXTERN(sub_82C81768);
REX_EXTERN(sub_82C81A20);
REX_EXTERN(sub_82C824D8);
REX_EXTERN(sub_82C82E10);
REX_EXTERN(sub_82C835F0);
REX_EXTERN(sub_82C83660);
REX_EXTERN(sub_82C87678);
REX_EXTERN(sub_82C87798);
REX_EXTERN(sub_82C88C78);
REX_EXTERN(sub_82C91D08);
REX_EXTERN(sub_82C9ADD8);
REX_EXTERN(sub_82C9AF18);
REX_EXTERN(sub_82C9BC60);
REX_EXTERN(sub_82C9BE78);
REX_EXTERN(sub_82C9BF30);
REX_EXTERN(sub_82C9C000);
REX_EXTERN(sub_82C9C068);
REX_EXTERN(sub_82C9C078);
REX_EXTERN(sub_82C9C088);
REX_EXTERN(sub_82C9C280);
REX_EXTERN(sub_82CA5198);
REX_EXTERN(sub_82CACA20);
REX_EXTERN(sub_82CD6E70);
REX_EXTERN(sub_82CE3F60);
REX_EXTERN(sub_82CE41B0);
REX_EXTERN(sub_82CE60F0);
REX_EXTERN(sub_82CE8B18);
REX_EXTERN(sub_82CE8C10);
REX_EXTERN(sub_82CE8CD0);
REX_EXTERN(sub_82CE9818);
REX_EXTERN(sub_82CE9928);
REX_EXTERN(sub_82CE9A20);
REX_EXTERN(sub_82CE9FF8);
REX_EXTERN(sub_82CEA030);
REX_EXTERN(sub_82CEBF80);
REX_EXTERN(sub_82CF0A90);
REX_EXTERN(sub_82CF0AE0);
REX_EXTERN(sub_82CF0B50);
REX_EXTERN(sub_82CF0CC0);
REX_EXTERN(sub_82CF0D10);
REX_EXTERN(sub_82CF11B0);
REX_EXTERN(sub_82CF1220);
REX_EXTERN(sub_82D0BE60);
REX_EXTERN(sub_82D0BF30);
REX_EXTERN(sub_82D0BF80);
REX_EXTERN(sub_82D0C350);
REX_EXTERN(sub_82D0C3C8);
REX_EXTERN(sub_82D0C3D8);
REX_EXTERN(sub_82D0C510);
REX_EXTERN(sub_82D0C720);
REX_EXTERN(sub_82D0C9A0);
REX_EXTERN(sub_82D0CB88);
REX_EXTERN(sub_82D0CD48);
REX_EXTERN(sub_82D0E450);
REX_EXTERN(sub_82D0F2F8);
REX_EXTERN(sub_82D132E8);
REX_EXTERN(sub_82CE8618);
REX_EXTERN(sub_82D0DD30);
REX_EXTERN(sub_82D0DCF0);
REX_EXTERN(sub_82D0DC20);
REX_EXTERN(sub_82D0DC10);
REX_EXTERN(sub_82D0CA98);
REX_EXTERN(sub_82D10470);
REX_EXTERN(sub_82D11650);
REX_EXTERN(sub_82D0E068);
REX_EXTERN(sub_82D0D6B8);

REX_EXTERN(sub_82D19448);
REX_EXTERN(sub_82D197D0);
REX_EXTERN(sub_82D1CD70);
REX_EXTERN(sub_82D1FEC8);
REX_EXTERN(sub_82D3D8B8);
REX_EXTERN(sub_82D4E168);
REX_EXTERN(sub_82D4EC90);
REX_EXTERN(sub_82D4FCB8);
REX_EXTERN(sub_82D503C8);
REX_EXTERN(sub_82D503D8);
REX_EXTERN(sub_82D50A58);
REX_EXTERN(sub_82D574B8);
REX_EXTERN(sub_82D574F8);
REX_EXTERN(sub_82D575D0);
REX_EXTERN(sub_82D575F0);
REX_EXTERN(sub_82D577D8);
REX_EXTERN(sub_82D57A40);
REX_EXTERN(sub_82D57B90);
REX_EXTERN(sub_82D57C80);
REX_EXTERN(sub_82D57F58);
REX_EXTERN(sub_82D57F70);
REX_EXTERN(sub_82D5BFD0);
REX_EXTERN(sub_82D5C080);
REX_EXTERN(sub_82D5C0C8);
REX_EXTERN(sub_82D5C118);
REX_EXTERN(sub_82D5CBC8);

namespace gtav::cheats {

uint32_t GlobalAddress(uint32_t index);

namespace {

using gtav::script::Call;
using gtav::script::F;
using gtav::script::Joaat;
using gtav::script::Load32;
using gtav::script::Store32;
using Clock = std::chrono::steady_clock;

constexpr auto kClearWeatherTypePersist = sub_82C6DB48;
constexpr auto kSetGameplayCamRelativeHeading = sub_82C76970;
constexpr auto kSetClockTime = sub_82C77D10;
constexpr auto kPauseClock = sub_82C77D60;
constexpr auto kIsCutscenePlaying = sub_82C78AA0;
constexpr auto kGetNumDlcWeapons = sub_82C7A988;
constexpr auto kDoesEntityExist = sub_82C7B318;
constexpr auto kBeginTextCommandThefeedPost = sub_82C80038;
constexpr auto kEndTextCommandThefeedPostTicker = sub_82C80458;
constexpr auto kAddTextComponentSubstringTextLabel = sub_82C808C8;
constexpr auto kGetWaypointBlipEnumId = sub_82C816E0;
constexpr auto kGetFirstBlipInfoId = sub_82C81768;
constexpr auto kGetBlipInfoIdCoord = sub_82C81A20;
constexpr auto kDoesBlipExist = sub_82C824D8;
constexpr auto kIsHudComponentActive = sub_82C82E10;
constexpr auto kIsPauseMenuActive = sub_82C835F0;
constexpr auto kGetPauseMenuState = sub_82C83660;
constexpr auto kGetGameTimer = sub_82C87678;
constexpr auto kGetGroundZFor3dCoord = sub_82C87798;
constexpr auto kHasCheatWithHashBeenActivated = sub_82C88C78;
constexpr auto kGetDlcWeaponData = sub_82C91D08;
constexpr auto kGetEntityCoords = sub_82C9ADD8;
constexpr auto kGetEntityHeading = sub_82C9AF18;
constexpr auto kFreezeEntityPosition = sub_82C9BC60;
constexpr auto kSetVehicleAsNoLongerNeeded = sub_82C9BE78;
constexpr auto kSetEntityCollision = sub_82C9BF30;
constexpr auto kSetEntityCoordsNoOffset = sub_82C9C000;
constexpr auto kSetEntityHeading = sub_82C9C068;
constexpr auto kSetEntityHealth = sub_82C9C078;
constexpr auto kSetEntityInvincible = sub_82C9C088;
constexpr auto kSetEntityVisible = sub_82C9C280;
constexpr auto kIsStuntJumpInProgress = sub_82CA5198;
constexpr auto kSetEntityAsMissionEntity = sub_82CACA20;
constexpr auto kStatSetCheatIsActive = sub_82CD6E70;
constexpr auto kIsControlPressed = sub_82CE3F60;
constexpr auto kIsDisabledControlPressed = sub_82CE41B0;
constexpr auto kCreatePed = sub_82CE60F0;
constexpr auto kClearPlayerWantedLevel = sub_82CE8B18;
constexpr auto kGetPlayerWantedLevel = sub_82CE8C10;
constexpr auto kIsPlayerPlaying = sub_82CE8CD0;
constexpr auto kIsPlayerControlOn = sub_82CE9818;
constexpr auto kIsPlayerBeingArrested = sub_82CE9928;
constexpr auto kPlayerId = sub_82CE9A20;
constexpr auto kIsSystemUiBeingDisplayed = sub_82CE9FF8;
constexpr auto kSetPlayerInvincible = sub_82CEA030;
constexpr auto kGetHashOfThisScriptName = sub_82CEBF80;
constexpr auto kHasModelLoaded = sub_82CF0A90;
constexpr auto kSetModelAsNoLongerNeeded = sub_82CF0AE0;
constexpr auto kIsModelInCdimage = sub_82CF0B50;
constexpr auto kRequestModel = sub_82CF0CC0;
constexpr auto kRequestCollisionAtCoord = sub_82CF0D10;
constexpr auto kIsSafeToStartPlayerSwitch = sub_82CF11B0;
constexpr auto kIsPlayerSwitchInProgress = sub_82CF1220;
constexpr auto kDeletePed = sub_82D0BE60;
constexpr auto kIsPedInAnyVehicle = sub_82D0BF30;
constexpr auto kIsPedInjured = sub_82D0BF80;
constexpr auto kIsPedModel = sub_82D0C350;
constexpr auto kSetPedArmour = sub_82D0C3C8;
constexpr auto kSetPedIntoVehicle = sub_82D0C3D8;
constexpr auto kGetVehiclePedIsIn = sub_82D0C510;
constexpr auto kIsPedSittingInAnyVehicle = sub_82D0C720;
constexpr auto kGetPedArmour = sub_82D0C9A0;
constexpr auto kIsPedInParachuteFreeFall = sub_82D0CB88;
constexpr auto kGetPedParachuteState = sub_82D0CD48;
constexpr auto kIsPedInAnyTrain = sub_82D0E450;
constexpr auto kIsPedRagdoll = sub_82D0F2F8;
constexpr auto kChangePlayerPed = sub_82D132E8;
constexpr auto kGetPlayerPed = sub_82CE8618;
constexpr auto kGetPedGroup = sub_82D0DD30;
constexpr auto kGetPedDefaultGroup = sub_82D0DCF0;
constexpr auto kSetPedGroup = sub_82D0DC20;
constexpr auto kSetPedDefaultGroup = sub_82D0DC10;
constexpr auto kSetPedTargetable = sub_82D0CA98;
constexpr auto kGetPedConfigFlag = sub_82D10470;
constexpr auto kNearbyPeds = sub_82D11650;
constexpr auto kPedType = sub_82D0E068;
constexpr auto kInCombat = sub_82D0D6B8;

constexpr auto kStatSetInt = sub_82D19448;
constexpr auto kStatGetInt = sub_82D197D0;
constexpr auto kSetBlockingOfNonTemporaryEvents = sub_82D1CD70;
constexpr auto kGetNumberOfThreadsRunningTheScriptWithThisHash = sub_82D1FEC8;
constexpr auto kClearPedTasksImmediately = sub_82D3D8B8;
constexpr auto kSetVehicleOnGroundProperly = sub_82D4E168;
constexpr auto kGetPedInVehicleSeat = sub_82D4EC90;
constexpr auto kSetVehicleDirtLevel = sub_82D4FCB8;
constexpr auto kSetVehicleFixed = sub_82D503C8;
constexpr auto kSetVehicleDeformationFixed = sub_82D503D8;
constexpr auto kSetVehicleEngineHealth = sub_82D50A58;
constexpr auto kGetPedWeapontypeInSlot = sub_82D574B8;
constexpr auto kGetAmmoInPedWeapon = sub_82D574F8;
constexpr auto kSetPedInfiniteAmmoClip = sub_82D575D0;
constexpr auto kGiveDelayedWeaponToPed = sub_82D575F0;
constexpr auto kGetAmmoInClip = sub_82D577D8;
constexpr auto kGetSelectedPedWeapon = sub_82D57A40;
constexpr auto kGiveWeaponComponentToPed = sub_82D57B90;
constexpr auto kHasPedGotWeaponComponent = sub_82D57C80;
constexpr auto kSetPedWeaponTintIndex = sub_82D57F58;
constexpr auto kGetPedWeaponTintIndex = sub_82D57F70;
constexpr auto kSetCurrentPedWeapon = sub_82D5BFD0;
constexpr auto kHasPedGotWeapon = sub_82D5C080;
constexpr auto kGiveWeaponToPed = sub_82D5C0C8;
constexpr auto kSetAmmoInClip = sub_82D5C118;
constexpr auto kCreateVehicle = sub_82D5CBC8;

constexpr uint32_t kScriptGlobals = 0x83DDD930;
constexpr uint32_t kCheatBlocks = 20179;
constexpr uint32_t kMissionType = 30322;
constexpr uint32_t kCheatsOff = 79808;
constexpr uint32_t kGameState = 81551;
constexpr uint32_t kPhoneState = 10435;
constexpr uint32_t kMissionDenied = 94706;
constexpr uint32_t kCandidateCount = 30283;
constexpr uint32_t kCandidates = 30289;
constexpr int32_t kMaxCandidates = 8;
constexpr uint32_t kAutosaveRequests = 81600;
constexpr uint32_t kQuickSave = 1691;
constexpr uint32_t kHeroWatch = 115976;
constexpr uint32_t kWheel = 13112;
constexpr uint32_t kWheelHudAllowed = kWheel + 4;
constexpr uint32_t kWheelSkydiveAllowed = kWheel + 12;
constexpr uint32_t kWheelOff[] = {kWheel + 5, kWheel + 6, kWheel + 11, kWheel + 17};
constexpr uint32_t kWheelBlocks[] = {60775, 60783, 86849, 59699, 47382, 79598};
constexpr uint32_t kWheelEvents = 81894;
constexpr uint32_t kWheelState = 60769;
constexpr uint32_t kWheelPause = 17866;
constexpr uint32_t kWheelScripts[] = {0xAB140056, 0xFD0013B3};
constexpr uint32_t kCharacterWheel = 19;
constexpr uint32_t kWeaponWheelHud = 19;
constexpr uint32_t kRadioWheelHud = 16;
constexpr uint32_t kCreatedPedType = 26;
constexpr int32_t kSeats = 8;
constexpr uint32_t kDlcWeaponDataSize = 1024;
constexpr int kAllCheats = 23;
constexpr int kPlayerCheats = 21;
constexpr int kWorldCheats = 22;
constexpr uint32_t kCodeKeys = 0x83A6D250;
constexpr size_t kCodeLength = 19;
constexpr float kRadians = 0.0174532925f;

struct Code {
  std::string_view name, buttons;
};

constexpr std::string_view kWeaponSlots[] = {
    "SLOT_UNARMED",      "SLOT_KNIFE",         "SLOT_NIGHTSTICK",     "SLOT_HAMMER",         "SLOT_BAT",
    "SLOT_CROWBAR",      "SLOT_GOLFCLUB",      "SLOT_STUNGUN",        "SLOT_PISTOL",         "SLOT_COMBATPISTOL",
    "SLOT_APPISTOL",     "SLOT_MICROSMG",      "SLOT_SMG",            "SLOT_ASSAULTRIFLE",   "SLOT_CARBINERIFLE",
    "SLOT_ADVANCEDRIFLE", "SLOT_MG",           "SLOT_COMBATMG",       "SLOT_PUMPSHOTGUN",    "SLOT_SAWNOFFSHOTGUN",
    "SLOT_ASSAULTSHOTGUN", "SLOT_SNIPERRIFLE", "SLOT_HEAVYSNIPER",    "SLOT_GRENADELAUNCHER", "SLOT_RPG",
    "SLOT_MINIGUN",      "SLOT_GRENADE",       "SLOT_STICKYBOMB",     "SLOT_SMOKEGRENADE",   "SLOT_MOLOTOV",
    "SLOT_FIREEXTINGUISHER", "SLOT_PETROLCAN", "SLOT_PARACHUTE",      "SLOT_DIGISCANNER",    "SLOT_OBJECT",
    "SLOT_ASSAULTSMG",   "SLOT_BULLPUPSHOTGUN", "SLOT_PISTOL50"};

struct WeaponParts {
  std::string_view weapon;
  std::string_view components[7];
};

constexpr WeaponParts kWeaponParts[] = {
    {"WEAPON_PISTOL", {"COMPONENT_PISTOL_CLIP_01", "COMPONENT_PISTOL_CLIP_02", "COMPONENT_AT_PI_FLSH", "COMPONENT_AT_PI_SUPP"}},
    {"WEAPON_COMBATPISTOL",
     {"COMPONENT_COMBATPISTOL_CLIP_01", "COMPONENT_COMBATPISTOL_CLIP_02", "COMPONENT_AT_PI_FLSH", "COMPONENT_AT_PI_SUPP"}},
    {"WEAPON_APPISTOL",
     {"COMPONENT_APPISTOL_CLIP_01", "COMPONENT_APPISTOL_CLIP_02", "COMPONENT_AT_PI_FLSH", "COMPONENT_AT_PI_SUPP"}},
    {"WEAPON_PISTOL50",
     {"COMPONENT_PISTOL50_CLIP_01", "COMPONENT_PISTOL50_CLIP_02", "COMPONENT_AT_PI_FLSH", "COMPONENT_AT_AR_SUPP_02"}},
    {"WEAPON_MICROSMG",
     {"COMPONENT_MICROSMG_CLIP_01", "COMPONENT_MICROSMG_CLIP_02", "COMPONENT_AT_PI_FLSH", "COMPONENT_AT_SCOPE_MACRO",
      "COMPONENT_AT_AR_SUPP_02"}},
    {"WEAPON_SMG",
     {"COMPONENT_SMG_CLIP_01", "COMPONENT_SMG_CLIP_02", "COMPONENT_AT_AR_FLSH", "COMPONENT_AT_PI_SUPP",
      "COMPONENT_AT_SCOPE_MACRO", "COMPONENT_AT_AR_AFGRIP"}},
    {"WEAPON_ASSAULTSMG",
     {"COMPONENT_ASSAULTSMG_CLIP_01", "COMPONENT_ASSAULTSMG_CLIP_02", "COMPONENT_AT_AR_FLSH", "COMPONENT_AT_SCOPE_MACRO",
      "COMPONENT_AT_AR_SUPP_02"}},
    {"WEAPON_COMBATPDW",
     {"COMPONENT_COMBATPDW_CLIP_01", "COMPONENT_COMBATPDW_CLIP_02", "COMPONENT_AT_AR_FLSH", "COMPONENT_AT_SCOPE_SMALL",
      "COMPONENT_AT_AR_AFGRIP"}},
    {"WEAPON_ASSAULTRIFLE",
     {"COMPONENT_ASSAULTRIFLE_CLIP_01", "COMPONENT_ASSAULTRIFLE_CLIP_02", "COMPONENT_AT_AR_AFGRIP",
      "COMPONENT_AT_AR_FLSH", "COMPONENT_AT_SCOPE_MACRO", "COMPONENT_AT_AR_SUPP_02"}},
    {"WEAPON_CARBINERIFLE",
     {"COMPONENT_CARBINERIFLE_CLIP_01", "COMPONENT_CARBINERIFLE_CLIP_02", "COMPONENT_AT_RAILCOVER_01",
      "COMPONENT_AT_AR_AFGRIP", "COMPONENT_AT_AR_FLSH", "COMPONENT_AT_SCOPE_MEDIUM", "COMPONENT_AT_AR_SUPP"}},
    {"WEAPON_ADVANCEDRIFLE",
     {"COMPONENT_ADVANCEDRIFLE_CLIP_01", "COMPONENT_ADVANCEDRIFLE_CLIP_02", "COMPONENT_AT_AR_FLSH",
      "COMPONENT_AT_SCOPE_SMALL", "COMPONENT_AT_AR_SUPP"}},
    {"WEAPON_MG", {"COMPONENT_MG_CLIP_01", "COMPONENT_MG_CLIP_02", "COMPONENT_AT_SCOPE_SMALL", "COMPONENT_AT_AR_AFGRIP"}},
    {"WEAPON_COMBATMG",
     {"COMPONENT_COMBATMG_CLIP_01", "COMPONENT_COMBATMG_CLIP_02", "COMPONENT_AT_AR_AFGRIP", "COMPONENT_AT_SCOPE_MEDIUM"}},
    {"WEAPON_PUMPSHOTGUN", {"COMPONENT_AT_SR_SUPP", "COMPONENT_AT_AR_FLSH"}},
    {"WEAPON_ASSAULTSHOTGUN",
     {"COMPONENT_ASSAULTSHOTGUN_CLIP_01", "COMPONENT_ASSAULTSHOTGUN_CLIP_02", "COMPONENT_AT_AR_AFGRIP",
      "COMPONENT_AT_AR_FLSH", "COMPONENT_AT_AR_SUPP"}},
    {"WEAPON_BULLPUPSHOTGUN", {"COMPONENT_AT_AR_AFGRIP", "COMPONENT_AT_AR_FLSH", "COMPONENT_AT_AR_SUPP_02"}},
    {"WEAPON_SNIPERRIFLE",
     {"COMPONENT_SNIPERRIFLE_CLIP_01", "COMPONENT_AT_SCOPE_LARGE", "COMPONENT_AT_SCOPE_MAX", "COMPONENT_AT_AR_SUPP_02"}},
    {"WEAPON_HEAVYSNIPER", {"COMPONENT_HEAVYSNIPER_CLIP_01", "COMPONENT_AT_SCOPE_LARGE", "COMPONENT_AT_SCOPE_MAX"}},
    {"WEAPON_GRENADELAUNCHER", {"COMPONENT_AT_AR_AFGRIP", "COMPONENT_AT_AR_FLSH", "COMPONENT_AT_SCOPE_SMALL"}},
    {"WEAPON_MINIGUN", {"COMPONENT_MINIGUN_CLIP_01"}},
};

constexpr Code kCodes[] = {
    {"INVINCIBILITY", "RIGHT A RIGHT LEFT RIGHT RB RIGHT LEFT A Y"},
    {"HEALTH_ARMOR", "B LB Y RT A X B RIGHT X LB LB LB"},
    {"WEAPONS", "Y RT LEFT LB A RIGHT Y DOWN X LB LB LB"},
    {"ABILITY", "A A X RB LB A RIGHT LEFT A"},
    {"WANTED_DOWN", "RB RB B RT RIGHT LEFT RIGHT LEFT RIGHT LEFT"},
    {"WANTED_UP", "RB RB B RT LEFT RIGHT LEFT RIGHT LEFT RIGHT"},
    {"WEATHER", "RT A LB LB LT LT LT X"},
    {"SLOWMO", "Y LEFT RIGHT RIGHT X RT RB"},
    {"SLOWMO_AIM", "X LT RB Y LEFT X LT RIGHT A"},
    {"EXPLOSIVE_AMMO", "RIGHT X A LEFT RB RT LEFT RIGHT RIGHT LB LB LB"},
    {"FLAMING_BULLETS", "LB RB X RB LEFT RT RB LEFT X RIGHT LB LB"},
    {"EXPLOSIVE_MELEE", "RIGHT LEFT A Y RB B B B LT"},
    {"SUPER_JUMP", "LEFT LEFT Y Y RIGHT RIGHT LEFT RIGHT X RB RT"},
    {"FAST_RUN", "Y LEFT RIGHT RIGHT LT LB X"},
    {"FAST_SWIM", "LEFT LEFT LB RIGHT RIGHT RT LEFT LT RIGHT"},
    {"SKYFALL", "LB LT RB RT LEFT RIGHT LEFT RIGHT LB LT RB RT LEFT RIGHT LEFT RIGHT"},
    {"DRUNK", "Y RIGHT RIGHT LEFT RIGHT X B LEFT"},
    {"MOON_GRAVITY", "LEFT LEFT LB RB LB RIGHT LEFT LB LEFT"},
    {"SLIDEY_CARS", "Y RB RB LEFT RB LB RT LB"},
    {"PARACHUTE", "LEFT RIGHT LB LT RB RT RT LEFT LEFT RIGHT LB"},
    {"BUZZARD", "B B LB B B B LB LT RB Y B Y"},
    {"COMET", "RB B RT RIGHT LB LT A A X RB"},
    {"SANCHEZ", "B A LB B B LB B RB RT LT LB LB"},
    {"TRASHMASTER", "B RB B RB LEFT LEFT RB LB B RIGHT"},
    {"LIMO", "RT RIGHT LT LEFT LEFT RB LB B RIGHT"},
    {"STUNT_PLANE", "B RIGHT LB LT LEFT RB LB LB LEFT LEFT A Y"},
    {"CADDY", "B LB LEFT RB LT A RB LB B A"},
    {"RAPID_GT", "RT LB B RIGHT LB RB RIGHT LEFT B RT"},
    {"DUSTER", "RIGHT LEFT RB RB RB LEFT Y Y A B LB LB"},
    {"PCJ600", "RB RIGHT LEFT RIGHT RT LEFT RIGHT X RIGHT LT LB LB"},
    {"BMX", "LEFT LEFT RIGHT RIGHT LEFT RIGHT X B Y RB RT"},
};

constexpr float kProbeHeights[] = {100, 150, 50, 0, 200, 250, 300, 350, 400, 450, 500, 550, 600, 650, 700, 750, 800};

struct Waypoint {
  bool active = false;
  bool probing = false;
  float x = 0.0f, y = 0.0f;
  size_t step = 0;
  Clock::time_point next{};
};

struct CodeCheck {
  std::string name;
  Clock::time_point at{};
};

struct PendingVehicle {
  uint32_t model = 0;
  Clock::time_point until{};
};

struct Character {
  uint32_t want = 0;
  Clock::time_point until{};
  uint32_t hero = 0;
  uint32_t ped = 0;
  uint32_t group = 0;
  bool heroTargetable = true;
  Clock::time_point check{};
  unsigned samples = 0;
  bool settled = false;
};

enum class Rule { kTeleport, kInvincible, kAmmo, kWanted, kVehicle, kRepair, kMoney, kWorld, kCharacter };

struct Toggle {
  std::atomic<bool> on{false};
};

Waypoint g_waypoint;
CodeCheck g_code_check;
PendingVehicle g_vehicle;
Character g_character;
std::atomic<bool> g_wear_ready{false};
uint32_t g_dlc_weapon_data = 0;
Toggle g_god;
Toggle g_ammo;
Toggle g_never_wanted;
Toggle g_freeze;

char Letter(std::string_view button) {
  if (button == "UP") return 'U';
  if (button == "DOWN") return 'D';
  if (button == "LEFT") return 'L';
  if (button == "RIGHT") return 'R';
  if (button == "LB") return '1';
  if (button == "LT") return '2';
  if (button == "RB") return '3';
  if (button == "RT") return '4';
  return button[0];
}

std::string Letters(std::string_view buttons) {
  std::istringstream in{std::string(buttons)};
  std::string letters;
  for (std::string button; in >> button;) letters += Letter(button);
  return letters;
}

uint32_t Scratch(const PPCContext& ctx) { return ((ctx.r1.u32 - 512) & ~15u) + 384; }

float LoadF(const uint8_t* base, uint32_t a) { return std::bit_cast<float>(Load32(base, a)); }

bool Flag(std::istringstream& in) {
  int value = 0;
  in >> value;
  return value != 0;
}

void MarkCheat(PPCContext& ctx, uint8_t* base) { Call(ctx, base, kStatSetCheatIsActive, {}); }

uint32_t Guest32(uint32_t address) {
  const auto* p = rex::system::kernel_memory()->TranslateVirtual<const uint8_t*>(address);
  return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3];
}

int32_t Global(uint32_t index) { return int32_t(Guest32(GlobalAddress(index))); }

bool ScriptRunning(PPCContext& ctx, uint8_t* base, std::string_view name) {
  return Call(ctx, base, kGetNumberOfThreadsRunningTheScriptWithThisHash, {Joaat(name)}) > 0;
}

bool MissionType(int32_t type) {
  return type == 0 || type == 2 || type == 3 || type == 4 || type == 8 || type == 9 || type == 10;
}

bool ActiveMissionType() { return MissionType(Global(kMissionType)); }
bool MissionComing() {
  if (ActiveMissionType() || Global(kMissionDenied) != 0) return true;
  const int32_t count = std::min(Global(kCandidateCount), kMaxCandidates);
  for (int32_t i = 0; i < count; ++i)
    if (MissionType(Global(kCandidates + 3 + 4 * uint32_t(i)))) return true;
  return false;
}

bool SaveComing() { return Global(kAutosaveRequests) > 0 || Global(kQuickSave) != 0; }

bool WheelOff() {
  return std::any_of(std::begin(kWheelOff), std::end(kWheelOff), [](uint32_t at) { return Global(at) != 0; });
}

bool WheelBlocked(PPCContext& ctx, uint8_t* base, uint32_t ped) {
  const uint32_t player = Call(ctx, base, kPlayerId, {});
  const auto hud = [&](uint32_t component) {
    return (Call(ctx, base, kIsHudComponentActive, {component}) & 0xFF) && !Global(kWheelHudAllowed);
  };
  const auto skydive = [&] {
    return !Global(kWheelSkydiveAllowed) && ((Call(ctx, base, kIsPedInParachuteFreeFall, {ped}) & 0xFF) ||
                                             int32_t(Call(ctx, base, kGetPedParachuteState, {ped})) != -1);
  };
  return (Call(ctx, base, kIsPedInjured, {ped}) & 0xFF) ||
         (Call(ctx, base, kIsPlayerBeingArrested, {player, 1}) & 0xFF) ||
         (Call(ctx, base, kIsPedRagdoll, {ped}) & 0xFF) ||
         ((Call(ctx, base, kIsPedInAnyVehicle, {ped, 0}) & 0xFF) &&
          !(Call(ctx, base, kIsPedSittingInAnyVehicle, {ped}) & 0xFF)) ||
         !(Call(ctx, base, kIsSafeToStartPlayerSwitch, {}) & 0xFF) ||
         (Call(ctx, base, kIsPlayerSwitchInProgress, {}) & 0xFF) || skydive() || WheelOff() ||
         std::any_of(std::begin(kWheelBlocks), std::end(kWheelBlocks), [](uint32_t at) { return Global(at) != 0; }) ||
         Global(kCheatsOff) == 1 || Global(kWheelEvents) > 0 || Global(kWheelState) == 4 ||
         Global(kWheelState) == 5 || Global(kPhoneState) > 3 ||
         std::any_of(std::begin(kWheelScripts), std::end(kWheelScripts),
                     [&](uint32_t script) {
                       return Call(ctx, base, kGetNumberOfThreadsRunningTheScriptWithThisHash, {script}) > 0;
                     }) ||
         int32_t(Call(ctx, base, kGetGameTimer, {})) <= Global(kWheelPause) + 100 ||
         (Call(ctx, base, kIsCutscenePlaying, {}) & 0xFF) || (Call(ctx, base, kIsPauseMenuActive, {}) & 0xFF) ||
         Call(ctx, base, kGetPauseMenuState, {}) != 0 || (Call(ctx, base, kIsSystemUiBeingDisplayed, {}) & 0xFF) ||
         (Call(ctx, base, kIsStuntJumpInProgress, {}) & 0xFF) || hud(kWeaponWheelHud) || hud(kRadioWheelHud) ||
         (Call(ctx, base, kIsPedInAnyTrain, {ped}) & 0xFF);
}

bool EnteringBlocked(PPCContext& ctx, uint8_t* base, uint32_t ped) {
  const uint32_t player = Call(ctx, base, kPlayerId, {});
  const int32_t state = Global(kGameState);
  return (Call(ctx, base, kIsPedInjured, {ped}) & 0xFF) || !(Call(ctx, base, kIsPlayerPlaying, {player}) & 0xFF) ||
         !(Call(ctx, base, kIsPlayerControlOn, {player}) & 0xFF) ||
         (Call(ctx, base, kIsPlayerSwitchInProgress, {}) & 0xFF) || state < 10 || state > 13;
}

const char* Denial(PPCContext& ctx, uint8_t* base, uint32_t ped, Rule rule, bool entering) {
  if (Global(kCheatsOff) == 1 || (entering && EnteringBlocked(ctx, base, ped))) return "CHEAT_NOT_NOW";
  const int32_t blocks = Global(kCheatBlocks);
  const auto blocked = [&](int group, int bit) {
    return ((blocks >> kAllCheats) | (blocks >> group) | (blocks >> bit)) & 1;
  };
  const int32_t type = Global(kMissionType);
  const bool mission = MissionType(type) || Global(kMissionDenied) != 0;
  const bool phone = entering && (ScriptRunning(ctx, base, "cellphone_flashhand") || Global(kPhoneState) > 3);
  const auto player_rule = [&](int bit) -> const char* {
    if (mission) return "CHEAT_MISSION_DENIED";
    if (phone) return "CHEAT_PHONE_DENIED";
    return bit >= 0 && blocked(kPlayerCheats, bit) ? "CHEAT_NOT_NOW" : nullptr;
  };
  const auto world_rule = [&](int bit, bool also) -> const char* {
    if (blocked(kWorldCheats, bit) || also) return "CHEAT_NOT_NOW";
    return phone ? "CHEAT_PHONE_DENIED" : nullptr;
  };
  switch (rule) {
    case Rule::kTeleport:
      return player_rule(17);
    case Rule::kInvincible:
      return player_rule(15);
    case Rule::kMoney:
      return (blocks >> kAllCheats) & 1 ? "CHEAT_NOT_NOW" : player_rule(-1);
    case Rule::kCharacter:
      if (const char* why = player_rule(-1)) return why;
      return ((blocks >> kAllCheats) | (blocks >> kPlayerCheats)) & 1 || MissionComing() || SaveComing() ||
                     WheelBlocked(ctx, base, ped)
                 ? "CHEAT_NOT_NOW"
                 : nullptr;
    case Rule::kAmmo:
      return world_rule(4, false);
    case Rule::kWanted:
      return world_rule(9, false);
    case Rule::kWorld:
      return world_rule(5, false);
    case Rule::kRepair:
      return world_rule(6, type == 8 || type == 9);
    case Rule::kVehicle:
      return world_rule(20, type == 8 || ScriptRunning(ctx, base, "barry1") || ScriptRunning(ctx, base, "tennis"));
  }
  return nullptr;
}

uint32_t Text(const PPCContext& ctx, uint8_t* base, uint32_t offset, std::string_view text) {
  const uint32_t at = ((ctx.r1.u32 - 512) & ~15u) + offset;
  std::memcpy(base + at, text.data(), text.size());
  base[at + text.size()] = 0;
  return at;
}

void Notify(PPCContext& ctx, uint8_t* base, const char* label) {
  Call(ctx, base, kBeginTextCommandThefeedPost, {Text(ctx, base, 400, "CHEAT_DENIED")});
  Call(ctx, base, kAddTextComponentSubstringTextLabel, {Text(ctx, base, 448, label)});
  Call(ctx, base, kEndTextCommandThefeedPostTicker, {0, 1});
}

bool RuleOf(const std::string& cmd, bool turning_on, Rule& rule) {
  if (cmd == "waypoint" || cmd == "go") rule = Rule::kTeleport;
  else if (cmd == "god" && turning_on) rule = Rule::kInvincible;
  else if (cmd == "ammo" && turning_on) rule = Rule::kAmmo;
  else if (cmd == "wanted" || (cmd == "neverwanted" && turning_on)) rule = Rule::kWanted;
  else if (cmd == "spawn" || cmd == "car") rule = Rule::kVehicle;
  else if (cmd == "repair") rule = Rule::kRepair;
  else if (cmd == "money") rule = Rule::kMoney;
  else if (cmd == "character") rule = Rule::kCharacter;
  else if (cmd == "weather" || cmd == "weathergame" || cmd == "hour" || (cmd == "freezetime" && turning_on))
    rule = Rule::kWorld;
  else return false;
  return true;
}

std::string TypeCode(PPCContext& ctx, uint8_t* base, const std::string& name) {
  const auto code = std::find_if(std::begin(kCodes), std::end(kCodes), [&](const Code& c) { return c.name == name; });
  if (code == std::end(kCodes)) {
    REXLOG_WARN("[cheats] unknown code {}", name);
    return {};
  }
  const std::string letters = Letters(code->buttons);
  if(letters.empty() || letters.size()>kCodeLength)return {};
  std::memset(base + kCodeKeys, 0, kCodeLength + 1);
  std::memcpy(base + kCodeKeys + kCodeLength - letters.size(), letters.data(), letters.size());
  const PPCContext saved = ctx;
  ctx.r1.u32 = (ctx.r1.u32 - 512) & ~15u;
  sub_824F5DF8(ctx, base);
  ctx = saved;
  g_code_check = {name, Clock::now() + std::chrono::milliseconds(1500)};
  REXLOG_INFO("[cheats] code {}: {} ({:08X})", name, letters, Joaat(letters));
  return letters;
}

void TickCodeCheck(const uint8_t* base, Clock::time_point now) {
  if (g_code_check.name.empty() || now < g_code_check.at) return;
  const bool taken = std::all_of(base + kCodeKeys, base + kCodeKeys + kCodeLength + 1, [](uint8_t c) { return !c; });
  REXLOG_INFO("[cheats] code {}: {}", g_code_check.name, taken ? "taken by the game" : "not taken by the game here");
  g_code_check.name.clear();
}

uint32_t HeroModel(PPCContext& ctx, uint8_t* base, uint32_t ped) {
  for (std::string_view hero : {"player_zero", "player_one", "player_two"})
    if (Call(ctx, base, kIsPedModel, {ped, Joaat(hero)}) & 0xFF) return Joaat(hero);
  return 0;
}

bool PersistentScript(PPCContext& ctx, uint8_t* base) {
  const uint32_t script = Call(ctx, base, kGetHashOfThisScriptName, {});
  return script == Joaat("main") || script == Joaat("main_persistent");
}

int32_t Seat(PPCContext& ctx, uint8_t* base, uint32_t ped, uint32_t& vehicle) {
  vehicle = 0;
  if (!(Call(ctx, base, kIsPedInAnyVehicle, {ped, 0}) & 0xFF)) return 0;
  vehicle = Call(ctx, base, kGetVehiclePedIsIn, {ped, 0});
  for (int32_t seat = -1; seat < kSeats; ++seat)
    if (Call(ctx, base, kGetPedInVehicleSeat, {vehicle, uint32_t(seat)}) == ped) return seat;
  vehicle = 0;
  return 0;
}

void Hide(PPCContext& ctx, uint8_t* base, uint32_t ped, bool hidden) {
  Call(ctx, base, kSetEntityVisible, {ped, uint32_t(!hidden)});
  Call(ctx, base, kSetEntityCollision, {ped, uint32_t(!hidden), 0});
  Call(ctx, base, kFreezeEntityPosition, {ped, uint32_t(hidden)});
  Call(ctx, base, kSetEntityInvincible, {ped, uint32_t(hidden)});
  Call(ctx, base, kSetBlockingOfNonTemporaryEvents, {ped, uint32_t(hidden)});
}

void DeletePed(PPCContext& ctx, uint8_t* base, uint32_t ped) {
  Call(ctx, base, kSetEntityAsMissionEntity, {ped, 1, 1});
  const uint32_t handle = Scratch(ctx);
  Store32(base, handle, ped);
  Call(ctx, base, kDeletePed, {handle});
}

void GiveWeaponOf(PPCContext& ctx, uint8_t* base, uint32_t from, uint32_t to, uint32_t weapon) {
  Call(ctx, base, kGiveWeaponToPed, {to, weapon, Call(ctx, base, kGetAmmoInPedWeapon, {from, weapon}), 0, 0});
  const auto parts = std::find_if(std::begin(kWeaponParts), std::end(kWeaponParts),
                                  [&](const WeaponParts& p) { return Joaat(p.weapon) == weapon; });
  if (parts != std::end(kWeaponParts))
    for (std::string_view component : parts->components)
      if (!component.empty() && (Call(ctx, base, kHasPedGotWeaponComponent, {from, weapon, Joaat(component)}) & 0xFF))
        Call(ctx, base, kGiveWeaponComponentToPed, {to, weapon, Joaat(component)});
  Call(ctx, base, kSetPedWeaponTintIndex, {to, weapon, Call(ctx, base, kGetPedWeaponTintIndex, {from, weapon})});
  const uint32_t clip = Scratch(ctx);
  Store32(base, clip, 0);
  if (Call(ctx, base, kGetAmmoInClip, {from, weapon, clip}) & 0xFF)
    Call(ctx, base, kSetAmmoInClip, {to, weapon, Load32(base, clip)});
}

void CopyLoadout(PPCContext& ctx, uint8_t* base, uint32_t from, uint32_t to) {
  Call(ctx, base, kSetPedArmour, {to, Call(ctx, base, kGetPedArmour, {from})});
  for (std::string_view slot : kWeaponSlots) {
    const uint32_t weapon = Call(ctx, base, kGetPedWeapontypeInSlot, {from, Joaat(slot)});
    if (weapon && weapon != Joaat("WEAPON_UNARMED") && weapon != Joaat("OBJECT")) GiveWeaponOf(ctx, base, from, to, weapon);
  }
  if (!g_dlc_weapon_data) g_dlc_weapon_data = rex::system::kernel_memory()->SystemHeapAlloc(kDlcWeaponDataSize);
  const uint32_t count = g_dlc_weapon_data ? Call(ctx, base, kGetNumDlcWeapons, {}) : 0;
  for (uint32_t i = 0; i < count; ++i) {
    if (!(Call(ctx, base, kGetDlcWeaponData, {i, g_dlc_weapon_data}) & 0xFF)) continue;
    const uint32_t weapon = Load32(base, g_dlc_weapon_data + 4);
    if (Call(ctx, base, kHasPedGotWeapon, {from, weapon, 0}) & 0xFF) GiveWeaponOf(ctx, base, from, to, weapon);
  }
  Call(ctx, base, kSetCurrentPedWeapon, {to, Call(ctx, base, kGetSelectedPedWeapon, {from}), 1});
}

void RequestCharacter(PPCContext& ctx, uint8_t* base, const std::string& name) {
  Character& c = g_character;
  const uint32_t model = Joaat(name);
  if (!(Call(ctx, base, kIsModelInCdimage, {model}) & 0xFF)) {
    REXLOG_WARN("[cheats] character {}: not in the game's data", name);
    return;
  }
  if (c.want && c.want != model) Call(ctx, base, kSetModelAsNoLongerNeeded, {c.want});
  c.want = model;
  c.until = Clock::now() + std::chrono::seconds(15);
  Call(ctx, base, kRequestModel, {model});
  REXLOG_INFO("[cheats] character {}: requested", name);
}

// TU27 SET_PLAYER_MODEL copies the outgoing effective group (8281E8F8).
// CHANGE_PLAYER_PED moves the player and wanted state but not this explicit copy.
// Keep the original protagonist for story restoration. Never change global hostility.
bool Targetable(PPCContext& ctx, uint8_t* base, uint32_t ped) {
  // SET_PED_CAN_BE_TARGETTED (82CFE6B0) writes the inverse to config bit 9.
  return !(Call(ctx, base, kGetPedConfigFlag, {ped, 9, 1}) & 255);
}

uint32_t CurrentPed(PPCContext& ctx, uint8_t* base) {
  // GET_PLAYER_PED(-1) bypasses the hooked PLAYER_PED_ID and reads PlayerInfo.
  return Call(ctx, base, kGetPlayerPed, {~0u});
}

void ApplyIdentity(PPCContext& ctx, uint8_t* base, const Character& c) {
  if (c.group) {
    // Effective lookup falls back to default. Set the override first so TU27
    // also refreshes the cached relationship index at intelligence + 2098.
    if (Call(ctx, base, kGetPedGroup, {c.ped}) != c.group)
      Call(ctx, base, kSetPedGroup, {c.ped, c.group});
    if (Call(ctx, base, kGetPedDefaultGroup, {c.ped}) != c.group)
      Call(ctx, base, kSetPedDefaultGroup, {c.ped, c.group});
  }
  if (!Targetable(ctx, base, c.ped)) Call(ctx, base, kSetPedTargetable, {c.ped, 1});
}

void CheckIdentity(PPCContext& ctx, uint8_t* base, Character& c, Clock::time_point now) {
  if (now < c.check || c.samples >= 6) return;
  c.check = now + std::chrono::seconds(2);
  if (CurrentPed(ctx, base) != c.ped) return;
  // One delayed verification after model initialization. Do not fight later scripts.
  if (!c.settled) {
    c.settled = true;
    ApplyIdentity(ctx, base, c);
    REXLOG_INFO("[identity5] active={:08X} expected={:08X} group={:08X} default={:08X} targetable={}",
                c.ped, c.group, Call(ctx, base, kGetPedGroup, {c.ped}),
                Call(ctx, base, kGetPedDefaultGroup, {c.ped}), Targetable(ctx, base, c.ped));
  }
  const auto stars = Call(ctx, base, kGetPlayerWantedLevel, {Call(ctx, base, kPlayerId, {})});
  if (!stars || stars > 5) return;
  constexpr uint32_t capacity = 16;
  const auto out = Scratch(ctx);
  Store32(base, out, capacity);
  const auto count = std::min(capacity, Call(ctx, base, kNearbyPeds, {c.ped, out, ~0u}));
  const bool kept = Call(ctx, base, kDoesEntityExist, {c.hero}) & 255;
  unsigned cops = 0, active = 0, hidden = 0;
  for (uint32_t i = 0; i < count; ++i) {
    const auto other = Load32(base, out + 4 + 4*i);
    if (!other || other == c.hero || other == c.ped || Call(ctx, base, kPedType, {other}) != 6) continue;
    ++cops;
    if (Call(ctx, base, kInCombat, {other, c.ped}) & 255) ++active;
    if (kept && (Call(ctx, base, kInCombat, {other, c.hero}) & 255)) ++hidden;
  }
  if (!cops) return;
  ++c.samples;
  REXLOG_INFO("[identity5] wanted={} cops={} targeting_active={} targeting_hidden={} group={:08X} targetable={}",
              stars, cops, active, hidden, Call(ctx, base, kGetPedGroup, {c.ped}), Targetable(ctx, base, c.ped));
}

void Wear(PPCContext& ctx, uint8_t* base, uint32_t ped) {
  Character& c = g_character;
  if (!c.hero && !HeroModel(ctx, base, ped)) {
    REXLOG_INFO("[cheats] character: the player is none of the three");
    Call(ctx, base, kSetModelAsNoLongerNeeded, {c.want});
    c.want = 0;
    return;
  }
  uint32_t xyz[3], vehicle = 0;
  Call(ctx, base, kGetEntityCoords, {ped, 1}, xyz);
  const int32_t seat = Seat(ctx, base, ped, vehicle);
  const uint32_t next = Call(ctx, base, kCreatePed, {kCreatedPedType, c.want, xyz[0], xyz[1], xyz[2],
                                                     Call(ctx, base, kGetEntityHeading, {ped}), 0, 0});
  Call(ctx, base, kSetModelAsNoLongerNeeded, {c.want});
  const uint32_t model = std::exchange(c.want, 0);
  if (!next) {
    REXLOG_WARN("[cheats] character {:08X}: the game made no ped", model);
    return;
  }
  const auto group = c.hero ? c.group : Call(ctx, base, kGetPedGroup, {ped});
  const bool targetable = c.hero ? c.heroTargetable : Targetable(ctx, base, ped);
  CopyLoadout(ctx, base, ped, next);
  Call(ctx, base, kChangePlayerPed, {Call(ctx, base, kPlayerId, {}), next, 0, 0});
  const auto current = CurrentPed(ctx, base);
  if (current != next) {
    if (current == ped) DeletePed(ctx, base, next);
    REXLOG_WARN("[identity5] transfer refused old={:08X} new={:08X} current={:08X}", ped, next, current);
    return;
  }
  if (c.hero) {
    DeletePed(ctx, base, ped);
  } else {
    c.hero = ped;
    Call(ctx, base, kSetEntityAsMissionEntity, {ped, 1, 1});
    Call(ctx, base, kClearPedTasksImmediately, {ped});
    Hide(ctx, base, ped, true);
    Call(ctx, base, kSetPedTargetable, {ped, 0});
  }
  if (vehicle) Call(ctx, base, kSetPedIntoVehicle, {next, vehicle, uint32_t(seat)});
  c.ped = next;
  c.group = group;
  c.heroTargetable = targetable;
  c.samples = 0;
  c.settled = false;
  c.check = Clock::now() + std::chrono::milliseconds(350);
  ApplyIdentity(ctx, base, c);
  REXLOG_INFO("[cheats] character {:08X} on: ped {:08X}, the hero {:08X} kept{}", model, next, c.hero,
              vehicle ? " (seat moved)" : "");
}

void ReturnHero(PPCContext& ctx, uint8_t* base, std::string_view why, bool dying) {
  Character& c = g_character;
  if (!(Call(ctx, base, kDoesEntityExist, {c.hero}) & 0xFF)) {
    Store32(base, GlobalAddress(kHeroWatch), 1);
    REXLOG_WARN("[cheats] hero ({}): the kept hero is gone, the game brings its own back", why);
    c = {};
    return;
  }
  uint32_t xyz[3], vehicle = 0;
  Call(ctx, base, kGetEntityCoords, {c.ped, 1}, xyz);
  const int32_t seat = Seat(ctx, base, c.ped, vehicle);
  Hide(ctx, base, c.hero, false);
  Call(ctx, base, kSetEntityCoordsNoOffset, {c.hero, xyz[0], xyz[1], xyz[2], 0, 0, 0});
  Call(ctx, base, kSetEntityHeading, {c.hero, Call(ctx, base, kGetEntityHeading, {c.ped})});
  Call(ctx, base, kChangePlayerPed, {Call(ctx, base, kPlayerId, {}), c.hero, 0, 0});
  if (CurrentPed(ctx, base) != c.hero) {
    Hide(ctx, base, c.hero, true);
    REXLOG_WARN("[identity5] hero transfer not confirmed, keeping temporary ped");
    return;
  }
  Call(ctx, base, kSetPedTargetable, {c.hero, uint32_t(c.heroTargetable)});
  DeletePed(ctx, base, c.ped);
  if (vehicle) Call(ctx, base, kSetPedIntoVehicle, {c.hero, vehicle, uint32_t(seat)});
  if (dying) Call(ctx, base, kSetEntityHealth, {c.hero, 0});
  REXLOG_INFO("[cheats] hero {:08X} back ({}){}", c.hero, why, dying ? ", dies in its place" : "");
  c = {};
}

void RequestHero(PPCContext& ctx, uint8_t* base, uint32_t ped) {
  Character& c = g_character;
  if (c.want) {
    Call(ctx, base, kSetModelAsNoLongerNeeded, {c.want});
    c.want = 0;
  }
  if (c.ped) {
    ReturnHero(ctx, base, "menu", false);
  } else if (!HeroModel(ctx, base, ped)) {
    Store32(base, GlobalAddress(kHeroWatch), 1);
    REXLOG_INFO("[cheats] hero: the player is none of the three, the game brings its own back");
  } else {
    REXLOG_INFO("[cheats] hero: already on");
  }
}

void TickCharacter(PPCContext& ctx, uint8_t* base, uint32_t ped, Clock::time_point now) {
  Character& c = g_character;
  if (c.ped && ped != c.ped) {
    REXLOG_INFO("[cheats] character: the game changed the player to {:08X}, the kept hero {:08X} goes", ped, c.hero);
    if (ped == c.hero) {
      Hide(ctx, base, ped, false);
      Call(ctx, base, kSetPedTargetable, {ped, uint32_t(c.heroTargetable)});
    } else if (Call(ctx, base, kDoesEntityExist, {c.hero}) & 0xFF) DeletePed(ctx, base, c.hero);
    c = {};
  }
  if (c.ped) {
    // The player can return from Cheats. Holding Down must never
    // transfer the temporary identity to the story character wheel.
    if (Call(ctx, base, kIsPedInjured, {ped}) & 0xFF)
      ReturnHero(ctx, base, "death", true);
    else if (Call(ctx, base, kIsPlayerBeingArrested, {Call(ctx, base, kPlayerId, {}), 1}) & 0xFF)
      ReturnHero(ctx, base, "arrest", false);
    else if (MissionComing())
      ReturnHero(ctx, base, "a mission is coming", false);
    else if (SaveComing())
      ReturnHero(ctx, base, "a save is coming", false);
    else if (WheelOff())
      ReturnHero(ctx, base, "the game turned the character wheel off", false);
    else CheckIdentity(ctx, base, c, now);
    if (!c.ped) return;
  }
  if (!c.want) return;
  const bool loaded = Call(ctx, base, kHasModelLoaded, {c.want}) & 0xFF;
  const bool allowed = loaded && !WheelBlocked(ctx, base, ped) && !MissionComing() && !SaveComing();
  g_wear_ready = allowed;
  if (now < c.until) {
    if (!loaded) Call(ctx, base, kRequestModel, {c.want});
    return;
  }
  REXLOG_WARN("[cheats] character {:08X}: {}", c.want,
              !loaded ? "not loaded in time" : allowed ? "no main script call in time" : "not allowed in time");
  g_wear_ready = false;
  Call(ctx, base, kSetModelAsNoLongerNeeded, {c.want});
  c.want = 0;
}


} // anonymous
uint32_t GlobalAddress(uint32_t index) { return Guest32(kScriptGlobals + 4 * (index >> 18)) + 4 * (index & 0x3FFFF); }
} // namespace gtav::cheats
#include "pause_dispatch.inl"

#include "mod_water.h"
#include <rex/system/xmemory.h>
extern "C" unsigned gtav_flood_view() noexcept {
 return gtav::mods::water::live.load(std::memory_order_acquire);
}
extern "C" void gtav_prepare_flood(unsigned char* base) noexcept {
 using namespace gtav::mods;
 // Tick owns the live view. A repeated streaming callback must not drain it.
 if(config.active.load()!=Id::Tsunami || !menuReady.load()||!base)return;
 if(water::installed.load())return;
 auto k=rex::system::kernel_state();
 if(!k||!k->memory()||!water::valid(base+water::header))return;
 auto m=k->memory();
 auto a=m->SystemHeapAlloc(water::bytes);
 if(!a || uint64_t(a)+water::bytes>0x100000000ull)return;
 auto dest=m->TranslateVirtual<uint8_t*>(a);
 if(!dest)return;
 water::build(dest);
 water::storage.store(a);
 water::installed.store(true);
 REXLOG_INFO("[mods3] companion sea ready 408 cells Z=90, vanilla grid retained");
}
