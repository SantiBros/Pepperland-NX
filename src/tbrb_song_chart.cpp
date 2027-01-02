// The chart of the song being played, for the auto strum (tbrb_strum.h): when a song's screen opens
// the game's script tells the port the song and each local player's part and difficulty
// ({printf tbrb chart_song SONG}, {printf tbrb chart_player PAD PART DIFFICULTY}, tbrb_menu_patch's
// SongScreens); the port reads the song's .mid (songs/SONG/SONG.mid, from the game's archive or a
// downloadable package) and keeps each guitar or bass player's notes. A fret press is then matched to
// the note it is for (a note near now with one of its frets, or the next one coming), by the song's
// time (the game's own, set once a frame, tbrb_audio_threads.cpp), and its strum is timed to the
// note. The log says every 10 s how the strums went and, for the misses that follow a strum, how
// far from its note it was and with which frets.
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstdint>
#include <pthread.h>
#include <condition_variable>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include <rex/cvar.h>
#include <rex/filesystem.h>
#include <rex/filesystem/devices/stfs_container_device.h>
#include <rex/filesystem/file.h>
#include <rex/filesystem/vfs.h>
#include <rex/logging.h>
#include <rex/runtime.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xam/content_manager.h>

#include "hx_data.h"
#include "tbrb_chart.h"
#include "tbrb_strum.h"

REXCVAR_DEFINE_BOOL(tbrb_chart_strum, true, "TBRB/Gameplay",
                    "Strum by the chart|With auto strum, each fret press is matched to its note in "
                    "the song's chart and strums on the note's time (a chord as soon as all its "
                    "frets are down); a press for no note does not strum. Off: every press waits "
                    "the chord window and strums");
REXCVAR_DEFINE_UINT32(tbrb_chord_limit_ms, 90, "TBRB/Gameplay",
                      "Chord limit (ms)|With the chart: the longest a chord waits for its other "
                      "frets after the first one, before it strums with the frets that are down")
    .range(30, 200);

double TbrbSongNowMs();  // tbrb_audio_threads.cpp
uint32_t TbrbSongRewinds();  // tbrb_audio_threads.cpp
bool TbrbDlcFindSong(const std::string& song, std::filesystem::path* package, std::string* base);

namespace {

constexpr int kPads = 4;
// The game's own window, the beatmatcher's slop, is 100 ms either side of a note.
// A press is for a note up to kLateMs after it or kNearMs before it, or for the next note up to
// kAheadMs ahead (a fret put down early); its strum comes no sooner than kLeadMs before the note.
int kNearMs = 130;
int kLateMs = 160;
int kAheadMs = 400;
constexpr int kLeadMs = 25;

uint64_t Mono() {
  return uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(
                      std::chrono::steady_clock::now().time_since_epoch())
                      .count());
}

struct PadChart {
  std::vector<tbrb::chart::Gem> gems;
  std::string what;    // "guitar expert", for the log
  int last = -1;       // the last note strummed
  uint32_t rewinds = 0;  // TbrbSongRewinds() when `last` was good
  // The last strum, for the game's hit or miss that follows it (the log).
  uint64_t strum_ns = 0;
  double strum_song_ms = 0.0;
  int strum_index = -1;
  uint32_t strum_frets = 0;     // the frets it showed
  // Counts for the log.
  uint32_t singles = 0, chords_full = 0, chords_late = 0, unmatched = 0, hits = 0, misses = 0;
  uint32_t no_note = 0;         // presses for no note (not strummed)
  // Strums by the chart against their note's time (strum - note, ms), for the log: hits and misses.
  double hit_dt_sum = 0.0, hit_dt_min = 1e9, hit_dt_max = -1e9;
  uint32_t miss_details = 0;    // misses after a strum logged in detail this song
};

std::mutex g_mutex;
rex::Runtime* g_runtime = nullptr;
std::string g_song;
std::vector<uint8_t> g_midi;  // the song's .mid
std::array<PadChart, kPads> g_pads;
uint64_t g_last_log = 0;
// 1.2.0: the chart is read on its own thread, so the game's never waits for it (1.1.0 read it as
// the song's screen opened, on the game's thread: a downloadable song's package search stood the
// song still for seconds on a console with many packages). The players the song announces before
// the chart is in are kept, and get their notes when it arrives; until then their presses wait the
// chord window, as without a chart. Each song (and its end) has a new generation: a chart that
// arrives for an earlier song is dropped.
struct PendingPlayer {
  bool set = false;
  std::string part, difficulty;
};
std::array<PendingPlayer, kPads> g_pending;  // under g_mutex
uint64_t g_generation = 0;                    // under g_mutex

