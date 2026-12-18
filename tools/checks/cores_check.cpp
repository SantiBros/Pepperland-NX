// Host check for the three/four core rule (src/tbrb_cores.h, TbrbCoresFilter): what the Switch build
// does to every svcSetThreadCoreMask call, for each way the game can be started.
//
//   c++ -std=c++20 -O1 -I src tools/checks/cores_check.cpp -o /tmp/cores_check && /tmp/cores_check
#include <cstdio>

#include "tbrb_cores.h"

static int failures = 0;

static void Expect(const char* what, TbrbCoreMaskCall got, int preferred, unsigned mask) {
  const bool ok = got.preferred == preferred && got.mask == mask;
  if (!ok) ++failures;
  std::printf("%s %-62s -> preferred %2d mask %#x%s\n", ok ? "ok  " : "FAIL", what, got.preferred,
              got.mask, ok ? "" : " (unexpected)");
}

int main() {
  // Three cores granted (hbmenu, title takeover): nothing changes, whatever the setting.
  for (bool use3 : {false, true}) {
    Expect("3 granted: pthread mask 0x7, preferred -1", TbrbCoresFilter(-1, 0x7, 0, use3, 0x7, -1), -1, 0x7);
    Expect("3 granted: pinned to core 2", TbrbCoresFilter(2, 0x4, 0, use3, 0x7, -1), 2, 0x4);
  }
  // Four granted, tbrb_cpu_cores = 4.
  Expect("4/4: pthread_create gives 0xF -> game cores only", TbrbCoresFilter(-1, 0xF, 0x8, true, 0xF, -1), -1, 0x7);
  Expect("4/4: 0xF preferring core 3 -> 0x7, no preferred core", TbrbCoresFilter(3, 0xF, 0x8, true, 0xF, -1), -1, 0x7);
  Expect("4/4: 0xF preferring core 1 kept", TbrbCoresFilter(1, 0xF, 0x8, true, 0xF, -1), 1, 0x7);
  Expect("4/4: -3 on a thread that prefers core 3 -> -1", TbrbCoresFilter(-3, 0xF, 0x8, true, 0xF, 3), -1, 0x7);
  Expect("4/4: -3 on a thread that prefers core 0 kept", TbrbCoresFilter(-3, 0xF, 0x8, true, 0xF, 0), -3, 0x7);
  Expect("4/4: game cores 0x7 untouched", TbrbCoresFilter(0, 0x7, 0x8, true, 0xF, -1), 0, 0x7);
  Expect("4/4: render threads 0x6 untouched", TbrbCoresFilter(2, 0x6, 0x8, true, 0xF, -1), 2, 0x6);
  Expect("4/4: core 3 alone (asked for) kept", TbrbCoresFilter(3, 0x8, 0x8, true, 0xF, -1), 3, 0x8);
  // Four granted, tbrb_cpu_cores = 3: core 3 never used.
  Expect("4/3: pthread 0xF -> 0x7", TbrbCoresFilter(-1, 0xF, 0x8, false, 0xF, -1), -1, 0x7);
  Expect("4/3: core 3 alone -> the game's cores", TbrbCoresFilter(3, 0x8, 0x8, false, 0xF, -1), -1, 0x7);
  Expect("4/3: core 1 alone untouched", TbrbCoresFilter(1, 0x2, 0x8, false, 0xF, -1), 1, 0x2);
  // The result never has core 3 in a mask of several cores, and never an empty mask.
  for (unsigned strip : {0u, 8u}) {
    for (bool use3 : {false, true}) {
      for (unsigned mask = 1; mask < 16; ++mask) {
        for (int pref = -3; pref < 4; ++pref) {
          if (pref == -2) continue;  // the process's default core: Horizon picks the mask itself
          if (pref >= 0 && !((mask >> pref) & 1u)) continue;  // refused by Horizon anyway
          for (int cur = -1; cur < 4; ++cur) {
            if (pref == -3 && cur >= 0 && !((mask >> cur) & 1u)) continue;  // refused anyway
            const unsigned process = strip ? 0xF : 0x7;
            if (mask & ~process) continue;
            const TbrbCoreMaskCall c = TbrbCoresFilter(pref, mask, strip, use3, process, cur);
            const bool several_with_3 = strip && (c.mask & 0x8) && (c.mask & 0x7);
            const bool core3_unwanted = strip && !use3 && (c.mask & 0x8);
            const bool bad_pref = c.preferred >= 0 && !((c.mask >> c.preferred) & 1u);
            const bool bad_keep = c.preferred == -3 && cur >= 0 && !((c.mask >> cur) & 1u);
            if (c.mask == 0 || several_with_3 || core3_unwanted || bad_pref || bad_keep) {
              ++failures;
              std::printf("FAIL sweep: strip %#x use3 %d mask %#x pref %d cur %d -> %d %#x\n", strip,
                          use3, mask, pref, cur, c.preferred, c.mask);
            }
          }
        }
      }
    }
  }
  std::printf(failures ? "%d failures\n" : "all good\n", failures);
  return failures ? 1 : 0;
}
