// The game's wait for the GPU, as a real wait.
//
// The game's Direct3D waits for the GPU to reach a fence (sub_8267A3F8 and five others like it) in a
// loop: it calls sub_826665D8, which spins 32 times on the Xenon's `db16cyc` hint, checks whether the
// GPU looks hung, and returns, and then it looks at the fence again. On the Xbox 360 that spinning
// costs one of six hardware threads. Here (tbrb_spin.cpp) the hints become CPU hints, yields and
// short sleeps, and the main thread still burned a core: in a PC profile of a song 79% of the main
// thread's time was this loop, and on the console (0.0.26, CPU 1785 MHz) the main thread showed 46%
// of a core during songs while doing far less than that.
//
// The fence it waits for is written by the command ring thread (tbrb_native_system.cpp), which
// bumps a counter each time it writes anything the game can see. So before each round of the loop
// the main thread now sleeps until that counter moves (or 2 ms pass, so the game's own hang check
// still runs), then runs the original function and looks at the fence as before. Nothing the game
// sees changes: it wakes for every write it could be waiting for, and the original code still
// decides when the wait is over.

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/ppc/context.h>
#include <rex/ppc/func.h>

#include "native/tbrb_native_system.h"

REXCVAR_DEFINE_BOOL(tbrb_gpu_wait_sleeps, true, "TBRB/Advanced",
                    "The game's wait for the GPU sleeps until the GPU writes something, instead of "
                    "spinning (less CPU and heat; native renderer only)")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);

extern "C" REX_FUNC(__imp__sub_826665D8);

namespace {
// The progress counter when this thread last left the poll: anything newer may be what it waits
// for. Taken before the caller looks at its fence, so a write in between is never missed.
thread_local uint64_t t_seen = ~uint64_t(0);
}  // namespace

#if defined(TBRB_PC_TEST)
// PC test only: $TBRB_DUMP_DIR/gpu_wait_spin present = the old spinning wait, to compare the two in
// one run (looked at every 1024 calls).
bool TestSpins() {
  static std::atomic<uint32_t> calls{0};
  static std::atomic<bool> spins{false};
  if ((calls.fetch_add(1, std::memory_order_relaxed) & 1023) == 0) {
    if (const char* dir = std::getenv("TBRB_DUMP_DIR")) {
      FILE* f = std::fopen((std::string(dir) + "/gpu_wait_spin").c_str(), "r");
      spins.store(f != nullptr, std::memory_order_relaxed);
      if (f) std::fclose(f);
    }
  }
  return spins.load(std::memory_order_relaxed);
}
#endif

REX_HOOK_RAW(sub_826665D8) {
  static const bool enabled = REXCVAR_GET(tbrb_gpu_wait_sleeps) && tbrb::native::Enabled();
#if defined(TBRB_PC_TEST)
  const bool sleeps = enabled && !TestSpins();
#else
  const bool sleeps = enabled;
#endif
  if (sleeps) {
    tbrb::native::WaitGpuProgress(t_seen, 2000);
  }
  __imp__sub_826665D8(ctx, base);
  if (sleeps) {
    t_seen = tbrb::native::GpuProgress();
  }
}
