// Theater Mode (1.1.0): a song watched, not played (see tbrb_menu_patch.cpp, TheaterMode).
#include <atomic>

#include <rex/logging.h>

namespace {
std::atomic<bool> g_theater{false};
}  // namespace

// Set by the game's scripts through the Settings bridge ({printf tbrb theater 1|0}).
void TbrbTheaterSet(bool on) {
  if (g_theater.exchange(on) != on) REXLOG_INFO("theater: {}", on ? "on" : "off");
}

bool TbrbTheaterActive() { return g_theater.load(std::memory_order_relaxed); }
