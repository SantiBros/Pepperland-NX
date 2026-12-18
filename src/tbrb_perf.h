// Live performance numbers for the debug menu (tbrb_perf.cpp), and the CPU layout of the game's
// main thread.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct TbrbPerfThread {
  std::string name;
  double cpu = -1.0;  // % of one core since the previous sample; negative: no interval yet
  int priority = -1;  // Horizon priority (lower runs first); -1 unknown
  int core = -1;      // preferred core
  uint64_t mask = 0;  // allowed cores
};

struct TbrbPerfSnapshot {
  // The game's frames over the last 5 seconds (VdSwap to VdSwap).
  double fps = 0.0, mean_ms = 0.0, p50_ms = 0.0, p95_ms = 0.0, p99_ms = 0.0, max_ms = 0.0;
  int frames = 0;
  double gpu_ms = -1.0;      // GPU time per frame from the renderer's sampled profile; -1 none
  double song_speed = -1.0;  // song time against real time over the last 10 s of a song; -1 none
  std::vector<TbrbPerfThread> threads;  // busiest first
  double cpu_total = 0.0;               // sum of the threads, % of one core
  bool threads_available = false;
};

// Called by the VdSwap wrapper (tbrb_diag.cpp) on every frame of the game.
void TbrbPerfOnFrame();

// One snapshot; call at most twice a second (the thread CPU is measured between calls).
TbrbPerfSnapshot TbrbPerfSample();

// The last frames' times in ms, oldest first (at most n), for the menu's graph.
std::vector<float> TbrbPerfFrameHistory(size_t n);

// The main thread's layout as it is now ("game", "main_first", "main_core"), and what was done.
std::string TbrbCpuLayoutStatus();

// For the renderer's threads at their start: the core mask they should use (0: leave as they are)
// and the preferred core.
uint64_t TbrbCpuLayoutRenderMask(int* preferred_core);
