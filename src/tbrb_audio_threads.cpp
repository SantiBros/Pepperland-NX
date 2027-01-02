// Priority of the game's two audio threads.
//
// From the PC port of this game (mercurialw0rld/thebeatlesrockband-pcport, src/refill_trace.cpp and
// src/audio_pacing.cpp, same default.xex): the music plays from a small looping buffer that one game
// thread refills (it polls sub_824D7B10), and the mixer renders from the audio callback
// (sub_82648278). That port raises both threads above the rest of the game, since they "sleep
// between short audio jobs". When the refill runs late, the loop plays the same piece of the song
// again, which is what a stall in a song sounded like on the Switch.
//
// Here each thread is raised the first time it enters one of those functions, and only if it is
// below the target (the SDK's Audio Worker, which runs the callback, is already at 0x2B).
//
// Music buffer refill. The looping buffer is two halves of 256 samples, and the refill thread
// fills one half each time its poll (sub_824D7B10) sees the play cursor move into the other half.
// Each fill moves the song's mixer on by 256 samples. On the Xbox the mixer runs every 5.3 ms like
// clockwork; here the audio driver asks for several quanta at once and the refill thread (it sleeps
// 1 ms between polls) sees the cursor jump a whole buffer, so a fill is skipped. Measured on the PC
// build in "Boys": 140 half changes a second where the voice needs 172. Here the poll also runs on
// the audio thread right after each quantum is mixed (a quantum moves the cursor less than one
// half), so no half is skipped whatever the driver or the frame rate does (measured: 172-174 fills a
// second, and the mixer's counter going round its 256 steps every 1.47-1.49 s); the refill thread
// keeps polling as before, and a lock keeps the two polls from running at once.
#if defined(TBRB_PC_TEST) && defined(__linux__)
#include <sys/resource.h>
#include <sys/syscall.h>
#include <unistd.h>
#endif
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>

#include <rex/cvar.h>
#include "tbrb_cores.h"
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/ppc/context.h>
#include <rex/ppc/func.h>

#ifdef __SWITCH__
#include <switch.h>
#endif

REXCVAR_DEFINE_UINT32(tbrb_audio_thread_priority, 0x2D, "TBRB/Advanced",
                      "Horizon priority given to the game's music refill and audio mixer threads "
                      "(0x2D: above the game's other threads at 0x3B; 0 leaves them as they are)")
    .range(0, 0x3F)
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_BOOL(tbrb_music_refill_after_mix, true, "TBRB/Advanced",
                    "Refill the music buffer right after each audio quantum is mixed, so no part of "
                    "it is skipped (the song, the notes and the venue keep their real speed)");

namespace {
std::atomic<uint32_t> g_raised{0};

void RaiseThisThread(const char* what) {
  // With four cores, the song's music and mixer threads prefer core 3 (tbrb_cores.cpp).
  TbrbPreferCore3(what, /*audio=*/true);
#if defined(TBRB_PC_TEST) && defined(__linux__)
  // PC test build on two cores: the game's main thread and the software GPU take both, the music
  // decoder starves and songs crawl. Nice the audio threads up.
  thread_local bool pc_done = false;
  if (!pc_done) {
    pc_done = true;
    setpriority(PRIO_PROCESS, pid_t(syscall(SYS_gettid)), -15);
    REXLOG_INFO("audio threads: {} thread niced to -15 (PC test)", what);
  }
#endif
#ifdef __SWITCH__
  thread_local bool done = false;
  if (done) return;
  done = true;
  const uint32_t target = REXCVAR_GET(tbrb_audio_thread_priority);
  if (!target) return;
  s32 current = 0;
  if (R_FAILED(svcGetThreadPriority(&current, CUR_THREAD_HANDLE)) || current <= s32(target)) {
    return;
  }
  if (R_SUCCEEDED(svcSetThreadPriority(CUR_THREAD_HANDLE, s32(target))) &&
      g_raised.fetch_add(1) < 8) {
    REXLOG_INFO("audio threads: the {} thread raised from priority {:#x} to {:#x}", what,
                current, target);
  }
#else
  (void)what;
#endif
}
}  // namespace

// Music trace, one line every 10 s from the refill thread: how often it polls the play cursor, the
// longest gap between polls, how many times the cursor crossed into the other half of the looping
// buffer (sub_824D2060 returns it; one half every 1024 units), and how much the fills
// (sub_824AFBC8) asked for and got. Cursor reads from other threads are counted apart.
namespace {
uint64_t MonoNs() {
  return uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(
                      std::chrono::steady_clock::now().time_since_epoch())
                      .count());
}
struct MusicStats {
  uint64_t window_start = 0, last_poll = 0;
  uint64_t polls = 0, late_polls = 0, max_gap = 0, poll_ns = 0, max_poll = 0;
  uint64_t cursor_reads = 0, flips = 0, fills = 0, requested = 0, returned = 0, skip_fills = 0;
  uint32_t half = 0xFFFFFFFFu;
  uint32_t reports = 0;
};
thread_local MusicStats t_music;
thread_local bool t_in_poll = false;
std::atomic<uint64_t> g_cursor_reads_elsewhere{0};

