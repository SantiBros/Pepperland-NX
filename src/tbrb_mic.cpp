// Microphone for vocals (1.1.0).
//
// How the Xbox 360 game gets its microphone (read from the translated code; addresses are the
// game's):
// - Synth init (sub_824D1590) makes one MicXbox (Harmonix's Mic class for the 360, constructor
//   sub_824CCA20) per USB port and starts four port threads (sub_824D3C00, sub_824D39C8).
// - Each port thread (sub_824D34A0, object in r3: +4 port number, +8 "stop", +9 "a mic is here")
//   asks the XDK's USB microphone library every 10 ms whether a microphone is plugged in
//   (sub_8288E7B0, on top of the kernel's MicDeviceRequest). When one is, it reads its USB
//   descriptor, matches it against the mic types in the game's config ("generic_usb" when none
//   match), tells the game a microphone is connected (sub_824D3148), and then reads its audio:
//   every USB packet is byte-swapped to big-endian 16-bit samples by the library and handed to the
//   game with sub_824D31A0(port, samples, bytes), which puts them in that port's MicXbox. The game
//   treats them as mono 48000 Hz (MicXbox::GetSampleRate returns 48000). When the microphone goes
//   away, sub_824D3268 tells the game.
// - MicDeviceRequest is undocumented and no emulator implements it, so on this port the library
//   never sees a microphone.
//
// Here the port thread of port 0 is replaced (when tbrb_mic is "auto"): it takes its samples from
// the Switch's own audio input (audin:u: a headset on the 3.5 mm jack, or whatever other input the
// system lists) and hands them to the game exactly as the library would, with the same calls. The
// other three ports have no microphone. With tbrb_mic "off" the game's own thread runs, as in 1.0.0.
//
// The Switch's Bluetooth carries no microphone audio (no hands-free profile), so Bluetooth headsets
// can't be used; the system's audin service is the only audio input an application has.
//
// "Connected" follows the samples: a microphone always has some noise, so the game is told a
// microphone is connected while the input gives non-zero samples, and disconnected after 3 seconds
// of digital silence (an input with nothing plugged in gives zeros, or doesn't open at all).
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include <fmt/format.h>

#include <rex/cvar.h>
#include "tbrb_cores.h"
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/ppc/context.h>
#include <rex/ppc/func.h>

#include "tbrb_ui_text.h"

#ifdef __SWITCH__
#include <malloc.h>
#include <switch.h>
#endif

REXCVAR_DEFINE_STRING(tbrb_mic, "auto", "TBRB/Audio",
                      "Microphone|auto: the Switch's audio input (a headset with a microphone on "
                      "the 3.5 mm jack, or another input the system lists) is the game's USB "
                      "microphone, for vocals. off: no microphone (as in 1.0.0)")
    .allowed({"auto", "off"})
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);

extern "C" REX_FUNC(__imp__sub_824D34A0);  // the game's own port thread
extern "C" REX_FUNC(sub_824D2FC8);         // port -> the game's mic record (allocates one)
extern "C" REX_FUNC(sub_824D3148);         // mic record, 256, type flag, &symbol: connected
extern "C" REX_FUNC(sub_824D31A0);         // port, samples, bytes: audio for the port's mic
extern "C" REX_FUNC(sub_824D3268);         // port: disconnected
extern "C" REX_FUNC(sub_824D3208);         // port -> f1: the game's microphone gain (0..1)
extern "C" REX_FUNC(sub_82512998);         // Symbol(this, const char*)

