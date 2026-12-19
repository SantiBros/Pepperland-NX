// Auto strum (tbrb_auto_strum), per player: the strum Rock Band needs, made from the fret presses.
// Plain C++ without the SDK, so tools/checks/strum_check.cpp runs it against real charts on a PC.
//
// Rock Band counts a guitar note when the strum bar moves while the frets are held: a single note
// is its fret (lower frets may be held too, higher ones make it wrong) and a chord is exactly its
// frets. On a controller the frets are buttons under two hands, and with auto strum pressing a fret
// is the strum. So the port decides when the strum happens and which frets the game sees with it:
//
// - With the song's chart (tbrb_chart.h) and the song's time, the press is matched to the note it
//   is for (the nearest note not yet strummed). A single note strums at once when its fret is
//   pressed. A chord strums as soon as all its frets are down (two thumbs never land on the same
//   millisecond), or after the chord limit with the ones that are. A button still down from the note
//   before that is not part of the new note is left out (a guitarist lifts that finger; two hands on
//   buttons often don't), so it cannot turn the note into a wrong one.
// - Without a chart (menus, or a press that matches no note): the press waits the chord window
//   (tbrb_chord_window_ms) for the other frets of a chord, as up to 1.1.0's test build.
//
// The game only sees frets with their strum: a new press is hidden until its strum, and between
// strums it sees the frets of the last strum that are still held (a sustain), until the highest of
// them is let go: then none, so letting go of a chord fret by fret never shows a lower fret alone.
// A press, a release or a button that was left out never shows the game a new fret by itself, so
// the game cannot take it as a hammer-on or a pull-off (a note "played" that wasn't pressed, then
// the real press counted as an extra strum).
// The strum shows in at least two reads and for 30 ms, then rests 15 ms, so the next press is a new
// strum. A press while a strum shows is the next note: it waits for its own strum.
#pragma once
// tools/checks: the auto strum of 1.1.0's first final build (src/tbrb_strum.h as it was), to compare.

#include <cstdint>

