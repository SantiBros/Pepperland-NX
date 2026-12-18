// Host check of the full-rate venue rule (src/world_rate_adaptive.h):
//   c++ -std=c++20 -O2 -I src tools/checks/world_rate_check.cpp -o /tmp/world_rate_check && /tmp/world_rate_check
// The venue's frame time depends on whether it is processed at the full rate; the rule must keep the
// full rate where it fits, give way where it does not, and not stay given way for a whole song
// because of the song's loading.
#include <cstdio>
#include <cstdlib>
#include <functional>

#include "world_rate_adaptive.h"

namespace {
int failures = 0;
void Expect(bool ok, const char* what) {
  std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
  if (!ok) ++failures;
}

struct Run {
  double full_share = 0;  // of the frames after `from_ms`
  uint64_t fallbacks = 0, retries = 0;
  bool settled_at_end = false;
};

// Runs `seconds` of a scene; cost(now_ms, full) is the frame time in ms.
Run Simulate(double seconds, const std::function<double(double, bool)>& cost, double from_ms) {
  tbrb::world_rate::Adaptive a;
  double now = 1000.0;
  bool full = true;
  uint64_t frames = 0, full_frames = 0;
  while (now < 1000.0 + seconds * 1000.0) {
    full = a.Frame(uint64_t(now), 35);
    if (now - 1000.0 >= from_ms) {
      ++frames;
      full_frames += full;
    }
    now += cost(now - 1000.0, full);
  }
  return {frames ? double(full_frames) / double(frames) : 0, a.fallbacks(), a.retries(), a.settled()};
}
}  // namespace

int main() {
  // The 1.0.0 console log (tbrb_038): a song's start where the full venue does not fit for a while
  // (textures and render targets still being made: 45 ms a frame with it, 33.3 at the game's
  // rhythm), then fits (33.3 ms) for the rest of the song.
  {
    auto cost = [](double t, bool full) { return (full && t < 40000) ? 45.0 : 33.3; };
    Run r = Simulate(240, cost, 90000);
    std::printf("     loading start: full share after 90 s %.2f, fallbacks %llu, retries %llu\n",
                r.full_share, (unsigned long long)r.fallbacks, (unsigned long long)r.retries);
    Expect(r.full_share > 0.98, "a slow song start does not keep the venue at the game's rhythm");
  }
  // A venue that never fits: 45 ms with the full venue, 33.3 at the game's rhythm.
  {
    auto cost = [](double, bool full) { return full ? 45.0 : 33.3; };
    Run r = Simulate(600, cost, 0);
    std::printf("     never fits: full share %.3f, fallbacks %llu, retries %llu\n", r.full_share,
                (unsigned long long)r.fallbacks, (unsigned long long)r.retries);
    Expect(r.full_share < 0.08, "a venue that does not fit mostly runs at the game's rhythm");
    Expect(r.retries >= 2 && r.retries <= 6, "it is tried again now and then (45 s, 90 s, 180 s...)");
  }
  // A heavy stretch in the middle (60-120 s), fine before and after.
  {
    auto cost = [](double t, bool full) { return (full && t > 60000 && t < 120000) ? 45.0 : 33.3; };
    Run r = Simulate(400, cost, 250000);
    std::printf("     heavy middle: full share after 250 s %.2f, retries %llu\n", r.full_share,
                (unsigned long long)r.retries);
    Expect(r.full_share > 0.98, "after a heavy stretch the full rate comes back within the song");
  }
  // Always fits.
  {
    auto cost = [](double, bool) { return 33.3; };
    Run r = Simulate(300, cost, 0);
    Expect(r.full_share > 0.999 && r.fallbacks == 0, "a venue that fits always runs at the full rate");
  }
  // Single hitches (one 200 ms frame every 10 s) do not drop it.
  {
    auto cost = [](double t, bool) { return (int(t) % 10000) < 34 ? 200.0 : 33.3; };
    Run r = Simulate(300, cost, 0);
    Expect(r.fallbacks == 0, "single hitches do not drop the full rate");
  }
  std::printf("%s\n", failures ? "FAILED" : "all good");
  return failures ? 1 : 0;
}
