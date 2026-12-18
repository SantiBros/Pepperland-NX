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
  // 1.1.0: a scene's first seconds (a song's start: hundreds of textures uploaded, render targets
  // made) are late whatever the venue costs. Falling back there still happens, but does not count
  // towards settling: on a Switch Lite at 1581/614.4 MHz (1.0.0, logs/tbrb_038) the venue settled
  // at the game's rhythm one minute into a song for the whole song, after the first fallbacks were
  // all the song's start.
  static constexpr uint64_t kStartGraceMs = 25000;
  // 1.1.0: a settled scene tries the full rate again after this long (doubling up to kMaxRetryMs),
  // so one heavy stretch does not keep a whole song at 15 updates a second.
  static constexpr uint64_t kFirstRetryMs = 45000;
  static constexpr uint64_t kMaxRetryMs = 180000;

  // One venue frame at now_ms. late_ms: the average frame time over the window (its kTrim longest
  // frames left out) above which the frame rate counts as dropped. Returns whether this frame processes everything (full rate).
  bool Frame(uint64_t now_ms, uint64_t late_ms) {
    // A load or a pause (over 250 ms) says nothing about the venue's cost: start counting again.
    // Over a second without a venue frame (the menus and the loading screens between two songs) is
    // a new scene: whatever was learnt about the last one is forgotten too.
    if (!last_ms_) scene_start_ms_ = now_ms;
    if (last_ms_) {
      const uint64_t gap = now_ms - last_ms_;
      if (gap > 1000) {
        settled_ = false;
        full_ = true;
        hold_ms_ = 2000;
        retry_ms_ = kFirstRetryMs;
        scene_start_ms_ = now_ms;
      }
      if (gap > 250) ResetWindow();
    }
    last_ms_ = now_ms;
    // The venue did not fit here several times in a row: keep the game's rhythm, steady, instead of
    // trying again every 16 s (a second at 30 updates, then back to 15). Since 1.1.0 not until the
    // next scene: once more after kFirstRetryMs, then twice as long after each failed try.
    if (settled_) {
      if (now_ms < settled_until_ms_) return false;
      settled_ = false;
      full_ = true;
      retrying_ = true;
      ++retries_;
      hold_ms_ = kMaxHoldMs;  // a failed try settles again at once
      ResetWindow();
    }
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
        // Back soon after the last time: the venue does not fit here, stay away longer. Not in a
        // scene's first seconds (its loading), and at once after a failed retry.
        const bool starting = now_ms - scene_start_ms_ < kStartGraceMs;
        const bool again = !starting && fallbacks_ && now_ms - last_fallback_ms_ < hold_ms_ + 4000;
        if ((again && hold_ms_ >= kMaxHoldMs) || retrying_) {
          settled_ = true;
          settled_until_ms_ = now_ms + retry_ms_;
          retry_ms_ = std::min<uint64_t>(retry_ms_ * 2, kMaxRetryMs);
        }
        retrying_ = false;
        hold_ms_ = starting ? 2000 : again ? std::min<uint64_t>(hold_ms_ * 2, kMaxHoldMs) : 2000;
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
    // A retry that held a whole window: the venue fits again, start over as in a new scene.
    if (retrying_ && full_ && count_ >= kWindow) {
      retrying_ = false;
      hold_ms_ = 2000;
      retry_ms_ = kFirstRetryMs;
    }
    return full_;
  }

  uint64_t fallbacks() const { return fallbacks_; }
  uint64_t retries() const { return retries_; }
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
  uint64_t scene_start_ms_ = 0;
  uint64_t settled_until_ms_ = 0;
  uint64_t retry_ms_ = kFirstRetryMs;
  bool retrying_ = false;
  uint64_t retries_ = 0;
};

}  // namespace tbrb::world_rate
