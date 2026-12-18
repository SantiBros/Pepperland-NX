// The game's main thread first on the CPU, and live performance numbers for the debug menu.
//
// Why the main thread: the console profiles of a song (docs/PERFORMANCE.md) have the game's main
// thread at 88-96% of a core at the system's own clocks (CPU 1020 MHz) and every other game thread
// far below, so the frame rate and the venue's full rate depend on that one thread getting its
// core. It shares priority 0x3B with four busy game threads (20-40% of a core each). Horizon
// rotates the threads of that priority on a core every 10 ms, so a 33 ms frame can lose a 10 ms
// slice to a thread that could have waited. With tbrb_cpu_layout = main_first the main thread runs
// at 0x3A: the other game threads take its core only while it waits (for the GPU, for its jobs),
// and the audio and renderer threads, which are above both (0x2B-0x2D), still come first. The GTA IV
// Switch port (BigTheftNX-4, docs 21-u20-cpu-layout.md) tried the same "main at 0x3A" layout; its
// main thread was not the busy one, ours is. main_core also keeps the main thread on core 0 and,
// from the next start, the renderer's two threads on cores 1 and 2.
//
// Not measured on a console yet: the debug menu's Performance tab shows each thread's CPU, the
// frame times and the venue's full-rate share live, to compare the three choices.
#include "tbrb_perf.h"
#include "tbrb_ui_text.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>

#include <fmt/format.h>
#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/thread.h>

#if defined(__SWITCH__)
#include <switch.h>
#include <rex/ui/switch_perf_live.h>
#else
#include <dirent.h>
#include <unistd.h>
#endif

REXCVAR_DEFINE_STRING(tbrb_cpu_layout, "main_first", "TBRB/Performance",
                      "CPU layout|main_first: the game's main thread (the one that limits the "
                      "frame rate) runs before the game's other threads (priority 0x3A instead of "
                      "0x3B); the audio and the renderer still come first. main_core: the same, "
                      "with the main thread kept on core 0 and, from the next start, the "
                      "renderer's threads on cores 1 and 2. game: every game thread at the same "
                      "priority, as before 1.1.0")
    .allowed({"main_first", "main_core", "game"});

double TbrbNativeGpuMs();  // native_renderer.cpp
double TbrbSongSpeed();    // tbrb_audio_threads.cpp

namespace {

uint64_t MonoNs() {
  return uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(
                      std::chrono::steady_clock::now().time_since_epoch())
                      .count());
}

// The last frames' times (VdSwap), written by the game's thread, read by the menu.
constexpr uint32_t kFrameRing = 512;
std::array<std::atomic<uint64_t>, kFrameRing> g_frame_ns{};
std::atomic<uint32_t> g_frame_next{0};

// The main thread's layout.
std::mutex g_layout_mutex;
std::string g_layout_applied;              // the choice in force ("" before the first frame)
std::string g_layout_status = "not yet";  // for the log
// For the menu, in the chosen language (TbrbCpuLayoutStatus): 0 not yet, 1 main thread not found,
// 2 applied (the console's numbers below), 3 PC test build.
int g_status_kind = 0;
unsigned g_status_priority = 0;
int g_status_core = -1;
unsigned long long g_status_mask = 0;
bool g_main_ok = false;
#if defined(__SWITCH__)
Handle g_main = 0;
s32 g_orig_priority = 0x3B, g_orig_core = -1;
u64 g_orig_mask = 0x7;
#endif

