// Diagnostics for the first runs on a console. They change nothing the game sees.
//
// - Every file the game opens is logged with the result (first kMaxFileLines opens), so the log
//   shows how far loading got: the archives, the intro video, the songs.
// - Every five seconds one line: frames the game handed to the GPU (VdSwap), files opened, and on
//   the Switch the guest memory committed and mapped. A game that is running shows the frame count
//   growing; a game that is stuck shows it flat.
//
// The imports are wrapped at link time (--wrap, see CMakeLists.txt).
#include <algorithm>
#include <algorithm>
#include <atomic>
#include <mutex>
#include <vector>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string>
#include <thread>

#include <rex/cvar.h>
#include "tbrb_cores.h"
#include <rex/logging.h>
#include <fmt/format.h>
#include <rex/ppc/context.h>
#include <rex/ppc/func.h>

REXCVAR_DEFINE_STRING(tbrb_commit_blocks, "physical", "TBRB/Advanced",
                      "Guest memory commit size on the Switch: physical (2 MB blocks in guest "
                      "physical memory), all (2 MB blocks everywhere) or off (exact pages)");
REXCVAR_DEFINE_BOOL(tbrb_diagnostics, true, "TBRB/Advanced",
                    "Log the files the game opens and a progress line every five seconds");
REXCVAR_DEFINE_BOOL(tbrb_stack_sampling, false, "TBRB/Advanced",
                    "Keep logs/rex/perfil_pilas.flag, which makes the SDK profiler pause every "
                    "thread once per millisecond to sample its stack (only for diagnosis; it slows "
                    "the game). false removes the flag at start")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);

#ifdef __SWITCH__
#include <switch.h>
extern "C" size_t RexGmCommittedBytes(void);
void TbrbSpinCounts(uint64_t* yields, uint64_t* sleeps);
void TbrbInputCounts(uint64_t* polls, uint64_t* strums);
void TbrbFretCounts(uint64_t presses[5], uint64_t strums[5]);
void TbrbWorldRateCounts(uint64_t* full, uint64_t* engine);
void TbrbBackCounts(uint64_t* menus, uint64_t* pause);
float TbrbEmulateFps();
extern "C" size_t RexGmMappedBytes(void);
#endif

REX_EXTERN(__real___imp__NtCreateFile);
REX_EXTERN(__real___imp__NtOpenFile);
REX_EXTERN(__real___imp__NtReadFile);
REX_EXTERN(__real___imp__VdSwap);

#if defined(TBRB_PC_TEST)
void TbrbTestAudioCounts(uint64_t* refills, uint64_t* renders);
#endif

