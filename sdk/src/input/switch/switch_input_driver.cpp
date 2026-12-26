#include "face_transition.h"
/**
 * @file        input/switch/switch_input_driver.cpp
 * @brief       Input driver for Nintendo Switch pads through libnx HID
 *
 * @license     BSD 3-Clause License
 *              See LICENSE file in the project root for full license text.
 */

#include <rex/input/switch/switch_input_driver.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
#include <string>
#include <tuple>

#include <rex/chrono/clock.h>
#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/ui/virtual_key.h>

#include <switch.h>
#include "pad_picture.h"
#include <atomic>
#include <chrono>
namespace pad_picture {
static std::atomic<Style> current{Unknown};
static bool Active(const HidNpadCommonState& p) {
  auto moved=[](HidAnalogStickState v){return v.x>10000 || v.x< -10000 || v.y>10000 || v.y< -10000;};
  return p.buttons || moved(p.analog_stick_l) || moved(p.analog_stick_r);
}
static void Observe(const PadState& pad) {
  bool hh=padIsHandheld(&pad);
  auto styles=padIsNpadActive(&pad,HidNpadIdType_No1)?padGetStyleSet(&pad):0u;
  Style ext=(styles&HidNpadStyleTag_NpadFullKey)?Pro:
            (styles&(HidNpadStyleTag_NpadJoyDual|HidNpadStyleTag_NpadJoyLeft|HidNpadStyleTag_NpadJoyRight))?Grip:Unknown;
  bool hi=false,ei=false;
  if(hh && ext!=Unknown){
    HidNpadCommonState a{},b{};
    hi=hidGetNpadStatesHandheld(HidNpadIdType_Handheld,&a,1) && Active(a);
    size_t count=0;
    if(ext==Pro)count=hidGetNpadStatesFullKey(HidNpadIdType_No1,&b,1);
    else if(styles&HidNpadStyleTag_NpadJoyDual)count=hidGetNpadStatesJoyDual(HidNpadIdType_No1,&b,1);
    else if(styles&HidNpadStyleTag_NpadJoyLeft)count=hidGetNpadStatesJoyLeft(HidNpadIdType_No1,&b,1);
    else count=hidGetNpadStatesJoyRight(HidNpadIdType_No1,&b,1);
    ei=count && Active(b);
  }
  Style old=current.load(std::memory_order_relaxed);
  Style next=Select(old,hh,ext,hi,ei);
  if(next!=old)current.store(next,std::memory_order_relaxed);
}
}
extern "C" unsigned gtav_pad_picture_style(){
  return pad_picture::current.load(std::memory_order_relaxed);
}
#include "gyro_motion.h"
extern "C" unsigned gtav_rumble_gain() __attribute__((weak));
extern "C" unsigned gtav_motion_options() __attribute__((weak));
extern "C" bool gtav_gameplay_inverted() __attribute__((weak));
extern "C" uint64_t gtav_pause_pad(uint64_t,bool*) __attribute__((weak));

// Face buttons (1.0.1). By default each Switch button acts as the Xbox 360 button with the same
// letter: A accepts and B goes back, as in other Switch games. With true they go by position, as on
// an Xbox pad: the bottom one (B on the Switch) acts as A, the mapping of 1.0.0. It applies at once;
// the settings menu reads it too (window_switch.cpp).
REXCVAR_DEFINE_BOOL(input_xbox_layout, false, "Input",
                    "Face buttons by position, as on an Xbox pad (the bottom button, B, acts as A). "
                    "false = by letter: A accepts and B goes back");

// Route recording for unattended test runs: the game's own pad input, written and played back here.
// MINUS on pad 1 marks the start (and, while recording, the end), so the load time before the route does not
// matter; the game does not see MINUS while either is set. Lines: "ms<TAB>npad buttons (hex)<TAB>lx ly rx ry".
REXCVAR_DEFINE_STRING(input_record, "", "Input",
                      "Record pad 1 to this file (e.g. sdmc:/switch/masseffect-nx/route.tsv) between two MINUS presses");
REXCVAR_DEFINE_STRING(input_play, "", "Input",
                      "Play this recorded file (input_record) back as pad 1, starting at the next MINUS press");

REXCVAR_DEFINE_BOOL(input_rumble_dynamic, true, "Input",
                    "Rumble: the Joy-Con frequency follows the Xbox motor speed (and weak values are lifted), as an "
                    "eccentric motor does; false = fixed 160/320 Hz, only the strength changes");

