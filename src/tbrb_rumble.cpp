// HD Rumble for notes: a short, light tick when a note is hit and a duller double buzz when a press
// is wrong (a wrong fret, or a strum with no note), so the two feel different without looking.
//
// The game's script tells the port of each judgement (tbrb_menu_patch.cpp, "HD Rumble's events";
// the bridge in tbrb_settings_menu.cpp): a miss comes with the player's controller number, a hit
// from the track's fret smashers does not, so it goes to the controller that pressed a button most
// recently (in the last 400 ms; tbrb_input.cpp keeps the times). A strum the game does not judge at
// all (no note near it) still vibrates, as a wrong press a little softer, once 220 ms pass with
// neither (TbrbRumbleStrum). The hits of one chord, which come
// one per fret in the same frame, make one tick.
//
// Controller numbers are the game's (0-3), mapped as the SDK maps them (switch_input_driver.cpp):
// player 1 is controller 1 and the handheld controls, players 2-4 controllers 2-4. A Switch Lite's
// own controls have no rumble motors: vibration there needs Joy-Con or a Pro Controller.
//
// Settings: tbrb_rumble (on/off) and tbrb_rumble_strength (20-100 %, 40 by default: light), in the
// game's Settings > Controls as well. The PC test build has no rumble motors: it logs each event.
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <mutex>
#include <vector>

#include <pthread.h>

#include <rex/cvar.h>
#include "tbrb_cores.h"
#include <rex/logging.h>

#ifdef __SWITCH__
#include <switch.h>
#endif

REXCVAR_DEFINE_BOOL(tbrb_rumble, true, "TBRB/Controls",
                    "Vibration|HD Rumble when you play a note: a light tick for a hit, a duller "
                    "double buzz for a wrong press. Joy-Con and Pro Controller only (a Switch "
                    "Lite's own controls have no rumble)");
REXCVAR_DEFINE_UINT32(tbrb_rumble_strength, 40, "TBRB/Controls",
                      "Vibration strength (%)|How strong the vibration is, 20 to 100. 40 is light")
    .range(10, 100);

int TbrbRecentPresser(uint64_t window_ns);