struct Loader {
  std::mutex mutex;
  std::condition_variable wake;
  pthread_t thread;
  bool started = false, start_failed = false, stop = false;
  bool work = false;
  std::string song;
  uint64_t generation = 0;
  uint64_t asked_ns = 0;
};
Loader g_loader;

bool ReadAll(rex::filesystem::Entry* entry, uint64_t offset, uint64_t size, std::vector<uint8_t>* out) {
  if (!entry) return false;
  rex::filesystem::File* file = nullptr;
  if (XFAILED(entry->Open(rex::filesystem::FileAccess::kGenericRead |
                              rex::filesystem::FileAccess::kFileReadData,
                          &file)) ||
      !file) {
    return false;
  }
  out->resize(size_t(size));
  size_t done = 0;
  bool ok = true;
  while (done < out->size()) {
    size_t got = 0;
    if (XFAILED(file->ReadSync(std::span<uint8_t>(out->data() + done, out->size() - done),
                               size_t(offset + done), &got)) ||
        got == 0) {
      ok = false;
      break;
    }
    done += got;
  }
  file->Destroy();
  return ok;
}

// From the game's archive: songs/SONG/SONG.mid.
bool ReadFromArchive(const std::string& song, std::vector<uint8_t>* out, std::string* where) {
  auto* vfs = g_runtime ? g_runtime->file_system() : nullptr;
  if (!vfs) return false;
  static hx::ArkHeader header;
  static bool header_read = false;
  if (!header_read) {
    std::vector<uint8_t> bytes;
    rex::filesystem::Entry* e = vfs->ResolvePath("game:\\gen\\main_xbox.hdr");
    std::string error;
    if (!e || !ReadAll(e, 0, e->size(), &bytes) || !header.Parse(bytes, &error)) return false;
    header_read = true;
  }
  const hx::ArkEntry* entry = header.Find("songs/" + song + "/" + song + ".mid");
  if (!entry || entry->unpacked) return false;
  uint64_t offset = entry->offset;
  for (size_t k = 0; k < header.sizes.size() && k < header.paths.size(); ++k) {
    if (offset < header.sizes[k]) {
      std::string path = "game:\\" + header.paths[k];
      for (char& c : path) {
        if (c == '/') c = '\\';
      }
      *where = header.paths[k];
      return ReadAll(vfs->ResolvePath(path), offset, entry->size, out);
    }
    offset -= header.sizes[k];
  }
  return false;
}

