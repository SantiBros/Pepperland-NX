// The chart of the song being played, for the auto strum (tbrb_strum.h): when a song's screen opens
// the game's script tells the port the song and each local player's part and difficulty
// ({printf tbrb chart_song SONG}, {printf tbrb chart_player PAD PART DIFFICULTY}, tbrb_menu_patch's
// SongScreens); the port reads the song's .mid (songs/SONG/SONG.mid, from the game's archive or a
// downloadable package) and keeps each guitar or bass player's notes. A fret press is then matched to
// the note it is for: the nearest one not strummed yet, by the song's time (the game's own, set once
// a frame, tbrb_audio_threads.cpp) and an offset learned from the game's own hits (the time the game
// judges against differs from the frame's song time by the console's audio and video delays).
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstdint>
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
                    "the song's chart: a single note strums at once, a chord as soon as all its "
                    "frets are down. Off: every press waits the chord window");
REXCVAR_DEFINE_UINT32(tbrb_chord_limit_ms, 90, "TBRB/Gameplay",
                      "Chord limit (ms)|With the chart: the longest a chord waits for its other "
                      "frets after the first one, before it strums with the frets that are down")
    .range(30, 200);

double TbrbSongNowMs();  // tbrb_audio_threads.cpp

namespace {

constexpr int kPads = 4;
// How far from the note a press is still taken as being for it, in ms of the song (the game's own
// window, the beatmatcher's slop, is 100 ms).
int kEarlyMs = 160;
int kLateMs = 130;

uint64_t Mono() {
  return uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(
                      std::chrono::steady_clock::now().time_since_epoch())
                      .count());
}

struct PadChart {
  std::vector<tbrb::chart::Gem> gems;
  std::string what;    // "guitar expert", for the log
  int last = -1;       // the last note strummed
  // The last strum, to learn the offset from the game's hit that follows it.
  uint64_t strum_ns = 0;
  double strum_song_ms = 0.0;
  int strum_index = -1;
  // Counts for the log.
  uint32_t singles = 0, chords_full = 0, chords_late = 0, unmatched = 0, hits = 0, misses = 0;
};

std::mutex g_mutex;
rex::Runtime* g_runtime = nullptr;
std::string g_song;
std::vector<uint8_t> g_midi;  // the song's .mid
std::array<PadChart, kPads> g_pads;
// The learned offset: the chart's time of a note minus the song's time of the press that hit it.
std::array<double, 15> g_samples{};
size_t g_sample_count = 0, g_sample_next = 0;
std::atomic<double> g_offset_ms{0.0};
uint64_t g_last_log = 0;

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

bool ReadFromPackages(const std::string& song, std::vector<uint8_t>* out, std::string* where) {
  auto* kernel = g_runtime ? g_runtime->kernel_state() : nullptr;
  auto* content = kernel ? kernel->content_manager() : nullptr;
  if (!content) return false;
  for (const auto& package : content->external_packages()) {
    auto device = std::make_unique<rex::filesystem::StfsContainerDevice>("\\Device\\TbrbChart",
                                                                       package.path);
    if (!device->Initialize()) continue;
    rex::filesystem::Entry* entry = device->ResolvePath("songs\\" + song + "\\" + song + ".mid");
    if (!entry) entry = FindNamed(device->ResolvePath(""), song + ".mid", 0);
    if (entry && ReadAll(entry, 0, entry->size(), out)) {
      *where = package.path.filename().string();
      return true;
    }
  }
  return false;
}

double Offset() { return g_offset_ms.load(std::memory_order_relaxed); }

void AddSample(double ms) {
  g_samples[g_sample_next] = ms;
  g_sample_next = (g_sample_next + 1) % g_samples.size();
  g_sample_count = std::min(g_sample_count + 1, g_samples.size());
  std::array<double, 15> sorted{};
  std::copy_n(g_samples.begin(), g_sample_count, sorted.begin());
  std::sort(sorted.begin(), sorted.begin() + g_sample_count);
  const double median = sorted[g_sample_count / 2];
  g_offset_ms.store(std::clamp(median, -120.0, 120.0), std::memory_order_relaxed);
}

void LogLocked(bool always) {
  const uint64_t now = Mono();
  if (!always && now - g_last_log < 10'000'000'000ull) return;
  g_last_log = now;
  for (int pad = 0; pad < kPads; ++pad) {
    PadChart& p = g_pads[pad];
    if (p.gems.empty()) continue;
    const uint32_t strums = p.singles + p.chords_full + p.chords_late + p.unmatched;
    if (!strums && !always) continue;
    REXLOG_INFO("chart strum: pad {} ({}): {} single notes at their press, {} chords with all "
                "their frets, {} chords at the limit, {} presses with no note near; game {} hits, "
                "{} misses; clock offset {:+.0f} ms",
                pad, p.what, p.singles, p.chords_full, p.chords_late, p.unmatched, p.hits, p.misses,
                Offset());
    p.singles = p.chords_full = p.chords_late = p.unmatched = p.hits = p.misses = 0;
  }
}

}  // namespace