namespace {

using Clock = std::chrono::steady_clock;

// One step of a pattern: the four HD Rumble values (amplitudes 0-1 before the strength) for a time.
struct Step {
  float amp_low, freq_low, amp_high, freq_high;
  int ms;
};

// Hit: a crisp tick, mostly in the high band. Miss: two low, rough pulses.
constexpr Step kHit[] = {{0.12f, 160.0f, 0.55f, 320.0f, 28}};
constexpr Step kMiss[] = {{0.60f, 85.0f, 0.12f, 170.0f, 55},
                          {0.0f, 85.0f, 0.0f, 170.0f, 35},
                          {0.45f, 85.0f, 0.10f, 170.0f, 40}};

constexpr int kPads = 4;
// How long a strum waits for the game's judgement before it counts as a wrong press: at 30 frames a
// second a hit or miss comes one to three frames after the strum.
Clock::duration JudgeWait() {
#if defined(TBRB_PC_TEST)
  // PC test only: the PC build runs songs at a few frames a second, so its judgements come later.
  static const int ms = [] {
    const char* v = std::getenv("TBRB_TEST_JUDGE_WAIT_MS");
    return v ? std::atoi(v) : 220;
  }();
  return std::chrono::milliseconds(ms);
#else
  return std::chrono::milliseconds(220);
#endif
}
// The fallback buzz, a little softer than a miss the game counted.
constexpr float kUnjudged = 0.7f;

struct RumblePad {
  std::vector<Step> steps;  // the pattern being played
  size_t next = 0;
  Clock::time_point due{};  // when steps[next] starts
  bool playing = false;
  Clock::time_point last_hit{};
  // A strum the game has not judged yet: if no hit or miss comes for it, it still gets a buzz.
  bool strum_pending = false;
  Clock::time_point strum_at{};
#ifdef __SWITCH__
  // Vibration devices, per controller layout (as the SDK's own vibration does).
  HidNpadIdType npad[2] = {};
  uint32_t style[2] = {};
  int count[2] = {};
  HidVibrationDeviceHandle handles[2][2] = {};
#endif
};

std::mutex g_mutex;
std::condition_variable g_wake;
std::array<RumblePad, kPads> g_pads;
// The worker that plays the patterns: made at the first vibration and kept until the game closes
// (TbrbRumbleStop joins it). Never detached: libnx has no pthread_detach, and a detached
// std::thread throws there (the first note of a song would have ended the game). pthread_create
// answers with a code instead of throwing.
pthread_t g_thread;
bool g_started = false, g_start_failed = false, g_stop = false;
bool g_work = false;  // something new for the worker (an event, a strum, the stop)
std::atomic<uint64_t> g_hits{0}, g_misses{0}, g_dropped{0}, g_unjudged{0};

#ifdef __SWITCH__
// Sends one value to every vibration device the game's controller `pad` has: for player 1 the
// handheld controls and controller 1 (whichever is used), for the others their controller.
void Send(int pad, RumblePad& p, const HidVibrationValue& v) {
  const HidNpadIdType ids[2] = {pad == 0 ? HidNpadIdType_Handheld : HidNpadIdType(-1),
                                HidNpadIdType(HidNpadIdType_No1 + pad)};
  for (int k = 0; k < 2; ++k) {
    if (int(ids[k]) < 0) continue;
    const uint32_t attached = hidGetNpadStyleSet(ids[k]);
    uint32_t style = 0;
    int count = 0;
    if (ids[k] == HidNpadIdType_Handheld) {
      if (attached & HidNpadStyleTag_NpadHandheld) style = HidNpadStyleTag_NpadHandheld, count = 2;
    } else if (attached & HidNpadStyleTag_NpadFullKey) {
      style = HidNpadStyleTag_NpadFullKey, count = 2;
    } else if (attached & HidNpadStyleTag_NpadJoyDual) {
      style = HidNpadStyleTag_NpadJoyDual, count = 2;
    } else if (attached & HidNpadStyleTag_NpadJoyLeft) {
      style = HidNpadStyleTag_NpadJoyLeft, count = 1;
    } else if (attached & HidNpadStyleTag_NpadJoyRight) {
      style = HidNpadStyleTag_NpadJoyRight, count = 1;
    }
    if (!count) continue;
    if (p.count[k] != count || p.style[k] != style || p.npad[k] != ids[k]) {
      if (R_FAILED(hidInitializeVibrationDevices(p.handles[k], count, ids[k],
                                                 HidNpadStyleTag(style)))) {
        p.count[k] = 0;
        continue;
      }
      p.npad[k] = ids[k];
      p.style[k] = style;
      p.count[k] = count;
    }
    const HidVibrationValue both[2] = {v, v};
    hidSendVibrationValues(p.handles[k], both, p.count[k]);
  }
}
#endif

void Apply(int pad, RumblePad& p, const Step& s, float strength) {
#ifdef __SWITCH__
  HidVibrationValue v{};
  v.amp_low = std::min(1.0f, s.amp_low * strength);
  v.freq_low = s.freq_low;
  v.amp_high = std::min(1.0f, s.amp_high * strength);
  v.freq_high = s.freq_high;
  Send(pad, p, v);
#else
  (void)pad, (void)p, (void)s, (void)strength;
#endif
}

void Stop(int pad, RumblePad& p) {
  Apply(pad, p, Step{0.0f, 160.0f, 0.0f, 320.0f, 0}, 0.0f);
}

void Worker() {
  uint64_t logged_hits = 0, logged_misses = 0;
  auto last_log = Clock::now();
  std::unique_lock<std::mutex> lock(g_mutex);
  for (;;) {
    if (g_stop) {
      for (int pad = 0; pad < kPads; ++pad) {
        if (g_pads[pad].playing) Stop(pad, g_pads[pad]);
        g_pads[pad].playing = false;
      }
      return;
    }
    auto next = Clock::now() + std::chrono::seconds(30);
    const float strength = std::clamp(REXCVAR_GET(tbrb_rumble_strength), 10u, 100u) / 100.0f;
    const auto now = Clock::now();
    for (int pad = 0; pad < kPads; ++pad) {
      RumblePad& p = g_pads[pad];
      if (p.strum_pending) {
        if (now - p.strum_at >= JudgeWait()) {
          p.strum_pending = false;
          g_unjudged.fetch_add(1, std::memory_order_relaxed);
          p.steps.clear();
          for (Step st : kMiss) {
            st.amp_low *= kUnjudged;
            st.amp_high *= kUnjudged;
            p.steps.push_back(st);
          }
          p.next = 0;
          p.due = now;
          p.playing = true;
#if defined(TBRB_PC_TEST)
          REXLOG_INFO("rumble: pad {} strum with no note (strength {}%)", pad,
                      REXCVAR_GET(tbrb_rumble_strength));
#endif
        } else {
          next = std::min(next, p.strum_at + JudgeWait());
        }
      }
      while (p.playing && p.due <= now) {
        if (p.next < p.steps.size()) {
          Apply(pad, p, p.steps[p.next], strength);
          p.due += std::chrono::milliseconds(p.steps[p.next].ms);
          ++p.next;
        } else {
          Stop(pad, p);
          p.playing = false;
        }
      }
      if (p.playing) next = std::min(next, p.due);
    }
    if (now - last_log > std::chrono::seconds(30)) {
      const uint64_t h = g_hits.load(), m = g_misses.load();
      if (h != logged_hits || m != logged_misses) {
        REXLOG_INFO("rumble: {} hits, {} misses, {} strums with no note so far ({} hits with no "
                    "controller to send to)", h, m, g_unjudged.load(), g_dropped.load());
        logged_hits = h;
        logged_misses = m;
      }
      last_log = now;
    }
    g_wake.wait_until(lock, next, [&] { return g_stop || Clock::now() >= next || g_work; });
    g_work = false;
  }
}

void* WorkerEntry(void*) {
  TbrbPreferCore3("rumble");
  Worker();
  return nullptr;
}

void StartWorker() {  // under g_mutex
  if (g_started || g_start_failed || g_stop) return;
  const int rc = pthread_create(&g_thread, nullptr, WorkerEntry, nullptr);
  if (rc != 0) {
    g_start_failed = true;
    REXLOG_WARN("rumble: no worker thread ({}); no vibration this run", rc);
    return;
  }
  g_started = true;
}

}  // namespace

