// How often the game redraws the venue and the characters.
//
// From the Linux port of this game (magical-mystery-recomp, project/src/world_rate_hooks.cpp and
// its known-issues KI on the half-rate venue, same default.xex): Rnd::BeginDrawing asks
// ProcCounter::ProcCommands (0x8241BFC0) what to process in each frame (1 world, 2 post, 4
// characters, 7 all). The engine imitates a film frame rate: with RndPostProc::sCurrent's
// emulate_fps (pointer at 0x82ACC198, field +0x158) at 30, the venue is processed every other
// RENDERED frame, as the game was made for 60 frames a second. It counts frames, not time, so at
// the 30 a second this port runs the venue and the characters change 15 times a second (measured
// on a 0.0.16 capture: the note highway changes in every video frame, the venue in every other).
// Their animation still follows real time, so it is coarser, not slower, but it reads as slow.
//
// Here, while the frame rate holds, every frame processes everything: the venue then changes 30
// times a second, which is what emulate_fps 30 means. When the frame rate really drops (the full
// venue costs GPU time in every frame instead of every other) the engine's own cadence comes back
// for a while. Menus and the intro use emulate_fps 0 (always everything) and are not touched.
//
// "Really drops" is the average over the last second, not single frames. 0.0.21 went back to the
// game's rhythm after 3 frames over 37 ms in 8, and on the console that happened all the time with
// the game still at 30 a second (296-301 frames in every 10 s of the song): frames of 37-41 ms next
// to frames of 29. The venue switched between 30 and 15 updates a second every few seconds (the
// recording shows long stretches of each), which is the uneven animation speed seen in songs.
// Since 0.0.26 the 3 longest frames of that second do not count (one hitch dropped the venue for
// 2-16 s in 0.0.24), and a venue that does not fit five times in a row keeps the game's rhythm
// instead of switching every 16 s (world_rate_adaptive.h). Since 1.1.0 a scene's first 25 s (its
// loading) do not count towards that, and a settled venue is tried again after 45 s, then 90, then
// every 180 s, instead of never until the next scene.
//
// 1.1.0 (after a console test): the game's rhythm made the venue's film run at half its speed
// against the song: in "All You Need Is Love", when many effects came on at once, the frames ran
// late, the venue went back to every other frame and its film slowed down while the notes and the
// song kept time (with the frame rate itself steady, as it was meant to). The venue's animation is
// stepped per processed frame, so 15 processed frames a second play it at half speed. Now the venue
// is processed in every frame of a song; the dynamic 3D resolution (tbrb_native_scene_dynamic) is
// what lowers the GPU work when frames run late. The old fallback is still there, off, as
// tbrb_full_rate_venue_fallback.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <algorithm>
#include <cstring>

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/ppc/context.h>
#include <rex/ppc/func.h>

#include "world_rate_adaptive.h"

REXCVAR_DEFINE_BOOL(tbrb_full_rate_venue, true, "TBRB/Performance",
                    "Venue at the full frame rate|The game redraws the stage and the band every "
                    "other frame (made for 60 frames a second: 15 a second here, which plays the "
                    "venue's film at half speed). On: every frame. Off: always the game's rhythm "
                    "(less GPU work)");
REXCVAR_DEFINE_BOOL(tbrb_full_rate_venue_fallback, false, "TBRB/Advanced",
                    "Venue fallback to the game's rhythm|On: when frames run late the venue goes back "
                    "to every other frame for a while (less GPU work, but its film then plays at "
                    "half speed against the song). Off: every frame always (the dynamic 3D "
                    "resolution lowers the GPU work instead)");
REXCVAR_DEFINE_UINT32(tbrb_full_rate_venue_late_ms, 35, "TBRB/Advanced",
                      "The full-rate venue goes back to the game's rhythm for a while when the "
                      "last 30 frames took longer than this on average, in ms (30 frames a second "
                      "is 33.3 ms; 35 is 28.6 a second)")
    .range(20, 100);

extern "C" REX_FUNC(__imp__sub_8241BFC0);