namespace {
constexpr uint32_t kMaxFileLines = 600;

std::atomic<uint64_t> g_swaps{0};
std::atomic<uint64_t> g_opens{0};
// Bytes the game asked to read from its files (during a song: mostly the song's audio, so its rate
// follows how fast the song plays).
std::atomic<uint64_t> g_read_bytes{0}, g_reads{0};
std::atomic<bool> g_stop{false};
std::thread g_heartbeat;

uint32_t ReadBe32(const uint8_t* base, uint32_t address) {
  const uint8_t* p = base + address;
  return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | uint32_t(p[3]);
}

// OBJECT_ATTRIBUTES { root, PANSI_STRING name, attributes }; ANSI_STRING { u16 length, u16 max,
// u32 buffer }, all big-endian guest values.
std::string PathOf(const uint8_t* base, uint32_t object_attributes) {
  if (object_attributes == 0) return "<null>";
  const uint32_t name = ReadBe32(base, object_attributes + 4);
  if (name == 0) return "<no name>";
  const uint32_t length = (uint32_t(base[name]) << 8) | uint32_t(base[name + 1]);
  const uint32_t buffer = ReadBe32(base, name + 4);
  if (buffer == 0 || length == 0 || length > 512) return "<empty>";
  return std::string(reinterpret_cast<const char*>(base + buffer), length);
}

void LogOpen(const char* call, const std::string& path, uint32_t status) {
  const uint64_t n = g_opens.fetch_add(1) + 1;
  if (!REXCVAR_GET(tbrb_diagnostics)) return;
  if (n <= kMaxFileLines) {
    REXLOG_INFO("diag: {} '{}' -> {:#010x}", call, path, status);
  } else if (n == kMaxFileLines + 1) {
    REXLOG_INFO("diag: more than {} file opens, no longer listed one by one", kMaxFileLines);
  }
}

#ifdef __SWITCH__
// GPU load as the GPU's own power controller measures it (NVGPU_GPU_IOCTL_PMU_GET_GPU_LOAD on
// /dev/nvhost-ctrl-gpu, in tenths of a percent; what Status Monitor shows). Unlike the renderer's
// timestamps it counts all GPU work, the presenter's included, and shows whether the GPU is the
// limit (near 100%) or is left idle waiting for the CPU side.
struct GpuLoad {
  u32 fd = 0;
  bool open = false;
  uint64_t sum = 0, samples = 0;
  uint32_t peak = 0;
  void Open() {
    open = R_SUCCEEDED(nvOpen(&fd, "/dev/nvhost-ctrl-gpu"));
  }
  void Sample() {
    if (!open) return;
    u32 load = 0;
    if (R_FAILED(nvIoctl(fd, 0x80044715, &load))) return;
    sum += load;
    ++samples;
    peak = std::max<uint32_t>(peak, load);
  }
  std::string TakeReport() {
    if (!open) return ", GPU load unknown";
    if (!samples) return ", GPU load no samples";
    const std::string line = fmt::format(", GPU load {:.0f}% (peak {:.0f}%)",
                                         double(sum) / double(samples) / 10.0, peak / 10.0);
    sum = samples = 0;
    peak = 0;
    return line;
  }
  void Close() {
    if (open) nvClose(fd);
    open = false;
  }
};

// What this program takes of two small kernel pools: memory blocks (20,000 for an application) and
// page tables (a few thousand, for every program of the console). When either runs out, every call
// that maps memory fails with 2001-0103, the driver's too, and the console freezes: 1.2.1 and before,
// with many song packages. The page tables are worked out from the blocks: one for each 2 MB region
// that isn't mapped whole by one block.
void LogKernelMemory() {
  const u64 begin = armGetSystemTick();
  size_t blocks = 0, tables = 0;
  u64 last_region = ~u64(0);
  for (u64 address = 0; blocks < 100000;) {
    MemoryInfo info{};
    u32 page_info = 0;
    if (R_FAILED(svcQueryMemory(&info, &page_info, address))) break;
    if (info.type == MemType_Reserved || info.size == 0 || info.addr + info.size <= address) break;
    ++blocks;
    if (info.type != MemType_Unmapped) {
      constexpr u64 kBig = 0x200000;
      const u64 end = info.addr + info.size;
      // Only a block's first and last region can be partly its own.
      for (const u64 region : {info.addr & ~(kBig - 1), (end - 1) & ~(kBig - 1)}) {
        const bool whole = info.addr <= region && end >= region + kBig;
        if (!whole && region != last_region) ++tables, last_region = region;
      }
    }
    address = info.addr + info.size;
  }
  REXLOG_INFO("diag: kernel memory: {} blocks, about {} page tables (counted in {:.1f} ms)", blocks,
              tables, double(armTicksToNs(armGetSystemTick() - begin)) / 1e6);
}
#endif

void Heartbeat() {
  TbrbPreferCore3("heartbeat");
  uint64_t last_swaps = 0;
  [[maybe_unused]] uint64_t last_yields = 0, last_sleeps = 0, last_polls = 0, last_strums = 0;
  [[maybe_unused]] uint64_t last_fret_presses[5] = {}, last_fret_strums[5] = {};
  uint32_t seconds = 0;
#ifdef __SWITCH__
  GpuLoad gpu_load;
  gpu_load.Open();
#endif
  while (!g_stop.load()) {
    TbrbCoresPlaceNamed();  // the SDK's audio threads to core 3 once they exist (four cores)
    for (int i = 0; i < 50 && !g_stop.load(); ++i) {
      std::this_thread::sleep_for(std::chrono::milliseconds(100));
#ifdef __SWITCH__
      gpu_load.Sample();
#endif
    }
    seconds += 5;
    const uint64_t swaps = g_swaps.load();
#ifdef __SWITCH__
    uint64_t yields = 0, sleeps = 0, polls = 0, strums = 0;
    TbrbSpinCounts(&yields, &sleeps);
    TbrbInputCounts(&polls, &strums);
    if (seconds % 15 == 0) LogKernelMemory();
    REXLOG_INFO("diag: t+{} s, game frames {} (+{} in 5 s){}, files opened {}, guest memory {} "
                "MB committed / {} MB mapped, spin waits +{} yields +{} sleeps, pad reads +{}, "
                "auto strums +{}",
                seconds, swaps, swaps - last_swaps, gpu_load.TakeReport(), g_opens.load(),
                RexGmCommittedBytes() >> 20, RexGmMappedBytes() >> 20, yields - last_yields,
                sleeps - last_sleeps, polls - last_polls, strums - last_strums);
    {
      uint64_t presses[5], fret_strums[5];
      TbrbFretCounts(presses, fret_strums);
      uint64_t pressed_total = 0;
      for (int f = 0; f < 5; ++f) pressed_total += presses[f] - last_fret_presses[f];
      if (pressed_total) {
        REXLOG_INFO("diag: frets ZL/L/R/ZR/B pressed +{}/+{}/+{}/+{}/+{}, strummed +{}/+{}/+{}/+{}/+{}",
                    presses[0] - last_fret_presses[0], presses[1] - last_fret_presses[1],
                    presses[2] - last_fret_presses[2], presses[3] - last_fret_presses[3],
                    presses[4] - last_fret_presses[4], fret_strums[0] - last_fret_strums[0],
                    fret_strums[1] - last_fret_strums[1], fret_strums[2] - last_fret_strums[2],
                    fret_strums[3] - last_fret_strums[3], fret_strums[4] - last_fret_strums[4]);
      }
      for (int f = 0; f < 5; ++f) {
        last_fret_presses[f] = presses[f];
        last_fret_strums[f] = fret_strums[f];
      }
    }
    {
      static uint64_t last_full = 0, last_engine = 0;
      uint64_t full = 0, engine = 0;
      TbrbWorldRateCounts(&full, &engine);
      if (full != last_full || engine != last_engine) {
        REXLOG_INFO("diag: venue frames +{} at the full rate, +{} at the game's rhythm (emulate_fps "
                    "{:.1f})",
                    full - last_full, engine - last_engine, TbrbEmulateFps());
      }
      last_full = full;
      last_engine = engine;
    }
    {
      static uint64_t last_menu_backs = 0, last_pause_backs = 0;
      uint64_t menu_backs = 0, pause_backs = 0;
      TbrbBackCounts(&menu_backs, &pause_backs);
      if (menu_backs != last_menu_backs || pause_backs != last_pause_backs) {
        REXLOG_INFO("diag: B as back +{} in menus, +{} in a pause menu",
                    menu_backs - last_menu_backs, pause_backs - last_pause_backs);
      }
      last_menu_backs = menu_backs;
      last_pause_backs = pause_backs;
    }
    last_yields = yields;
    last_sleeps = sleeps;
    last_polls = polls;
    last_strums = strums;
#else
#if defined(TBRB_PC_TEST)
    {
      // Audio render callbacks per second tell how fast the game's audio clock (and the song) runs:
      // the PC test build on two cores can starve the music decoder.
      static uint64_t last_refills = 0, last_renders = 0;
      uint64_t refills = 0, renders = 0;
      TbrbTestAudioCounts(&refills, &renders);
      static uint64_t last_read_bytes = 0;
      const uint64_t read_bytes = g_read_bytes.load();
      REXLOG_INFO("diag: t+{} s, game frames {} (+{} in 5 s), files opened {}, audio renders {:.1f}/s, "
                  "music refills {:.1f}/s, file reads {:.1f} KB/s",
                  seconds, swaps, swaps - last_swaps, g_opens.load(),
                  double(renders - last_renders) / 5.0, double(refills - last_refills) / 5.0,
                  double(read_bytes - last_read_bytes) / 5.0 / 1024.0);
      last_read_bytes = read_bytes;
      last_refills = refills;
      last_renders = renders;
    }
#else
    REXLOG_INFO("diag: t+{} s, game frames {} (+{} in 5 s), files opened {}", seconds, swaps,
                swaps - last_swaps, g_opens.load());
#endif
#endif
    last_swaps = swaps;
  }
#ifdef __SWITCH__
  gpu_load.Close();
#endif
}
}  // namespace