namespace {

constexpr uint32_t kDefaultTypeGuard = 0x82AD0540;   // bit 0: kDefaultType is set
constexpr uint32_t kDefaultType = 0x82AD0544;        // Symbol "generic_usb"
constexpr uint32_t kDefaultTypeName = 0x82095FD4;    // "generic_usb"
constexpr int kRate = 48000;
constexpr int kChunk = 480;                          // 10 ms, as often as the library polls
constexpr std::chrono::seconds kSilenceTimeout{3};
constexpr float kDefaultGain = 0.225f;               // the game's Mic Gain in a new profile
constexpr float kGainRangeDb = 24.0f;

// Samples from the capture thread to the game's port thread: mono, 16-bit, 48000 Hz.
class Ring {
 public:
  void Push(const int16_t* s, size_t n) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (size_t i = 0; i < n; ++i) {
      data_[(head_ + size_) % kSize] = s[i];
      if (size_ < kSize) {
        ++size_;
      } else {
        head_ = (head_ + 1) % kSize;  // full: drop the oldest (the game is not reading)
      }
    }
  }
  size_t Pop(int16_t* out, size_t max) {
    std::lock_guard<std::mutex> lock(mutex_);
    const size_t n = std::min(max, size_);
    for (size_t i = 0; i < n; ++i) out[i] = data_[(head_ + i) % kSize];
    head_ = (head_ + n) % kSize;
    size_ -= n;
    return n;
  }
  void Clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    head_ = size_ = 0;
  }

 private:
  static constexpr size_t kSize = kRate / 4;  // 250 ms
  std::mutex mutex_;
  int16_t data_[kSize] = {};
  size_t head_ = 0, size_ = 0;
};

Ring g_ring;
std::mutex g_state_mutex;
std::string g_device;  // the input in use, for the log and the debug menu
// What the debug menu shows: one of these, with its detail.
enum class Status { kNotStarted, kNoService, kNoInput, kCapturing, kNoBuildInput };
Status g_status = Status::kNotStarted;
std::string g_status_detail;
std::vector<std::string> g_inputs;  // what the system lists
std::atomic<bool> g_capture_started{false};
std::atomic<bool> g_capture_running{false};
std::atomic<int64_t> g_last_sound_ms{-1};
std::atomic<bool> g_connected{false};
std::atomic<uint64_t> g_samples_to_game{0};
std::atomic<int> g_level{0};  // peak of the last 100 ms, 0..32767
std::mutex g_symbol_mutex;

int64_t NowMs() {
  return std::chrono::duration_cast<std::chrono::milliseconds>(
             std::chrono::steady_clock::now().time_since_epoch())
      .count();
}

void SetStatus(Status status, std::string detail, const std::string& log) {
  REXLOG_INFO("mic: {}", log);
  std::lock_guard<std::mutex> lock(g_state_mutex);
  g_status = status;
  g_status_detail = std::move(detail);
}

// What the input gave, in the log (1.1.0, for console reports): the first time it gives sound, and
// every 10 s while capturing how much came in, how loud, and whether the game has the microphone.
// The capture thread is the only caller.
void Report(size_t frames, int peak, bool sound) {
  static int64_t window_start = 0;
  static uint64_t window_frames = 0, window_buffers = 0, window_sound_buffers = 0;
  static int window_peak = 0;
  static bool first_sound = false;
  const int64_t now = NowMs();
  if (!window_start) window_start = now;
  window_frames += frames;
  ++window_buffers;
  if (sound) ++window_sound_buffers;
  window_peak = std::max(window_peak, peak);
  if (sound && !first_sound) {
    first_sound = true;
    REXLOG_INFO("mic: the input gives sound (peak {}%): a microphone is there", peak * 100 / 32767);
  }
  if (now - window_start < 10000) return;
  const double secs = double(now - window_start) / 1000.0;
  REXLOG_INFO("mic: last {:.0f} s: {:.0f} samples/s from the input, {} of {} buffers with sound, peak {}%; "
              "the game {} the microphone, {} samples given so far",
              secs, double(window_frames) / secs, window_sound_buffers, window_buffers,
              window_peak * 100 / 32767, g_connected.load() ? "has" : "does not have",
              (unsigned long long)g_samples_to_game.load());
  window_start = now;
  window_frames = window_buffers = window_sound_buffers = 0;
  window_peak = 0;
}