namespace {

constexpr uint32_t kPostProcCurrent = 0x82ACC198;  // RndPostProc::sCurrent
constexpr uint32_t kEmulateFps = 0x158;

std::atomic<float> g_emulate_fps{-1.0f};
std::atomic<uint64_t> g_full_frames{0};
std::atomic<uint64_t> g_engine_frames{0};

uint32_t Load32(const uint8_t* base, uint32_t address) {
  uint32_t value;
  std::memcpy(&value, base + address, sizeof(value));
  return __builtin_bswap32(value);
}

uint64_t NowMs() {
  return uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(
                      std::chrono::steady_clock::now().time_since_epoch())
                      .count());
}

// Only the game's main thread calls ProcCommands.
tbrb::world_rate::Adaptive g_adaptive;

bool FullRateNow() {
  const bool full =
      g_adaptive.Frame(NowMs(), uint64_t(REXCVAR_GET(tbrb_full_rate_venue_late_ms)));
  static bool was_settled = false;
  static uint64_t was_retries = 0;
  if (g_adaptive.settled() != was_settled) {
    was_settled = g_adaptive.settled();
    if (was_settled) {
      REXLOG_INFO("world rate: the full-rate venue did not fit ({} fallbacks); the game's own "
                  "rhythm for a while, then it is tried again",
                  g_adaptive.fallbacks());
    } else if (g_adaptive.retries() != was_retries) {
      REXLOG_INFO("world rate: the full-rate venue is tried again (try {})", g_adaptive.retries());
    } else {
      REXLOG_INFO("world rate: new scene, the full-rate venue is tried again");
    }
    was_retries = g_adaptive.retries();
  }
  return full;
}

#if defined(TBRB_PC_TEST)
// What the game (or the full-rate hook) decided to process, per second: tells a paused song from a
// running one.
void TestLogProcess(const uint8_t* base, uint32_t counter, uint32_t result, float fps, bool plain) {
  static uint32_t hist[9] = {};
  static uint64_t last_ms = 0;
  static uint8_t last_lock = 0xFF, last_always = 0xFF;
  hist[std::min<uint32_t>(result, 8u)]++;
  const uint8_t lock = base[counter], always = base[counter + 20];
  const uint64_t now = NowMs();
  if (lock != last_lock || always != last_always || now - last_ms >= 1000) {
    REXLOG_INFO("world rate test: lock {} always {} fps {:.0f} plain {} | 0:{} 1:{} 2:{} 3:{} 4:{} "
                "5:{} 6:{} 7:{} other:{}",
                lock, always, fps, plain, hist[0], hist[1], hist[2], hist[3], hist[4], hist[5],
                hist[6], hist[7], hist[8]);
    std::memset(hist, 0, sizeof(hist));
    last_ms = now;
    last_lock = lock;
    last_always = always;
  }
}
#endif

}  // namespace

// For the pad mapping (menus have emulate_fps 0) and the heartbeat.
float TbrbEmulateFps() { return g_emulate_fps.load(std::memory_order_relaxed); }

