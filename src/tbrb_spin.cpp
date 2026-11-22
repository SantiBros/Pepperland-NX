// Spin waits of the game.
//
// The Xbox 360 has six hardware threads; the game busy-waits on them with the Xenon `db16cyc` hint,
// which only lowers the waiting hardware thread's priority for a moment. It does so while the main
// thread waits for the GPU to take its commands (sub_826665D8, called in a loop by sub_8267A3F8 and
// others), and in its job barriers (sub_82646F68, sub_8267CC10, sub_82646B00).
//
// The recompiler emits nothing for `db16cyc`, so on the Switch each of those loops kept a whole core
// busy. With three cores and every game thread at the same priority (0x3B), a spinning thread kept
// the threads it was waiting for, and the one that feeds the audio, off the core: the 0.0.6 profile
// of a song had the main thread at 96% (most of it in the GPU wait) and two job threads at ~40% each,
// half of it in the barrier, with the audio short of data on up to a quarter of its requests.
//
// tools/patch_generated.py puts REX_SPIN_HINT() after every `db16cyc` in the generated code. This is
// what it does: a cheap CPU hint for the first spins, then a yield to the other ready threads every
// few spins, and short sleeps once a wait has gone on for a while. The Guitar Hero III Switch port
// does the same for the same D3D wait (its src/guest_waits.h, gh3_guest_waits).
//
// Since 0.0.27 the D3D wait for the GPU first sleeps until the command ring writes something
// (src/tbrb_gpu_wait.cpp), so its hints here are only the 32 of each round; the job barriers still
// spin, yield and sleep as below.
#include <atomic>
#include <cstdint>

#include <rex/cvar.h>
#include <rex/logging.h>

#ifdef __SWITCH__
#include <switch.h>
#endif

REXCVAR_DEFINE_BOOL(tbrb_spin_yield, true, "TBRB/Advanced",
                    "Let other threads run while the game busy-waits (GPU wait, job barriers). "
                    "false = spin like the Xbox 360 does, keeping a core busy");
REXCVAR_DEFINE_UINT32(tbrb_spin_sleep_us, 50, "TBRB/Advanced",
                      "Microseconds to sleep in a busy-wait that has lasted more than 1 ms "
                      "(0 = only yield, never sleep)");

namespace {
std::atomic<bool> g_enabled{true};
std::atomic<uint32_t> g_sleep_ns{50000};
std::atomic<uint64_t> g_yields{0};
std::atomic<uint64_t> g_sleeps{0};

#ifdef __SWITCH__
// Hints closer together than this belong to the same wait.
constexpr uint64_t kSameWaitNs = 500000;
// Spins of plain CPU hints before the first yield: most barrier waits end in a few.
constexpr uint32_t kFreeSpins = 32;
// Of the rest, one in kYieldEvery yields, and one in kSleepEvery may sleep.
constexpr uint32_t kYieldEvery = 8;
constexpr uint32_t kSleepEvery = 32;
// A wait yields for this long before it starts sleeping.
constexpr uint64_t kYieldOnlyNs = 1000000;

struct SpinState {
  uint64_t last_tick = 0;
  uint64_t start_tick = 0;
  uint32_t spins = 0;
};
thread_local SpinState t_spin;
#endif
}  // namespace

extern "C" void tbrb_spin_hint(void) {
#ifdef __SWITCH__
  if (!g_enabled.load(std::memory_order_relaxed)) return;
  SpinState& s = t_spin;
  const uint64_t now = armGetSystemTick();
  if (now - s.last_tick > armNsToTicks(kSameWaitNs)) {
    s.spins = 0;
    s.start_tick = now;
  }
  const uint32_t n = ++s.spins;
  if (n <= kFreeSpins || n % kYieldEvery) {
    __asm__ volatile("yield" ::: "memory");
    s.last_tick = now;
    return;
  }
  const uint32_t sleep_ns = g_sleep_ns.load(std::memory_order_relaxed);
  if (sleep_ns && n % kSleepEvery == 0 && now - s.start_tick > armNsToTicks(kYieldOnlyNs)) {
    svcSleepThread(sleep_ns);
    g_sleeps.fetch_add(1, std::memory_order_relaxed);
  } else {
    svcSleepThread(YieldType_WithCoreMigration);  // let any ready thread of this priority run
    g_yields.fetch_add(1, std::memory_order_relaxed);
  }
  s.last_tick = armGetSystemTick();
#endif
}

void TbrbSpinConfigure() {
  g_enabled = REXCVAR_GET(tbrb_spin_yield);
  g_sleep_ns = REXCVAR_GET(tbrb_spin_sleep_us) * 1000u;
  REXLOG_INFO("spin waits: {} (sleep {} us after 1 ms)",
              g_enabled.load() ? "yield" : "spin like the Xbox 360", REXCVAR_GET(tbrb_spin_sleep_us));
}

// For the heartbeat: yields and sleeps since the start.
void TbrbSpinCounts(uint64_t* yields, uint64_t* sleeps) {
  *yields = g_yields.load(std::memory_order_relaxed);
  *sleeps = g_sleeps.load(std::memory_order_relaxed);
}