// Called from the thread that presents a frame (VdSwap). The game's first frames may come from
// another thread (the loading screens); the main thread is looked for until it presents one.
void ApplyLayout(const std::string& layout) {
  std::lock_guard<std::mutex> lock(g_layout_mutex);
  if (!g_main_ok) {
    // The host thread's name: the SDK names a guest thread's host thread "Main XThread (F8000038)".
    rex::thread::Thread* host = rex::thread::Thread::GetCurrentThread();
    const std::string name = host ? host->name() : std::string();
    g_main_ok = name.rfind("Main XThread", 0) == 0;
    static std::string last_logged = "-";
    if (g_main_ok || name != last_logged) {
      REXLOG_INFO("cpu layout: a frame from thread '{}'{}", name,
                  g_main_ok ? ", the game's main thread" : ": not the main thread, still looking");
      last_logged = name;
    }
#if defined(__SWITCH__)
    if (g_main_ok) {
      g_main = threadGetCurHandle();
      svcGetThreadPriority(&g_orig_priority, g_main);
      svcGetThreadCoreMask(&g_orig_core, &g_orig_mask, g_main);
    }
#endif
  }
  g_layout_applied = layout;
  if (!g_main_ok) {
    g_layout_status = "main thread not found";
    g_status_kind = 1;
    return;
  }
#if defined(__SWITCH__)
  s32 priority = g_orig_priority, core = g_orig_core;
  u64 mask = g_orig_mask;
  if (layout == "main_first" || layout == "main_core") priority = std::min<s32>(g_orig_priority, 0x3A);
  if (layout == "main_core") core = 0, mask = 0x1;
  const Result rp = svcSetThreadPriority(g_main, priority);
  // A preferred core of -1 with the original mask is how the thread started (no preference).
  const Result rc = svcSetThreadCoreMask(g_main, core, mask);
  s32 now_priority = -1, now_core = -1;
  u64 now_mask = 0;
  svcGetThreadPriority(&now_priority, g_main);
  svcGetThreadCoreMask(&now_core, &now_mask, g_main);
  g_layout_status = fmt::format("{}: priority {:#x}, core {}, mask {:#x}", layout,
                                unsigned(now_priority), now_core, now_mask);
  g_status_kind = 2;
  g_status_priority = unsigned(now_priority);
  g_status_core = now_core;
  g_status_mask = (unsigned long long)now_mask;
  REXLOG_INFO("cpu layout: {} (priority result {:08X}, core result {:08X}; at start priority {:#x}, "
              "core {}, mask {:#x})",
              g_layout_status, uint32_t(rp), uint32_t(rc), unsigned(g_orig_priority), g_orig_core,
              g_orig_mask);
#else
  g_layout_status = layout + " (the console's scheduler only: nothing changed on the PC)";
  g_status_kind = 3;
  REXLOG_INFO("cpu layout: {}", g_layout_status);
#endif
}

#if !defined(__SWITCH__)
// PC: the process's threads from /proc, for the menu's thread list in PC tests.
struct ProcThread {
  uint64_t ticks = 0;
};
std::map<int, ProcThread> g_proc_last;
uint64_t g_proc_last_ns = 0;

std::vector<TbrbPerfThread> ProcThreads() {
  std::vector<TbrbPerfThread> out;
  const uint64_t now = MonoNs();
  const double elapsed_s = g_proc_last_ns ? double(now - g_proc_last_ns) / 1e9 : 0.0;
  g_proc_last_ns = now;
  const double hz = double(sysconf(_SC_CLK_TCK));
  std::map<int, ProcThread> seen;
  if (DIR* d = opendir("/proc/self/task")) {
    while (dirent* e = readdir(d)) {
      const int tid = std::atoi(e->d_name);
      if (tid <= 0) continue;
      char path[64];
      std::snprintf(path, sizeof(path), "/proc/self/task/%d/stat", tid);
      FILE* f = std::fopen(path, "r");
      if (!f) continue;
      char buf[1024] = {};
      const size_t n = std::fread(buf, 1, sizeof(buf) - 1, f);
      std::fclose(f);
      buf[n] = 0;
      // "tid (comm) state ..." : comm may hold spaces; the fields after the last ')'.
      char* open = std::strchr(buf, '(');
      char* close = std::strrchr(buf, ')');
      if (!open || !close || close < open) continue;
      TbrbPerfThread t;
      t.name.assign(open + 1, close);
      unsigned long utime = 0, stime = 0;
      long priority = 0, nice = 0;
      // Fields after ')': state(3) ... utime(14) stime(15) ... priority(18) nice(19).
      if (std::sscanf(close + 2, "%*c %*d %*d %*d %*d %*d %*u %*u %*u %*u %*u %lu %lu %*d %*d %ld %ld",
                      &utime, &stime, &priority, &nice) != 4) {
        continue;
      }
      const uint64_t ticks = uint64_t(utime) + uint64_t(stime);
      seen[tid].ticks = ticks;
      auto it = g_proc_last.find(tid);
      if (it != g_proc_last.end() && elapsed_s > 0.0) {
        t.cpu = double(ticks - it->second.ticks) / hz * 100.0 / elapsed_s;
      }
      (void)nice;  // the console's priorities only: none shown on the PC
      out.push_back(std::move(t));
    }
    closedir(d);
  }
  g_proc_last = std::move(seen);
  return out;
}
#endif

}  // namespace