namespace rex::input::nx {

namespace {

constexpr int16_t kThumbThreshold = 0x4E00;
constexpr uint8_t kTriggerThreshold = 0x1F;
constexpr uint32_t kRepeatDelayMs = 400;
constexpr uint32_t kRepeatRateMs = 100;

// Low byte of a DeviceId is the slot, the upper half a per-run connection
// counter, so a pad that reconnects never gets an id it had before.
constexpr uint64_t kDeviceIdTag = 0x4E5800;  // "NX"

struct ButtonMapping {
  uint64_t npad;
  uint16_t xinput;
};

// Face buttons by letter (the default): the Switch's A is the Xbox A.
constexpr std::array<ButtonMapping, 4> kFrontsPerLetter = {{
    {HidNpadButton_A, X_INPUT_GAMEPAD_A},
    {HidNpadButton_B, X_INPUT_GAMEPAD_B},
    {HidNpadButton_X, X_INPUT_GAMEPAD_X},
    {HidNpadButton_Y, X_INPUT_GAMEPAD_Y},
}};

// By position (input_xbox_layout), as on an Xbox pad: the bottom one is A.
// On Switch pads that button is labelled B.
constexpr std::array<ButtonMapping, 4> kFrontsPerPosition = {{
    {HidNpadButton_B, X_INPUT_GAMEPAD_A},
    {HidNpadButton_A, X_INPUT_GAMEPAD_B},
    {HidNpadButton_Y, X_INPUT_GAMEPAD_X},
    {HidNpadButton_X, X_INPUT_GAMEPAD_Y},
}};

// The other buttons are the same with both layouts.
constexpr std::array<ButtonMapping, 10> kButtonMappings = {{
    {HidNpadButton_Up, X_INPUT_GAMEPAD_DPAD_UP},
    {HidNpadButton_Down, X_INPUT_GAMEPAD_DPAD_DOWN},
    {HidNpadButton_Left, X_INPUT_GAMEPAD_DPAD_LEFT},
    {HidNpadButton_Right, X_INPUT_GAMEPAD_DPAD_RIGHT},
    {HidNpadButton_Plus, X_INPUT_GAMEPAD_START},
    {HidNpadButton_Minus, X_INPUT_GAMEPAD_BACK},
    {HidNpadButton_L, X_INPUT_GAMEPAD_LEFT_SHOULDER},
    {HidNpadButton_R, X_INPUT_GAMEPAD_RIGHT_SHOULDER},
    {HidNpadButton_StickL, X_INPUT_GAMEPAD_LEFT_THUMB},
    {HidNpadButton_StickR, X_INPUT_GAMEPAD_RIGHT_THUMB},
}};

// The order of this list is also the order in which events are sent if
// multiple buttons change at once. Same table as the SDL driver.
constexpr std::array<rex::ui::VirtualKey, 34> kVkLookup = {
    // 00 - True buttons from xinput button field
    rex::ui::VirtualKey::kXInputPadDpadUp,
    rex::ui::VirtualKey::kXInputPadDpadDown,
    rex::ui::VirtualKey::kXInputPadDpadLeft,
    rex::ui::VirtualKey::kXInputPadDpadRight,
    rex::ui::VirtualKey::kXInputPadStart,
    rex::ui::VirtualKey::kXInputPadBack,
    rex::ui::VirtualKey::kXInputPadLThumbPress,
    rex::ui::VirtualKey::kXInputPadRThumbPress,
    rex::ui::VirtualKey::kXInputPadLShoulder,
    rex::ui::VirtualKey::kXInputPadRShoulder,
    rex::ui::VirtualKey::kNone, /* Guide has no VK */
    rex::ui::VirtualKey::kNone, /* Unknown */
    rex::ui::VirtualKey::kXInputPadA,
    rex::ui::VirtualKey::kXInputPadB,
    rex::ui::VirtualKey::kXInputPadX,
    rex::ui::VirtualKey::kXInputPadY,
    // 16 - Fake buttons generated from analog inputs
    rex::ui::VirtualKey::kXInputPadLTrigger,
    rex::ui::VirtualKey::kXInputPadRTrigger,
    // 18
    rex::ui::VirtualKey::kXInputPadLThumbUp,
    rex::ui::VirtualKey::kXInputPadLThumbDown,
    rex::ui::VirtualKey::kXInputPadLThumbRight,
    rex::ui::VirtualKey::kXInputPadLThumbLeft,
    rex::ui::VirtualKey::kXInputPadLThumbUpLeft,
    rex::ui::VirtualKey::kXInputPadLThumbUpRight,
    rex::ui::VirtualKey::kXInputPadLThumbDownRight,
    rex::ui::VirtualKey::kXInputPadLThumbDownLeft,
    // 26
    rex::ui::VirtualKey::kXInputPadRThumbUp,
    rex::ui::VirtualKey::kXInputPadRThumbDown,
    rex::ui::VirtualKey::kXInputPadRThumbRight,
    rex::ui::VirtualKey::kXInputPadRThumbLeft,
    rex::ui::VirtualKey::kXInputPadRThumbUpLeft,
    rex::ui::VirtualKey::kXInputPadRThumbUpRight,
    rex::ui::VirtualKey::kXInputPadRThumbDownRight,
    rex::ui::VirtualKey::kXInputPadRThumbDownLeft,
};

enum class RepeatState {
  kIdle,       // no buttons pressed or repeating has ended
  kWaiting,    // a button is held and the delay is awaited
  kRepeating,  // actively repeating at a rate
};

int16_t ClampStickAxis(s32 value) {
  return static_cast<int16_t>(std::clamp<s32>(value, INT16_MIN, INT16_MAX));
}

// Check if the analog inputs exceed their thresholds to become a button press
// and build the bitfield.
uint64_t AnalogToKeyfield(const X_INPUT_GAMEPAD& gamepad) {
  uint64_t f = 0;

  f |= static_cast<uint64_t>(gamepad.left_trigger > kTriggerThreshold) << 16;
  f |= static_cast<uint64_t>(gamepad.right_trigger > kTriggerThreshold) << 17;

  auto thumb_x = static_cast<int16_t>(gamepad.thumb_lx);
  auto thumb_y = static_cast<int16_t>(gamepad.thumb_ly);
  for (size_t i = 0; i <= 8; i = i + 8) {
    uint64_t u = thumb_y > kThumbThreshold;
    uint64_t d = thumb_y < ~kThumbThreshold;
    uint64_t r = thumb_x > kThumbThreshold;
    uint64_t l = thumb_x < ~kThumbThreshold;
    if (u && l) {
      u = l = 0;
      f |= uint64_t(1) << (22 + i);
    }
    if (u && r) {
      u = r = 0;
      f |= uint64_t(1) << (23 + i);
    }
    if (d && r) {
      d = r = 0;
      f |= uint64_t(1) << (24 + i);
    }
    if (d && l) {
      d = l = 0;
      f |= uint64_t(1) << (25 + i);
    }
    f |= u << (18 + i);
    f |= d << (19 + i);
    f |= r << (20 + i);
    f |= l << (21 + i);

    thumb_x = static_cast<int16_t>(gamepad.thumb_rx);
    thumb_y = static_cast<int16_t>(gamepad.thumb_ry);
  }
  return f;
}

std::atomic<AppMenuInput> g_app_menu{nullptr};

}  // namespace

void SetAppMenuInput(AppMenuInput callback) { g_app_menu.store(callback, std::memory_order_release); }

struct SwitchInputDriver::Slot {
  nx_motion::Device motion;
  HidNpadIdType npad_id = HidNpadIdType_No1;
  PadState pad{};
  bool connected = false;
  DeviceId id = DeviceId::kInvalid;

