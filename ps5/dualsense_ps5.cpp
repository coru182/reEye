// reEye: the DualSense's own features on the PS5: adaptive triggers, light bar, haptics, speaker and gyro.
//
// Triggers, light and gyro go through libScePad. The haptics and the speaker are audio: libSceAudioOut has a port for
// each controller's actuators (type 10, left and right grip) and one for its speaker (type 4). Each controller with
// something to play has a thread that mixes 256 samples at a time (5.3 ms) and sleeps when there is nothing left.
//
// The actuators only listen to the audio port in vibration mode 1; the motor levels of scePadSetVibration only work in
// mode 2. A controller starts in mode 2 and changes to 1 once its audio port is open, so if the port can't be opened,
// or stops, the game's plain rumble keeps working.
#include "dualsense_ps5.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstring>
#include <mutex>
#include <thread>

#include <rex/logging.h>

#include "ge_dualsense.h"

extern "C" {
int scePadSetTriggerEffect(int handle, const void* param);
int scePadSetLightBar(int handle, const void* rgba);
int scePadResetLightBar(int handle);
int scePadSetMotionSensorState(int handle, bool on);
int scePadSetVibration(int handle, const void* motors);
int scePadSetVibrationMode(int handle, int mode);
int sceAudioOutInit(void);
int sceAudioOutOpen(int user, int type, int index, unsigned grain, unsigned rate, unsigned format);
int sceAudioOutOutput(int handle, const void* samples);
int sceAudioOutSetVolume(int handle, int channel_mask, const int* volumes);
int sceAudioOutClose(int handle);
}

namespace reeye::ds {
namespace {

constexpr int kPorts = 4;
constexpr int kGrain = 256;
constexpr float kRate = 48000.f;
constexpr int kPortSpeaker = 4, kPortHaptics = 10;
constexpr unsigned kMono16 = 0, kStereo16 = 1;
constexpr int kModeHaptics = 1, kModeMotors = 2;
constexpr auto kForget = std::chrono::milliseconds(250);  // a port the game stopped setting

// libScePad's trigger effect: a mask of the triggers it is for, then one command for each (L2, R2)
struct TriggerCommand {
  uint32_t mode;
  uint32_t reserved;
  uint8_t data[48];
};
struct TriggerParam {
  uint8_t mask;
  uint8_t reserved[7];
  TriggerCommand command[2];
};
static_assert(sizeof(TriggerCommand) == 56 && sizeof(TriggerParam) == 120, "libScePad trigger effect ABI");

// libScePad's state: the angular velocity (radians a second: pitch, yaw, roll) and the sample's time (microseconds)
constexpr size_t kPadGyro = 40, kPadTime = 80;

using Clock = std::chrono::steady_clock;

struct Voice {
  Kick kick;
  float at = 0;     // samples played
  float phase = 0;  // 0 to 1
  bool on = false;
};

struct Speech {
  const int16_t* samples = nullptr;
  size_t count = 0, at = 0;
  float volume = 1;
};

struct Pad {
  // the input driver's side (its lock)
  int user = -1, handle = -1;
  Look now;               // what the controller has
  bool set = false;       // `now` was sent at least once
  bool pressed[2] = {};   // L2, R2, for triggers with their own press point
  bool motion = false;
  uint64_t gyro_time = 0;
  int errors = 0;

  // both sides (Pad::lock)
  std::mutex lock;
  Look want;
  Clock::time_point wanted{};
  double yaw = 0, pitch = 0;
  bool turned = false;

