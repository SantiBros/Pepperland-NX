// Host checks for the frame-pacing arithmetic of 0.0.22 to 0.0.26 (no GPU, no console):
//   - the full-rate venue gives way only when the frame rate really drops (world_rate_adaptive.h);
//   - the dynamic 3D resolution goes down only when the GPU is near the budget (native_scene_dynamic.h);
//   - the upscale of a scaled image made at an older scale still fills the full target
//     (native_scene_scale.h, BlitExtent with the image's own scale).
// Build: g++ -std=c++20 -O1 -I../../src -I../../src/native pacing_check.cpp -o pacing_check
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "world_rate_adaptive.h"
#include "native_scene_dynamic.h"
#include "native_scene_scale.h"

static int failures = 0;
#define CHECK(cond, ...)                         \
  do {                                           \
    if (!(cond)) {                               \
      std::printf("FAIL %s: ", #cond);           \
      std::printf(__VA_ARGS__);                  \
      std::printf("\n");                         \
      ++failures;                                \
    }                                            \
  } while (0)

int main() {
  using tbrb::world_rate::Adaptive;
  // 1. Jitter at 30 a second, as in the 0.0.21 console log: frames of 37-41 ms next to 29 ms ones.
  {
    Adaptive a;
    uint64_t t = 1000;
    int full = 0, total = 0;
    const int pattern[] = {38, 28, 39, 27, 33, 40, 26, 33};
    for (int i = 0; i < 3000; ++i) {
      t += pattern[i % 8];
      full += a.Frame(t, 35);
      ++total;
    }
    std::printf("jitter around 33.0 ms: full rate %d of %d frames, %llu fallbacks\n", full, total,
                (unsigned long long)a.fallbacks());
    CHECK(a.fallbacks() == 0, "jitter must not drop the venue to the game's rhythm");
  }
  // 2. A real drop to 25 a second for 3 s, then back to 30: falls back, then returns.
  {
    Adaptive a;
    uint64_t t = 1000;
    for (int i = 0; i < 300; ++i) a.Frame(t += 33, 35);
    bool dropped = false;
    for (int i = 0; i < 75; ++i) dropped |= !a.Frame(t += 40, 35);
    CHECK(dropped, "25 a second must drop to the game's rhythm");
    bool back = false;
    for (int i = 0; i < 300; ++i) back |= a.Frame(t += 33, 35);
    CHECK(back, "the venue must come back to full rate at 30 a second");
    std::printf("drop to 25/s: fell back %llu time(s), came back: %s\n",
                (unsigned long long)a.fallbacks(), back ? "yes" : "no");
  }
  // 2b. 0.0.24 console log, mid-song: 3 frames over 50 ms and 1 over 100 ms in 10 s, the game still
  //     at 30 a second. A hitch of each kind every 2-3 s must not drop the venue.
  {
    Adaptive a;
    uint64_t t = 1000;
    for (int i = 0; i < 300; ++i) a.Frame(t += 33, 35);
    const int hitch[] = {120, 60, 75, 180, 55};
    for (int i = 0; i < 900; ++i) {
      const bool spike = i % 70 == 35;
      a.Frame(t += spike ? hitch[(i / 70) % 5] : 33, 35);
    }
    std::printf("single hitches of 55-180 ms every ~2.3 s: %llu fallbacks\n",
                (unsigned long long)a.fallbacks());
    CHECK(a.fallbacks() == 0, "a single hitch must not drop the venue");
  }
  // 2c. Song start: a burst of 3 long frames together (loading the song) is left out as well...
  {
    Adaptive a;
    uint64_t t = 1000;
    for (int i = 0; i < 60; ++i) a.Frame(t += 33, 35);
    a.Frame(t += 150, 35);
    a.Frame(t += 120, 35);
    a.Frame(t += 200, 35);
    for (int i = 0; i < 300; ++i) a.Frame(t += 33, 35);
    CHECK(a.fallbacks() == 0, "3 long frames together must not drop the venue");
    // ...but a second at 20 a second (the venue does not fit) still does.
    Adaptive b;
    t = 1000;
    for (int i = 0; i < 60; ++i) b.Frame(t += 33, 35);
    for (int i = 0; i < 40; ++i) b.Frame(t += 50, 35);
    CHECK(b.fallbacks() == 1, "20 a second must drop the venue (fallbacks %llu)",
          (unsigned long long)b.fallbacks());
    std::printf("song-start burst of 3 long frames: %llu fallbacks; 1 s at 20/s: %llu fallback\n",
                (unsigned long long)a.fallbacks(), (unsigned long long)b.fallbacks());
  }
  // 2d. Stock clocks where the full venue never fits (22 frames a second with it, 30 without): it settles on the
  //     game's rhythm instead of trying again every 16 s, and the next song (a new scene) resets it.
  {
    Adaptive a;
    uint64_t t = 1000;
    int full_after_settle = 0;
    bool full = true;
    for (int i = 0; i < 30 * 90; ++i) {
      // 45 ms a frame with the full venue, 33 at the game's rhythm (half the venue's work).
      full = a.Frame(t += full ? 45 : 33, 35);
      if (a.settled() && full) ++full_after_settle;
    }
    CHECK(a.settled(), "a venue that never fits must settle (fallbacks %llu)",
          (unsigned long long)a.fallbacks());
    CHECK(a.fallbacks() <= 5, "at most 5 tries before settling (%llu)",
          (unsigned long long)a.fallbacks());
    CHECK(full_after_settle == 0, "no full-rate frame once settled");
    const uint64_t tries = a.fallbacks();
    a.Frame(t += 3000, 35);  // the menus between two songs
    CHECK(!a.settled(), "a new scene must try the full rate again");
    for (int i = 0; i < 300; ++i) a.Frame(t += 33, 35);
    CHECK(a.fallbacks() == tries, "the new scene at 30 a second keeps the full rate");
    std::printf("venue that never fits (22/s): settled after %llu tries; next song: %s\n",
                (unsigned long long)tries, a.settled() ? "still settled" : "full rate again");
  }
  // 3. Old rule for comparison (3 frames over 37 ms in 8): how often it fell back on the jitter.
  {
    const int pattern[] = {38, 28, 39, 27, 33, 40, 26, 33};
    unsigned bits = 0;
    int fallbacks = 0;
    for (int i = 0; i < 3000; ++i) {
      bits = ((bits << 1) | (pattern[i % 8] > 37 ? 1u : 0u)) & 0xFF;
      if (__builtin_popcount(bits) >= 3) {
        ++fallbacks;
        bits = 0;
      }
    }
    std::printf("old rule on the same jitter: %d fallbacks in 3000 frames\n", fallbacks);
  }

  using tbrb::native::scene::DynamicConfig;
  using tbrb::native::scene::DynamicScale;
  // 4. The 0.0.21 console song: late frames with GPU waits, GPU busy 13 ms of 33.3.
  {
    DynamicScale d(DynamicConfig{}, 1.0);
    const double frames[] = {37.8, 29.0, 33.4, 41.6, 28.0, 38.2, 30.0, 33.3};
    const double waits[] = {24.8, 0.0, 0.0, 28.4, 0.0, 20.3, 0.0, 0.0};
    for (int i = 0; i < 3000; ++i) d.Update(frames[i % 8], waits[i % 8], 13.0, 33.3);
    std::printf("console song (GPU 13 ms): scale %.2f, %llu down, %llu up\n", d.scale(),
                (unsigned long long)d.downs(), (unsigned long long)d.ups());
    CHECK(d.downs() == 0 && d.scale() == 1.0, "a GPU at 13 of 33 ms must not lower the resolution");
  }
  // 5. GPU-bound: GPU 32 ms per frame, frames 40 ms with waits: goes down.
  {
    DynamicScale d(DynamicConfig{}, 1.0);
    for (int i = 0; i < 200; ++i) d.Update(40.0, 10.0, 32.0, 33.3);
    std::printf("GPU-bound (GPU 32 ms): scale %.2f, %llu down\n", d.scale(),
                (unsigned long long)d.downs());
    CHECK(d.downs() > 0 && d.scale() < 1.0, "a GPU-bound song must lower the resolution");
  }

  using namespace tbrb::native::scene;
  // 6. Upscale extents: the image made at 0.9 while the controller is already at 0.95.
  {
    const uint32_t sw = ScaledSize(0.9f, 1280), sh = ScaledSize(0.9f, 720);
    SceneBlit old_way = BlitExtent(0.95f, sw, sh, 1280, 720);
    SceneBlit new_way = BlitExtent(0.9f, sw, sh, 1280, 720);
    std::printf("image %ux%u made at 0.90, scale now 0.95: old %ux%u -> %ux%u, new %ux%u -> %ux%u\n",
                sw, sh, old_way.scaled_w, old_way.scaled_h, old_way.full_w, old_way.full_h,
                new_way.scaled_w, new_way.scaled_h, new_way.full_w, new_way.full_h);
    CHECK(new_way.full_w == 1280 && new_way.full_h == 720, "must fill the 1280x720 target");
    for (int made = 13; made <= 20; ++made) {
      const float s = float(made) / 20.0f;
      SceneBlit e = BlitExtent(s, ScaledSize(s, 1280), ScaledSize(s, 720), 1280, 720);
      CHECK(e.valid && e.full_w == 1280 && e.full_h == 720, "scale %.2f: %ux%u", s, e.full_w,
            e.full_h);
    }
  }
  std::printf(failures ? "%d FAILED\n" : "all checks passed\n", failures);
  return failures ? 1 : 0;
}