// Called by the capture backends with interleaved 16-bit samples.
void Deliver(const int16_t* s, size_t frames, int channels) {
  const size_t frames_in = frames;
  int16_t mono[1024];
  int peak = 0;
  bool sound = false;
  while (frames) {
    const size_t n = std::min<size_t>(frames, 1024);
    for (size_t i = 0; i < n; ++i) {
      int v;
      if (channels >= 2) {
        // A headset microphone is on one channel: take the louder one, not the average.
        const int l = s[i * channels], r = s[i * channels + 1];
        v = std::abs(l) >= std::abs(r) ? l : r;
      } else {
        v = s[i];
      }
      mono[i] = int16_t(v);
      if (v) sound = true;
      peak = std::max(peak, std::abs(v));
    }
    g_ring.Push(mono, n);
    s += n * channels;
    frames -= n;
  }
  g_level.store(std::min(peak, 32767), std::memory_order_relaxed);
  if (sound) g_last_sound_ms.store(NowMs(), std::memory_order_relaxed);
  Report(frames_in, peak, sound);
}

#ifdef __SWITCH__
// audin:u without libnx's audin.c, which always opens the default input: here the input is chosen
// from the list. The commands are the ones libnx uses (3.0.0+ "Auto" versions).
constexpr size_t kNameLen = 0x100;
Service g_audin_srv;
Service g_audin;
Event g_buffer_event;

struct InBuffer {  // AudioInBuffer
  InBuffer* next;
  void* buffer;
  u64 buffer_size;
  u64 data_size;
  u64 data_offset;
};

Result ListInputs(std::vector<std::string>& names) {
  char raw[8 * kNameLen] = {};
  u32 count = 0;
  Result rc = serviceDispatchOut(&g_audin_srv, 2, count,
                                 .buffer_attrs = {SfBufferAttr_HipcAutoSelect | SfBufferAttr_Out},
                                 .buffers = {{raw, sizeof(raw)}}, );
  if (R_SUCCEEDED(rc)) {
    for (u32 i = 0; i < count && i < 8; ++i) {
      names.emplace_back(raw + i * kNameLen, strnlen(raw + i * kNameLen, kNameLen));
    }
  }
  return rc;
}

Result OpenInput(const std::string& name, std::string& opened, u32& rate, u32& channels,
                 u32& format) {
  char in_name[kNameLen] = {};
  char out_name[kNameLen] = {};
  std::memcpy(in_name, name.data(), std::min(name.size(), kNameLen - 1));
  const struct {
    u32 sample_rate;
    u32 channel_count;
    u64 client_pid;
  } in = {u32(kRate), 0x00020000u, 0};  // the channel count as libnx passes it
  struct {
    u32 sample_rate;
    u32 channel_count;
    u32 pcm_format;
    u32 state;
  } out = {};
  Result rc = serviceDispatchInOut(
      &g_audin_srv, 3, in, out,
      .buffer_attrs = {SfBufferAttr_HipcAutoSelect | SfBufferAttr_In,
                       SfBufferAttr_HipcAutoSelect | SfBufferAttr_Out},
      .buffers = {{in_name, kNameLen}, {out_name, kNameLen}}, .in_send_pid = true,
      .in_num_handles = 1, .in_handles = {CUR_PROCESS_HANDLE}, .out_num_objects = 1,
      .out_objects = &g_audin, );
  if (R_SUCCEEDED(rc)) {
    opened.assign(out_name, strnlen(out_name, kNameLen));
    rate = out.sample_rate;
    channels = out.channel_count;
    format = out.pcm_format;
  }
  return rc;
}

Result AppendBuffer(InBuffer* b) {
  const u64 tag = u64(uintptr_t(b));
  return serviceDispatchIn(&g_audin, 8, tag,
                           .buffer_attrs = {SfBufferAttr_HipcAutoSelect | SfBufferAttr_In},
                           .buffers = {{b, sizeof(*b)}}, );
}

Result ReleasedBuffers(InBuffer** out, u32 max, u32& count) {
  return serviceDispatchOut(&g_audin, 9, count,
                            .buffer_attrs = {SfBufferAttr_HipcAutoSelect | SfBufferAttr_Out},
                            .buffers = {{out, max * sizeof(InBuffer*)}}, );
}

