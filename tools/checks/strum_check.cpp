// strum_check: the auto strum (src/tbrb_strum.h) against a song's real chart, with a simulated
// player on the triggers layout, and a model of how Rock Band judges a strum.
//
//   c++ -std=c++20 -O2 -I src tools/checks/strum_check.cpp src/tbrb_chart.cpp -o /tmp/strum_check
//   /tmp/strum_check SONG.mid [guitar|bass] [easy|medium|hard|expert]
//
// The .mid is the song's own chart (songs/SONG/SONG.mid in your copy of the game; never in this
// repository). The player presses each note's frets on time give or take a little, a chord's frets
// a few ms apart (sometimes over 40), and often lets the button of the note before go late, as two
// hands on buttons do. The game model: a strum is judged against the nearest note within 100 ms
// (the beatmatcher's slop) not yet hit; a single note is its highest fret shown, a chord exactly its
// frets; a strum near no note, or with the wrong frets, is a wrong strum. It also counts fret changes
// the game sees without a strum (a fret appearing, or the highest fret going down to another held
// one), which Rock Band can take as a hammer-on or a pull-off of a note nobody pressed.
//
// Sustains: a note longer than 250 ms in the chart is held by the player to its end (or to the next
// note), and the game keeps it while the frets it shows still make the note and no other strum
// comes; a strum for no note, or the note's fret let go, ends it.
//
// It runs the same player through 1.1.0's test build's strum, the first final build's (Smart, as it
// was: strum at the press, every press strums), today's without a chart (Simple) and today's Smart
// (timed to the note, no strum for a press with no note), and fails if today's Smart does worse
// than the first final build anywhere, or ever shows a fret change without a strum.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <random>
#include <string>
#include <vector>

#include "tbrb_chart.h"
#include "tbrb_strum.h"
#include "strum_prev.h"

// The strum of 1.1.0's test build, as it was (src/tbrb_input.cpp before the chart), to compare.
namespace old {
struct AutoStrum {
  uint32_t frets_held = 0;
  bool active = false;
  uint32_t reads = 0;
  uint64_t until_ns = 0;
  uint64_t released_ns = 0;
  bool pending = false;
  uint64_t pending_ns = 0;
  uint32_t window_frets = 0;  // frets pressed during the window
  uint32_t tap_frets = 0;     // frets of a tap shorter than the window, shown with its strum
  uint32_t carried = 0;       // buttons already held when the window started (the note before)
};
struct StrumOut {
  bool strum = false;
  uint32_t frets = 0;  // the frets the game is shown on this read
};
uint64_t g_chord_window_ns = 40000000ull;

// Fret numbers (bit 0 green ... bit 4 orange) of a set of buttons, with the buttons of each fret.
uint32_t FretSet(uint32_t buttons, const uint32_t fret_buttons[5]) {
  uint32_t frets = 0;
  for (int f = 0; f < 5; ++f) {
    if (buttons & fret_buttons[f]) frets |= 1u << f;
  }
  return frets;
}

// Buttons still held from the note before that change what a new press plays. Rock Band reads the
// highest fret held for a single note, so a higher fret still down turns the new note into a miss;
// a chord must be exactly its frets. With the frets on two hands (L and R are different hands) the
// button of the note before is often still down when the next one is pressed, which a guitarist's
// single hand never does: from yellow (R) down to red (L), for one.
bool LeftoverMisleads(uint32_t leftover, uint32_t fresh, const uint32_t fret_buttons[5]) {
  const uint32_t new_frets = FretSet(fresh, fret_buttons);
  const uint32_t old_frets = FretSet(leftover, fret_buttons);
  if (!new_frets || !old_frets) return false;
  const int top = 31 - __builtin_clz(new_frets);
  if (old_frets >> (top + 1)) return true;           // above the new note
  return __builtin_popcount(new_frets) >= 2;          // an extra fret in a chord
}

StrumOut AutoStrumStep(AutoStrum& s, uint32_t frets_now, uint64_t now,
                       const uint32_t fret_buttons[5]) {
  const uint32_t pressed = frets_now & ~s.frets_held;
  s.frets_held = frets_now;
  if (pressed) {
    if (!s.pending) {  // a new note (or chord) starts its window, even while a strum shows
      s.pending = true;
      s.pending_ns = now;
      s.window_frets = 0;
      s.carried = frets_now & ~pressed;
    }
    s.window_frets |= pressed;
  }
  // Frets waiting for their own strum are not shown yet.
  const uint32_t hidden = s.pending ? (s.window_frets & frets_now) : 0;
  if (s.active) {
    ++s.reads;
    if (s.reads > 2 && now >= s.until_ns) {  // shown in two reads and for 30 ms
      s.active = false;
      s.tap_frets = 0;
      s.released_ns = now + 15000000ull;
      return {false, frets_now & ~hidden};  // this read shows it released
    }
    return {true, (frets_now & ~hidden) | s.tap_frets};
  }
  if (s.pending && now >= s.released_ns) {
    // Every fret of the window let go before it ended: a quick tap still strums, now, with them.
    const bool tap = (frets_now & s.window_frets) == 0;
    bool ready = tap || now - s.pending_ns >= g_chord_window_ns;
    // A button of the note before that would change this note waits up to a second window to be
    // let go: if it is, the note strums without it then; if it is still down, it was meant (a
    // chord kept from the note before) and strums with it.
    const uint32_t leftover = s.carried & frets_now & ~s.window_frets;
    if (ready && leftover && now - s.pending_ns < 2 * g_chord_window_ns &&
        LeftoverMisleads(leftover, s.window_frets, fret_buttons)) {
      ready = false;
    }
    if (ready) {
      s.pending = false;
      s.active = true;
      s.reads = 1;
      s.until_ns = now + 30000000ull;
      s.tap_frets = tap ? s.window_frets : 0;
            return {true, frets_now | s.tap_frets};
    }
  }
  return {false, frets_now & ~hidden};
}

}  // namespace old

