// When the full-rate venue (tbrb_world_rate.cpp) gives way to the game's own rhythm: only arithmetic
// on frame times, so it can be checked on the PC (tools/world_rate_check.cpp).
#pragma once

#include <algorithm>
#include <cstdint>

namespace tbrb::world_rate {

class Adaptive {
 public:
  static constexpr int kWindow = 30;  // frames, about one second at 30 a second
  static constexpr int kTrim = 3;     // the longest frame times of the window that do not count
  static constexpr uint64_t kMaxHoldMs = 16000;

  // One venue frame at now_ms. late_ms: the average frame time over the window (its kTrim longest
  // frames left out) above which the frame rate counts as dropped. Returns whether this frame processes everything (full rate).
  bool Frame(uint64_t now_ms, uint64_t late_ms) {
    // A load or a pause (over 250 ms) says nothing about the venue's cost: start counting again.
    // Over a second without a venue frame (the menus and the loading screens between two songs) is
    // a new scene: whatever was learnt about the last one is forgotten too.
    if (last_ms_) {
      const uint64_t gap = now_ms - last_ms_;
      if (gap > 1000) {
        settled_ = false;
        full_ = true;
        hold_ms_ = 2000;
      }
      if (gap > 250) ResetWindow();
    }
    last_ms_ = now_ms;
    // The venue did not fit here several times in a row: keep the game's rhythm, steady, until the
    // next scene instead of trying again every 16 s (a second at 30 updates, then back to 15).
    if (settled_) return false;
    times_ms_[next_] = now_ms;
    next_ = (next_ + 1) % kWindow;
    if (count_ < kWindow) ++count_;
    if (count_ < kWindow) return full_;
    // The frame times of the window (oldest first: the slot about to be overwritten), without its
    // kTrim longest. Until 0.0.25 the plain average counted them: one hitch of 100-200 ms (a file
    // opened, a log line waiting for the SD card) was enough to put the venue back at 15 updates a
    // second for 2 to 16 s, mid-song as well as at its start, with the game still at 30 a second.
    // A real drop makes every frame late and still shows in the frames that remain.
    uint64_t gaps[kWindow - 1];
    for (int i = 0; i < kWindow - 1; ++i) {
      const int a = (next_ + i) % kWindow, b = (next_ + i + 1) % kWindow;
      gaps[i] = times_ms_[b] - times_ms_[a];
    }
    std::nth_element(gaps, gaps + (kWindow - 1 - kTrim), gaps + (kWindow - 1));
    uint64_t kept = 0;
    for (int i = 0; i < kWindow - 1 - kTrim; ++i) kept += gaps[i];
    const bool slow = kept > late_ms * uint64_t(kWindow - 1 - kTrim);
    if (full_) {
      if (slow) {
        // Back soon after the last time: the venue does not fit here, stay away longer.
        const bool again = fallbacks_ && now_ms - last_fallback_ms_ < hold_ms_ + 4000;
        if (again && hold_ms_ >= kMaxHoldMs) settled_ = true;
        hold_ms_ = again ? std::min<uint64_t>(hold_ms_ * 2, kMaxHoldMs) : 2000;
        last_fallback_ms_ = now_ms;
        engine_until_ms_ = now_ms + hold_ms_;
        full_ = false;
        ++fallbacks_;
        ResetWindow();
      }
    } else if (now_ms >= engine_until_ms_ && !slow) {
      full_ = true;
      ResetWindow();
    }
    return full_;
  }

  uint64_t fallbacks() const { return fallbacks_; }
  bool settled() const { return settled_; }

 private:
  void ResetWindow() {
    count_ = 0;
    next_ = 0;
  }

  uint64_t times_ms_[kWindow] = {};
  int count_ = 0;
  int next_ = 0;
  bool full_ = true;
  uint64_t engine_until_ms_ = 0;
  uint64_t hold_ms_ = 2000;
  uint64_t last_fallback_ms_ = 0;
  uint64_t fallbacks_ = 0;
  uint64_t last_ms_ = 0;
  bool settled_ = false;
};

}  // namespace tbrb::world_rate