  X_INPUT_STATE state{};
  bool state_changed = false;
  bool is_active = true;

  uint64_t app_menu_held = 0;
  SwitchFaceTransition face_transition{};
  uint64_t app_menu_swallowed = 0;
  bool fps_chord_latched=false;

  // Keystroke synthesis, per pad rather than per guest user.
  uint64_t key_buttons = 0;
  RepeatState repeat_state = RepeatState::kIdle;
  uint8_t repeat_index = 0;
  uint32_t repeat_time = 0;

  // Vibration devices are initialized for one controller layout; redone only
  // when the attached layout changes.
  HidNpadIdType vibration_npad_id = HidNpadIdType_No1;
  uint32_t vibration_style = 0;
  int vibration_count = 0;
  std::array<HidVibrationDeviceHandle, 2> vibration_handles{};
  // The last value sent to the controller. Stack sampling put 5.8 % of the thread that prepares
  // each frame inside SetState: the game calls XInputSetState very often, and every call ended
  // in hidSendVibrationValues, an IPC request that blocks the thread. With vibration off
  // (input_rumble = false) it kept sending "zero" over and over. If the requested value is
  // the same as the controller already has, nothing is sent: the controller is already in that
  // state.
  unsigned vibration_gain=~0u;
  bool vibration_sent = false;
  uint16_t vibration_left = 0;
  uint16_t vibration_right = 0;
};

SwitchInputDriver::SwitchInputDriver(rex::ui::Window* window, size_t window_z_order)
    : InputDriver(window, window_z_order) {}

SwitchInputDriver::~SwitchInputDriver() {
  if (!initialized_) {
    return;
  }
  // XInput vibration holds until changed, so a pad left rumbling would keep
  // rumbling after the process exits.
  std::lock_guard<std::mutex> lock(mutex_);
  for (auto& slot : slots_) {
    if (slot) slot->motion.stop();
    if (slot && slot->vibration_count) {
      std::array<HidVibrationValue, 2> stop{};
      for (auto& value : stop) {
        value.freq_low = 160.0f;
        value.freq_high = 320.0f;
      }
      hidSendVibrationValues(slot->vibration_handles.data(), stop.data(), slot->vibration_count);
    }
  }
}

X_STATUS SwitchInputDriver::Setup() {
  // Reference counted in libnx. MarathonRecomp-NX found that without it the
  // first padUpdate can abort with 2345-0008 when HID was not brought up by
  // __appInit.
  Result rc = hidInitialize();
  if (R_FAILED(rc)) {
    REXLOG_ERROR("SwitchInputDriver: hidInitialize failed: 0x{:08X}", rc);
    return X_STATUS_UNSUCCESSFUL;
  }
  padConfigureInput(kSlotCount, HidNpadStyleSet_NpadStandard);

  static constexpr std::array<HidNpadIdType, kSlotCount> kNpadIds = {
      HidNpadIdType_No1, HidNpadIdType_No2, HidNpadIdType_No3, HidNpadIdType_No4};
  for (size_t i = 0; i < kSlotCount; ++i) {
    auto slot = std::make_unique<Slot>();
    slot->npad_id = kNpadIds[i];
    if (i == 0) {
      padInitialize(&slot->pad, HidNpadIdType_No1, HidNpadIdType_Handheld);
    } else {
      padInitialize(&slot->pad, kNpadIds[i]);
    }
    slots_[i] = std::move(slot);
  }
  hidPermitVibration(true);
  initialized_ = true;
  return X_STATUS_SUCCESS;
}

namespace {
struct RouteSample {
  uint32_t ms;
  uint64_t buttons;
  int32_t lx, ly, rx, ry;
};
struct RouteState {
  bool configured = false;
  std::string record_path, play_path;
  FILE* record = nullptr;
  bool recording = false, playing = false, minus_before = false;
  uint64_t start_tick = 0, last_flush_tick = 0;
  RouteSample last{};
  std::vector<RouteSample> samples;
  size_t next = 0;
  RouteSample current{};
};
RouteState route_;
uint32_t RouteMs(uint64_t start) { return uint32_t(armTicksToNs(armGetSystemTick() - start) / 1000000); }
}  // namespace

// input_record / input_play (see the cvars above). Pad 1 only, on the polling thread.
static void RouteRecording(uint64_t& held, HidAnalogStickState& left, HidAnalogStickState& right) {
  RouteState& r = route_;
  if (!r.configured) {
    r.configured = true;
    r.record_path = REXCVAR_GET(input_record);
    r.play_path = REXCVAR_GET(input_play);
    if (!r.play_path.empty()) {
      if (FILE* f = std::fopen(r.play_path.c_str(), "r")) {
        RouteSample m{};
        unsigned long long buttons = 0;
        while (std::fscanf(f, "%u\t%llx\t%d %d %d %d", &m.ms, &buttons, &m.lx, &m.ly, &m.rx, &m.ry) == 6) {
          m.buttons = buttons;
          r.samples.push_back(m);
        }
        std::fclose(f);
      }
      REXLOG_INFO("input_play: {} samples from {}", r.samples.size(), r.play_path);
    }
  }
  if (r.record_path.empty() && r.play_path.empty()) {
    return;
  }
  const bool minus = (held & HidNpadButton_Minus) != 0;
  const bool minus_pressed = minus && !r.minus_before;
  r.minus_before = minus;
  held &= ~uint64_t(HidNpadButton_Minus);  // the marker is not game input
  if (!r.record_path.empty()) {
    if (minus_pressed && !r.recording) {
      r.record = std::fopen(r.record_path.c_str(), "w");
      r.recording = r.record != nullptr;
      r.start_tick = r.last_flush_tick = armGetSystemTick();
      r.last = RouteSample{~0u, ~0ull, 0, 0, 0, 0};
      REXLOG_INFO("input_record: recording to {} ({})", r.record_path, r.recording ? "open" : "FAILED");
    } else if (minus_pressed && r.recording) {
      std::fclose(r.record);
      r.record = nullptr;
      r.recording = false;
      REXLOG_INFO("input_record: recording closed");
    }
    if (r.recording) {
      const RouteSample m{RouteMs(r.start_tick), held, left.x, left.y, right.x, right.y};
      if (m.buttons != r.last.buttons || m.lx != r.last.lx || m.ly != r.last.ly || m.rx != r.last.rx ||
          m.ry != r.last.ry) {
        std::fprintf(r.record, "%u\t%llx\t%d %d %d %d\n", m.ms, static_cast<unsigned long long>(m.buttons), m.lx,
                     m.ly, m.rx, m.ry);
        r.last = m;
      }
      if (armTicksToNs(armGetSystemTick() - r.last_flush_tick) > 1000000000ull) {
        std::fflush(r.record);
        r.last_flush_tick = armGetSystemTick();
      }
    }
  }
  if (!r.play_path.empty() && !r.samples.empty()) {
    if (minus_pressed && !r.playing) {
      r.playing = true;
      r.next = 0;
      r.current = RouteSample{};
      r.start_tick = armGetSystemTick();
      REXLOG_INFO("input_play: playback started");
    }
    if (r.playing) {
      const uint32_t now = RouteMs(r.start_tick);
      while (r.next < r.samples.size() && r.samples[r.next].ms <= now) {
        r.current = r.samples[r.next++];
      }
      if (r.next >= r.samples.size() && now > r.samples.back().ms + 500) {
        r.playing = false;
        r.current = RouteSample{};
        REXLOG_INFO("input_play: playback finished");
      }
      // The recording replaces the pad completely (sys-botbase's own presses included).
      held = r.current.buttons;
      left.x = r.current.lx;
      left.y = r.current.ly;
      right.x = r.current.rx;
      right.y = r.current.ry;
    }
  }
}

void SwitchInputDriver::Poll(size_t index) {
  Slot& slot = *slots_[index];
  padUpdate(&slot.pad);
  if(index==0)pad_picture::Observe(slot.pad);

  const bool connected = padIsConnected(&slot.pad);
  if (connected != slot.connected) {
    slot.connected = connected;
    if (connected) {
      slot.id = DeviceId((uint64_t(++connection_counter_) << 32) | (kDeviceIdTag << 8) | index);
      slot.state = {};
      slot.state_changed = true;
      slot.key_buttons = 0;
      slot.fps_chord_latched=false;
      slot.repeat_state = RepeatState::kIdle;
      slot.vibration_count = 0;
    } else {
      slot.id = DeviceId::kInvalid;
    }
  }
  if (!connected) {
    slot.motion.stop();
    return;
  }

  uint64_t held = padGetButtons(&slot.pad);
  constexpr uint64_t kFpsChord=HidNpadButton_Plus|HidNpadButton_Minus;
  if(index==0){
    if((held&kFpsChord)==0)slot.fps_chord_latched=false;
    if((held&kFpsChord)==kFpsChord&&!slot.fps_chord_latched){
      const auto old=rex::cvar::GetFlagByName("gtav_native_fps");
      if(!old.empty()){
        slot.fps_chord_latched=true;
        if(appletGetFocusState()==AppletFocusState_InFocus)
          rex::cvar::SetFlagByName("gtav_native_fps",old=="true"?"false":"true");
      }
    }
    if(slot.fps_chord_latched)held&=~kFpsChord;
  }
  HidAnalogStickState left = padGetStickPos(&slot.pad, 0);
  HidAnalogStickState right = padGetStickPos(&slot.pad, 1);
  if (index == 0) {
    RouteRecording(held, left, right);
  }
  const bool swap = gtav_gameplay_inverted ?
      (index==0 && !(held & (HidNpadButton_Plus|HidNpadButton_Minus)) &&
       gtav_gameplay_inverted()) : REXCVAR_GET(input_xbox_layout);
  constexpr uint64_t faces=HidNpadButton_A|HidNpadButton_B|HidNpadButton_X|HidNpadButton_Y;
  held=slot.face_transition.Filter(held,faces,swap);
  bool freeze=false;
  if (index==0 && gtav_pause_pad) {
    held=gtav_pause_pad(held,&freeze);
    if(freeze){left={};right={};}
  }
  if (const AppMenuInput menu = g_app_menu.load(std::memory_order_acquire)) {
    const uint64_t pressed = held & ~slot.app_menu_held;
    slot.app_menu_held = held;
    const bool xbox = !gtav_gameplay_inverted && REXCVAR_GET(input_xbox_layout);
    uint32_t keys = 0;
    if (pressed & (HidNpadButton_Up | HidNpadButton_StickLUp)) keys |= kAppMenuUp;
    if (pressed & (HidNpadButton_Down | HidNpadButton_StickLDown)) keys |= kAppMenuDown;
    if (pressed & (HidNpadButton_Left | HidNpadButton_StickLLeft)) keys |= kAppMenuLeft;
    if (pressed & (HidNpadButton_Right | HidNpadButton_StickLRight)) keys |= kAppMenuRight;
    if (pressed & (xbox ? HidNpadButton_B : HidNpadButton_A)) keys |= kAppMenuAccept;
    if (pressed & (xbox ? HidNpadButton_A : HidNpadButton_B)) keys |= kAppMenuBack;
    if (menu(keys)) {
      freeze=true;
      slot.app_menu_swallowed = held;
      held = 0;
      left = {};
      right = {};
    } else {
      slot.app_menu_swallowed &= held;
      held &= ~slot.app_menu_swallowed;
    }
  }
  if (index==0 && gtav_motion_options) {
    const unsigned options=gtav_motion_options();
    if(options && !freeze &&
       !(held & (HidNpadButton_Plus|HidNpadButton_Minus)) &&
       appletGetFocusState()==AppletFocusState_InFocus){
      using namespace std::chrono;
      auto ms=duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
      slot.motion.poll(slot.pad,pad_picture::current.load(),options,ms,right);
    }else if(slot.motion.source)slot.motion.stop();
  }
  X_INPUT_GAMEPAD gamepad{};
  uint16_t buttons = 0;
  const auto& fronts = swap ? kFrontsPerPosition : kFrontsPerLetter;
  for (const ButtonMapping& mapping : fronts) {
    if (held & mapping.npad) {
      buttons |= mapping.xinput;
    }
  }
  for (const ButtonMapping& mapping : kButtonMappings) {
    if (held & mapping.npad) {
      buttons |= mapping.xinput;
    }
  }
  gamepad.buttons = buttons;
  // ZL and ZR are digital.
  gamepad.left_trigger = (held & HidNpadButton_ZL) ? 0xFF : 0;
  gamepad.right_trigger = (held & HidNpadButton_ZR) ? 0xFF : 0;
  gamepad.thumb_lx = ClampStickAxis(left.x);
  gamepad.thumb_ly = ClampStickAxis(left.y);
  gamepad.thumb_rx = ClampStickAxis(right.x);
  gamepad.thumb_ry = ClampStickAxis(right.y);

  if (std::memcmp(&gamepad, &slot.state.gamepad, sizeof(gamepad)) != 0) {
    slot.state.gamepad = gamepad;
    slot.state_changed = true;
  }
}
SwitchInputDriver::Slot* SwitchInputDriver::FindSlot(DeviceId id) {
  const size_t index = static_cast<uint64_t>(id) & 0xFF;
  if (id == DeviceId::kInvalid || index >= kSlotCount) {
    return nullptr;
  }
  Poll(index);
  Slot* slot = slots_[index].get();
  return slot->connected && slot->id == id ? slot : nullptr;
}

void SwitchInputDriver::EnumerateDevices(std::vector<DeviceInfo>& out) {
  if (!initialized_) {
    return;
  }
  std::lock_guard<std::mutex> lock(mutex_);
  for (size_t i = 0; i < kSlotCount; ++i) {
    Poll(i);
    const Slot& slot = *slots_[i];
    if (!slot.connected) {
      continue;
    }
    DeviceInfo info;
    info.id = slot.id;
    const uint32_t style = padGetStyleSet(&slot.pad);
    if (i == 0 && slot.pad.active_handheld) {
      info.name = "Nintendo Switch (handheld)";
    } else if (style & HidNpadStyleTag_NpadFullKey) {
      info.name = "Pro Controller";
    } else if (style & HidNpadStyleTag_NpadJoyDual) {
      info.name = "Joy-Con (L/R)";
    } else if (style & HidNpadStyleTag_NpadJoyLeft) {
      info.name = "Joy-Con (L)";
    } else if (style & HidNpadStyleTag_NpadJoyRight) {
      info.name = "Joy-Con (R)";
    } else {
      info.name = "Nintendo Switch controller";
    }
    info.guid = "switch-npad-" + std::to_string(i + 1);
    info.synthetic = false;
    out.push_back(std::move(info));
  }
}

X_RESULT SwitchInputDriver::GetDeviceState(DeviceId id, X_INPUT_STATE* out_state) {
  std::lock_guard<std::mutex> lock(mutex_);
  Slot* slot = FindSlot(id);
  if (!slot) {
    return X_ERROR_DEVICE_NOT_CONNECTED;
  }

  // Make sure packet_number is only incremented by 1, even if there have been
  // multiple updates between GetState calls. Also track `is_active` to
  // increment the packet number if it changed.
  const bool is_active = this->is_active();
  if (is_active != slot->is_active || (is_active && slot->state_changed)) {
    slot->state.packet_number = uint32_t(slot->state.packet_number) + 1;
    slot->is_active = is_active;
    slot->state_changed = false;
  }
  std::memcpy(out_state, &slot->state, sizeof(*out_state));
  if (!is_active) {
    // Simulate an "untouched" controller.
    std::memset(&out_state->gamepad, 0, sizeof(out_state->gamepad));
  }
  return X_ERROR_SUCCESS;
}

X_RESULT SwitchInputDriver::GetDeviceCapabilities(DeviceId id, uint32_t flags,
                                                  X_INPUT_CAPABILITIES* out_caps) {
  (void)flags;
  if (!out_caps) {
    return X_ERROR_BAD_ARGUMENTS;
  }
  std::lock_guard<std::mutex> lock(mutex_);
  Slot* slot = FindSlot(id);
  if (!slot) {
    return X_ERROR_DEVICE_NOT_CONNECTED;
  }
  std::memset(out_caps, 0, sizeof(*out_caps));
  out_caps->type = 0x01;      // XINPUT_DEVTYPE_GAMEPAD
  out_caps->sub_type = 0x01;  // XINPUT_DEVSUBTYPE_GAMEPAD
  const bool handheld = slot->npad_id == HidNpadIdType_No1 && slot->pad.active_handheld;
  out_caps->flags = handheld ? 0 : X_INPUT_CAPS_WIRELESS;
  out_caps->gamepad.buttons = 0xF3FF;
  out_caps->gamepad.left_trigger = 0xFF;
  out_caps->gamepad.right_trigger = 0xFF;
  out_caps->gamepad.thumb_lx = static_cast<int16_t>(0xFFFFu);
  out_caps->gamepad.thumb_ly = static_cast<int16_t>(0xFFFFu);
  out_caps->gamepad.thumb_rx = static_cast<int16_t>(0xFFFFu);
  out_caps->gamepad.thumb_ry = static_cast<int16_t>(0xFFFFu);
  out_caps->vibration.left_motor_speed = 0xFFFFu;
  out_caps->vibration.right_motor_speed = 0xFFFFu;
  return X_ERROR_SUCCESS;
}

X_RESULT SwitchInputDriver::SetDeviceVibration(DeviceId id, X_INPUT_VIBRATION* vibration) {
  std::lock_guard<std::mutex> lock(mutex_);
  Slot* slot = FindSlot(id);
  if (!slot) {
    return X_ERROR_DEVICE_NOT_CONNECTED;
  }

  HidNpadIdType npad_id = slot->npad_id;
  uint32_t style = 0;
  int count = 0;
  if (slot->npad_id == HidNpadIdType_No1 && slot->pad.active_handheld) {
    npad_id = HidNpadIdType_Handheld;
    style = HidNpadStyleTag_NpadHandheld;
    count = 2;
  } else {
    const uint32_t attached = hidGetNpadStyleSet(npad_id);
    if (attached & HidNpadStyleTag_NpadFullKey) {
      style = HidNpadStyleTag_NpadFullKey;
      count = 2;
    } else if (attached & HidNpadStyleTag_NpadJoyDual) {
      style = HidNpadStyleTag_NpadJoyDual;
      count = 2;
    } else if (attached & HidNpadStyleTag_NpadJoyLeft) {
      style = HidNpadStyleTag_NpadJoyLeft;
      count = 1;
    } else if (attached & HidNpadStyleTag_NpadJoyRight) {
      style = HidNpadStyleTag_NpadJoyRight;
      count = 1;
    } else {
      // Nothing that can rumble.
      return X_ERROR_SUCCESS;
    }
  }

  if (!slot->vibration_count || slot->vibration_npad_id != npad_id ||
      slot->vibration_style != style) {
    Result rc = hidInitializeVibrationDevices(slot->vibration_handles.data(), count, npad_id,
                                              static_cast<HidNpadStyleTag>(style));
    if (R_FAILED(rc)) {
      slot->vibration_count = 0;
      return X_ERROR_FUNCTION_FAILED;
    }
    slot->vibration_npad_id = npad_id;
    slot->vibration_style = style;
    slot->vibration_count = count;
    slot->vibration_sent = false;  // new or reassigned controller: it needs the state sent
    REXLOG_INFO("[rumble] vibration devices for npad {} style 0x{:X}: {} handle(s) {:08X} {:08X}", int(npad_id),
                style, count, slot->vibration_handles[0].type_value,
                count > 1 ? slot->vibration_handles[1].type_value : 0u);
  }

  // See the vibration_sent comment in Slot: same value as the last one sent, nothing to do.
  const uint16_t left = uint16_t(vibration->left_motor_speed);
  const uint16_t right = uint16_t(vibration->right_motor_speed);
  const unsigned gain=gtav_rumble_gain?gtav_rumble_gain():10u;
  if (slot->vibration_sent && slot->vibration_gain==gain && slot->vibration_left == left &&
      slot->vibration_right == right) {
    return X_ERROR_SUCCESS;
  }

  // XInput's left motor is the heavy low-frequency one, the right motor the
  // light high-frequency one.
  // An Xbox rumble motor is an eccentric mass: a faster motor shakes harder AND at a higher pitch. With a fixed
  // frequency the Joy-Cons only change loudness and every effect feels the same (user, 2026-10-08), so with
  // input_rumble_dynamic the frequency follows the motor speed too (low band 80-160 Hz, high band 200-320 Hz, inside
  // what the Joy-Con actuator plays well), and weak values are lifted (square root) so light effects are felt.
  HidVibrationValue value{};
  const float l = float(uint16_t(vibration->left_motor_speed)) / 65535.0f;
  const float r = float(uint16_t(vibration->right_motor_speed)) / 65535.0f;
  if (REXCVAR_GET(input_rumble_dynamic)) {
    value.amp_low = std::sqrt(l);
    value.freq_low = 80.0f + 80.0f * l;
    value.amp_high = std::sqrt(r) * 0.8f;
    value.freq_high = 200.0f + 120.0f * r;
  } else {
    value.amp_low = l;
    value.freq_low = 160.0f;
    value.amp_high = r;
    value.freq_high = 320.0f;
  }
  value.amp_low *= gain*.1f;value.amp_high *= gain*.1f;
  std::array<HidVibrationValue, 2> values = {value, value};
  if (R_FAILED(hidSendVibrationValues(slot->vibration_handles.data(), values.data(),
                                      slot->vibration_count))) {
    slot->vibration_sent = false;  // retried on the next call
    return X_ERROR_FUNCTION_FAILED;
  }
  if (!slot->vibration_sent || (left && !slot->vibration_left) || (right && !slot->vibration_right)) {
    static int logged = 0;
    if (logged < 20) {
      ++logged;
      REXLOG_INFO("[rumble] sent low {:.2f} high {:.2f} to {} handle(s)", value.amp_low, value.amp_high,
                  slot->vibration_count);
    }
  }
  slot->vibration_gain=gain;
  slot->vibration_sent = true;
  slot->vibration_left = left;
  slot->vibration_right = right;
  return X_ERROR_SUCCESS;
}

X_RESULT SwitchInputDriver::GetDeviceKeystroke(DeviceId id, uint32_t flags,
                                               X_INPUT_KEYSTROKE* out_keystroke) {
  (void)flags;
  if (!out_keystroke) {
    return X_ERROR_BAD_ARGUMENTS;
  }
  std::lock_guard<std::mutex> lock(mutex_);
  Slot* slot = FindSlot(id);
  if (!slot) {
    return X_ERROR_DEVICE_NOT_CONNECTED;
  }

  // If input is not active (e.g. due to a dialog overlay), force buttons to
  // "unpressed". The algorithm will automatically send UP events when
  // 'is_active()' goes low and DOWN events when it goes high again.
  const bool is_active = this->is_active();
  const uint64_t curr_butts =
      is_active ? (static_cast<uint64_t>(static_cast<uint16_t>(slot->state.gamepad.buttons)) |
                   AnalogToKeyfield(slot->state.gamepad))
                : uint64_t(0);

  // Handle repeating
  const auto guest_now = static_cast<uint32_t>(rex::chrono::Clock::QueryGuestUptimeMillis());
  if (slot->repeat_state == RepeatState::kWaiting &&
      (slot->repeat_time + kRepeatDelayMs < guest_now)) {
    slot->repeat_state = RepeatState::kRepeating;
  }
  if (slot->repeat_state == RepeatState::kRepeating &&
      (slot->repeat_time + kRepeatRateMs < guest_now)) {
    slot->repeat_time = guest_now;
    rex::ui::VirtualKey vk = kVkLookup.at(slot->repeat_index);
    out_keystroke->virtual_key = uint16_t(vk);
    out_keystroke->unicode = 0;
    // InputSystem stamps the guest user this device is assigned to.
    out_keystroke->user_index = 0;
    out_keystroke->hid_code = 0;
    out_keystroke->flags = X_INPUT_KEYSTROKE_KEYDOWN | X_INPUT_KEYSTROKE_REPEAT;
    return X_ERROR_SUCCESS;
  }

  const uint64_t butts_changed = curr_butts ^ slot->key_buttons;
  if (!butts_changed) {
    return X_ERROR_EMPTY;
  }

  // First try to clear buttons with up events. This is to match xinput
  // behavior when transitioning thumb sticks, e.g. so that THUMB_UPLEFT is
  // up before THUMB_LEFT is down.
  for (auto [clear_pass, pass] = std::tuple{true, 0}; pass < 2; clear_pass = false, pass++) {
    for (uint8_t i = 0; i < uint8_t(std::size(kVkLookup)); i++) {
      const uint64_t fbutton = uint64_t(1) << i;
      if (!(butts_changed & fbutton)) {
        continue;
      }
      rex::ui::VirtualKey vk = kVkLookup.at(i);
      if (vk == rex::ui::VirtualKey::kNone) {
        continue;
      }

      out_keystroke->virtual_key = uint16_t(vk);
      out_keystroke->unicode = 0;
      out_keystroke->user_index = 0;
      out_keystroke->hid_code = 0;

      const bool is_pressed = curr_butts & fbutton;
      if (clear_pass && !is_pressed) {
        out_keystroke->flags = X_INPUT_KEYSTROKE_KEYUP;
        slot->key_buttons &= ~fbutton;
        slot->repeat_state = RepeatState::kIdle;
        return X_ERROR_SUCCESS;
      }
      if (!clear_pass && is_pressed) {
        out_keystroke->flags = X_INPUT_KEYSTROKE_KEYDOWN;
        slot->key_buttons |= fbutton;
        slot->repeat_state = RepeatState::kWaiting;
        slot->repeat_index = i;
        slot->repeat_time = guest_now;
        return X_ERROR_SUCCESS;
      }
    }
  }
  return X_ERROR_EMPTY;
}

}  // namespace rex::input::nx