void TbrbPerfOnFrame() {
  const uint64_t now = MonoNs();
  const uint32_t i = g_frame_next.fetch_add(1, std::memory_order_relaxed);
  g_frame_ns[i % kFrameRing].store(now, std::memory_order_relaxed);
  // The layout: at the first frame, and every 30 frames when the setting changed.
  if (i % 30 == 0) {
    const std::string& want = REXCVAR_GET(tbrb_cpu_layout);
    bool changed;
    {
      std::lock_guard<std::mutex> lock(g_layout_mutex);
      changed = want != g_layout_applied || !g_main_ok;
    }
    if (changed) ApplyLayout(want);
  }
}

std::string TbrbCpuLayoutStatus() {
  static const TbrbText kNotYet = {"Main thread: not seen yet (it is found at the game's first frame).",
                                   "Thread principal : pas encore vu (il est trouvé à la première image du jeu).",
                                   "Hauptthread: noch nicht gesehen (er wird beim ersten Bild des Spiels gefunden).",
                                   "Hilo principal: aún no visto (se encuentra en el primer fotograma del juego).",
                                   "Thread principale: non ancora visto (si trova al primo fotogramma del gioco)."};
  static const TbrbText kNotFound = {"Main thread: not found, the CPU layout is not applied.",
                                     "Thread principal : introuvable, la répartition CPU n'est pas appliquée.",
                                     "Hauptthread: nicht gefunden, die CPU-Aufteilung wird nicht angewendet.",
                                     "Hilo principal: no encontrado, el reparto de la CPU no se aplica.",
                                     "Thread principale: non trovato, la ripartizione CPU non è applicata."};
  static const TbrbText kApplied = {"Main thread now: priority %#x, preferred core %d, cores mask %#llx",
                                    "Thread principal : priorité %#x, cœur préféré %d, masque de cœurs %#llx",
                                    "Hauptthread jetzt: Priorität %#x, bevorzugter Kern %d, Kernmaske %#llx",
                                    "Hilo principal ahora: prioridad %#x, núcleo preferido %d, máscara de núcleos %#llx",
                                    "Thread principale ora: priorità %#x, core preferito %d, maschera dei core %#llx"};
  static const TbrbText kPc = {"PC test build: the layout only changes the console's scheduler.",
                               "Version de test PC : la répartition ne change que l'ordonnanceur de la console.",
                               "PC-Testversion: Die Aufteilung ändert nur den Scheduler der Konsole.",
                               "Versión de prueba de PC: el reparto solo cambia el planificador de la consola.",
                               "Versione di prova PC: la ripartizione cambia solo lo scheduler della console."};
  std::lock_guard<std::mutex> lock(g_layout_mutex);
  switch (g_status_kind) {
    case 1: return TbrbTr(kNotFound);
    case 2: {
      char line[192];
      std::snprintf(line, sizeof(line), TbrbTr(kApplied), g_status_priority, g_status_core, g_status_mask);
      return line;
    }
    case 3: return TbrbTr(kPc);
    default: return TbrbTr(kNotYet);
  }
}

