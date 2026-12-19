// Auto strum (tbrb_auto_strum), per player: the strum Rock Band needs, made from the fret presses.
// Plain C++ without the SDK, so tools/checks/strum_check.cpp runs it against real charts on a PC.
//
// Rock Band counts a guitar note when the strum bar moves while the frets are held: a single note
// is its fret (lower frets may be held too, higher ones make it wrong) and a chord is exactly its
// frets. A sustain lasts while its frets stay held and no other strum comes. On a controller the
// frets are buttons under two hands, and with auto strum pressing a fret is the strum. So the port
// decides when the strum happens and which frets the game sees with it:
//
// - With the song's chart (tbrb_chart.h) and the song's time ("Smart"), a press is for the next
//   note that has one of its frets: a note near now (up to 130 ms either side), or else the next
//   note coming, up to 400 ms ahead (a fret put down early, often while a sustain is still held).
//   The strum comes when the note's frets are down, and not before the note's time (less 25 ms): a
//   press made early strums on the note instead of before it, where the game took it as a miss. A
//   chord strums as soon as all its frets are down (two thumbs never land on the same millisecond),
//   or the chord limit after its first fret (and its time) with the ones that are. A button still
//   down from the note before that is not part of the new note is left out (a guitarist lifts that
//   finger; two hands on buttons often don't), so it cannot turn the note into a wrong one.
//   A press that is for no note does not strum: the game would take that strum as a miss and, over
//   a sustain, end the sustain. It keeps looking for its note for a second (a fret put down long
//   before its note), then gives up. While a note waits for its time, a press for another note
//   strums the waiting one at once (quick notes stay in order).
// - Without a chart (menus, Simple, no song time): the press waits the chord window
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

#include <cstdint>

namespace tbrb::strum {

// The note a press is for, from the chart (fret numbers: bit 0 green ... bit 4 orange).
struct Target {
  bool valid = false;
  uint8_t frets = 0;
  int index = -1;          // the note's place in the chart, given back with the strum
  bool chart = false;      // the chart is in use: a press for no note does not strum
  uint64_t delay_ns = 0;   // how long from the lookup until the strum may come (the note's time)
};
// `frets`: the fret numbers of the press it is for.
using TargetFn = Target (*)(void* context, uint32_t frets);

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
  uint64_t not_before_ns = 0;  // the note's time: its strum does not come before
  uint64_t looked_ns = 0;      // the last lookup of a press with no note yet
  uint32_t queued = 0;         // a press for the next note, made as a waiting note strummed
  uint8_t missing = 0;         // a chord strummed at its limit: the frets it was still waiting for,
  uint64_t missing_ns = 0;     // and when
  uint32_t dropped = 0;        // presses for no note that gave up (for the log)
};