// Whether a song is on (1.1.0): the game's own word for it, from its gameplay screens' enter and
// exit (tbrb_menu_patch.cpp, SongScreens). Up to 1.0.0 the stage's emulated frame rate was taken
// for it, and some stages keep that at 0 through the song (the song then counted as a menu for the
// buttons). The frame rate is still the answer until the game has said anything (a menu patch
// that could not be made).
namespace {
std::atomic<int> g_song_state{-1};  // -1: the game has not said, 0: menus, 1: a song
}  // namespace
// A menu over the song (its pause menu, or the results and choices after it ends), from the
// game's scripts ({printf tbrb song_menu 1|0}, tbrb_menu_patch.cpp: SongScreens, SongMenuPause).
std::atomic<bool> g_song_menu{false};
void TbrbSetSongMenu(bool on) {
  if (g_song_menu.exchange(on, std::memory_order_relaxed) != on) {
    REXLOG_INFO("song screen: {}", on ? "a menu over the song" : "the song played");
  }
}
bool TbrbSongMenu() { return g_song_menu.load(std::memory_order_relaxed); }
void TbrbSetInSong(bool on) {
  g_song_menu.store(false, std::memory_order_relaxed);
  const int was = g_song_state.exchange(on ? 1 : 0, std::memory_order_relaxed);
  if (was != (on ? 1 : 0)) {
    REXLOG_INFO("song screen: {} (stage emulate_fps {:.1f})", on ? "entered" : "left",
                g_emulate_fps.load(std::memory_order_relaxed));
  }
}
bool TbrbSongStateKnown() { return g_song_state.load(std::memory_order_relaxed) >= 0; }
bool TbrbInSong() {
  const int state = g_song_state.load(std::memory_order_relaxed);
  if (state >= 0) return state == 1;
  return g_emulate_fps.load(std::memory_order_relaxed) != 0.0f;
}
// The game frame of the venue's last update (ProcCommands), for telling a paused song from a
// running one.
uint64_t TbrbGameFrames();
std::atomic<uint64_t> g_venue_frame{0};
uint64_t TbrbVenueLastFrame() { return g_venue_frame.load(std::memory_order_relaxed); }
void TbrbWorldRateCounts(uint64_t* full, uint64_t* engine) {
  *full = g_full_frames.load(std::memory_order_relaxed);
  *engine = g_engine_frames.load(std::memory_order_relaxed);
}

REX_HOOK_RAW(sub_8241BFC0) {
  g_venue_frame.store(TbrbGameFrames(), std::memory_order_relaxed);
  float fps = 0.0f;
  const uint32_t post = Load32(base, kPostProcCurrent);
  if (post >= 0x40000000u && post < 0xA0000000u) {
    const uint32_t bits = Load32(base, post + kEmulateFps);
    std::memcpy(&fps, &bits, sizeof(fps));
  }
  const float before = g_emulate_fps.exchange(fps, std::memory_order_relaxed);
  static uint32_t last_post = 0xFFFFFFFFu;
  if (before != fps || post != last_post) {
    last_post = post;
    if (post >= 0x40000000u && post < 0xA0000000u) {
      // The venue's post-processing settings (field offsets from the Linux port of this game,
      // RndPostProc::SyncProperty at 0x8241DA58), to compare venues that look too bright.
      auto f = [&](uint32_t offset) {
        const uint32_t bits = Load32(base, post + offset);
        float v;
        std::memcpy(&v, &bits, sizeof(v));
        return v;
      };
      REXLOG_INFO("world rate: post-processing {:08X}, emulate_fps {:.1f}, bloom intensity {:.3f}, "
                  "bloom colour alpha {:.3f}, trail duration {:.3f}, hall of time rate {:.3f}, "
                  "motion blur blend {:.3f}",
                  post, fps, f(0x40), f(0x38), f(0x144), f(0x168), f(0x190));
    } else {
      REXLOG_INFO("world rate: post-processing {:08X}, emulate_fps {:.1f}", post, fps);
    }
  }
  // r3 is the counter: byte 0 set means the game locked what to process, byte 20 set means always
  // everything. Both are left to the game.
  const uint32_t counter = ctx.r3.u32;
  const bool plain = fps > 0.0f && fps < 34.0f && base[counter] == 0 && base[counter + 20] == 0;
  if (plain) {
    if (REXCVAR_GET(tbrb_full_rate_venue) &&
        (!REXCVAR_GET(tbrb_full_rate_venue_fallback) || FullRateNow())) {
      g_full_frames.fetch_add(1, std::memory_order_relaxed);
#if defined(TBRB_PC_TEST)
      TestLogProcess(base, counter, 7, fps, plain);
#endif
      ctx.r3.u64 = 7;
      return;
    }
    g_engine_frames.fetch_add(1, std::memory_order_relaxed);
  }
  __imp__sub_8241BFC0(ctx, base);
#if defined(TBRB_PC_TEST)
  TestLogProcess(base, counter, ctx.r3.u32, fps, plain);
#endif
}
