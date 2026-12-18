// Three or four CPU cores (tbrb_cores.cpp).
#pragma once

#include <cstdint>
#include <string>

void TbrbCoresInit();                     // at setup, once the settings are read
// A background thread, from itself: core 3 with four cores (audio: only with tbrb_core3_audio).
bool TbrbPreferCore3(const char* what, bool audio = false);
void TbrbCoresPlaceNamed();               // the SDK's audio threads, by name (every few seconds)
int TbrbCoresGiven();                     // 3 or 4
bool TbrbCore3InUse();
std::string TbrbCoresStatus();

// The rule the Switch build applies to every svcSetThreadCoreMask call (a pure function, so
// tools/checks/cores_check.cpp can check it on a computer). strip: 0x8 when four cores are granted,
// else 0. use_core3: four granted and tbrb_cpu_cores = 4. current_preferred: the thread's preferred
// core now (only read for preferred -3, "keep it").
struct TbrbCoreMaskCall {
  int32_t preferred;
  uint32_t mask;
};
inline TbrbCoreMaskCall TbrbCoresFilter(int32_t preferred, uint32_t mask, uint32_t strip,
                                        bool use_core3, uint32_t process_mask,
                                        int32_t current_preferred) {
  if (!strip || !(mask & strip)) return {preferred, mask};
  if (mask & ~strip) {
    // Several cores with core 3 among them: the game's cores only.
    mask &= ~strip;
    if (preferred >= 0 && ((strip >> preferred) & 1u)) preferred = -1;
    // -3 (keep the preferred core) on a thread that prefers core 3 would be refused once core 3 is
    // out of its mask: no preferred core then (-1).
    if (preferred == -3 && current_preferred >= 0 && ((strip >> current_preferred) & 1u)) {
      preferred = -1;
    }
    return {preferred, mask};
  }
  if (!use_core3) {
    // Core 3 alone with tbrb_cpu_cores = 3: the game's cores instead.
    return {-1, process_mask & ~strip};
  }
  return {preferred, mask};  // core 3 alone, four cores in use: as asked
}
