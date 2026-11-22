// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Dynamic 3D resolution (tbrb_native_scene_dynamic). The venue is drawn into the scaled scene image
// of tbrb_native_scene_scale (T16); this picks that scale per frame, between 0.65 and the configured
// scale, in steps of 0.05.
//
// 0.0.19: the first controller (T31) only looked at the time between swaps against 16.7 ms, so it was
// useless under the 30 fps cap the Switch runs with in handheld (the time between swaps stays at the
// cap while the GPU keeps up and shows no headroom), and it was off. This one works under any cap:
//   - it goes down when frames run late (later than the cap plus a margin) *because of the GPU*: the
//     renderer waited for the GPU's fences in them and the GPU time per frame is near the budget
//     (0.0.22). A frame late for another reason (the game's own threads, a load, a stall elsewhere)
//     does not lower the resolution, which would not help;
//   - it goes back up only after a quiet stretch with no late frame, when the GPU time per frame
//     measured with timestamps says the next level still fits in the budget with room to spare, and a
//     level that ran late a moment ago waits longer each time (so the picture does not pump between
//     two levels every few seconds).
// Only arithmetic here (levels, windows, time), no GPU and no clock.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace tbrb::native::scene {

struct DynamicConfig {
  double late_margin_ms = 3.0;  // a frame this much longer than the cap is late
  double gpu_wait_ms = 2.0;     // ... and the GPU's doing if the renderer waited this long for it
  int late_window = 8;          // of the last this many frames
  int late_count = 3;           // ... this many late ones lower the resolution
  double hold_s = 0.6;          // least time at one level before the next change
  double quiet_s = 3.0;         // no late frame for this long before going up
  double fit = 0.80;            // the next level's estimated GPU time must be under fit * budget
  double gpu_bound = 0.75;      // late frames count only with the GPU time per frame over this * budget
  double retry_s = 20.0;        // a level that ran late less than this ago (times its penalty) waits
  int max_penalty = 16;         // ... penalty times quiet_s; the penalty doubles with each repeat
  int step_levels = 1;          // 0.05 (1/20)
  int min_level = 13;           // 0.65
  int max_level = 20;           // 1.0 (the configured tbrb_native_scene_scale)
};

class DynamicScale {
 public:
  DynamicScale() = default;
  explicit DynamicScale(DynamicConfig config, double start_scale) : config_(config) {
    config_.max_level = std::clamp(config_.max_level, config_.min_level, 20);
    int level = int(std::lround(start_scale * 20.0));
    level_ = std::clamp(level, config_.min_level, config_.max_level);
    failed_at_.fill(-1e9);
    penalty_.fill(1);
  }

  double scale() const { return double(level_) / 20.0; }
  int level() const { return level_; }
  const DynamicConfig& config() const { return config_; }

  // One sample per frame. frame_ms: time since the previous swap. gpu_wait_ms: how long the renderer
  // waited for the GPU's fences in this frame. gpu_ms: GPU time per frame (timestamps, averaged; 0 or
  // less = unknown). budget_ms: the frame cap (vblanks per frame * 16.7). Returns the scale to use.
  double Update(double frame_ms, double gpu_wait_ms, double gpu_ms, double budget_ms) {
    // The first swap and loading hitches say nothing about the GPU's load.
    if (!(frame_ms > 0.0) || frame_ms > 1000.0 || !(budget_ms > 0.0)) return scale();
    const double dt = frame_ms / 1000.0;
    clock_s_ += dt;
    hold_s_ += dt;
    quiet_s_ += dt;
    // Late, the renderer waited for the GPU, and the GPU is near the budget: only then can a smaller
    // venue help. Without the last condition, 0.0.21 on the console went down and up between 0.75
    // and 1.0 all song long with the GPU busy 11-14 ms of a 33 ms frame: the late frames came from
    // something else (they were 37-41 ms next to 29 ms ones, 30 frames a second on average), the
    // picture got softer and sharper every few seconds, and lowering it never made them go away.
    const bool gpu_near_budget = !(gpu_ms > 0.0) || gpu_ms >= config_.gpu_bound * budget_ms;
    const bool late = frame_ms > budget_ms + config_.late_margin_ms &&
                      gpu_wait_ms >= config_.gpu_wait_ms && gpu_near_budget;
    const uint32_t mask = (config_.late_window >= 32) ? 0xFFFFFFFFu
                                                      : ((1u << config_.late_window) - 1u);
    late_bits_ = ((late_bits_ << 1) | (late ? 1u : 0u)) & mask;
    if (late) quiet_s_ = 0.0;
    if (hold_s_ < config_.hold_s) return scale();
    if (__builtin_popcount(late_bits_) >= config_.late_count) {
      if (level_ > config_.min_level) {
        // This level does not fit: remember it, and wait longer each time it fails again soon.
        const size_t l = size_t(level_);
        const bool again = clock_s_ - failed_at_[l] < config_.retry_s * penalty_[l];
        penalty_[l] = again ? std::min(penalty_[l] * 2, config_.max_penalty) : 1;
        failed_at_[l] = clock_s_;
        level_ = std::max(config_.min_level, level_ - config_.step_levels);
        Reset();
        ++downs_;
      }
      return scale();
    }
    if (level_ < config_.max_level) {
      const int next = std::min(config_.max_level, level_ + config_.step_levels);
      const size_t n = size_t(next);
      const bool recent = clock_s_ - failed_at_[n] < config_.retry_s * penalty_[n];
      const double need = recent ? config_.quiet_s * penalty_[n] : config_.quiet_s;
      // Most of the GPU time of a song is the venue's pixels, which go with the square of the scale;
      // the rest does not shrink, so this overestimates the next level's time (on the safe side).
      const double ratio = (double(next) * double(next)) / (double(level_) * double(level_));
      const bool fits = !(gpu_ms > 0.0) || gpu_ms * ratio < config_.fit * budget_ms;
      if (quiet_s_ >= need && fits) {
        level_ = next;
        Reset();
        ++ups_;
      }
    }
    return scale();
  }

  // Forces a level (PC test hook).
  void SetLevel(int level) {
    level_ = std::clamp(level, config_.min_level, config_.max_level);
    Reset();
  }

  uint64_t downs() const { return downs_; }
  uint64_t ups() const { return ups_; }

 private:
  void Reset() {
    hold_s_ = 0.0;
    quiet_s_ = 0.0;
    late_bits_ = 0;
  }

  DynamicConfig config_;
  int level_ = 20;
  double clock_s_ = 0.0;
  double hold_s_ = 0.0;
  double quiet_s_ = 0.0;
  uint32_t late_bits_ = 0;
  std::array<double, 21> failed_at_{};
  std::array<int, 21> penalty_{};
  uint64_t downs_ = 0, ups_ = 0;
};

}  // namespace tbrb::native::scene
