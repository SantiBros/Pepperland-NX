// Three or four CPU cores.
//
// A Switch game gets cores 0, 1 and 2; core 3 is the system's. A homebrew program gets the cores its
// launcher's NPDM grants: hbmenu through a held game (title takeover) grants three, and Sphaira can
// start a program with four (its "CPU Cores: 4" option, or a forwarder it installs with four cores),
// as the GTA IV port (TheGabr0-AI/BigTheftNX-4) and the Prototype port (lemasterxar5/
// blacklight_reswitch) ask for. With four, the system keeps using core 3 for its own services, so a
// program has to place its threads itself (Sphaira: "only for homebrew that manages thread affinity
// correctly"): every new thread would otherwise get all four (libnx's pthread_create gives a thread
// the process's whole mask) and the game's threads would land on core 3 at random.
//
// What this does, after those ports' "system core" (sdk/src/core/threading_switch.cpp there,
// itself after NetherSX2_nx's four-core mode):
//   - svcSetThreadCoreMask is wrapped (--wrap): a mask of several cores loses core 3, so the game's
//     threads stay on cores 0-2 as on three cores and never take the system's core;
//   - the port's background threads prefer core 3 and keep the others to spill onto: the song's
//     music decoder and mixer, the SDK's Audio Worker (the XMA Decoder only with tbrb_core3_xma:
//     the GTA IV port's audio stuttered with it there), the shader and pipeline compilers, the
//     microphone, Discord, rumble, update and heartbeat threads. They used to share
//     cores 0-2 with the game's main thread, which the console profiles show near a full core
//     (docs/PERFORMANCE.md): what they take off those cores is time the game gets back. A thread
//     that prefers core 3 still runs elsewhere when the system keeps core 3 busy, so none can
//     starve there.
//
// tbrb_cpu_cores = 4 (default) does that whenever four cores are granted; 3 keeps every thread on
// cores 0-2 even then (core 3 out of every mask). With three cores granted both do nothing.
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <set>
#include <string>

#include <fmt/format.h>
#include <rex/cvar.h>
#include <rex/logging.h>

#include "tbrb_cores.h"

#if defined(__SWITCH__)
#include <switch.h>
#include <rex/ui/switch_perf_live.h>
#endif

REXCVAR_DEFINE_STRING(tbrb_cpu_cores, "4", "TBRB/Performance",
                      "CPU cores|4: when the game is started with four cores (Sphaira's CPU Cores 4 "
                      "option, or a forwarder it installs with four), core 3 runs the audio and the "
                      "shader compiles and cores 0-2 stay for the game. 3: every thread on cores "
                      "0-2, as on three cores. With three cores given, both are the same")
    .allowed({"4", "3"})
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);
// The song's audio threads (the music refill and audio render threads, the SDK's Audio Worker) on
// core 3 with four cores. false: only the shader compiles and the port's helper threads move there.
REXCVAR_DEFINE_BOOL(tbrb_core3_audio, true, "TBRB/Performance",
                    "Audio on core 3|With four cores in use, the song's music and audio threads and the "
                    "SDK's Audio Worker on core 3. Off: they stay on cores 0-2 and only the shader compiles "
                    "and the port's small threads use core 3 (try it if the sound crackles with four cores)")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);
// The GTA IV port's first four-core console run had its audio stutter with the XMA Decoder on core 3
// (the system takes about half of that core): there it stays with the game by default.
REXCVAR_DEFINE_BOOL(tbrb_core3_xma, false, "TBRB/Performance",
                    "XMA Decoder on core 3|With four cores in use, the SDK's XMA Decoder thread on core 3 "
                    "too. Off (default): it stays on cores 0-2, as the GTA IV port chose after its audio "
                    "stuttered with it on core 3")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);

namespace {

std::atomic<uint32_t> g_process_mask{0x7};  // the cores granted (InfoType_CoreMask)
std::atomic<uint32_t> g_strip{0};           // 0x8: core 3 out of masks of several cores
std::atomic<bool> g_use_core3{false};       // background threads prefer core 3
std::atomic<bool> g_read{false};
std::atomic<uint32_t> g_moved{0};
std::mutex g_mutex;
std::string g_status = "not read yet";

void ReadGrant() {
  if (g_read.load(std::memory_order_acquire)) return;
  std::lock_guard<std::mutex> lock(g_mutex);
  if (g_read.load(std::memory_order_relaxed)) return;
  uint64_t mask = 0x7;
#if defined(__SWITCH__)
  if (R_FAILED(svcGetInfo(&mask, InfoType_CoreMask, CUR_PROCESS_HANDLE, 0)) || mask == 0) mask = 0x7;
#endif
  mask &= 0xF;
  g_process_mask.store(uint32_t(mask), std::memory_order_relaxed);
  // Before the settings are read (a thread made at the very start): four cores means core 3 stays
  // out of the game's masks, the safe side of both choices.
  g_strip.store((mask & 0x8) && (mask & 0x7) ? 0x8u : 0u, std::memory_order_relaxed);
  g_read.store(true, std::memory_order_release);
}

}  // namespace