// From a downloadable package (tbrb_dlc.cpp registered them): its songs/SONG/SONG.mid, or any
// SONG.mid in it.
rex::filesystem::Entry* FindNamed(rex::filesystem::Entry* entry, const std::string& name, int depth) {
  if (!entry || depth > 6) return nullptr;
  for (const auto& child : entry->children()) {
    std::string n = child->name();
    std::transform(n.begin(), n.end(), n.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    if (n == name) return child.get();
    if (rex::filesystem::Entry* found = FindNamed(child.get(), name, depth + 1)) return found;
  }
  return nullptr;
}

bool ReadFromPackage(const std::filesystem::path& path, const std::string& song,
                     const std::string& base, std::vector<uint8_t>* out) {
  rex::filesystem::StfsContainerDevice device("\\Device\\TbrbChart", path);
  if (!device.Initialize()) return false;
  rex::filesystem::Entry* entry = nullptr;
  if (!base.empty()) {
    std::string win = base + ".mid";
    std::replace(win.begin(), win.end(), '/', '\\');
    entry = device.ResolvePath(win);
  }
  if (!entry) entry = device.ResolvePath("songs\\" + song + "\\" + song + ".mid");
  if (!entry) entry = FindNamed(device.ResolvePath(""), song + ".mid", 0);
  return entry && ReadAll(entry, 0, entry->size(), out);
}

// From a downloadable package: the one that holds the song (tbrb_dlc.cpp checked them all at the
// start and kept which one), else - a package whose songs.dta the port could not read - each in
// turn. Runs on the chart's own thread, never the game's.
bool ReadFromPackages(const std::string& song, std::vector<uint8_t>* out, std::string* where) {
  std::filesystem::path package;
  std::string base;
  if (TbrbDlcFindSong(song, &package, &base)) {
    if (ReadFromPackage(package, song, base, out)) {
      *where = package.filename().string();
      return true;
    }
    return false;
  }
  auto* kernel = g_runtime ? g_runtime->kernel_state() : nullptr;
  auto* content = kernel ? kernel->content_manager() : nullptr;
  if (!content) return false;
  for (const auto& p : content->external_packages()) {
    if (ReadFromPackage(p.path, song, "", out)) {
      *where = p.path.filename().string();
      return true;
    }
  }
  return false;
}

void LogLocked(bool always) {
  const uint64_t now = Mono();
  if (!always && now - g_last_log < 10'000'000'000ull) return;
  g_last_log = now;
  for (int pad = 0; pad < kPads; ++pad) {
    PadChart& p = g_pads[pad];
    if (p.gems.empty()) continue;
    const uint32_t strums = p.singles + p.chords_full + p.chords_late + p.unmatched;
    if (!strums && !p.no_note && !always) continue;
    REXLOG_INFO("chart strum: pad {} ({}): {} single notes, {} chords with all their frets, {} "
                "chords at the limit, {} strums with no chart, {} presses for no note (no strum); "
                "game {} hits, {} misses; hits {:+.0f} ms from their note on average ({:+.0f} to "
                "{:+.0f})",
                pad, p.what, p.singles, p.chords_full, p.chords_late, p.unmatched, p.no_note, p.hits,
                p.misses, p.hits ? p.hit_dt_sum / p.hits : 0.0, p.hits ? p.hit_dt_min : 0.0,
                p.hits ? p.hit_dt_max : 0.0);
    p.singles = p.chords_full = p.chords_late = p.unmatched = p.hits = p.misses = p.no_note = 0;
    p.hit_dt_sum = 0.0;
    p.hit_dt_min = 1e9;
    p.hit_dt_max = -1e9;
  }
}

}  // namespace

void TbrbChartInstall(rex::Runtime* runtime) {
  g_runtime = runtime;
#if defined(TBRB_PC_TEST)
  // PC test: the PC draws a song at about a frame a second, so a press is matched to a note up to
  // 10 s away (the matching, not its timing, is what this tests).
  if (std::getenv("TBRB_TEST_CHART_WIDE")) kNearMs = kLateMs = kAheadMs = 10000;
#endif
}

namespace {

void ParsePlayerLocked(int pad) {
  PadChart& p = g_pads[pad];
  const PendingPlayer& who = g_pending[pad];
  p = PadChart{};
  bool read = who.part == "guitar" || who.part == "bass";
#if defined(TBRB_PC_TEST)
  read = read || (who.part == "drum" && std::getenv("TBRB_TEST_USB_BOT"));
#endif
  if (!who.set || g_midi.empty() || !read) return;
  const int diff = tbrb::chart::DifficultyIndex(who.difficulty);
  std::string error;
  if (!tbrb::chart::Parse(g_midi.data(), g_midi.size(), who.part, diff, &p.gems, &error)) {
    p.gems.clear();
    REXLOG_INFO("chart strum: pad {} {} {}: {}", pad, who.part, who.difficulty, error);
    return;
  }
  p.what = who.part + " " + who.difficulty;
  size_t chords = 0;
  for (const auto& g : p.gems) chords += __builtin_popcount(g.frets) > 1;
  REXLOG_INFO("chart strum: pad {} plays {} {}: {} notes, {} chords", pad, g_song, p.what,
              p.gems.size(), chords);
}

// The chart thread: reads the asked song's chart, from the game's archive or its package.
void* LoaderMain(void*) {
  std::unique_lock<std::mutex> lock(g_loader.mutex);
  for (;;) {
    g_loader.wake.wait(lock, [] { return g_loader.stop || g_loader.work; });
    if (g_loader.stop) break;
    g_loader.work = false;
    const std::string song = g_loader.song;
    const uint64_t generation = g_loader.generation;
    const uint64_t asked = g_loader.asked_ns;
    lock.unlock();
    std::vector<uint8_t> midi;
    std::string where;
    const bool found = ReadFromArchive(song, &midi, &where) || ReadFromPackages(song, &midi, &where);
    {
      std::lock_guard<std::mutex> chart_lock(g_mutex);
      if (generation == g_generation) {
        if (!found) {
          REXLOG_INFO("chart strum: no chart found for {}: presses wait the chord window", song);
        } else {
          g_midi = std::move(midi);
          REXLOG_INFO("chart strum: {} ({} bytes from {}, read in {:.1f} ms, off the game's "
                      "thread)",
                      song, g_midi.size(), where, double(Mono() - asked) / 1e6);
          for (int pad = 0; pad < kPads; ++pad) {
            if (g_pending[pad].set) ParsePlayerLocked(pad);
          }
        }
      }
    }
    lock.lock();
  }
  return nullptr;
}

void AskLoader(const std::string& song, uint64_t generation) {
  std::lock_guard<std::mutex> lock(g_loader.mutex);
  if (!g_loader.started && !g_loader.start_failed) {
    // Never detached (libnx has no pthread_detach): TbrbChartStop joins it.
    if (pthread_create(&g_loader.thread, nullptr, LoaderMain, nullptr) == 0) {
      g_loader.started = true;
    } else {
      g_loader.start_failed = true;
      REXLOG_WARN("chart strum: no thread for the charts: auto strum without the chart");
    }
  }
  if (!g_loader.started) return;
  g_loader.song = song;
  g_loader.generation = generation;
  g_loader.asked_ns = Mono();
  g_loader.work = true;
  g_loader.wake.notify_one();
}

}  // namespace

// The game closes (TbrbApp::OnShutdown): the chart thread ends.
void TbrbChartStop() {
  {
    std::lock_guard<std::mutex> lock(g_loader.mutex);
    if (!g_loader.started) return;
    g_loader.stop = true;
    g_loader.wake.notify_one();
  }
  pthread_join(g_loader.thread, nullptr);
  g_loader.started = false;
}

// {printf tbrb chart_song SONG}: a song's screen opened. Only asks for the chart: the game's thread
// goes on at once.
void TbrbChartSong(const std::string& song) {
  uint64_t generation = 0;
  {
    std::lock_guard<std::mutex> lock(g_mutex);
    for (PadChart& p : g_pads) p = PadChart{};
    for (PendingPlayer& w : g_pending) w = PendingPlayer{};
    g_song = song;
    g_midi.clear();
    generation = ++g_generation;
  }
  if (song.empty() || !REXCVAR_GET(tbrb_chart_strum)) return;
#if defined(TBRB_PC_TEST)
  // PC test: a downloadable song's chart read as the song's would be (TBRB_TEST_CHART_SONG=NAME).
  if (const char* other = std::getenv("TBRB_TEST_CHART_SONG")) {
    std::vector<uint8_t> midi;
    std::string from;
    const bool found = ReadFromPackages(other, &midi, &from);
    std::vector<tbrb::chart::Gem> gems;
    std::string error;
    const bool parsed = found && tbrb::chart::Parse(midi.data(), midi.size(), "guitar", 3, &gems, &error);
    REXLOG_INFO("chart strum test: package chart {}: found {} ({} bytes from {}), expert guitar {} "
                "notes {}", other, found, midi.size(), from, parsed, gems.size());
  }
#endif
  AskLoader(song, generation);
}

// {printf tbrb chart_player PAD PART DIFFICULTY}: a local player of that song. Its notes now if the
// chart is in, else when it arrives.
void TbrbChartPlayer(int pad, const std::string& part, const std::string& difficulty) {
  if (pad < 0 || pad >= kPads) return;
  std::lock_guard<std::mutex> lock(g_mutex);
  g_pending[pad] = PendingPlayer{true, part, difficulty};
  g_pads[pad] = PadChart{};
  if (!g_midi.empty()) ParsePlayerLocked(pad);
}

// {printf tbrb song 0}: the song's screen closed.
void TbrbChartSongEnd() {
  std::lock_guard<std::mutex> lock(g_mutex);
  LogLocked(true);
  for (PadChart& p : g_pads) p = PadChart{};
  for (PendingPlayer& w : g_pending) w = PendingPlayer{};
  g_midi.clear();
  ++g_generation;  // a chart still being read is for a song that has ended
}

// The note a new press of this pad is for (tbrb_strum.h's lookup), or none.
tbrb::strum::Target TbrbChartTarget(int pad, uint32_t frets) {
  tbrb::strum::Target t;
  if (pad < 0 || pad >= kPads) return t;
  const double song = TbrbSongNowMs();
  if (song < 0.0) {
#if defined(TBRB_PC_TEST)
    REXLOG_INFO("chart strum test: pad {} press with no song time", pad);
#endif
    return t;
  }
  std::lock_guard<std::mutex> lock(g_mutex);
  PadChart& p = g_pads[pad];
  if (p.gems.empty()) return t;
  t.chart = true;
  // The song went back (RESTART): its notes are to be played again. Up to 1.2.0 they stayed
  // "already strummed" up to where the song had been, and no press strummed until it got there.
  if (const uint32_t rewinds = TbrbSongRewinds(); rewinds != p.rewinds) {
    p.rewinds = rewinds;
    if (p.last >= 0) {
      REXLOG_INFO("chart strum: pad {}: the song went back to {:.1f} s, its notes count again", pad,
                  song / 1000.0);
    }
    p.last = -1;
    p.strum_index = -1;
  }
  // The song's time is the chart's: the game scrolls and judges the notes by it. (1.1.0's first
  // final build learned an offset from the hits; on a console it was the player's own timing, -13
  // to +40 ms, and with strums timed to the notes it would only chase itself.)
  const double at = song;
  // The notes not strummed yet from kLateMs ago: of those near now (kNearMs), the nearest that has
  // one of the press's frets; else the next note coming, up to kAheadMs ahead, if it has one.
  auto it = std::lower_bound(p.gems.begin(), p.gems.end(), at - kLateMs,
                             [](const tbrb::chart::Gem& g, double ms) { return g.ms < ms; });
  int first = int(it - p.gems.begin());
  if (first <= p.last) first = p.last + 1;
  int best = -1;
  double best_d = 1e9;
  for (int i = first; i < int(p.gems.size()); ++i) {
    const double d = p.gems[i].ms - at;
    if (d > kAheadMs) break;
    const bool match = (p.gems[i].frets & frets) != 0;
    if (d <= kNearMs) {
      if (match && std::abs(d) < best_d) {
        best = i;
        best_d = std::abs(d);
      }
      continue;
    }
    if (best < 0 && match) best = i;  // only the next note past the near ones
    break;
  }
  if (best < 0) {
#if defined(TBRB_PC_TEST)
    REXLOG_INFO("chart strum test: pad {} press (frets {:x}) at song {:.0f} ms: no note for it (next {} ms)",
                pad, frets, song, first < int(p.gems.size()) ? p.gems[first].ms : -1);
#endif
    return t;
  }
  t.valid = true;
  t.frets = p.gems[best].frets;
  t.index = best;
  const double wait_ms = p.gems[best].ms - kLeadMs - at;
  t.delay_ns = wait_ms > 0.0 ? uint64_t(wait_ms * 1e6) : 0;
#if defined(TBRB_PC_TEST)
  REXLOG_INFO("chart strum test: pad {} press (frets {:x}) at song {:.0f} ms: note {} at {} ms, "
              "frets {:x}, strum in {:.0f} ms",
              pad, frets, song, best, p.gems[best].ms, t.frets, double(t.delay_ns) / 1e6);
#endif
  return t;
}

// A press of this pad was for no note and did not strum (tbrb_input.cpp).
#if defined(TBRB_PC_TEST)
// PC test (TBRB_TEST_USB_BOT): what a player who reads the chart holds at the song's time now: each
// note's frets from halfway since the last one (at most 150 ms ahead), strummed on its time.
bool TbrbChartTestPlayer(int pad, uint32_t* frets, bool* strum) {
  *frets = 0;
  *strum = false;
  const double t = TbrbSongNowMs();
  if (pad < 0 || pad >= kPads || t < 0.0) return false;
  std::lock_guard<std::mutex> lock(g_mutex);
  const auto& gems = g_pads[pad].gems;
  for (size_t i = 0; i < gems.size(); ++i) {
    const double prev = i ? gems[i - 1].ms : -1000.0;
    const double next = i + 1 < gems.size() ? gems[i + 1].ms : gems[i].ms + 1000.0;
    const double from = std::max((prev + gems[i].ms) / 2, gems[i].ms - 150.0);
    const double to = std::max((gems[i].ms + next) / 2, next - 150.0);
    if (t < from || t >= to) continue;
    if (t < std::max<double>(gems[i].ms + 60, gems[i].end_ms)) *frets = gems[i].frets;
    *strum = t >= gems[i].ms - 5 && t < std::min(gems[i].ms + 45.0, (gems[i].ms + next) / 2);
    return true;
  }
  return false;
}
#endif

void TbrbChartNoNote(int pad) {
  if (pad < 0 || pad >= kPads) return;
  std::lock_guard<std::mutex> lock(g_mutex);
  ++g_pads[pad].no_note;
  LogLocked(false);
}

// A strum of this pad started (tbrb_input.cpp).
void TbrbChartStrummed(int pad, const tbrb::strum::Out& out, uint8_t target_frets,
                       uint32_t strummed_frets) {
  if (pad < 0 || pad >= kPads) return;
  const double song = TbrbSongNowMs();
  std::lock_guard<std::mutex> lock(g_mutex);
  PadChart& p = g_pads[pad];
  if (p.gems.empty()) return;
  if (!out.by_chart || out.target_index < 0) {
    ++p.unmatched;
  } else {
    p.last = std::max(p.last, out.target_index);
    if (__builtin_popcount(target_frets) <= 1) {
      ++p.singles;
    } else if ((strummed_frets & target_frets) == target_frets) {
      ++p.chords_full;
    } else {
      ++p.chords_late;
    }
    p.strum_ns = Mono();
    p.strum_song_ms = song;
    p.strum_index = out.target_index;
    p.strum_frets = strummed_frets;
  }
  LogLocked(false);
}

// The game judged a note (the HD Rumble events): a hit right after a strum by the chart teaches the
// offset between the song's time and the chart's.
void TbrbChartJudged(bool miss, int pad) {
  std::lock_guard<std::mutex> lock(g_mutex);
#if defined(TBRB_PC_TEST)
  // Every judgement, whoever strummed (the test player strums without the smart strum).
  static uint32_t all_hits = 0, all_misses = 0;
  ++(miss ? all_misses : all_hits);
  if (std::getenv("TBRB_TEST_USB_BOT")) {
    REXLOG_INFO("robot player: the game judged a {} at {:.0f} ms ({} hits, {} misses so far)",
                miss ? "miss" : "hit", TbrbSongNowMs(), all_hits, all_misses);
  }
#endif
  const uint64_t now = Mono();
  int best = -1;
  for (int k = 0; k < kPads; ++k) {
    const PadChart& p = g_pads[k];
    if (p.gems.empty() || p.strum_index < 0 || now - p.strum_ns > 150'000'000ull) continue;
    if (pad >= 0 && pad != k) continue;
    if (best < 0 || p.strum_ns > g_pads[best].strum_ns) best = k;
  }
  if (best < 0) return;
  PadChart& p = g_pads[best];
  const bool known = p.strum_song_ms >= 0.0 && p.strum_index < int(p.gems.size());
  const double dt = known ? p.strum_song_ms - double(p.gems[p.strum_index].ms) : 0.0;
  if (miss) {
    ++p.misses;
    // What the strum was, for the next console test: its time against its note, and the frets.
    if (known && p.miss_details < 25) {
      ++p.miss_details;
      REXLOG_INFO("chart strum: pad {} miss after the strum for note {} ({} ms, frets {:x}): strummed "
                  "{:+.0f} ms from it with frets {:x}",
                  best, p.strum_index, p.gems[p.strum_index].ms, p.gems[p.strum_index].frets, dt,
                  p.strum_frets);
    }
    p.strum_index = -1;
    return;
  }
  ++p.hits;
  if (known) {
    p.hit_dt_sum += dt;
    p.hit_dt_min = std::min(p.hit_dt_min, dt);
    p.hit_dt_max = std::max(p.hit_dt_max, dt);
#if defined(TBRB_PC_TEST)
    REXLOG_INFO("chart strum test: hit of note {} at {} ms, strummed at song {:.0f} ms",
                p.strum_index, p.gems[p.strum_index].ms, p.strum_song_ms);
#endif
  }
  p.strum_index = -1;  // one sample per strum (a chord's frets are a hit each)
}