void MusicReport(uint64_t now, const char* who) {
  MusicStats& m = t_music;
  if (!m.window_start) {
    m.window_start = now;
    return;
  }
  const double seconds = double(now - m.window_start) / 1e9;
  if (seconds < 10.0) return;
  if (m.fills || m.flips) {
    REXLOG_INFO("music ({}): polls {:.0f}/s ({:.2f} ms each, longest {:.2f} ms, longest gap {:.1f} ms, "
                "{} gaps over 21 ms), buffer half changes {:.1f}/s, fills {:.1f}/s asked {:.0f} got "
                "{:.0f} per s ({} fills skipped audio), cursor reads by other threads {}",
                who, double(m.polls) / seconds,
                m.polls ? double(m.poll_ns) / 1e6 / double(m.polls) : 0.0, double(m.max_poll) / 1e6,
                double(m.max_gap) / 1e6, m.late_polls, double(m.flips) / seconds,
                double(m.fills) / seconds, double(m.requested) / seconds,
                double(m.returned) / seconds, m.skip_fills, g_cursor_reads_elsewhere.exchange(0));
  }
  const uint32_t half = m.half;
  m = MusicStats{};
  m.window_start = now;
  m.last_poll = now;
  m.half = half;
}
}  // namespace

#if defined(TBRB_PC_TEST)
// Voice position (the game's XAudio GetPosition-like call inside the cursor read): how fast the
// music voice's position grows, and the stream's buffer length.
thread_local uint64_t t_pos_first_ns = 0, t_pos_last_report = 0;
thread_local uint32_t t_pos_first = 0, t_pos_last = 0, t_buf_len = 0;
thread_local uint64_t t_pos_total = 0;
extern "C" REX_FUNC(__imp__sub_8263FC60);
REX_HOOK_RAW(sub_8263FC60) {
  const uint32_t out = ctx.r4.u32;
  __imp__sub_8263FC60(ctx, base);
  if (!t_in_poll || !out) return;
  const uint32_t pos = uint32_t(base[out]) << 24 | uint32_t(base[out + 1]) << 16 |
                       uint32_t(base[out + 2]) << 8 | uint32_t(base[out + 3]);
  const uint64_t now = MonoNs();
  if (!t_pos_first_ns) {
    t_pos_first_ns = now;
    t_pos_last_report = now;
    t_pos_last = pos;
    return;
  }
  if (pos >= t_pos_last) t_pos_total += pos - t_pos_last;
  t_pos_last = pos;
  if (now - t_pos_last_report >= 10'000'000'000ull) {
    REXLOG_INFO("music test: voice position grows {:.0f}/s (now {}), stream buffer length {}",
                double(t_pos_total) * 1e9 / double(now - t_pos_last_report), pos, t_buf_len);
    t_pos_total = 0;
    t_pos_last_report = now;
  }
}
#endif

extern "C" REX_FUNC(__imp__sub_824D2060);
REX_HOOK_RAW(sub_824D2060) {
#if defined(TBRB_PC_TEST)
  if (t_in_poll && ctx.r3.u32) {
    const uint32_t a = ctx.r3.u32 + 4;
    t_buf_len = uint32_t(base[a]) << 24 | uint32_t(base[a + 1]) << 16 | uint32_t(base[a + 2]) << 8 |
                uint32_t(base[a + 3]);
  }
#endif
  __imp__sub_824D2060(ctx, base);
  if (!t_in_poll) {
    g_cursor_reads_elsewhere.fetch_add(1, std::memory_order_relaxed);
#if defined(TBRB_PC_TEST)
    static std::atomic<int> logged{0};
    static uint32_t seen[8] = {};
    const uint32_t lr = uint32_t(ctx.lr);
    bool known = false;
    for (uint32_t v : seen) known |= (v == lr);
    if (!known && logged.load() < 8) {
      seen[logged.fetch_add(1) & 7] = lr;
      REXLOG_INFO("music test: cursor read from {:08X} (result {:#x})", lr, ctx.r3.u32);
    }
#endif
    return;
  }
  ++t_music.cursor_reads;
  const uint32_t half = ctx.r3.u32 >> 10;
  if (t_music.half != 0xFFFFFFFFu && half != t_music.half) ++t_music.flips;
  t_music.half = half;
}

#if defined(TBRB_PC_TEST)
std::atomic<uint32_t> g_test_track{0}, g_test_decoder{0}, g_test_stream{0}, g_test_mixer_last{0},
    g_test_mixer_after{0xFFFFFFFFu};