// A judgement from the game's script: a miss with the game's controller number, or a hit with -1
// (it goes to the controller that pressed a button last).
void TbrbRumbleEvent(bool miss, int pad) {
  if (!REXCVAR_GET(tbrb_rumble)) return;
  if (pad < 0) pad = TbrbRecentPresser(400000000ull);
  if (pad < 0 || pad >= kPads) {
    const uint64_t dropped = g_dropped.fetch_add(1, std::memory_order_relaxed) + 1;
#if defined(TBRB_PC_TEST)
    if (dropped % 20 == 1) {
      REXLOG_INFO("rumble: {} {} with no controller to give it to so far", dropped,
                  miss ? "misses" : "hits");
    }
#else
    (void)dropped;
#endif
    return;
  }
  (miss ? g_misses : g_hits).fetch_add(1, std::memory_order_relaxed);
  std::lock_guard<std::mutex> lock(g_mutex);
  RumblePad& p = g_pads[pad];
  const auto now = Clock::now();
  p.strum_pending = false;  // the game judged it
  if (!miss) {
    // The other frets of the same chord, or a hit while a miss still plays: one is enough.
    if (now - p.last_hit < std::chrono::milliseconds(30)) return;
    if (p.playing && p.steps.size() == std::size(kMiss)) return;
    p.last_hit = now;
    p.steps.assign(std::begin(kHit), std::end(kHit));
  } else {
    p.steps.assign(std::begin(kMiss), std::end(kMiss));
  }
  p.next = 0;
  p.due = now;
  p.playing = true;
#if defined(TBRB_PC_TEST)
  REXLOG_INFO("rumble: pad {} {} (strength {}%)", pad, miss ? "miss" : "hit",
              REXCVAR_GET(tbrb_rumble_strength));
#endif
  StartWorker();
  g_work = true;
  g_wake.notify_one();
}

// A strum during a song (tbrb_input.cpp): it vibrates as a wrong press if the game neither hits
// nor misses with it (a strum where no note is near, which the game lets go).
void TbrbRumbleStrum(int pad) {
  if (!REXCVAR_GET(tbrb_rumble) || pad < 0 || pad >= kPads) return;
  std::lock_guard<std::mutex> lock(g_mutex);
  RumblePad& p = g_pads[pad];
  if (p.strum_pending) return;  // the first strum of a run waits; the next ones join it
  p.strum_pending = true;
  p.strum_at = Clock::now();
  StartWorker();
  g_work = true;
  g_wake.notify_one();
}

// A sample of the current strength (the Settings menu plays one when it changes).
void TbrbRumbleSample() {
  const int pad = std::max(0, TbrbRecentPresser(2000000000ull));
  TbrbRumbleEvent(false, pad);
}

// At shutdown: the worker stops any vibration and ends.
void TbrbRumbleStop() {
  bool join = false;
  {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_stop = true;
    g_work = true;
    join = g_started;
  }
  g_wake.notify_all();
  if (join) pthread_join(g_thread, nullptr);
}