struct Settings {
  uint64_t window_ns = 40000000ull;       // without a chart: the wait for a chord's other frets
  uint64_t chord_limit_ns = 90000000ull;  // with a chart: the longest a chord waits for its frets
  uint64_t look_ns = 1000000000ull;       // with a chart: how long a press with no note looks for one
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

// A new wait, for the buttons just pressed.
inline void BeginWait(State& s, uint32_t pressed, uint32_t held, uint64_t now,
                      const uint32_t fret_buttons[5], TargetFn lookup, void* context) {
  s.pending = true;
  s.pending_ns = now;
  s.window = pressed;
  s.carried = held & ~pressed;
  s.target = lookup ? lookup(context, FretSet(pressed, fret_buttons)) : Target{};
  s.looked_ns = now;
  s.not_before_ns = now + s.target.delay_ns;
}

// The strum starts now, showing `buttons`.
inline Out StartStrum(State& s, uint32_t buttons, uint32_t held, bool tap, bool by_chart,
                      uint64_t now, const uint32_t fret_buttons[5]) {
  s.pending = false;
  s.missing = by_chart ? uint8_t(s.target.frets & ~FretSet(buttons, fret_buttons)) : 0;
  s.missing_ns = now;
  s.active = true;
  s.reads = 1;
  s.until_ns = now + 30000000ull;
  s.strum_buttons = buttons & held;
  s.tap_buttons = tap ? (s.window & buttons) : 0;
  Out out;
  out.strum = true;
  out.buttons = s.strum_buttons | s.tap_buttons;
  out.started = true;
  out.strummed = buttons;
  out.by_chart = by_chart;
  out.target_index = by_chart ? s.target.index : -1;
  return out;
}

// The buttons a strum by the chart shows: the presses of its wait that are still down (or all of
// them for a tap), and the buttons held from before that the note wants.
inline uint32_t ChartButtons(const State& s, uint32_t held, bool tap, const uint32_t fret_buttons[5]) {
  const uint32_t want = s.target.frets;
  const uint32_t kept = FretSet(s.carried & held, fret_buttons) & want;
  return (tap ? s.window : (s.window & held)) | (s.carried & held & ButtonsOf(kept, fret_buttons));
}

// One read. `held` are the fret buttons down now; `lookup` (may be null) gives the note a press is
// for.
inline Out Step(State& s, uint32_t held, uint64_t now, const uint32_t fret_buttons[5],
                const Settings& settings, TargetFn lookup, void* context) {
  uint32_t pressed = held & ~s.held;
  s.held = held;
  // A press for another note while a note waits for its time. Long before that time, the presses
  // together may be a chord for a later note: if the chart has one with all of them, that is the
  // note. Otherwise (and near its time) the waiting note strums now, without the new press, which
  // waits for its own strum.
  if (pressed && s.pending && !s.active && s.target.valid && now < s.not_before_ns &&
      (FretSet(pressed, fret_buttons) & ~s.target.frets)) {
    const uint32_t together = FretSet((s.window & held) | pressed, fret_buttons);
    if (lookup && now + 40000000ull < s.not_before_ns) {
      const Target t = lookup(context, together);
      if (t.valid && (together & ~t.frets) == 0) {
        s.target = t;
        s.not_before_ns = now + t.delay_ns;
        s.window |= pressed;
        pressed = 0;
      }
    }
  }
  if (pressed && s.pending && !s.active && s.target.valid && now < s.not_before_ns &&
      (FretSet(pressed, fret_buttons) & ~s.target.frets)) {
    const bool tap = (s.window & held & ~pressed) == 0;
    const uint32_t buttons = ChartButtons(s, held & ~pressed, tap, fret_buttons);
    if (FretSet(buttons, fret_buttons) & s.target.frets) {
      Out out = StartStrum(s, buttons, held & ~pressed, tap, true, now, fret_buttons);
      s.queued = pressed;
      s.strum_buttons &= ~pressed;
      return out;
    }
  }
  if (s.queued && !s.pending) {  // the press that came while a note waited
    pressed |= s.queued & held;
    s.queued = 0;
  }
  // A fret of a chord that strummed at its limit without it, coming just after: still that
  // chord's, not a press for the next note (it would take the next note too early).
  if (pressed && !s.pending && s.missing && now - s.missing_ns < 100000000ull &&
      (FretSet(pressed, fret_buttons) & ~s.missing) == 0) {
    s.missing &= uint8_t(~FretSet(pressed, fret_buttons));
    pressed = 0;
  }
  if (pressed) {
    if (!s.pending) {  // a new note (or chord) starts its wait, even while a strum shows
      BeginWait(s, pressed, held, now, fret_buttons, lookup, context);
    } else {
      s.window |= pressed;
    }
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
    // A press for no note yet: look again now and then (its note may come into reach).
    if (lookup && s.target.chart && !s.target.valid && now - s.looked_ns >= 8000000ull) {
      s.looked_ns = now;
      const Target t = lookup(context, FretSet(s.window & held, fret_buttons));
      if (t.valid) {
        s.target = t;
        s.not_before_ns = now + t.delay_ns;
      }
    }
    const bool tap = (s.window & held) == 0;  // every press of the wait let go: strum with them
    if (s.target.valid) {
      const uint32_t want = s.target.frets;
      const uint32_t fresh = FretSet(tap ? s.window : (s.window & held), fret_buttons);
      const uint32_t kept = FretSet(s.carried & held, fret_buttons) & want;
      if (now >= s.not_before_ns) {
        const uint64_t from = s.pending_ns > s.not_before_ns ? s.pending_ns : s.not_before_ns;
        const bool all = ((fresh | kept) & want) == want;
        const bool ready = __builtin_popcount(want) <= 1 ? (fresh & want) != 0
                                                         : (all || tap || now - from >= settings.chord_limit_ns);
        if (ready && (fresh & want)) {
          return StartStrum(s, ChartButtons(s, held, tap, fret_buttons), held, tap, true, now, fret_buttons);
        }
        if (!(fresh & want) && (tap || (s.window & held) == 0)) {
          s.pending = false;  // its frets let go before their note: nothing to strum
          ++s.dropped;
        }
      }
      return {false, s.shown};
    }
    if (s.target.chart) {
      // For no note: no strum. Given up after a while, or when its buttons are let go.
      if (tap || now - s.pending_ns >= settings.look_ns) {
        s.pending = false;
        ++s.dropped;
      }
      return {false, s.shown};
    }
    bool ready = tap || now - s.pending_ns >= settings.window_ns;
    // A button of the note before that would change this note waits up to a second window to be
    // let go: if it is, the note strums without it; if it is still down, it strums with it.
    const uint32_t leftover = s.carried & held & ~s.window;
    if (ready && leftover && now - s.pending_ns < 2 * settings.window_ns &&
        LeftoverMisleads(leftover, s.window, fret_buttons)) {
      ready = false;
    }
    if (ready) return StartStrum(s, held | s.window, held, tap, false, now, fret_buttons);
  }
  return {false, s.shown};
}

}  // namespace tbrb::strum
