// Theater Mode (1.1.0): a song watched, not played (see tbrb_menu_patch.cpp, TheaterMode).
#include <atomic>

#include <rex/cvar.h>
#include <rex/logging.h>

#if defined(__SWITCH__)
#include <switch.h>
#endif

REXCVAR_DEFINE_BOOL(tbrb_theater_awake, true, "TBRB/Gameplay",
                    "Theater Mode keeps the screen on|While a song plays in Theater Mode the Switch "
                    "does not dim the screen or go to sleep for lack of input (as a video player). "
                    "Off: the system's own auto sleep");

namespace {
std::atomic<bool> g_theater{false};
std::atomic<bool> g_awake{false};

// The system's "media playing" state: no screen dimming and no auto sleep while it is on.
void KeepAwake(bool on) {
  if (g_awake.exchange(on) == on) return;
#if defined(__SWITCH__)
  const Result rc = appletSetMediaPlaybackState(on);
  REXLOG_INFO("theater: screen kept on {} ({:#x})", on ? "on" : "off", uint32_t(rc));
#else
  REXLOG_INFO("theater: screen kept on {} (the Switch only)", on ? "on" : "off");
#endif
}
}  // namespace

// Set by the game's scripts through the Settings bridge ({printf tbrb theater 1|0}).
void TbrbTheaterSet(bool on) {
  if (g_theater.exchange(on) != on) REXLOG_INFO("theater: {}", on ? "on" : "off");
  KeepAwake(on && REXCVAR_GET(tbrb_theater_awake));
}

bool TbrbTheaterActive() { return g_theater.load(std::memory_order_relaxed); }

// SETTINGS > THEATER MODE > Keep Screen On changed (only outside a song: SETTINGS is in the main menu).
void TbrbTheaterAwakeChanged() { KeepAwake(g_theater.load() && REXCVAR_GET(tbrb_theater_awake)); }