namespace {

using tbrb::chart::Gem;
constexpr uint32_t kButtons[5] = {1u << 6, 1u << 4, 1u << 5, 1u << 7, 1u << 1};  // ZL L R ZR B
constexpr int kSustainMs = 250;  // a chart note this long or longer is held

struct Press {
  int fret;
  int down_ms;
  int up_ms;
};

struct Result {
  int gems = 0, hit = 0, wrong = 0, phantom = 0;
  int chords = 0, chords_hit = 0;
  int sustains = 0, sustains_kept = 0;  // sustained notes hit, and of them held to their end
  double single_delay = 0, chord_delay = 0;
  int singles_timed = 0, chords_timed = 0;
};

struct LookupContext {
  const std::vector<Gem>* gems;
  int* now_ms;
  int* last;
  int clock_error_ms;
};

// The first final build's lookup: the nearest note not strummed, 130 ms late to 160 ms early.
prev::Target LookupPrev(void* p) {
  auto* c = static_cast<LookupContext*>(p);
  prev::Target t;
  const double at = *c->now_ms + c->clock_error_ms;
  const auto& gems = *c->gems;
  int index = int(std::lower_bound(gems.begin(), gems.end(), at - 130,
                                   [](const Gem& g, double ms) { return g.ms < ms; }) -
                  gems.begin());
  if (index <= *c->last) index = *c->last + 1;
  if (index >= int(gems.size()) || gems[index].ms > at + 160) return t;
  if (index + 1 < int(gems.size()) && std::abs(gems[index + 1].ms - at) < std::abs(gems[index].ms - at)) {
    ++index;
  }
  t.valid = true;
  t.frets = gems[index].frets;
  t.index = index;
  return t;
}

// Today's, as src/tbrb_song_chart.cpp's TbrbChartTarget: a note near now with one of the press's
// frets, else the next note coming (400 ms), its strum 25 ms before it at the soonest.
tbrb::strum::Target LookupNow(void* p, uint32_t frets) {
  auto* c = static_cast<LookupContext*>(p);
  tbrb::strum::Target t;
  t.chart = true;
  const double at = *c->now_ms + c->clock_error_ms;
  const auto& gems = *c->gems;
  int first = int(std::lower_bound(gems.begin(), gems.end(), at - 160,
                                   [](const Gem& g, double ms) { return g.ms < ms; }) -
                  gems.begin());
  if (first <= *c->last) first = *c->last + 1;
  int best = -1;
  double best_d = 1e9;
  for (int i = first; i < int(gems.size()); ++i) {
    const double d = gems[i].ms - at;
    if (d > 400) break;
    const bool match = (gems[i].frets & frets) != 0;
    if (d <= 130) {
      if (match && std::abs(d) < best_d) {
        best = i;
        best_d = std::abs(d);
      }
      continue;
    }
    if (best < 0 && match) best = i;
    break;
  }
  if (best < 0) return t;
  t.valid = true;
  t.frets = gems[best].frets;
  t.index = best;
  const double wait = gems[best].ms - 25 - at;
  t.delay_ns = wait > 0 ? uint64_t(wait * 1e6) : 0;
  return t;
}

struct PlayerStyle {
  double timing_sd = 18, early_ms = 0;  // press time around the note: spread, and how early on average
  double chord_spread = 12;             // a chord's other frets after its first (half-normal sd)
  double late_release = 0.05;           // how often a button is let go after the next note's press
  double prefret = 0;                   // after a sustain: how often the next note's frets go down early
};

std::vector<Press> Player(const std::vector<Gem>& gems, unsigned seed, const PlayerStyle& st) {
  std::mt19937 rng(seed);
  std::normal_distribution<double> timing(-st.early_ms, st.timing_sd);
  std::normal_distribution<double> spread(0.0, st.chord_spread);
  std::uniform_real_distribution<double> u(0.0, 1.0);
  // When each note is pressed: around its time, or early after a sustain (a fret put down while the
  // sustain is still held, not the same fret).
  std::vector<int> at(gems.size());
  bool prefret_next = false;
  for (size_t i = 0; i < gems.size(); ++i) {
    at[i] = gems[i].ms + int(timing(rng));
    const bool sustain_before = i > 0 && gems[i - 1].end_ms - gems[i - 1].ms >= kSustainMs;
    if (prefret_next && sustain_before && !(gems[i].frets & gems[i - 1].frets)) {
      at[i] = gems[i].ms - 150 - int(u(rng) * 200);
    }
    if (i > 0) at[i] = std::max(at[i], at[i - 1] + 15);  // in order
    prefret_next = gems[i].end_ms - gems[i].ms >= kSustainMs && u(rng) < st.prefret;
  }
  std::vector<Press> presses;
  for (size_t i = 0; i < gems.size(); ++i) {
    const int next = i + 1 < gems.size() ? at[i + 1] : at[i] + 400;
    const bool sustain = gems[i].end_ms - gems[i].ms >= kSustainMs;
    bool first = true;
    for (int f = 0; f < 5; ++f) {
      if (!(gems[i].frets & (1 << f))) continue;
      const int down = at[i] + (first ? 0 : int(std::abs(spread(rng))));
      first = false;
      // Let go about when the next note is pressed; sometimes late (the other hand already on the
      // next button), never after this button is pressed again. A sustain is held to its end.
      int up = std::max(down + 30, next - 15);
      if (sustain) {  // held to its end, also over the next note's frets put down early
        up = std::max(down + 30, gems[i].end_ms + 20);
        if (i + 1 < gems.size()) up = std::min(up, gems[i + 1].ms + 30);
      }
      if (u(rng) < st.late_release) up = std::max(up, next + int(u(rng) * 70));
      if (i + 1 < gems.size() && (gems[i + 1].frets & (1 << f))) up = std::min(up, next - 10);
      presses.push_back({f, down, std::max(up, down + 5)});
    }
  }
  return presses;
}

// mode 0: 1.1.0's test build; 1: the first final build (Smart); 2: today without a chart (Simple);
// 3: today, Smart.
Result Run(const std::vector<Gem>& gems, const std::vector<Press>& presses, int mode,
           int clock_error_ms) {
  old::AutoStrum old_state;
  Result r;
  r.gems = int(gems.size());
  std::vector<bool> judged(gems.size(), false);
  tbrb::strum::State state;
  tbrb::strum::Settings settings;
  prev::State prev_state;
  prev::Settings prev_settings;
  int now = 0, last = -1;
  LookupContext ctx{&gems, &now, &last, clock_error_ms};
  const int end = gems.back().end_ms + 1000;
  bool strum_was = false;
  uint32_t shown_was = 0;
  int sustain = -1;  // the sustained note being held, if any
  // When each note's first fret went down, for the delay.
  std::vector<int> first_down(gems.size(), 1 << 30);
  {
    size_t p = 0;
    for (size_t i = 0; i < gems.size(); ++i) {
      for (int k = 0; k < __builtin_popcount(gems[i].frets) && p < presses.size(); ++k, ++p) {
        first_down[i] = std::min(first_down[i], presses[p].down_ms);
      }
    }
  }
  for (now = gems.front().ms - 500; now < end; ++now) {
    uint32_t held = 0;
    for (const Press& p : presses) {
      if (p.down_ms <= now && now < p.up_ms) held |= kButtons[p.fret];
    }
    bool strum = false, by_chart = false, started = false;
    uint32_t buttons = 0;
    int target = -1;
    if (mode == 0) {
      const old::StrumOut o = old::AutoStrumStep(old_state, held, uint64_t(now) * 1000000ull, kButtons);
      strum = o.strum;
      buttons = o.frets;
    } else if (mode == 1) {
      const prev::Out o = prev::Step(prev_state, held, uint64_t(now) * 1000000ull, kButtons,
                                     prev_settings, LookupPrev, &ctx);
      strum = o.strum, buttons = o.buttons, started = o.started, by_chart = o.by_chart;
      target = o.target_index;
    } else {
      const tbrb::strum::Out o = tbrb::strum::Step(state, held, uint64_t(now) * 1000000ull, kButtons,
                                                   settings, mode == 3 ? LookupNow : nullptr, &ctx);
      strum = o.strum, buttons = o.buttons, started = o.started, by_chart = o.by_chart;
      target = o.target_index;
    }
    if (started && by_chart) last = std::max(last, target);
    {
      static const char* from = std::getenv("STRUM_TRACE_FROM");
      static const char* to = std::getenv("STRUM_TRACE_TO");
      static uint32_t trace_held = ~0u, trace_buttons = ~0u;
      static bool trace_strum = false;
      if (mode == 3 && from && to && now >= std::atoi(from) && now <= std::atoi(to) &&
          (held != trace_held || buttons != trace_buttons || strum != trace_strum)) {
        std::printf("    t=%d held %x -> game %x%s%s (pending %d target %d frets %x not_before %llu)\n", now,
                    tbrb::strum::FretSet(held, kButtons), tbrb::strum::FretSet(buttons, kButtons),
                    strum ? " STRUM" : "", started ? " started" : "", state.pending, state.target.index,
                    state.target.frets, (unsigned long long)(state.not_before_ns / 1000000ull));
      }
      trace_held = held, trace_buttons = buttons, trace_strum = strum;
    }
    const uint32_t frets = tbrb::strum::FretSet(buttons, kButtons);
    // A fret that appears without a strum (a hammer-on to the game), or the highest fret going down
    // to another held one (a pull-off).
    if (!strum && (frets & ~shown_was)) ++r.phantom;
    if (!strum && frets && shown_was && (31 - __builtin_clz(frets)) < (31 - __builtin_clz(shown_was))) {
      ++r.phantom;
    }
    // The sustain being held: kept while its frets show and no other strum comes.
    if (sustain >= 0) {
      const Gem& g = gems[sustain];
      const bool done = now >= g.end_ms - 100;
      bool still;
      if (__builtin_popcount(g.frets) == 1) {
        still = frets && (31 - __builtin_clz(frets)) == __builtin_ctz(g.frets);
      } else {
        still = (frets & g.frets) == g.frets;
      }
      if (done) {
        ++r.sustains_kept;
        sustain = -1;
      } else if (!still || (strum && !strum_was)) {
        sustain = -1;  // let go, or another strum: the sustain ends early
      }
    }
    if (strum && !strum_was) {
      // The game judges this strum.
      int best = -1;
      for (size_t i = 0; i < gems.size(); ++i) {
        if (judged[i] || std::abs(gems[i].ms - now) > 100) continue;
        if (best < 0 || std::abs(gems[i].ms - now) < std::abs(gems[best].ms - now)) best = int(i);
      }
      bool ok = false;
      if (best >= 0) {
        const uint8_t want = gems[best].frets;
        if (__builtin_popcount(want) == 1) {
          ok = frets && (31 - __builtin_clz(frets)) == __builtin_ctz(want);
        } else {
          ok = frets == want;
        }
      }
      if (ok) {
        judged[best] = true;
        ++r.hit;
        const int delay = now - first_down[best];
        if (__builtin_popcount(gems[best].frets) == 1) {
          r.single_delay += delay;
          ++r.singles_timed;
        } else {
          r.chord_delay += delay;
          ++r.chords_timed;
          ++r.chords_hit;
        }
        if (gems[best].end_ms - gems[best].ms >= kSustainMs) {
          ++r.sustains;
          sustain = best;
        }
      } else {
        ++r.wrong;
        static int shown_debug = 0;
        if (std::getenv("STRUM_DEBUG") && mode == 3 && shown_debug < 15) {
          ++shown_debug;
          std::printf("    wrong: at %d frets %x target %d; nearest unjudged %d at %d frets %x\n", now, frets,
                      target, best, best >= 0 ? gems[best].ms : -1, best >= 0 ? gems[best].frets : 0);
        }
      }
    }
    strum_was = strum;
    shown_was = frets;
  }
  for (const Gem& g : gems) r.chords += __builtin_popcount(g.frets) > 1;
  if (std::getenv("STRUM_DEBUG") && mode == 3) {
    int shown = 0;
    for (size_t i = 0; i < gems.size() && shown < 15; ++i) {
      if (judged[i]) continue;
      ++shown;
      std::printf("    missed note %zu at %d frets %x (first press %d)\n", i, gems[i].ms, gems[i].frets,
                  first_down[i]);
    }
  }
  return r;
}

void Print(const char* name, const Result& r) {
  std::printf("  %-24s hit %5.1f%% (%d/%d), chords %5.1f%%, wrong strums %d, sustains held %d/%d, "
              "fret changes without a strum %d, delay single %.0f ms chord %.0f ms\n",
              name, 100.0 * r.hit / r.gems, r.hit, r.gems, r.chords ? 100.0 * r.chords_hit / r.chords : 100.0,
              r.wrong, r.sustains_kept, r.sustains, r.phantom,
              r.singles_timed ? r.single_delay / r.singles_timed : 0.0,
              r.chords_timed ? r.chord_delay / r.chords_timed : 0.0);
}

void Add(Result& t, const Result& x) {
  t.gems += x.gems; t.hit += x.hit; t.wrong += x.wrong; t.phantom += x.phantom;
  t.chords += x.chords; t.chords_hit += x.chords_hit;
  t.sustains += x.sustains; t.sustains_kept += x.sustains_kept;
  t.single_delay += x.single_delay; t.chord_delay += x.chord_delay;
  t.singles_timed += x.singles_timed; t.chords_timed += x.chords_timed;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) {
    std::fprintf(stderr, "usage: %s SONG.mid [guitar|bass] [easy|medium|hard|expert]\n", argv[0]);
    return 2;
  }
  std::ifstream f(argv[1], std::ios::binary);
  std::vector<uint8_t> midi((std::istreambuf_iterator<char>(f)), {});
  const std::string part = argc > 2 ? argv[2] : "guitar";
  const std::string diff = argc > 3 ? argv[3] : "expert";
  std::vector<Gem> gems;
  std::string error;
  if (!tbrb::chart::Parse(midi.data(), midi.size(), part, tbrb::chart::DifficultyIndex(diff), &gems,
                          &error)) {
    std::fprintf(stderr, "%s: %s\n", argv[1], error.c_str());
    return 2;
  }
  int sustained = 0;
  for (const Gem& g : gems) sustained += g.end_ms - g.ms >= kSustainMs;
  std::printf("%s %s %s: %zu notes, %d sustained\n", argv[1], part.c_str(), diff.c_str(), gems.size(),
              sustained);
  bool good = true;
  struct Case {
    const char* what;
    PlayerStyle style;
    int clock_error;
  } cases[] = {
      {"tidy player", {18, 0, 12, 0.05, 0}, 0},
      {"uneven chords", {18, 0, 35, 0.10, 0}, 0},
      {"late releases", {18, 0, 20, 0.45, 0}, 0},
      {"presses early", {25, 60, 20, 0.10, 0}, 0},
      {"early frets over sustains", {18, 0, 20, 0.10, 0.6}, 0},
      {"clock 40 ms off", {18, 0, 25, 0.25, 0.3}, 40},
      {"clock 40 ms off, -", {18, 0, 25, 0.25, 0.3}, -40},
  };
  for (const Case& c : cases) {
    Result totals[4];
    for (unsigned seed = 1; seed <= 6; ++seed) {
      const auto presses = Player(gems, seed, c.style);
      for (int mode = 0; mode < 4; ++mode) Add(totals[mode], Run(gems, presses, mode, c.clock_error));
    }
    std::printf(" %s:\n", c.what);
    Print("1.1.0 test build", totals[0]);
    Print("first final build", totals[1]);
    Print("now, Simple (no chart)", totals[2]);
    Print("now, Smart", totals[3]);
    const Result& prev = totals[1];
    const Result& now = totals[3];
    // Worse by more than one note in a thousand (the same player, so beyond chance), any fret change
    // the game sees without a strum, or fewer sustains held: a failure.
    if (now.hit < prev.hit - now.gems / 1000 || now.phantom > 0 || now.sustains_kept * 1.0 / std::max(1, now.sustains) <
                                                     prev.sustains_kept * 1.0 / std::max(1, prev.sustains) - 0.01) {
      good = false;
    }
  }
  std::printf("%s\n", good ? "PASS" : "FAIL");
  return good ? 0 : 1;
}
