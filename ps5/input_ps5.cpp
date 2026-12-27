// reEye: DualSense controllers through libScePad, as the 360's controllers 1 to 4. Controller 1 is the user who
// started the app; 2 to 4 are the other signed-in users whose controllers are on (guest accounts will do), for the
// game's split screen. The pad data prefix, button bits and user handling follow reSplit2's and reKing's
// ps5/input_ps5.cpp (from reUndr's input_ps5.c, MIT, bystritskiy).
// What a DualSense does beyond that (adaptive triggers, light bar, haptics, speaker, gyro) is in dualsense_ps5.cpp.
// ReXGlue's default input system takes it in place of SDL's gamepads on the PS5 (patches/rexglue-ps5.patch).
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>

#include <rex/input/input.h>
#include <rex/input/input_driver.h>
#include <rex/logging.h>

#include "dualsense_ps5.h"

extern "C" {
int scePadInit(void);
int scePadOpen(int user, int type, int index, const void* param);
int scePadGetHandle(int user, int type, int index);
int scePadClose(int handle);
int scePadReadState(int handle, void* data);
int scePadSetVibration(int handle, const void* motors);
int scePadSetVibrationMode(int handle, int mode);
int sceUserServiceInitialize(const void* param);
int sceUserServiceGetInitialUser(int* user);
int sceUserServiceGetLoginUserIdList(void* list);  // four signed user ids, -1 where none
}

namespace rex::input::ps5 {

namespace {
// the public prefix of libScePad's state, padded to well past its real size
struct PadData {
  uint32_t buttons;
  uint8_t lx, ly, rx, ry, l2, r2;
  uint8_t reserved[66];
  uint8_t connected;
  uint8_t tail[179];
};
static_assert(offsetof(PadData, connected) == 76, "libScePad connected ABI");

constexpr uint32_t kL3 = 0x2, kR3 = 0x4, kOptions = 0x8, kUp = 0x10, kRight = 0x20, kDown = 0x40, kLeft = 0x80,
                   kL1 = 0x400, kR1 = 0x800, kTriangle = 0x1000, kCircle = 0x2000, kCross = 0x4000,
                   kSquare = 0x8000, kTouchpad = 0x100000;

// DualSense button → Xbox 360 button (Cross is A, Circle B, Square X, Triangle Y; Options is Start, the touchpad
// Back)
constexpr struct {
  uint32_t ps5;
  uint16_t xbox;
} kButtons[] = {
    {kUp, X_INPUT_GAMEPAD_DPAD_UP},       {kDown, X_INPUT_GAMEPAD_DPAD_DOWN},
    {kLeft, X_INPUT_GAMEPAD_DPAD_LEFT},   {kRight, X_INPUT_GAMEPAD_DPAD_RIGHT},
    {kOptions, X_INPUT_GAMEPAD_START},    {kTouchpad, X_INPUT_GAMEPAD_BACK},
    {kL3, X_INPUT_GAMEPAD_LEFT_THUMB},    {kR3, X_INPUT_GAMEPAD_RIGHT_THUMB},
    {kL1, X_INPUT_GAMEPAD_LEFT_SHOULDER}, {kR1, X_INPUT_GAMEPAD_RIGHT_SHOULDER},
    {kCross, X_INPUT_GAMEPAD_A},          {kCircle, X_INPUT_GAMEPAD_B},
    {kSquare, X_INPUT_GAMEPAD_X},         {kTriangle, X_INPUT_GAMEPAD_Y},
};

// a libScePad stick (0-255, 128 centred, y down) as XInput's: -32768..32767, y up when `flip`
int16_t Axis(uint8_t v, bool flip) {
  int d = int(v) - 128;
  int a = d >= 0 ? d * 32767 / 127 : d * 256;
  if (flip) a = a == -32768 ? 32767 : -a;
  return int16_t(a);
}

constexpr int kPorts = 4;
constexpr int kNoUser = -1;
bool ValidUser(int u) { return u >= 0 && u != 255; }
}  // namespace

class Ps5InputDriver final : public InputDriver {
 public:
  Ps5InputDriver() : InputDriver(nullptr, 0) {}

  X_STATUS Setup() override {
    sceUserServiceInitialize(nullptr);  // already done is fine
    int rc = scePadInit();
    if (rc < 0) REXLOG_WARN("input: scePadInit {:08X}", uint32_t(rc));
    std::lock_guard<std::mutex> lock(lock_);
    Scan(true);
    if (slots_[0].handle < 0) {
      REXLOG_ERROR("input: no controller for the starting user {:X}", uint32_t(slots_[0].user));
      return X_STATUS_UNSUCCESSFUL;
    }
    return X_STATUS_SUCCESS;
  }