std::atomic<uint64_t> g_test_fill_calls{0}, g_test_fill_moved{0}, g_test_fill_still{0};
#endif
extern "C" REX_FUNC(__imp__sub_824AFBC8);
REX_HOOK_RAW(sub_824AFBC8) {
  if (!t_in_poll) {
    __imp__sub_824AFBC8(ctx, base);
    return;
  }
  const uint32_t count_ptr = ctx.r5.u32, entry_buf = ctx.r4.u32;
  auto load = [base](uint32_t a) {
    return a ? (uint32_t(base[a]) << 24 | uint32_t(base[a + 1]) << 16 | uint32_t(base[a + 2]) << 8 |
                uint32_t(base[a + 3]))
             : 0u;
  };
  t_music.requested += load(count_ptr);
#if defined(TBRB_PC_TEST)
  const uint32_t out_buf = ctx.r4.u32;
  // The song mixer's state words (+568+12, +568+20) before and after the fill.
  const uint32_t mixer = ctx.r3.u32 + 568;
  const uint32_t m12 = load(mixer + 12), m20 = load(mixer + 20);
  {
    // Did anything move the mixer between two fills?
    const uint32_t last_after = g_test_mixer_after.load();
    static std::atomic<int> moved_logged{0};
    if (last_after != 0xFFFFFFFFu && m12 != last_after && moved_logged.fetch_add(1) < 60) {
      REXLOG_INFO("song clock test: mixer +12 was {} after the last fill and is {} now", last_after,
                  m12);
    }
    g_test_mixer_last.store(mixer);
  }
#endif
  __imp__sub_824AFBC8(ctx, base);
#if defined(TBRB_PC_TEST)
  {
    const uint32_t a12 = load(mixer + 12), a20 = load(mixer + 20);
    g_test_mixer_after.store(a12);
    static std::atomic<int> wraps_logged{0};
    if (a12 < m12 && m12 != 0xFFFFFFFFu && wraps_logged.fetch_add(1) < 30) {
      REXLOG_INFO("song clock test: mixer +12 wrapped from {} to {} (+20 {})", m12, a12, a20);
    }
    g_test_fill_calls.fetch_add(1);
    if (a12 == m12 && a20 == m20) {
      g_test_fill_still.fetch_add(1);
    } else {
      g_test_fill_moved.fetch_add(a12 - m12);
    }
    static std::atomic<int> logged{0};
    if (logged.fetch_add(1) < 6) {
      REXLOG_INFO("song clock test: fill mixer {:08X} +12 {} -> {}, +20 {} -> {}", mixer, m12, a12,
                  m20, a20);
    }
  }
#endif
  t_music.returned += load(count_ptr);
  ++t_music.fills;
  if (!entry_buf) ++t_music.skip_fills;
#if defined(TBRB_PC_TEST)
  // $TBRB_TEST_MUSIC_DUMP: append what each fill wrote (16-bit stereo, big-endian) to that file.
  static FILE* dump = [] {
    const char* path = std::getenv("TBRB_TEST_MUSIC_DUMP");
    return path ? std::fopen(path, "wb") : nullptr;
  }();
  if (dump && out_buf) {
    const uint32_t frames = load(count_ptr);
    if (frames && frames <= 4096) std::fwrite(base + out_buf, 4, frames, dump);
  }
#endif
}

extern "C" REX_FUNC(__imp__sub_824D7B10);
#if defined(TBRB_PC_TEST)
std::atomic<uint64_t> g_test_refills{0}, g_test_renders{0};
void TbrbTestAudioCounts(uint64_t* refills, uint64_t* renders) {
  *refills = g_test_refills.load();
  *renders = g_test_renders.load();
}
#endif
namespace {
std::mutex g_refill_mutex;
std::atomic<uint32_t> g_refill_object{0};  // the music player the refill thread polls (it never ends)

void RunRefillPoll(PPCContext& ctx, uint8_t* base, const char* who) {
  const uint64_t start = MonoNs();
  if (t_music.last_poll) {
    const uint64_t gap = start - t_music.last_poll;
    t_music.max_gap = std::max(t_music.max_gap, gap);
    if (gap > 21'000'000ull) ++t_music.late_polls;
  }
  t_in_poll = true;
  if (REXCVAR_GET(tbrb_music_refill_after_mix)) {
    std::lock_guard<std::mutex> lock(g_refill_mutex);
    __imp__sub_824D7B10(ctx, base);
  } else {
    __imp__sub_824D7B10(ctx, base);
  }
  t_in_poll = false;
  const uint64_t end = MonoNs();
  ++t_music.polls;
  t_music.poll_ns += end - start;
  if (end - start > t_music.max_poll) t_music.max_poll = end - start;
  t_music.last_poll = end;
  MusicReport(end, who);
}
}  // namespace

REX_HOOK_RAW(sub_824D7B10) {
#if defined(TBRB_PC_TEST)
  g_test_refills.fetch_add(1, std::memory_order_relaxed);
#endif
  RaiseThisThread("music refill");
  g_refill_object.store(ctx.r3.u32, std::memory_order_relaxed);
  RunRefillPoll(ctx, base, "refill thread");
}