uint64_t TbrbCpuLayoutRenderMask(int* preferred_core) {
  if (REXCVAR_GET(tbrb_cpu_layout) != "main_core") return 0;
  if (preferred_core) *preferred_core = 1;
  return 0x6;  // cores 1 and 2: core 0 is the main thread's
}

std::vector<float> TbrbPerfFrameHistory(size_t n) {
  std::vector<float> out;
  const uint32_t next = g_frame_next.load(std::memory_order_relaxed);
  const uint32_t count = std::min<uint32_t>(std::min(next, kFrameRing), uint32_t(n + 1));
  uint64_t newer = 0;
  for (uint32_t k = 0; k < count; ++k) {
    const uint64_t t = g_frame_ns[(next - 1 - k) % kFrameRing].load(std::memory_order_relaxed);
    if (!t) break;
    if (newer && newer > t) out.push_back(float(double(newer - t) / 1e6));
    newer = t;
  }
  std::reverse(out.begin(), out.end());
  return out;
}

TbrbPerfSnapshot TbrbPerfSample() {
  TbrbPerfSnapshot s;
  // Frames of the last 5 seconds.
  const uint64_t now = MonoNs();
  const uint32_t next = g_frame_next.load(std::memory_order_relaxed);
  const uint32_t count = std::min(next, kFrameRing);
  std::vector<uint64_t> stamps;
  stamps.reserve(count);
  for (uint32_t k = 0; k < count; ++k) {
    const uint64_t t = g_frame_ns[(next - 1 - k) % kFrameRing].load(std::memory_order_relaxed);
    if (!t || now - t > 5'000'000'000ull) break;
    stamps.push_back(t);
  }
  if (stamps.size() >= 2) {
    std::vector<double> ms;
    for (size_t k = 0; k + 1 < stamps.size(); ++k) {
      if (stamps[k] > stamps[k + 1]) ms.push_back(double(stamps[k] - stamps[k + 1]) / 1e6);
    }
    if (!ms.empty()) {
      double sum = 0.0;
      for (double v : ms) sum += v;
      std::sort(ms.begin(), ms.end());
      auto pct = [&](double p) { return ms[std::min(ms.size() - 1, size_t(p * double(ms.size())))]; };
      s.frames = int(ms.size());
      s.mean_ms = sum / double(ms.size());
      s.fps = s.mean_ms > 0.0 ? 1000.0 / s.mean_ms : 0.0;
      s.p50_ms = pct(0.50);
      s.p95_ms = pct(0.95);
      s.p99_ms = pct(0.99);
      s.max_ms = ms.back();
    }
  }
  s.gpu_ms = TbrbNativeGpuMs();
  s.song_speed = TbrbSongSpeed();
  // The threads.
#if defined(__SWITCH__)
  static RexPerfThreadLive live[160];
  const size_t n = RexSwitchPerfThreadsLive(live, std::size(live));
  for (size_t k = 0; k < n; ++k) {
    TbrbPerfThread t;
    t.name = live[k].name[0] ? live[k].name : "?";
    t.cpu = live[k].cpu;
    t.priority = live[k].priority;
    t.core = live[k].core;
    t.mask = live[k].mask;
    s.threads.push_back(std::move(t));
  }
  s.threads_available = n > 0;
#else
  s.threads = ProcThreads();
  s.threads_available = !s.threads.empty();
#endif
  for (const TbrbPerfThread& t : s.threads) {
    if (t.cpu > 0.0) s.cpu_total += t.cpu;
  }
  std::sort(s.threads.begin(), s.threads.end(),
            [](const TbrbPerfThread& a, const TbrbPerfThread& b) { return a.cpu > b.cpu; });
  return s;
}
