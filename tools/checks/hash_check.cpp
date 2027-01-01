// SPDX-License-Identifier: GPL-3.0-or-later
//
// How late the renderer notices that the game has put other data in memory it already knew
// (src/native/native_hash.h), for data looked up every frame, every second frame (a stage drawn at
// half rate), every third, in bursts, and after a gap. Also what the checks cost.
//
//   c++ -std=c++20 -O2 -DXXH_INLINE_ALL -I src/native -I XXHASH tools/checks/hash_check.cpp
//
// With -DOLD_HASH_H='"path"' it runs an earlier native_hash.h through the same cases.
#ifdef OLD_HASH_H
#include OLD_HASH_H
#else
#include "native_hash.h"
#endif

#include <cstdio>
#include <cstring>

using tbrb::native::ChangeDetector;

namespace {
struct Case {
  const char* name;
  bool (*looked)(uint64_t frame);
};
const Case kCases[] = {
    {"every frame", [](uint64_t) { return true; }},
    {"even frames", [](uint64_t f) { return f % 2 == 0; }},
    {"odd frames", [](uint64_t f) { return f % 2 == 1; }},
    {"every third", [](uint64_t f) { return f % 3 == 1; }},
    {"every fourth", [](uint64_t f) { return f % 4 == 3; }},
    {"every 8th", [](uint64_t f) { return f % 8 == 5; }},
    {"shots of 40, 90 apart", [](uint64_t f) { return f % 130 < 40; }},
};
}  // namespace

int main() {
  bool ok = true;
  std::vector<uint8_t> old_data(64 * 1024), new_data, tiny;
  for (size_t i = 0; i < old_data.size(); ++i) old_data[i] = uint8_t(i * 7 + (i >> 8));
  new_data = old_data;
  for (auto& b : new_data) b ^= 0x5A;  // another picture
  tiny = old_data;
  tiny[40000] ^= 1;  // a change the samples cannot see
  for (int kind = 0; kind < 2; ++kind) {
    const auto& after = kind ? tiny : new_data;
    std::printf("%s\n", kind ? "one byte changed:" : "another picture in the same memory:");
    for (const Case& c : kCases) {
      int worst = 0, never = 0, runs = 0;
      uint64_t bytes = 0, looks = 0;
      for (uint64_t stagger = 0; stagger < 64; ++stagger) {
        for (uint64_t change = 600; change < 616; ++change) {
          ChangeDetector d;
          uint64_t before = 0;
          int stale = 0;
          bool seen = false;
          for (uint64_t f = 1; f < change + 600; ++f) {
            if (!c.looked(f)) continue;
            const auto& now = f < change ? old_data : after;
            ++looks;
            const uint64_t h = d.Check(now.data(), now.size(), f, stagger, bytes);
            if (f < change) {
              before = h;
            } else if (h == before) {
              ++stale;
            } else {
              seen = true;
              break;
            }
          }
          ++runs;
          if (!seen) ++never;
          else worst = std::max(worst, stale);
        }
      }
      const bool fine = never == 0 && worst <= 16;
      ok = ok && fine;
      std::printf("  %-22s shown wrong at most %2d looks, never noticed in %4d of %d; %.1f KB read a look %s\n",
                  c.name, worst, never, runs, double(bytes) / 1024.0 / double(looks), fine ? "" : "<-- WRONG");
    }
  }
  std::printf("%s\n", ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}