#if defined(TBRB_PC_TEST)
// PC test: pace the mixer to one 256-sample quantum every 5.333 ms (the SDL driver releases several
// at once), when TBRB_TEST_AUDIO_PACE is set.
void TestPaceRender() {
  static const bool enabled = std::getenv("TBRB_TEST_AUDIO_PACE") != nullptr;
  if (!enabled) return;
  thread_local uint64_t epoch = 0, frames = 0, last = 0;
  thread_local unsigned prefill = 0;
  uint64_t now = MonoNs();
  if (prefill < 8) {
    ++prefill;
    epoch = last = now;
    return;
  }
  uint64_t due = epoch + (++frames * 256ull * 1000000000ull) / 48000ull;
  if (due < last + 3000000ull) due = last + 3000000ull;
  if (now > due + 80'000'000ull) {
    epoch = now;
    frames = 0;
    due = now;
  }
  if (due > now) std::this_thread::sleep_for(std::chrono::nanoseconds(due - now));
  last = MonoNs();
}
#endif

extern "C" REX_FUNC(__imp__sub_82648278);
REX_HOOK_RAW(sub_82648278) {
#if defined(TBRB_PC_TEST)
  g_test_renders.fetch_add(1, std::memory_order_relaxed);
  TestPaceRender();
#endif
  RaiseThisThread("audio render");
  __imp__sub_82648278(ctx, base);
  // The refill poll, right after the quantum (see the top of this file). The registers are put back
  // afterwards: to the game this call never happened, apart from the buffer it fills.
  const uint32_t music = g_refill_object.load(std::memory_order_relaxed);
  if (music && REXCVAR_GET(tbrb_music_refill_after_mix)) {
    const PPCContext saved = ctx;
    ctx.r3.u64 = music;
    RunRefillPoll(ctx, base, "after mix");
    ctx = saved;
  }
}

#if defined(TBRB_PC_TEST)
// PC test: where the song's clock comes from (sub_82254E40 sets the game's song seconds from the
// audio object's time, vtable+148 of [[this+72]], unless this+86 says to use the timer).
extern "C" REX_FUNC(__imp__sub_82254E40);
REX_HOOK_RAW(sub_82254E40) {
  auto load = [base](uint32_t a) {
    return a ? (uint32_t(base[a]) << 24 | uint32_t(base[a + 1]) << 16 | uint32_t(base[a + 2]) << 8 |
                uint32_t(base[a + 3]))
             : 0u;
  };
  auto loadf = [&](uint32_t a) {
    const uint32_t v = load(a);
    float f;
    memcpy(&f, &v, 4);
    return f;
  };
  const uint32_t self = ctx.r3.u32;
  static uint64_t last = 0;
  static double last_pos = -1.0;
  const uint64_t now = MonoNs();
  if (now - last > 5'000'000'000ull && self) {
    const uint32_t p = load(self + 72), q = p ? load(p) : 0, vt = q ? load(q) : 0;
    const uint32_t a = q ? load(q + 492) : 0, b = a ? load(a + 24) : 0, c = b ? load(b + 56) : 0;
    double pos = -1.0;
    uint32_t track = 0;
    if (c && load(c + 32) != load(c + 36) && load(c + 44)) {
      track = load(load(c + 32));
      const uint32_t r7 = load(track + 0x8008), r6 = load(track + 0x801C), r8 = load(track + 0x8028);
      if (r7) {
        int64_t r3 = int64_t(r6 / r7) * r7 * 16384 + r8;
        while (r3 >= int64_t(r6) * 16384) r3 -= int64_t(r7) * 16384;
        pos = double(r3) / 2.0 / double(load(c + 44));
      }
    }
    const double seconds = last ? double(now - last) / 1e9 : 0.0;
    // Watch track 4 (one of the two with byte +4 set: they hand a block over only when the
    // mixer is exactly half the ring ahead).
    g_test_track.store((c && (load(c + 36) - load(c + 32)) / 4 > 4) ? load(load(c + 32) + 16)
                                                                     : track);
    g_test_decoder.store(c ? load(c + 28) : 0);
    g_test_stream.store(c);
    const uint64_t calls = g_test_fill_calls.exchange(0), still = g_test_fill_still.exchange(0),
                   moved = g_test_fill_moved.exchange(0);
    REXLOG_INFO("song clock test: fills {} ({} left the mixer as it was), mixer +12 moved {} in "
                "them ({:.1f} per moving fill)",
                calls, still, moved, calls > still ? double(moved) / double(calls - still) : 0.0);
    REXLOG_INFO("song clock test: timer flag {} time function {:08X}; stream {:08X} state {} "
                "speed +176 {:.3f} +208 {:.3f}; track {:08X} at {:.2f} s ({:.3f} of real time)",
                base[self + 86], vt ? load(vt + 148) : 0, c, c ? load(c + 12) : 0,
                c ? loadf(c + 176) : 0.0f, c ? loadf(c + 208) : 0.0f, track, pos,
                (pos >= 0 && last_pos >= 0 && seconds > 0) ? (pos - last_pos) / seconds : 0.0);
    last = now;
    last_pos = pos;
  }
  __imp__sub_82254E40(ctx, base);
}
#endif