  X_RESULT GetCapabilities(uint32_t user_index, uint32_t, X_INPUT_CAPABILITIES* out_caps) override {
    {
      std::lock_guard<std::mutex> lock(lock_);
      PadData d;
      if (user_index >= kPorts || !Read(user_index, d)) return X_ERROR_DEVICE_NOT_CONNECTED;
    }
    if (out_caps) {
      std::memset(out_caps, 0, sizeof(*out_caps));
      out_caps->type = 0x01;      // XINPUT_DEVTYPE_GAMEPAD
      out_caps->sub_type = 0x01;  // XINPUT_DEVSUBTYPE_GAMEPAD
      out_caps->gamepad.buttons = 0xFFFF;
      out_caps->gamepad.left_trigger = 0xFF;
      out_caps->gamepad.right_trigger = 0xFF;
      out_caps->gamepad.thumb_lx = int16_t(0x7FFF);
      out_caps->gamepad.thumb_ly = int16_t(0x7FFF);
      out_caps->gamepad.thumb_rx = int16_t(0x7FFF);
      out_caps->gamepad.thumb_ry = int16_t(0x7FFF);
      out_caps->vibration.left_motor_speed = 0xFFFF;
      out_caps->vibration.right_motor_speed = 0xFFFF;
    }
    return X_ERROR_SUCCESS;
  }

  X_RESULT GetState(uint32_t user_index, X_INPUT_STATE* out_state) override {
    if (user_index >= kPorts) return X_ERROR_DEVICE_NOT_CONNECTED;
    PadData d;
    std::lock_guard<std::mutex> lock(lock_);
    if (!Read(user_index, d)) return X_ERROR_DEVICE_NOT_CONNECTED;
    Slot& s = slots_[user_index];
    reeye::ds::Update(int(user_index), reinterpret_cast<const uint8_t*>(&d), d.l2, d.r2);
    uint16_t buttons = 0;
    for (const auto& b : kButtons) {
      if (d.buttons & b.ps5) buttons |= b.xbox;
    }
    if (out_state) {
      if (std::memcmp(&d, &s.last, offsetof(PadData, reserved)) != 0) {
        std::memcpy(&s.last, &d, offsetof(PadData, reserved));
        s.packet++;
      }
      out_state->packet_number = s.packet;
      out_state->gamepad.buttons = buttons;
      out_state->gamepad.left_trigger = d.l2;
      out_state->gamepad.right_trigger = d.r2;
      out_state->gamepad.thumb_lx = Axis(d.lx, false);
      out_state->gamepad.thumb_ly = Axis(d.ly, true);
      out_state->gamepad.thumb_rx = Axis(d.rx, false);
      out_state->gamepad.thumb_ry = Axis(d.ry, true);
    }
    return X_ERROR_SUCCESS;
  }

  X_RESULT SetState(uint32_t user_index, X_INPUT_VIBRATION* vibration) override {
    if (user_index >= kPorts) return X_ERROR_DEVICE_NOT_CONNECTED;
    std::lock_guard<std::mutex> lock(lock_);
    Slot& s = slots_[user_index];
    if (s.handle < 0 || !s.connected) return X_ERROR_DEVICE_NOT_CONNECTED;
    if (vibration) {
      const uint8_t motors[2] = {uint8_t(uint16_t(vibration->left_motor_speed) >> 8),
                                 uint8_t(uint16_t(vibration->right_motor_speed) >> 8)};
      if (!reeye::ds::Rumble(int(user_index), motors[0], motors[1])) scePadSetVibration(s.handle, motors);
    }
    return X_ERROR_SUCCESS;
  }

  X_RESULT GetKeystroke(uint32_t user_index, uint32_t, X_INPUT_KEYSTROKE*) override {
    if (user_index >= kPorts) return X_ERROR_DEVICE_NOT_CONNECTED;
    std::lock_guard<std::mutex> lock(lock_);
    const Slot& s = slots_[user_index];
    return s.handle >= 0 && s.connected ? X_ERROR_EMPTY : X_ERROR_DEVICE_NOT_CONNECTED;
  }

 private:
  struct Slot {
    int user = kNoUser, handle = -1;
    bool owned = false, connected = false;
    PadData last{};
    uint32_t packet = 0;
  };