// One input opened and capturing; false when it doesn't open, or opens but gives no audio within
// 2 seconds (an input that needs another way to be fed), so the next one can be tried.
constexpr int kBuffers = 4;

struct Capture {
  InBuffer buffers[kBuffers] = {};
  u32 channels = 0;
  std::string name;
};

bool StartInput(const std::string& want, Capture& cap) {
  std::string opened;
  u32 rate = 0, channels = 0, format = 0;
  Result rc = OpenInput(want, opened, rate, channels, format);
  REXLOG_INFO("mic: open '{}': {:#x} (got '{}', {} Hz, {} channels, format {})", want, rc, opened,
              rate, channels, format);
  if (R_FAILED(rc)) return false;
  if (format != PcmFormat_Int16 || rate != u32(kRate) || channels < 1 || channels > 2) {
    serviceClose(&g_audin);  // a format this code doesn't convert
    return false;
  }
  Handle event = INVALID_HANDLE;
  rc = serviceDispatch(&g_audin, 4, .out_handle_attrs = {SfOutHandleAttr_HipcCopy},
                       .out_handles = &event, );
  if (R_FAILED(rc)) {
    REXLOG_WARN("mic: '{}': no buffer event ({:#x})", opened, rc);
    serviceClose(&g_audin);
    return false;
  }
  eventLoadRemote(&g_buffer_event, event, true);
  // Buffers of 1024 frames (21 ms each): the smallest the service takes (0x1000 bytes).
  const size_t bytes = 1024 * channels * sizeof(int16_t);
  const size_t size = (bytes + 0xFFF) & ~size_t(0xFFF);
  for (InBuffer& b : cap.buffers) {
    b = {};
    b.buffer = memalign(0x1000, size);
    b.buffer_size = size;
    b.data_size = bytes;
    std::memset(b.buffer, 0, size);
  }
  cap.channels = channels;
  cap.name = opened.empty() ? (want.empty() ? "default input" : want) : opened;
  rc = serviceDispatch(&g_audin, 1);  // Start
  for (InBuffer& b : cap.buffers) {
    if (R_SUCCEEDED(rc)) rc = AppendBuffer(&b);
  }
  bool flowing = false;
  if (R_SUCCEEDED(rc) && R_SUCCEEDED(eventWait(&g_buffer_event, 2'000'000'000ULL))) {
    InBuffer* released[kBuffers] = {};
    u32 count = 0;
    flowing = R_SUCCEEDED(ReleasedBuffers(released, kBuffers, count)) && count > 0;
    for (u32 i = 0; i < count && i < u32(kBuffers); ++i) {
      if (released[i]) AppendBuffer(released[i]);
    }
  }
  if (!flowing) {
    REXLOG_WARN("mic: '{}' gave no audio ({:#x}): trying the next input", cap.name, rc);
    serviceDispatch(&g_audin, 2);  // Stop
    eventClose(&g_buffer_event);
    serviceClose(&g_audin);
    for (InBuffer& b : cap.buffers) free(b.buffer);
    return false;
  }
  return true;
}

void CaptureSwitch() {
  Result rc = smGetService(&g_audin_srv, "audin:u");
  if (R_FAILED(rc)) {
    SetStatus(Status::kNoService, fmt::format("{:#x}", rc),
              fmt::format("no audio input service (audin:u: {:#x})", rc));
    return;
  }
  std::vector<std::string> names;
  rc = ListInputs(names);
  {
    std::lock_guard<std::mutex> lock(g_state_mutex);
    g_inputs = names;
  }
  std::string listed;
  for (const std::string& n : names) listed += (listed.empty() ? "" : ", ") + n;
  REXLOG_INFO("mic: inputs listed by the system ({:#x}): {}", rc, listed.empty() ? "none" : listed);

  // Another input than the jack is one the player plugged in (USB): it goes first. Then the jack,
  // then the system's default (an empty name).
  std::vector<std::string> order;
  for (const std::string& n : names) {
    if (n != "BuiltInHeadset") order.push_back(n);
  }
  for (const std::string& n : names) {
    if (n == "BuiltInHeadset") order.push_back(n);
  }
  order.push_back("");
  Capture cap;
  bool open = false;
  for (const std::string& n : order) {
    if ((open = StartInput(n, cap))) break;
  }
  if (!open) {
    SetStatus(Status::kNoInput, "", "no usable audio input");
    serviceClose(&g_audin_srv);
    return;
  }
  {
    std::lock_guard<std::mutex> lock(g_state_mutex);
    g_device = cap.name;
  }
  SetStatus(Status::kCapturing, cap.name, fmt::format("capturing from '{}'", cap.name));
  g_capture_running = true;
  while (g_capture_running) {
    if (R_FAILED(eventWait(&g_buffer_event, 100'000'000ULL))) continue;
    InBuffer* released[kBuffers] = {};
    u32 count = 0;
    if (R_FAILED(ReleasedBuffers(released, kBuffers, count))) continue;
    for (u32 i = 0; i < count && i < u32(kBuffers); ++i) {
      InBuffer* b = released[i];
      if (!b) continue;
      const size_t frames = b->data_size / (cap.channels * sizeof(int16_t));
      Deliver(static_cast<const int16_t*>(b->buffer), frames, int(cap.channels));
      AppendBuffer(b);
    }
  }
  serviceDispatch(&g_audin, 2);  // Stop
  eventClose(&g_buffer_event);
  serviceClose(&g_audin);
  serviceClose(&g_audin_srv);
  for (InBuffer& b : cap.buffers) free(b.buffer);
}
#endif

#if defined(TBRB_PC_TEST)
// PC test build: TBRB_TEST_MIC=sine:<hz>[:<seconds of sound>,<seconds of silence>] feeds a tone
// (a stand-in for a microphone; the PC build has no capture of its own).
void CaptureTest(const std::string& spec) {
  double hz = 220.0, on_s = 0, off_s = 0;
  if (std::sscanf(spec.c_str(), "sine:%lf:%lf,%lf", &hz, &on_s, &off_s) < 1) {
    SetStatus(Status::kNoBuildInput, "", "TBRB_TEST_MIC: expected sine:<hz>");
    return;
  }
  {
    std::lock_guard<std::mutex> lock(g_state_mutex);
    g_device = "test tone " + spec;
  }
  SetStatus(Status::kCapturing, "test tone " + spec, "capturing from test tone " + spec);
  g_capture_running = true;
  double phase = 0;
  const auto start = std::chrono::steady_clock::now();
  auto next = start;
  while (g_capture_running) {
    next += std::chrono::milliseconds(10);
    std::this_thread::sleep_until(next);
    const double t = std::chrono::duration<double>(next - start).count();
    const bool on = on_s <= 0 || std::fmod(t, on_s + off_s) < on_s;
    int16_t s[kChunk];
    for (int i = 0; i < kChunk; ++i) {
      s[i] = on ? int16_t(std::lround(std::sin(phase) * 8000.0)) : 0;
      phase += 2 * M_PI * hz / kRate;
      if (phase > 2 * M_PI) phase -= 2 * M_PI;
    }
    Deliver(s, kChunk, 1);
  }
}
#endif

std::thread g_capture_thread;

void StartCapture() {
  if (g_capture_started.exchange(true)) return;
  g_capture_thread = std::thread([] {
    TbrbPreferCore3("microphone");
#ifdef __SWITCH__
    CaptureSwitch();
#elif defined(TBRB_PC_TEST)
    const char* spec = std::getenv("TBRB_TEST_MIC");
    if (spec && *spec) {
      CaptureTest(spec);
    } else {
      SetStatus(Status::kNoBuildInput, "", "no audio input on this build (TBRB_TEST_MIC not set)");
    }
#else
    SetStatus(Status::kNoBuildInput, "", "no audio input on this build");
#endif
  });
}

bool HasSound() {
  const int64_t last = g_last_sound_ms.load(std::memory_order_relaxed);
  return last >= 0 && NowMs() - last <
                          std::chrono::duration_cast<std::chrono::milliseconds>(kSilenceTimeout).count();
}

uint32_t Load32(const uint8_t* base, uint32_t a) {
  return uint32_t(base[a]) << 24 | uint32_t(base[a + 1]) << 16 | uint32_t(base[a + 2]) << 8 |
         uint32_t(base[a + 3]);
}
void Store32(uint8_t* base, uint32_t a, uint32_t v) {
  base[a] = uint8_t(v >> 24);
  base[a + 1] = uint8_t(v >> 16);
  base[a + 2] = uint8_t(v >> 8);
  base[a + 3] = uint8_t(v);
}

// The "generic_usb" mic type, set up the way the game's thread does it the first time.
uint32_t DefaultType(PPCContext& ctx, uint8_t* base) {
  std::lock_guard<std::mutex> lock(g_symbol_mutex);
  const uint32_t guard = Load32(base, kDefaultTypeGuard);
  if (!(guard & 1)) {
    Store32(base, kDefaultTypeGuard, guard | 1);
    ctx.r3.u64 = kDefaultType;
    ctx.r4.u64 = kDefaultTypeName;
    sub_82512998(ctx, base);
  }
  return Load32(base, kDefaultType);
}

}  // namespace

// The game's port thread, r3 = its port record. Port 0 gets the Switch's audio input.
REX_HOOK_RAW(sub_824D34A0) {
  const uint32_t port = ctx.r3.u32;
  const uint32_t number = Load32(base, port + 4);
  if (REXCVAR_GET(tbrb_mic) == "off") {
    __imp__sub_824D34A0(ctx, base);
    return;
  }
  const uint64_t lr = ctx.lr;
  const uint64_t sp = ctx.r1.u64;
  // A frame of our own on the thread's stack: the samples (big-endian) and the type symbol.
  constexpr uint32_t kFrame = 0x1000 + 256;
  const uint32_t frame = uint32_t(sp) - kFrame;
  Store32(base, frame, uint32_t(sp));  // back chain
  ctx.r1.u64 = frame;
  const uint32_t samples_at = frame + 128;
  const uint32_t type_at = frame + 112;

  auto stopping = [&] { return base[port + 8] != 0; };
  auto sleep_ms = [](int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); };

  if (number == 0) StartCapture();
  REXLOG_INFO("mic: port {} thread{}", number, number == 0 ? " (the Switch's audio input)" : "");
  while (!stopping()) {
    if (number != 0 || !HasSound()) {
      sleep_ms(50);
      continue;
    }
    // Connected: what the game's thread does once the library reports a microphone.
    base[port + 9] = 1;
    ctx.r3.u64 = number;
    sub_824D2FC8(ctx, base);
    const uint32_t record = ctx.r3.u32;
    if (!record) {
      base[port + 9] = 0;
      sleep_ms(500);
      continue;
    }
    Store32(base, type_at, DefaultType(ctx, base));
    ctx.r3.u64 = record;
    ctx.r4.u64 = 256;
    ctx.r5.u64 = 0;
    ctx.r6.u64 = type_at;
    sub_824D3148(ctx, base);
    g_ring.Clear();
    g_connected = true;
    REXLOG_INFO("mic: connected to the game (port {})", number);
    auto next = std::chrono::steady_clock::now();
    while (!stopping() && HasSound()) {
      next += std::chrono::milliseconds(10);
      std::this_thread::sleep_until(next);
      // The game's microphone gain (OPTIONS > Vocal > Mic Gain: 12 steps from 0.0001 to 1.0, 0.225
      // by default, config/sound.dta). On the 360 it was a point in the USB microphone's own gain
      // range (in dB, from its lowest to its highest); here it scales the samples the same way,
      // around the game's default as the input as it comes: 24 dB over the whole slider, about
      // -5 dB at its bottom and capped at +12 dB (4 times) at its top.
      ctx.r3.u64 = number;
      sub_824D3208(ctx, base);
      const float setting = std::clamp(float(ctx.f1.f64), 0.0f, 1.0f);
      const float gain =
          std::min(std::pow(10.0f, (setting - kDefaultGain) * kGainRangeDb / 20.0f), 4.0f);
#if defined(TBRB_PC_TEST)
      static float logged_gain = -1.0f;
      if (setting != logged_gain) {
        logged_gain = setting;
        REXLOG_INFO("mic test: the game's microphone gain is {:.3f} (samples x{:.2f})", setting, gain);
      }
#endif
      int16_t s[2048];
      size_t n = g_ring.Pop(s, 2048);
      if (!n) continue;
      for (size_t i = 0; i < n; ++i) {
        const int v = int(std::lround(s[i] * gain));
        const uint16_t u = uint16_t(int16_t(std::clamp(v, -32768, 32767)));
        base[samples_at + i * 2] = uint8_t(u >> 8);
        base[samples_at + i * 2 + 1] = uint8_t(u);
      }
      ctx.r3.u64 = number;
      ctx.r4.u64 = samples_at;
      ctx.r5.u64 = n * 2;
      sub_824D31A0(ctx, base);
      g_samples_to_game.fetch_add(n, std::memory_order_relaxed);
    }
    ctx.r3.u64 = number;
    sub_824D3268(ctx, base);
    base[port + 9] = 0;
    g_connected = false;
    REXLOG_INFO("mic: disconnected from the game (port {}){}", number,
                stopping() ? "" : ": 3 s of silence from the input");
  }
  ctx.r1.u64 = sp;
  ctx.lr = lr;
  ctx.r3.u64 = 0;
}