  // the mixer's (Pad::lock)
  std::condition_variable wake;
  std::thread thread;
  bool run = false;
  bool haptics = false;        // the actuators' port is open and the controller listens to it
  bool haptics_failed = false;
  bool speaker_failed = false;
  Voice voices[8];
  Speech speech[4];
  float strong = 0, weak = 0;  // the game's own rumble, 0 to 1
  Clock::time_point kicked{};  // the last knock: the game's rumble for the same shot stays out of it
};
Pad g_pads[kPorts];

uint32_t Hex(int rc) { return uint32_t(rc); }

void Fill(TriggerCommand& c, const Trigger& t) {
  std::memset(&c, 0, sizeof c);
  c.mode = t.mode;
  c.data[0] = t.a;
  c.data[1] = t.b;
  c.data[2] = t.c;
}

// a few errors of each controller are logged, not one a frame
void Check(Pad& p, int port, const char* what, int rc) {
  if (rc >= 0 || p.errors >= 8) return;
  p.errors++;
  REXLOG_WARN("dualsense: controller {}: {} {:08X}", port + 1, what, Hex(rc));
}

void Send(Pad& p, int port, const Look& look) {
  if (!p.set || !(look.l2 == p.now.l2) || !(look.r2 == p.now.r2)) {
    TriggerParam t;
    std::memset(&t, 0, sizeof t);
    t.mask = 3;
    Fill(t.command[0], look.l2);
    Fill(t.command[1], look.r2);
    Check(p, port, "scePadSetTriggerEffect", scePadSetTriggerEffect(p.handle, &t));
  }
  if (look.light) {
    if (!p.set || !p.now.light || look.r != p.now.r || look.g != p.now.g || look.b != p.now.b) {
      const uint8_t rgba[4] = {look.r, look.g, look.b, 0};
      Check(p, port, "scePadSetLightBar", scePadSetLightBar(p.handle, rgba));
    }
  } else if (p.set && p.now.light) {
    Check(p, port, "scePadResetLightBar", scePadResetLightBar(p.handle));
  }
  p.now = look;
  p.set = true;
}

// the pull the game sees: a trigger with its own press point is either pressed or not
uint8_t Pull(uint8_t raw, const Trigger& t, bool& pressed) {
  if (t.press == 0) {
    pressed = false;
    return raw;
  }
  pressed = pressed ? raw >= t.release : raw >= t.press;
  return pressed ? 255 : 0;
}

bool Busy(const Pad& p) {
  if (p.strong > 0 || p.weak > 0) return true;
  for (const Voice& v : p.voices)
    if (v.on) return true;
  for (const Speech& s : p.speech)
    if (s.samples) return true;
  return false;
}

struct Rumbler {
  float strong = 0, weak = 0;        // follow the game's levels without clicks
  float strong_phase = 0, weak_phase = 0;
  uint32_t seed = 0x1234567;
  float Noise() {
    seed = seed * 1664525u + 1013904223u;
    return float(int32_t(seed)) / 2147483648.f;
  }
};

constexpr float kTau = 6.2831853f;

// 256 frames for the two actuators
void MixHaptics(Pad& p, Rumbler& r, int16_t* out) {
  const bool own = Clock::now() - p.kicked < std::chrono::milliseconds(180);
  const float strong = own ? 0.f : p.strong, weak = own ? 0.f : p.weak;
  for (int i = 0; i < kGrain; ++i) {
    r.strong += (strong - r.strong) * 0.004f;
    r.weak += (weak - r.weak) * 0.004f;
    r.strong_phase += 58.f / kRate;
    r.weak_phase += 165.f / kRate;
    r.strong_phase -= std::floor(r.strong_phase);
    r.weak_phase -= std::floor(r.weak_phase);
    const float both =
        0.8f * r.strong * std::sin(kTau * r.strong_phase) + 0.45f * r.weak * std::sin(kTau * r.weak_phase);
    float left = both, right = both;
    for (Voice& v : p.voices) {
      if (!v.on) continue;
      const float length = v.kick.ms * kRate / 1000.f;
      const float t = v.at / length;
      if (t >= 1.f) {
        v.on = false;
        continue;
      }
      const float fall = (1.f - t) * (1.f - t);
      v.phase += (v.kick.to_hz + (v.kick.from_hz - v.kick.to_hz) * fall) / kRate;
      v.phase -= std::floor(v.phase);
      const float attack = std::min(1.f, v.at / 48.f);  // 1 ms
      const float grit = v.at < 480.f ? v.kick.grit * (1.f - v.at / 480.f) * r.Noise() : 0.f;  // 10 ms
      const float s = v.kick.level * attack * fall * (std::sin(kTau * v.phase) + grit);
      left += s * std::min(1.f, 2.f * (1.f - v.kick.pan));
      right += s * std::min(1.f, 2.f * v.kick.pan);
      v.at += 1.f;
    }
    out[2 * i] = int16_t(std::clamp(left, -1.f, 1.f) * 32000.f);
    out[2 * i + 1] = int16_t(std::clamp(right, -1.f, 1.f) * 32000.f);
  }
}

bool MixSpeech(Pad& p, float* mono) {
  std::fill(mono, mono + kGrain, 0.f);
  bool any = false;
  for (Speech& s : p.speech) {
    if (!s.samples) continue;
    any = true;
    for (int i = 0; i < kGrain && s.at < s.count; ++i) mono[i] += s.volume * float(s.samples[s.at++]);
    if (s.at >= s.count) s.samples = nullptr;
  }
  return any;
}

// One controller's mixer. It opens the ports itself: opening one can take a while, and the game shouldn't wait.
void Mixer(int port, int user, int pad) {
  Pad& p = g_pads[port];
  sceAudioOutInit();  // already initialized is fine
  int haptics = -1, speaker = -1;
  unsigned speaker_format = kStereo16;
  Rumbler rumbler;
  int16_t out[kGrain * 2];
  float mono[kGrain];
  int quiet = 0;  // buffers of silence since the last sound: a few are played, so nothing is cut short

  auto to_motors = [&] {
    if (haptics >= 0) sceAudioOutClose(haptics);
    haptics = -1;
    scePadSetVibrationMode(pad, kModeMotors);
    p.haptics = false;
  };

  std::unique_lock<std::mutex> lock(p.lock);
  while (p.run) {
    const bool wanted = HapticsWanted();
    if (wanted && haptics < 0 && !p.haptics_failed) {
      lock.unlock();
      const int h = sceAudioOutOpen(user, kPortHaptics, 0, kGrain, unsigned(kRate), kStereo16);
      const int rc = h >= 0 ? scePadSetVibrationMode(pad, kModeHaptics) : h;
      if (h >= 0 && rc < 0) sceAudioOutClose(h);
      lock.lock();
      if (rc >= 0) {
        const uint8_t still[2] = {0, 0};
        scePadSetVibration(pad, still);
        haptics = h;
        p.haptics = true;
        REXLOG_INFO("dualsense: controller {}: haptics on (port {:X})", port + 1, Hex(h));
      } else {
        scePadSetVibrationMode(pad, kModeMotors);
        p.haptics_failed = true;
        REXLOG_WARN("dualsense: controller {}: no haptics ({:08X}), plain rumble instead", port + 1, Hex(rc));
      }
      continue;
    }
    if (!wanted && haptics >= 0) {
      to_motors();
      REXLOG_INFO("dualsense: controller {}: haptics off, plain rumble", port + 1);
    }
    if (!Busy(p) && ++quiet > 8) {
      p.wake.wait_for(lock, std::chrono::milliseconds(500));  // the settings may change meanwhile
      if (Busy(p)) quiet = 0;
      continue;
    }
    if (Busy(p)) quiet = 0;
    if (haptics < 0) {
      for (Voice& v : p.voices) v.on = false;
      p.strong = p.weak = 0;
    }
    if (haptics >= 0) MixHaptics(p, rumbler, out);
    const bool speaks = MixSpeech(p, mono);
    const bool open_speaker = speaks && speaker < 0 && !p.speaker_failed;
    lock.unlock();

    bool played = false;
    int haptics_rc = 0, speaker_rc = 0;
    if (haptics >= 0) {
      haptics_rc = sceAudioOutOutput(haptics, out);
      played = true;
    }
    if (open_speaker) {
      // two channels, or one if it won't have two
      speaker_format = kStereo16;
      speaker = sceAudioOutOpen(user, kPortSpeaker, 0, kGrain, unsigned(kRate), kStereo16);
      if (speaker < 0) {
        speaker_format = kMono16;
        speaker = sceAudioOutOpen(user, kPortSpeaker, 0, kGrain, unsigned(kRate), kMono16);
      }
      speaker_rc = speaker;
      if (speaker >= 0) {
        const int unity[2] = {32768, 32768};
        sceAudioOutSetVolume(speaker, speaker_format == kStereo16 ? 3 : 1, unity);
        REXLOG_INFO("dualsense: controller {}: speaker on (port {:X}, {})", port + 1, Hex(speaker),
                    speaker_format == kStereo16 ? "stereo" : "mono");
      }
    }
    if (speaker >= 0) {
      int16_t say[kGrain * 2];
      const int channels = speaker_format == kStereo16 ? 2 : 1;
      for (int i = 0; i < kGrain; ++i)
        for (int c = 0; c < channels; ++c) say[i * channels + c] = int16_t(std::clamp(mono[i], -32768.f, 32767.f));
      speaker_rc = sceAudioOutOutput(speaker, say);
      played = true;
    }
    // nothing to pace the loop with: a buffer's time
    if (!played) std::this_thread::sleep_for(std::chrono::microseconds(5333));

    lock.lock();
    if (haptics_rc < 0) {
      REXLOG_WARN("dualsense: controller {}: the haptics stopped ({:08X}), plain rumble instead", port + 1,
                  Hex(haptics_rc));
      p.haptics_failed = true;
      to_motors();
    }
    if (speaker_rc < 0) {
      REXLOG_WARN("dualsense: controller {}: no speaker ({:08X})", port + 1, Hex(speaker_rc));
      if (speaker >= 0) sceAudioOutClose(speaker);
      speaker = -1;
      p.speaker_failed = true;
    }
  }
  p.haptics = false;
  lock.unlock();
  if (haptics >= 0) sceAudioOutClose(haptics);
  if (speaker >= 0) sceAudioOutClose(speaker);
}

}  // namespace

void Attach(int port, int user, int handle) {
  if (port < 0 || port >= kPorts) return;
  Detach(port);
  Pad& p = g_pads[port];
  p.user = user;
  p.handle = handle;
  p.set = false;
  p.errors = 0;
  p.motion = false;
  p.gyro_time = 0;
  p.pressed[0] = p.pressed[1] = false;
  scePadSetVibrationMode(handle, kModeMotors);  // it may come back from haptics
  {
    std::lock_guard<std::mutex> lock(p.lock);
    p.want = Look{};
    p.haptics = p.haptics_failed = p.speaker_failed = false;
    p.strong = p.weak = 0;
    for (Voice& v : p.voices) v.on = false;
    for (Speech& s : p.speech) s.samples = nullptr;
    p.yaw = p.pitch = 0;
    p.turned = false;
    p.run = true;
  }
  p.thread = std::thread(Mixer, port, user, handle);
}

void Detach(int port) {
  if (port < 0 || port >= kPorts) return;
  Pad& p = g_pads[port];
  if (p.handle < 0) return;
  {
    std::lock_guard<std::mutex> lock(p.lock);
    p.run = false;
  }
  p.wake.notify_all();
  if (p.thread.joinable()) p.thread.join();
  Send(p, port, Look{});  // free triggers and its own light for whatever uses it next
  p.handle = -1;
}

void Update(int port, const uint8_t* pad, uint8_t& l2, uint8_t& r2) {
  if (port < 0 || port >= kPorts) return;
  Pad& p = g_pads[port];
  if (p.handle < 0) return;
  const bool gyro = GyroWanted();
  if (gyro != p.motion) {
    Check(p, port, "scePadSetMotionSensorState", scePadSetMotionSensorState(p.handle, gyro));
    p.motion = gyro;
    p.gyro_time = 0;
  }
  Look look;
  {
    std::lock_guard<std::mutex> lock(p.lock);
    if (Clock::now() - p.wanted < kForget) look = p.want;
    if (gyro) {
      float w[3];
      uint64_t time;
      std::memcpy(w, pad + kPadGyro, sizeof w);
      std::memcpy(&time, pad + kPadTime, sizeof time);
      if (p.gyro_time != 0 && time > p.gyro_time && time - p.gyro_time < 100000 && std::isfinite(w[0]) &&
          std::isfinite(w[1])) {
        const double dt = double(time - p.gyro_time) * 1e-6;
        p.pitch += w[0] * dt;
        p.yaw -= w[1] * dt;  // libScePad's yaw grows to the left
        p.turned = true;
      }
      p.gyro_time = time;
    }
  }
  if (!p.set || !(look == p.now)) Send(p, port, look);
  l2 = Pull(l2, look.l2, p.pressed[0]);
  r2 = Pull(r2, look.r2, p.pressed[1]);
}

bool Rumble(int port, uint8_t strong, uint8_t weak) {
  if (port < 0 || port >= kPorts) return false;
  Pad& p = g_pads[port];
  std::lock_guard<std::mutex> lock(p.lock);
  if (!p.haptics) return false;
  p.strong = float(strong) / 255.f;
  p.weak = float(weak) / 255.f;
  p.wake.notify_all();
  return true;
}

void Set(uint32_t port, const Look& look) {
  if (port >= uint32_t(kPorts)) return;
  Pad& p = g_pads[port];
  std::lock_guard<std::mutex> lock(p.lock);
  p.want = look;
  p.wanted = Clock::now();
}

void Knock(uint32_t port, const Kick& kick) {
  if (port >= uint32_t(kPorts)) return;
  Pad& p = g_pads[port];
  std::lock_guard<std::mutex> lock(p.lock);
  if (!p.run || !p.haptics) return;
  Voice* v = &p.voices[0];
  for (Voice& c : p.voices) {
    if (!c.on) {
      v = &c;
      break;
    }
    if (c.at > v->at) v = &c;  // all busy: the oldest gives way
  }
  *v = Voice{kick, 0.f, 0.f, true};
  p.kicked = Clock::now();
  p.wake.notify_all();
}

bool Haptics(uint32_t port) {
  if (port >= uint32_t(kPorts)) return false;
  Pad& p = g_pads[port];
  std::lock_guard<std::mutex> lock(p.lock);
  return p.haptics;
}

void Speak(uint32_t port, const int16_t* samples, size_t count, float volume) {
  if (port >= uint32_t(kPorts) || !samples || count == 0) return;
  Pad& p = g_pads[port];
  std::lock_guard<std::mutex> lock(p.lock);
  if (!p.run || p.speaker_failed) return;
  Speech* s = &p.speech[0];
  for (Speech& c : p.speech) {
    if (!c.samples) {
      s = &c;
      break;
    }
    if (c.count - c.at < s->count - s->at) s = &c;  // all busy: the one nearest its end
  }
  *s = Speech{samples, count, 0, volume};
  p.wake.notify_all();
}

bool Turned(uint32_t port, float& yaw, float& pitch) {
  yaw = pitch = 0;
  if (port >= uint32_t(kPorts)) return false;
  Pad& p = g_pads[port];
  std::lock_guard<std::mutex> lock(p.lock);
  if (!p.turned) return false;
  yaw = float(p.yaw);
  pitch = float(p.pitch);
  p.yaw = p.pitch = 0;
  p.turned = false;
  return true;
}

}  // namespace reeye::ds