#if defined(TBRB_PC_TEST)
// PC test: the song stream's work per poll on the main thread. The decoder's poll (sub_829A6D90),
// the stream taking decoded samples (sub_829A3828: offered r5, taken r3), and the tracks handing
// blocks to the mixer (sub_824AF940).
namespace {
std::atomic<uint64_t> g_tk_polls{0}, g_tk_need{0}, g_tk_ready{0}, g_tk_submitted{0},
    g_tk_ahead_sum{0}, g_tk_caught_up{0};
std::atomic<int> g_tk_logged{0};
std::atomic<uint64_t> g_dt_steps{0}, g_dt_idle{0}, g_dt_worked{0}, g_dt_samples{0}, g_dt_fed{0},
    g_dt_kicks{0}, g_dt_full{0};
std::atomic<uint64_t> g_st_stream_polls{0}, g_st_list_polls{0};
std::atomic<uint32_t> g_st_stream_obj{0};
std::atomic<uint64_t> g_st_dec_polls{0}, g_st_dec_ns{0}, g_st_offer_calls{0}, g_st_offered{0},
    g_st_taken{0}, g_st_submits{0}, g_st_submit_ok{0}, g_st_last{0};
void StreamTestReport() {
  const uint64_t now = MonoNs();
  uint64_t last = g_st_last.load();
  if (!last) {
    g_st_last.store(now);
    return;
  }
  if (now - last < 5'000'000'000ull) return;
  if (!g_st_last.compare_exchange_strong(last, now)) return;
  const double s = double(now - last) / 1e9;
  const uint64_t polls = g_st_dec_polls.exchange(0);
  REXLOG_INFO("stream test: decoder thread kicks {:.1f}/s, steps {:.1f}/s ({:.1f} with nothing "
              "handed over, {:.1f} produced, {:.1f} stopped at a full buffer), compressed fed "
              "{:.1f} KB/s",
              double(g_dt_kicks.exchange(0)) / s, double(g_dt_steps.exchange(0)) / s,
              double(g_dt_idle.exchange(0)) / s, double(g_dt_worked.exchange(0)) / s,
              double(g_dt_full.exchange(0)) / s, double(g_dt_fed.exchange(0)) / 1024.0 / s);
  {
    const uint64_t polls_t = g_tk_polls.exchange(0);
    REXLOG_INFO("track test: song track 4 polled {:.1f}/s, play block half the ring from the write "
                "block {:.1f}/s, 16 KB ready {:.1f}/s, blocks handed to the mixer {:.1f}/s, write ahead "
                "of play {:.2f} blocks on average",
                double(polls_t) / s, double(g_tk_need.exchange(0)) / s,
                double(g_tk_ready.exchange(0)) / s, double(g_tk_submitted.exchange(0)) / s,
                polls_t ? double(g_tk_ahead_sum.exchange(0)) / double(polls_t) : 0.0);
  }
  REXLOG_INFO("stream test: audio list polls {:.1f}/s, stream polls {:.1f}/s (last {:08X})",
              double(g_st_list_polls.exchange(0)) / s, double(g_st_stream_polls.exchange(0)) / s,
              g_st_stream_obj.load());
  REXLOG_INFO("stream test: decoder polls {:.1f}/s ({:.2f} ms each), offers {:.1f}/s of {:.0f} "
              "samples/s, taken {:.0f}/s, submits {:.1f}/s ({:.1f}/s returned nonzero)",
              double(polls) / s, polls ? double(g_st_dec_ns.exchange(0)) / 1e6 / double(polls) : 0.0,
              double(g_st_offer_calls.exchange(0)) / s, double(g_st_offered.exchange(0)) / s,
              double(g_st_taken.exchange(0)) / s, double(g_st_submits.exchange(0)) / s,
              double(g_st_submit_ok.exchange(0)) / s);
}
}  // namespace
extern "C" REX_FUNC(__imp__sub_829A3C50);
REX_HOOK_RAW(sub_829A3C50) {
  g_st_stream_polls.fetch_add(1);
  g_st_stream_obj.store(ctx.r3.u32);
  __imp__sub_829A3C50(ctx, base);
}
int TestStreamPolls() {
  // $TBRB_DUMP_DIR/stream_polls: audio list polls per frame (test knob; no file: the default).
  static uint64_t next_read = 0;
  static int polls = 0;
  const uint64_t now = MonoNs();
  if (now >= next_read) {
    next_read = now + 1'000'000'000ull;
    polls = 0;
    if (const char* dir = std::getenv("TBRB_DUMP_DIR")) {
      if (FILE* f = std::fopen((std::string(dir) + "/stream_polls").c_str(), "r")) {
        unsigned v = 0;
        if (std::fscanf(f, "%u", &v) == 1 && v >= 1 && v <= 8) polls = int(v);
        std::fclose(f);
      }
    }
  }
  return polls;
}
extern "C" REX_FUNC(__imp__sub_829A5E60);
REX_HOOK_RAW(sub_829A5E60) {
  auto load = [base](uint32_t a) {
    return uint32_t(base[a]) << 24 | uint32_t(base[a + 1]) << 16 | uint32_t(base[a + 2]) << 8 |
           uint32_t(base[a + 3]);
  };
  const uint32_t d = ctx.r3.u32;
  if (!d || d != g_test_decoder.load()) {
    __imp__sub_829A5E60(ctx, base);
    return;
  }
  const bool handed = base[d + 268] != 0;
  const uint32_t fed = load(d + 64);
  g_dt_steps.fetch_add(1);
  if (!handed) g_dt_idle.fetch_add(1);
  if (int32_t(fed) > 0) g_dt_fed.fetch_add(fed);
  __imp__sub_829A5E60(ctx, base);
  const uint32_t buf = load(d + 272);
  const uint32_t fill = buf ? (load(buf + 4) - load(buf)) / 2 : 0;
  if (ctx.r3.u32 & 0xFF) {
    g_dt_worked.fetch_add(1);
  } else if (handed && fill >= 4096) {
    g_dt_full.fetch_add(1);
  }
  (void)fill;
}
void TestTrackBefore(uint8_t* base, uint32_t t, uint32_t* w0, uint32_t* staging0) {
  auto load = [base](uint32_t a) {
    return uint32_t(base[a]) << 24 | uint32_t(base[a + 1]) << 16 | uint32_t(base[a + 2]) << 8 |
           uint32_t(base[a + 3]);
  };
  *w0 = load(t + 0x8014);
  *staging0 = load(t + 0x800C);
}
void TestTrackAfter(uint8_t* base, uint32_t t, uint32_t w0, uint32_t staging0, bool caught_up) {
  auto load = [base](uint32_t a) {
    return uint32_t(base[a]) << 24 | uint32_t(base[a + 1]) << 16 | uint32_t(base[a + 2]) << 8 |
           uint32_t(base[a + 3]);
  };
  const uint32_t w1 = load(t + 0x8014), cursor = load(t + 0x8028), ring = load(t + 0x8008);
  const uint32_t p = cursor >> 14;
  g_tk_polls.fetch_add(1);
  {
    const int32_t diff = int32_t(p) - int32_t(w0);
    if (diff == 4 || diff == -4) g_tk_need.fetch_add(1);
  }
  if (staging0 >= 16384) g_tk_ready.fetch_add(1);
  if (w1 != w0) g_tk_submitted.fetch_add(1);
  if (caught_up) g_tk_caught_up.fetch_add(1);
  if (ring) g_tk_ahead_sum.fetch_add((w1 + ring - p) % ring);
  if (g_tk_logged.fetch_add(1) < 400 && (w1 != w0 || (g_tk_logged.load() % 8) == 0)) {
    REXLOG_INFO("track test: state {} write {} -> {} play {} (cursor {}) staging {} -> {}{}",
                load(t + 0x8010), w0, w1, p, cursor, staging0, load(t + 0x800C),
                caught_up ? " (catch-up)" : "");
  }
}
// $TBRB_DUMP_DIR/halfring_catchup: 0 puts the game's rule back for the half-ring tracks (test knob).
int TestCatchupMaxAhead() {
  static uint64_t next_read = 0;
  static int value = -1;
  const uint64_t now = MonoNs();
  if (now >= next_read) {
    next_read = now + 1'000'000'000ull;
    value = -1;
    if (const char* dir = std::getenv("TBRB_DUMP_DIR")) {
      if (FILE* f = std::fopen((std::string(dir) + "/halfring_catchup").c_str(), "r")) {
        int v = -1;
        if (std::fscanf(f, "%d", &v) == 1) value = v;
        std::fclose(f);
      }
    }
  }
  return value;
}
extern "C" REX_FUNC(__imp__sub_829A4C60);
REX_HOOK_RAW(sub_829A4C60) {
  g_dt_kicks.fetch_add(1);
  __imp__sub_829A4C60(ctx, base);
}
extern "C" REX_FUNC(__imp__sub_829A6D90);
REX_HOOK_RAW(sub_829A6D90) {
  if (ctx.r3.u32 != g_test_decoder.load()) {
    __imp__sub_829A6D90(ctx, base);
    StreamTestReport();
    return;
  }
  const uint64_t t0 = MonoNs();
  __imp__sub_829A6D90(ctx, base);
  g_st_dec_polls.fetch_add(1);
  g_st_dec_ns.fetch_add(MonoNs() - t0);
  StreamTestReport();
}
extern "C" REX_FUNC(__imp__sub_829A3828);
REX_HOOK_RAW(sub_829A3828) {
  if (ctx.r3.u32 != g_test_stream.load()) {
    __imp__sub_829A3828(ctx, base);
    return;
  }
  g_st_offer_calls.fetch_add(1);
  g_st_offered.fetch_add(ctx.r5.u32);
  __imp__sub_829A3828(ctx, base);
  g_st_taken.fetch_add(ctx.r3.u32);
}
extern "C" REX_FUNC(__imp__sub_824AF940);
REX_HOOK_RAW(sub_824AF940) {
  g_st_submits.fetch_add(1);
  __imp__sub_824AF940(ctx, base);
  if (ctx.r3.u32 & 0xFF) g_st_submit_ok.fetch_add(1);
}
#endif

// Song speed: the song's tracks that hand blocks to the mixer half a ring ahead.
//
// The song (sub_829A6D90 on the main thread, fed by the decoder thread) hands decoded samples to
// all its tracks at once (sub_829A3828), at most as many as the fullest track's buffer has room for.
// Each track then hands 16 KB blocks to the song's mixer ring (8 blocks) in sub_829A96A0. Most
// tracks hand a block over whenever the mixer has left the block the track would write; two tracks
// of every song (byte +4 of the track set; tracks 4 and 5 of "Boys") only hand one over when the
// mixer is exactly half the ring ahead of it. Once those two fall behind they wait a whole lap of the
// ring, their buffers stay full, and that holds back the samples for every other track: the mixer
// keeps going at real time and plays blocks nobody refilled, and the song's clock (the notes, the
// venue) follows what was really handed over.
//
// Measured on the PC build in "Boys" (song clock against the game's real-time clock, 15 s windows;
// the mixed music written by every fill checked for 46 ms pieces that repeat earlier audio exactly):
//   the game's rule:                        song speed 0.47-0.52, 47.9% of the music repeated
//   those two write when 2-7 blocks ahead:  0.91-1.01, 7.9% repeated
//   those two write like the other tracks:  1.005-1.008 in five windows in a row, 0.0% repeated
// More stream polls per frame (1, 2 or 3) did not change the game's rule (0.47-0.50).
//
// So here those two tracks write like the other tracks of the song: byte +4 is cleared for the
// call. The game's rule comes back with tbrb_song_stream_catchup = false. What it was meant for is
// not known; with it gone the ring keeps less audio behind the mixer for those two tracks.
REXCVAR_DEFINE_BOOL(tbrb_song_stream_catchup, true, "TBRB/Advanced",
                    "Let every track of a song refill the mixer as soon as it can (the song, the "
                    "notes and the venue keep their real speed; off: the game's own rule)");

extern "C" REX_FUNC(__imp__sub_829A96A0);
REX_HOOK_RAW(sub_829A96A0) {
  const uint32_t t = ctx.r3.u32;
  bool enabled = REXCVAR_GET(tbrb_song_stream_catchup);
#if defined(TBRB_PC_TEST)
  if (const int knob = TestCatchupMaxAhead(); knob >= 0) enabled = enabled && knob > 0;
  const bool watch = t && t == g_test_track.load();
  uint32_t w0 = 0, staging0 = 0;
  if (watch) TestTrackBefore(base, t, &w0, &staging0);
#endif
  const uint8_t mode = t ? base[t + 4] : 0;
  const bool like_others = enabled && mode != 0;
  if (like_others) {
    base[t + 4] = 0;
    __imp__sub_829A96A0(ctx, base);
    base[t + 4] = mode;
  } else {
    __imp__sub_829A96A0(ctx, base);
  }
#if defined(TBRB_PC_TEST)
  if (watch) TestTrackAfter(base, t, w0, staging0, like_others);
#endif
}

// Song speed at low frame rates. Once per frame the main thread polls the game's audio objects
// (sub_824AEB48), and each poll hands the song's tracks at most 2048 samples (the cap in
// sub_829A3828, a 4 KB buffer on the stack), while the decoder thread, woken once per frame, keeps
// 4096 decoded samples ready. The Xbox polled 60 times a second: 123 000 samples a second for a song
// that needs 44 100. Below 21.5 frames a second one poll per frame is not enough and the song slows
// down (measured on the PC build: at about 5 frames a second the song clock ran at about 0.25).
// Here the list is polled at 60 a second on average when the game runs slower, at most twice in one
// frame (the decoder only has 4096 samples ready per frame): the song keeps its speed down to about
// 11 frames a second. The objects in the list are the song streams and the game's sound players,
// whose polls check how far their sounds have got.
REXCVAR_DEFINE_BOOL(tbrb_audio_poll_60hz, true, "TBRB/Advanced",
                    "Poll the game's audio 60 times a second when the game runs slower (up to two "
                    "polls a frame), so songs keep their speed at low frame rates");

namespace {
uint64_t g_audio_poll_last = 0;
double g_audio_poll_owed = 0.0;
}  // namespace

extern "C" REX_FUNC(__imp__sub_824AEB48);
REX_HOOK_RAW(sub_824AEB48) {
  const uint64_t now = MonoNs();
  uint32_t polls = 1;
  if (REXCVAR_GET(tbrb_audio_poll_60hz) && g_audio_poll_last) {
    const double elapsed = double(now - g_audio_poll_last) / 1e9;
    if (elapsed < 0.5) {  // a load or a pause is not made up
      g_audio_poll_owed += elapsed * 60.0;
      polls = g_audio_poll_owed >= 2.0 ? 2u : 1u;
      g_audio_poll_owed = std::min(std::max(g_audio_poll_owed - double(polls), 0.0), 1.0);
    } else {
      g_audio_poll_owed = 0.0;
    }
  }
  g_audio_poll_last = now;
#if defined(TBRB_PC_TEST)
  if (const int knob = TestStreamPolls(); knob > 0) polls = uint32_t(knob);
  g_st_list_polls.fetch_add(polls);
#endif
  if (polls == 1) {
    __imp__sub_824AEB48(ctx, base);
    return;
  }
  const PPCContext saved = ctx;
  for (uint32_t i = 0; i < polls; ++i) {
    if (i) ctx = saved;
    __imp__sub_824AEB48(ctx, base);
  }
}

// Song clock in the log (all builds): the game sets its song time once a frame (sub_82254E40 calls
// sub_823B2660 with it in seconds from 0x82254F28). Every 10 s of a song: how far the song moved
// against real time, so a log from the console shows whether songs run at their speed.
namespace {
double g_song_clock_first = -1.0, g_song_clock_last = -1.0;
uint64_t g_song_clock_since = 0;
// The last 10 s window's speed, for the debug menu (TbrbSongSpeed).
std::atomic<double> g_song_speed{-1.0};
std::atomic<uint64_t> g_song_speed_at{0};
// The song's time now, in ms (tbrb_song_chart.cpp): the last frame's song time and the real time
// since, at most 100 ms more (a paused song stops moving); -1 when no song set one in the last 0.5 s.
std::atomic<double> g_song_now_s{-1.0};
std::atomic<uint64_t> g_song_now_at{0};
std::atomic<uint32_t> g_song_rewinds{0};
}  // namespace

// How many times the song's time has gone back: a restart from the pause menu (the song's screen
// stays open through it, so nothing else says so), a practice section again, or a new song.
uint32_t TbrbSongRewinds() { return g_song_rewinds.load(std::memory_order_acquire); }

double TbrbSongNowMs() {
  const uint64_t at = g_song_now_at.load(std::memory_order_acquire);
  const double song = g_song_now_s.load(std::memory_order_relaxed);
  const uint64_t now = MonoNs();
#if defined(TBRB_PC_TEST)
  static const uint64_t stale = std::getenv("TBRB_TEST_CHART_WIDE") ? 5'000'000'000ull : 500'000'000ull;
#else
  constexpr uint64_t stale = 500'000'000ull;
#endif
  if (!at || song < 0.0 || now - at > stale) return -1.0;
  return song * 1000.0 + std::min(double(now - at) / 1e6, 100.0);
}

// Song time against real time over the last 10 s of a song (1.000: its real speed); -1 when no
// song has reported in the last 15 s.
double TbrbSongSpeed() {
  const uint64_t at = g_song_speed_at.load(std::memory_order_relaxed);
  if (!at || MonoNs() - at > 15'000'000'000ull) return -1.0;
  return g_song_speed.load(std::memory_order_relaxed);
}
extern "C" REX_FUNC(__imp__sub_823B2660);
REX_HOOK_RAW(sub_823B2660) {
  if (uint32_t(ctx.lr) == 0x82254F2Cu) {
    const double song = ctx.f1.f64;
    const uint64_t now = MonoNs();
    if (song < g_song_clock_last - 0.25) g_song_rewinds.fetch_add(1, std::memory_order_release);
    g_song_now_s.store(song, std::memory_order_relaxed);
    g_song_now_at.store(now, std::memory_order_release);
    if (g_song_clock_since == 0 || song < g_song_clock_last || song - g_song_clock_last > 5.0) {
      g_song_clock_first = song;  // a new song, a seek or a restart
      g_song_clock_since = now;
    } else if (now - g_song_clock_since >= 10'000'000'000ull) {
      const double real = double(now - g_song_clock_since) / 1e9, moved = song - g_song_clock_first;
      if (moved > 0.0) {
        REXLOG_INFO("song clock: {:.2f} s of song in {:.2f} s ({:.3f} of real time), now at {:.1f} s",
                    moved, real, moved / real, song);
        g_song_speed.store(moved / real, std::memory_order_relaxed);
        g_song_speed_at.store(now, std::memory_order_relaxed);
      }
      g_song_clock_first = song;
      g_song_clock_since = now;
    }
    g_song_clock_last = song;
  }
  __imp__sub_823B2660(ctx, base);
}