void TbrbChartInstall(rex::Runtime* runtime) {
  g_runtime = runtime;
#if defined(TBRB_PC_TEST)
  // PC test: the PC draws a song at about a frame a second, so a press is matched to a note up to
  // 10 s away (the matching, not its timing, is what this tests).
  if (std::getenv("TBRB_TEST_CHART_WIDE")) kEarlyMs = kLateMs = 10000;
#endif
}

// {printf tbrb chart_song SONG}: a song's screen opened.
void TbrbChartSong(const std::string& song) {
  std::lock_guard<std::mutex> lock(g_mutex);
  for (PadChart& p : g_pads) p = PadChart{};
  g_song = song;
  g_midi.clear();
  if (song.empty() || !REXCVAR_GET(tbrb_chart_strum)) return;
  std::string where;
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
  const auto start = Mono();
  if (!ReadFromArchive(song, &g_midi, &where) && !ReadFromPackages(song, &g_midi, &where)) {
    g_midi.clear();
    REXLOG_INFO("chart strum: no chart found for {}: presses wait the chord window", song);
    return;
  }
  REXLOG_INFO("chart strum: {} ({} bytes from {}, {:.1f} ms)", song, g_midi.size(), where,
              double(Mono() - start) / 1e6);
}

// {printf tbrb chart_player PAD PART DIFFICULTY}: a local player of that song.
void TbrbChartPlayer(int pad, const std::string& part, const std::string& difficulty) {
  if (pad < 0 || pad >= kPads) return;
  std::lock_guard<std::mutex> lock(g_mutex);
  PadChart& p = g_pads[pad];
  p = PadChart{};
  if (g_midi.empty() || (part != "guitar" && part != "bass")) return;
  const int diff = tbrb::chart::DifficultyIndex(difficulty);
  std::string error;
  if (!tbrb::chart::Parse(g_midi.data(), g_midi.size(), part, diff, &p.gems, &error)) {
    p.gems.clear();
    REXLOG_INFO("chart strum: pad {} {} {}: {}", pad, part, difficulty, error);
    return;
  }
  p.what = part + " " + difficulty;
  size_t chords = 0;
  for (const auto& g : p.gems) chords += __builtin_popcount(g.frets) > 1;
  REXLOG_INFO("chart strum: pad {} plays {} {}: {} notes, {} chords", pad, g_song, p.what,
              p.gems.size(), chords);
}

// {printf tbrb song 0}: the song's screen closed.
void TbrbChartSongEnd() {
  std::lock_guard<std::mutex> lock(g_mutex);
  LogLocked(true);
  for (PadChart& p : g_pads) p = PadChart{};
  g_midi.clear();
}

// The note a new press of this pad is for (tbrb_strum.h's lookup), or none.
tbrb::strum::Target TbrbChartTarget(int pad) {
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
  const PadChart& p = g_pads[pad];
  if (p.gems.empty()) return t;
  const double at = song + Offset();
  // The first note not strummed yet that is not too late, then the nearer of it and the next.
  auto it = std::lower_bound(p.gems.begin(), p.gems.end(), at - kLateMs,
                             [](const tbrb::chart::Gem& g, double ms) { return g.ms < ms; });
  int index = int(it - p.gems.begin());
  if (index <= p.last) index = p.last + 1;
  if (index >= int(p.gems.size()) || p.gems[index].ms > at + kEarlyMs) {
#if defined(TBRB_PC_TEST)
    REXLOG_INFO("chart strum test: pad {} press at song {:.0f} ms: no note near (next {} ms)", pad, song,
                index < int(p.gems.size()) ? p.gems[index].ms : -1);
#endif
    return t;
  }
  if (index + 1 < int(p.gems.size()) &&
      std::abs(p.gems[index + 1].ms - at) < std::abs(p.gems[index].ms - at)) {
    ++index;
  }
  t.valid = true;
  t.frets = p.gems[index].frets;
  t.index = index;
#if defined(TBRB_PC_TEST)
  REXLOG_INFO("chart strum test: pad {} press at song {:.0f} ms (+{:.0f}): note {} at {} ms, frets {:x}",
              pad, song, Offset(), index, p.gems[index].ms, t.frets);
#endif
  return t;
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
  }
  LogLocked(false);
}

// The game judged a note (the HD Rumble events): a hit right after a strum by the chart teaches the
// offset between the song's time and the chart's.
void TbrbChartJudged(bool miss, int pad) {
  std::lock_guard<std::mutex> lock(g_mutex);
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
  if (miss) {
    ++p.misses;
    p.strum_index = -1;
    return;
  }
  ++p.hits;
  if (p.strum_song_ms >= 0.0 && p.strum_index < int(p.gems.size())) {
    AddSample(double(p.gems[p.strum_index].ms) - p.strum_song_ms);
#if defined(TBRB_PC_TEST)
    REXLOG_INFO("chart strum test: hit of note {} at {} ms, strummed at song {:.0f} ms; offset now {:+.0f}",
                p.strum_index, p.gems[p.strum_index].ms, p.strum_song_ms, Offset());
#endif
  }
  p.strum_index = -1;  // one sample per strum (a chord's frets are a hit each)
}