#if defined(__SWITCH__)
extern "C" Result __real_svcSetThreadCoreMask(Handle handle, s32 preferred_core, u32 affinity_mask);
// Every core mask set in the program (libnx's pthread_create, the SDK, the port) goes through here.
extern "C" Result __wrap_svcSetThreadCoreMask(Handle handle, s32 preferred_core, u32 affinity_mask) {
  ReadGrant();
  const uint32_t strip = g_strip.load(std::memory_order_relaxed);
  s32 current = -1;
  if (preferred_core == -3 && strip && (affinity_mask & strip)) {
    u64 now_mask = 0;
    if (R_FAILED(svcGetThreadCoreMask(&current, &now_mask, handle))) current = -1;
  }
  const TbrbCoreMaskCall call =
      TbrbCoresFilter(preferred_core, affinity_mask, strip, g_use_core3.load(std::memory_order_relaxed),
                      g_process_mask.load(std::memory_order_relaxed), current);
  return __real_svcSetThreadCoreMask(handle, call.preferred, call.mask);
}
#endif

// TbrbApp, once the settings are read: the choice, and the calling (UI) thread back on cores 0-2
// (a forwarder hands the program's first thread over with every core).
void TbrbCoresInit() {
  ReadGrant();
  const uint32_t mask = g_process_mask.load(std::memory_order_relaxed);
  const bool four = (mask & 0x8) && (mask & 0x7);
  const bool want4 = REXCVAR_GET(tbrb_cpu_cores) != "3";
  g_use_core3.store(four && want4, std::memory_order_relaxed);
  g_strip.store(four ? 0x8u : 0u, std::memory_order_relaxed);
#if defined(__SWITCH__)
  s32 preferred = -1;
  u64 now = 0;
  if (four && R_SUCCEEDED(svcGetThreadCoreMask(&preferred, &now, CUR_THREAD_HANDLE)) && (now & 0x8)) {
    svcSetThreadCoreMask(CUR_THREAD_HANDLE, -1, u32(now));  // the wrap takes core 3 out
  }
#endif
  {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (!four) {
      g_status = fmt::format("{} cores given (mask {:#x}): all on cores 0-2", __builtin_popcount(mask), mask);
    } else if (want4) {
      g_status = fmt::format("4 cores given (mask {:#x}): core 3 for the audio and shader threads, 0-2 for the game", mask);
    } else {
      g_status = fmt::format("4 cores given (mask {:#x}), tbrb_cpu_cores = 3: every thread on cores 0-2", mask);
    }
  }
  REXLOG_INFO("cpu cores: {}", g_status);
}

// A background thread, from itself: core 3 preferred, every core allowed (it spills onto cores 0-2
// when the system keeps core 3 busy, as it ran before). Nothing without four cores in use.
bool TbrbPreferCore3(const char* what, bool audio) {
#if defined(__SWITCH__)
  ReadGrant();
  if (!g_use_core3.load(std::memory_order_relaxed)) return false;
  if (audio && !REXCVAR_GET(tbrb_core3_audio)) return false;
  thread_local bool done = false;
  if (done) return true;
  done = true;
  const uint32_t mask = g_process_mask.load(std::memory_order_relaxed);
  const Result rc = __real_svcSetThreadCoreMask(CUR_THREAD_HANDLE, 3, mask);
  if (g_moved.fetch_add(1) < 24) {
    REXLOG_INFO("cpu cores: the {} thread prefers core 3 (mask {:#x}): {}", what, mask,
                R_SUCCEEDED(rc) ? "done" : fmt::format("result {:08X}", uint32_t(rc)));
  }
  return R_SUCCEEDED(rc);
#else
  (void)what;
  (void)audio;
  return false;
#endif
}

// The SDK's own audio threads, found by name (called every few seconds: they start with the game's
// audio). Each is moved once.
void TbrbCoresPlaceNamed() {
#if defined(__SWITCH__)
  if (!g_use_core3.load(std::memory_order_relaxed) || !REXCVAR_GET(tbrb_core3_audio)) return;
  static std::set<uint32_t> placed;
  static const char* const kNames[] = {"Audio Worker", "XMA Decoder"};
  RexPerfThreadId ids[160];
  const size_t n = RexSwitchPerfThreadIds(ids, std::size(ids));
  const uint32_t mask = g_process_mask.load(std::memory_order_relaxed);
  const size_t names = REXCVAR_GET(tbrb_core3_xma) ? 2 : 1;
  for (size_t i = 0; i < n; ++i) {
    for (size_t k = 0; k < names; ++k) {
      const char* name = kNames[k];
      if (std::string(ids[i].name).rfind(name, 0) != 0 || placed.count(ids[i].handle)) continue;
      placed.insert(ids[i].handle);
      const Result rc = __real_svcSetThreadCoreMask(ids[i].handle, 3, mask);
      REXLOG_INFO("cpu cores: '{}' prefers core 3 (mask {:#x}): {}", ids[i].name, mask,
                  R_SUCCEEDED(rc) ? "done" : fmt::format("result {:08X}", uint32_t(rc)));
    }
  }
#endif
}

// For the menus: cores given (3 or 4) and whether core 3 is in use.
int TbrbCoresGiven() {
  ReadGrant();
  return __builtin_popcount(g_process_mask.load(std::memory_order_relaxed));
}
bool TbrbCore3InUse() { return g_use_core3.load(std::memory_order_relaxed); }
std::string TbrbCoresStatus() {
  std::lock_guard<std::mutex> lock(g_mutex);
  return g_status;
}