  void Connection(int port, bool on) {
    Slot& s = slots_[port];
    if (s.connected == on) return;
    s.connected = on;
    REXLOG_INFO("input: controller {} {} (user {:X})", port + 1, on ? "connected" : "disconnected",
                uint32_t(s.user));
    if (on) {
      reeye::ds::Attach(port, s.user, s.handle);
    } else {
      reeye::ds::Detach(port);
    }
  }

  void Release(int port) {
    Slot& s = slots_[port];
    Connection(port, false);  // while its handle is still open
    if (s.handle >= 0) {
      const uint8_t stop[2] = {0, 0};
      scePadSetVibration(s.handle, stop);
      if (s.owned) scePadClose(s.handle);
    }
    s.handle = -1;
    s.owned = false;
  }

  static void Open(Slot& s) {
    if (s.handle >= 0 || !ValidUser(s.user)) return;
    s.handle = scePadOpen(s.user, 0, 0, nullptr);
    s.owned = s.handle >= 0;
    if (s.handle < 0) s.handle = scePadGetHandle(s.user, 0, 0);  // already open (the system's own handle)
    if (s.handle >= 0) scePadSetVibrationMode(s.handle, 2);
  }

  // the port's controller state; false if it has none, or it's off
  bool Read(int port, PadData& d) {
    Scan(false);
    std::memset(&d, 0, sizeof d);
    Slot& s = slots_[port];
    if (s.handle < 0) return false;
    if (scePadReadState(s.handle, &d) < 0) {
      Release(port);
      return false;
    }
    Connection(port, d.connected != 0);
    return s.connected;
  }

  // At most once a second: controller 1 on the starting user, 2 to 4 on the other signed-in users with a controller
  // on. A port whose controller is off goes to the next such user.
  void Scan(bool now) {
    const auto t = std::chrono::steady_clock::now();
    if (!now && t < next_scan_) return;
    next_scan_ = t + std::chrono::seconds(1);
    struct {
      int user[4];
    } users = {{-1, -1, -1, -1}};
    const bool listed = sceUserServiceGetLoginUserIdList(&users) >= 0;
    auto signed_in = [&](int u) {
      return std::find(std::begin(users.user), std::end(users.user), u) != std::end(users.user);
    };
    auto taken = [&](int u) {
      for (const Slot& s : slots_)
        if (s.user == u) return true;
      return false;
    };
    for (int i = 0; i < kPorts; i++) {
      if (listed && ValidUser(slots_[i].user) && !signed_in(slots_[i].user)) {
        Release(i);
        slots_[i].user = kNoUser;
      }
    }
    int initial = kNoUser;
    sceUserServiceGetInitialUser(&initial);
    if (!ValidUser(slots_[0].user) && ValidUser(initial) && (!listed || signed_in(initial))) {
      for (int i = 1; i < kPorts; i++) {
        if (slots_[i].user == initial) {
          Release(i);
          slots_[i].user = kNoUser;
        }
      }
      slots_[0].user = initial;
    }
    for (Slot& s : slots_) Open(s);
    if (slots_[0].handle >= 0 && !slots_[0].connected) {
      PadData d{};
      if (scePadReadState(slots_[0].handle, &d) >= 0) Connection(0, d.connected != 0);
    }
    if (!listed) return;
    for (int i = 1; i < kPorts; i++) {
      Slot& s = slots_[i];
      PadData probe{};
      if (s.handle >= 0 && scePadReadState(s.handle, &probe) >= 0 && probe.connected) {
        Connection(i, true);
        continue;
      }
      for (int u : users.user) {
        if (!ValidUser(u) || taken(u)) continue;
        Slot c;
        c.user = u;
        Open(c);
        std::memset(&probe, 0, sizeof probe);
        if (c.handle >= 0 && scePadReadState(c.handle, &probe) >= 0 && probe.connected) {
          Release(i);
          slots_[i] = c;
          Connection(i, true);
          break;
        }
        if (c.handle >= 0 && c.owned) scePadClose(c.handle);
      }
    }
  }

  std::mutex lock_;
  Slot slots_[kPorts];
  std::chrono::steady_clock::time_point next_scan_{};
};

// called by ReXGlue's CreateDefaultInputSystem on the PS5
std::unique_ptr<InputDriver> CreatePs5InputDriver() {
  return std::make_unique<Ps5InputDriver>();
}

}  // namespace rex::input::ps5