void TbrbDiagStart() {
  if (!REXCVAR_GET(tbrb_diagnostics) || g_heartbeat.joinable()) return;
  g_stop = false;
  g_heartbeat = std::thread(Heartbeat);
}

void TbrbDiagStop() {
  g_stop = true;
  if (g_heartbeat.joinable()) g_heartbeat.join();
}

// r3 = handle out, r4 = desired access, r5 = OBJECT_ATTRIBUTES*
REX_EXTERN(__wrap___imp__NtCreateFile) {
  const std::string path = PathOf(base, ctx.r5.u32);
  __real___imp__NtCreateFile(ctx, base);
  LogOpen("NtCreateFile", path, ctx.r3.u32);
}

// r3 = handle, r8 = buffer, r9 = length, r10 = byte offset (LARGE_INTEGER*)
REX_EXTERN(__wrap___imp__NtReadFile) {
  g_read_bytes.fetch_add(ctx.r9.u32, std::memory_order_relaxed);
  g_reads.fetch_add(1, std::memory_order_relaxed);
#if defined(TBRB_PC_TEST)
  {
    // Who reads: the guest return addresses up the stack (back chain at 0(r1), the caller's LR
    // saved at -8 from the caller's frame), one line per distinct chain.
    static std::mutex m;
    static std::vector<uint64_t> seen;
    uint32_t chain[8] = {uint32_t(ctx.lr)};
    uint64_t h = 1469598103934665603ull;
    for (uint32_t v : chain) h = (h ^ v) * 1099511628211ull;
    std::lock_guard<std::mutex> lock(m);
    if (seen.size() < 24 && std::find(seen.begin(), seen.end(), h) == seen.end()) {
      seen.push_back(h);
      REXLOG_INFO("read test: {} bytes, stack {:08X} {:08X} {:08X} {:08X} {:08X} {:08X} {:08X} {:08X}",
                  ctx.r9.u32, chain[0], chain[1], chain[2], chain[3], chain[4], chain[5], chain[6],
                  chain[7]);
    }
  }
#endif
  __real___imp__NtReadFile(ctx, base);
}

REX_EXTERN(__wrap___imp__NtOpenFile) {
  const std::string path = PathOf(base, ctx.r5.u32);
  __real___imp__NtOpenFile(ctx, base);
  LogOpen("NtOpenFile", path, ctx.r3.u32);
}

// Frames the game has handed to the GPU so far (the input layer measures pauses in frames).
uint64_t TbrbGameFrames() { return g_swaps.load(std::memory_order_relaxed); }

void TbrbPerfOnFrame();  // tbrb_perf.cpp: frame times, the main thread's CPU layout
REX_EXTERN(__wrap___imp__VdSwap) {
  g_swaps.fetch_add(1);
  TbrbPerfOnFrame();
  __real___imp__VdSwap(ctx, base);
}