#if defined(TBRB_PC_TEST)
// PC test: what the game reads back. MicXbox::GetRecentBuf (vtable 25) returns 1536 samples; its
// level shows whether the samples given above reach what the game analyses.
extern "C" REX_FUNC(__imp__sub_824CD160);
REX_HOOK_RAW(sub_824CD160) {
  const uint64_t lr = ctx.lr;
  __imp__sub_824CD160(ctx, base);
  ctx.lr = lr;
  static std::atomic<uint64_t> calls{0};
  static std::atomic<int64_t> last_log{0};
  const uint64_t n = calls.fetch_add(1) + 1;
  const int64_t now = NowMs();
  if (now - last_log.load() >= 5000) {
    last_log = now;
    const uint32_t buf = ctx.r3.u32;
    double sum = 0;
    int peak = 0;
    for (int i = 0; i < 1536; ++i) {
      const int v = int16_t(uint16_t(base[buf + i * 2]) << 8 | base[buf + i * 2 + 1]);
      sum += double(v) * v;
      peak = std::max(peak, std::abs(v));
    }
    REXLOG_INFO("mic test: game read its recent buffer {} times; rms {:.0f}, peak {}", n,
                std::sqrt(sum / 1536), peak);
  }
}
extern "C" REX_FUNC(__imp__sub_824CCE50);
REX_HOOK_RAW(sub_824CCE50) {
  REXLOG_INFO("mic test: the game starts the microphone (MicXbox::Start {:#x})", ctx.r3.u32);
  __imp__sub_824CCE50(ctx, base);
}
#endif