namespace prev {

// The note a press is for, from the chart (fret numbers: bit 0 green ... bit 4 orange).
struct Target {
  bool valid = false;
  uint8_t frets = 0;
  int index = -1;  // the note's place in the chart, given back with the strum
};
using TargetFn = Target (*)(void* context);

struct State {
  uint32_t held = 0;           // fret buttons down on the last read
  uint32_t shown = 0;          // the last strum's buttons, shown while held
  bool active = false;         // a strum is showing
  uint32_t reads = 0;
  uint64_t until_ns = 0;
  uint64_t rest_until_ns = 0;  // after a strum, the next one waits until then
  uint32_t strum_buttons = 0;  // what the showing strum shows (held since it started)
  uint32_t tap_buttons = 0;    // buttons of a tap (released before the strum), shown with it
  bool pending = false;        // a press waits for its strum
  uint64_t pending_ns = 0;
  uint32_t window = 0;         // buttons pressed since the press that started the wait
  uint32_t carried = 0;        // buttons already down then (from the note before)
  Target target;               // the note the press is for, when the chart says
};

struct Settings {
  uint64_t window_ns = 40000000ull;       // without a chart: the wait for a chord's other frets
  uint64_t chord_limit_ns = 90000000ull;  // with a chart: the longest a chord waits for its frets
};

struct Out {
  bool strum = false;
  uint32_t buttons = 0;     // fret buttons the game sees on this read
  bool started = false;     // a strum started on this read
  uint32_t strummed = 0;    // its buttons
  int target_index = -1;    // the chart note it was for, or -1
  bool by_chart = false;    // the chart decided it
};

// Fret numbers of a set of buttons.
inline uint32_t FretSet(uint32_t buttons, const uint32_t fret_buttons[5]) {
  uint32_t frets = 0;
  for (int f = 0; f < 5; ++f) {
    if (buttons & fret_buttons[f]) frets |= 1u << f;
  }
  return frets;
}

// The buttons of a set of fret numbers.
inline uint32_t ButtonsOf(uint32_t frets, const uint32_t fret_buttons[5]) {
  uint32_t buttons = 0;
  for (int f = 0; f < 5; ++f) {
    if (frets & (1u << f)) buttons |= fret_buttons[f];
  }
  return buttons;
}

// What is still shown of `shown` with `held` down: the buttons still held, or nothing when the
// highest of them was let go while lower ones are still down (the game would take the lower fret as
// a pull-off: a note nobody pressed).
inline uint32_t StillShown(uint32_t shown, uint32_t held, const uint32_t fret_buttons[5]) {
  const uint32_t kept = shown & held;
  const uint32_t before = FretSet(shown, fret_buttons), after = FretSet(kept, fret_buttons);
  if (after && __builtin_clz(after) > __builtin_clz(before)) return 0;
  return kept;
}

// Without a chart: a button still down from the note before that would change the new one (a fret
// above a single note, or an extra fret in a chord).
inline bool LeftoverMisleads(uint32_t leftover, uint32_t fresh, const uint32_t fret_buttons[5]) {
  const uint32_t new_frets = FretSet(fresh, fret_buttons);
  const uint32_t old_frets = FretSet(leftover, fret_buttons);
  if (!new_frets || !old_frets) return false;
  const int top = 31 - __builtin_clz(new_frets);
  if (old_frets >> (top + 1)) return true;
  return __builtin_popcount(new_frets) >= 2;
}

// One read. `held` are the fret buttons down now; `lookup` (may be null) gives the note a new press
// is for.
inline Out Step(State& s, uint32_t held, uint64_t now, const uint32_t fret_buttons[5],
                const Settings& settings, TargetFn lookup, void* context) {
  const uint32_t pressed = held & ~s.held;
  s.held = held;
  if (pressed) {
    if (!s.pending) {  // a new note (or chord) starts its wait, even while a strum shows
      s.pending = true;
      s.pending_ns = now;
      s.window = 0;
      s.carried = held & ~pressed;
      s.target = lookup ? lookup(context) : Target{};
    }
    s.window |= pressed;
  }
  // A button let go leaves the strum's frets for good (pressed again, it is a new note).
  s.shown = StillShown(s.shown, held, fret_buttons);
  s.strum_buttons = StillShown(s.strum_buttons, held, fret_buttons);
  if (s.active) {
    ++s.reads;
    if (s.reads > 2 && now >= s.until_ns) {  // shown in two reads and for 30 ms
      s.active = false;
      s.rest_until_ns = now + 15000000ull;
      s.shown = StillShown(s.strum_buttons | s.tap_buttons, held, fret_buttons);  // a tap is let go
      s.tap_buttons = 0;
      return {false, s.shown};
    }
    return {true, s.strum_buttons | s.tap_buttons};
  }
  if (s.pending && now >= s.rest_until_ns) {
    const bool tap = (s.window & held) == 0;  // every press of the wait let go: strum now with them
    bool ready = false;
    bool by_chart = false;
    uint32_t buttons = 0;
    if (s.target.valid) {
      const uint32_t want = s.target.frets;
      const uint32_t fresh = FretSet(s.window, fret_buttons);
      const uint32_t kept = FretSet(s.carried & held, fret_buttons) & want;  // held from before, wanted
      if (fresh & want) {
        by_chart = true;
        if (__builtin_popcount(want) <= 1) {
          ready = true;  // a single note: its fret is down
        } else {
          ready = tap || ((fresh | kept) & want) == want || now - s.pending_ns >= settings.chord_limit_ns;
        }
        buttons = s.window | (s.carried & held & ButtonsOf(kept, fret_buttons));
      }
    }
    if (!by_chart) {
      ready = tap || now - s.pending_ns >= settings.window_ns;
      // A button of the note before that would change this note waits up to a second window to be
      // let go: if it is, the note strums without it; if it is still down, it strums with it.
      const uint32_t leftover = s.carried & held & ~s.window;
      if (ready && leftover && now - s.pending_ns < 2 * settings.window_ns &&
          LeftoverMisleads(leftover, s.window, fret_buttons)) {
        ready = false;
      }
      buttons = held | s.window;
    }
    if (ready) {
      s.pending = false;
      s.active = true;
      s.reads = 1;
      s.until_ns = now + 30000000ull;
      s.strum_buttons = buttons & held;
      s.tap_buttons = tap ? s.window : 0;
      Out out;
      out.strum = true;
      out.buttons = (buttons & held) | s.tap_buttons;
      out.started = true;
      out.strummed = buttons;
      out.by_chart = by_chart;
      out.target_index = by_chart ? s.target.index : -1;
      return out;
    }
  }
  return {false, s.shown};
}

}  // namespace prev