void TbrbMicStop() {
  g_capture_running = false;
  if (g_capture_thread.joinable()) g_capture_thread.join();
}

// For the debug menu, in the game's language.
std::vector<std::string> TbrbMicLines() {
  static const TbrbText kSetting = {"Setting: %s", "Réglage : %s", "Einstellung: %s", "Ajuste: %s",
                                    "Impostazione: %s"};
  static const TbrbText kAuto = {"Headset/USB", "Casque/USB", "Headset/USB", "Auriculares/USB",
                                 "Cuffie/USB"};
  static const TbrbText kOff = {"Off", "Non", "Aus", "No", "No"};
  static const TbrbText kStatus = {"Status: %s", "État : %s", "Status: %s", "Estado: %s",
                                   "Stato: %s"};
  static const TbrbText kNotStarted = {"not started (the game starts it)", "pas démarré (le jeu le démarre)",
                                       "nicht gestartet (das Spiel startet es)",
                                       "sin iniciar (lo inicia el juego)",
                                       "non avviato (lo avvia il gioco)"};
  static const TbrbText kNoService = {"no audio input service (%s)", "aucun service d'entrée audio (%s)",
                                      "kein Audioeingangsdienst (%s)",
                                      "sin servicio de entrada de audio (%s)",
                                      "nessun servizio di ingresso audio (%s)"};
  static const TbrbText kNoInput = {"no usable audio input", "aucune entrée audio utilisable",
                                    "kein nutzbarer Audioeingang", "ninguna entrada de audio usable",
                                    "nessun ingresso audio utilizzabile"};
  static const TbrbText kCapturing = {"capturing from \"%s\"", "capture depuis « %s »",
                                      "Aufnahme von „%s“", "capturando de \"%s\"",
                                      "acquisizione da \"%s\""};
  static const TbrbText kNoBuild = {"no audio input on this build", "pas d'entrée audio sur cette version",
                                    "kein Audioeingang in dieser Version",
                                    "sin entrada de audio en esta versión",
                                    "nessun ingresso audio in questa versione"};
  static const TbrbText kInputs = {"Inputs listed by the system: %s", "Entrées listées par le système : %s",
                                   "Vom System gelistete Eingänge: %s",
                                   "Entradas que lista el sistema: %s",
                                   "Ingressi elencati dal sistema: %s"};
  static const TbrbText kNone = {"none", "aucune", "keine", "ninguna", "nessuno"};
  static const TbrbText kConnected = {"Connected to the game: %s", "Connecté au jeu : %s",
                                      "Mit dem Spiel verbunden: %s", "Conectado al juego: %s",
                                      "Collegato al gioco: %s"};
  static const TbrbText kYes = {"yes", "oui", "ja", "sí", "sì"};
  static const TbrbText kNo = {"no", "non", "nein", "no", "no"};
  static const TbrbText kLevel = {"Level: %d%%", "Niveau : %d%%", "Pegel: %d%%", "Nivel: %d%%",
                                  "Livello: %d%%"};
  static const TbrbText kSamples = {"Samples given to the game: %llu", "Échantillons donnés au jeu : %llu",
                                    "An das Spiel gegebene Samples: %llu",
                                    "Muestras entregadas al juego: %llu",
                                    "Campioni forniti al gioco: %llu"};
  auto f = [](const TbrbText& t, auto... args) {
    char buf[512];
    std::snprintf(buf, sizeof(buf), TbrbTr(t), args...);
    return std::string(buf);
  };
  std::vector<std::string> lines;
  std::lock_guard<std::mutex> lock(g_state_mutex);
  lines.push_back(f(kSetting, TbrbTr(REXCVAR_GET(tbrb_mic) == "off" ? kOff : kAuto)));
  std::string status;
  switch (g_status) {
    case Status::kNotStarted: status = TbrbTr(kNotStarted); break;
    case Status::kNoService: status = f(kNoService, g_status_detail.c_str()); break;
    case Status::kNoInput: status = TbrbTr(kNoInput); break;
    case Status::kCapturing: status = f(kCapturing, g_status_detail.c_str()); break;
    case Status::kNoBuildInput: status = TbrbTr(kNoBuild); break;
  }
  lines.push_back(f(kStatus, status.c_str()));
  std::string inputs;
  for (const std::string& n : g_inputs) inputs += (inputs.empty() ? "" : ", ") + n;
  lines.push_back(f(kInputs, inputs.empty() ? TbrbTr(kNone) : inputs.c_str()));
  lines.push_back(f(kConnected, TbrbTr(g_connected ? kYes : kNo)));
  lines.push_back(f(kLevel, int(g_level.load() * 100 / 32767)));
  lines.push_back(f(kSamples, (unsigned long long)g_samples_to_game.load()));
  return lines;
}
