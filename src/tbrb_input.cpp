// Which instrument each controller is, and the guitar's buttons.
//
// The game decides what a controller is from XINPUT_CAPABILITIES.SubType: 6 guitar, 11 bass, 8 drum
// kit; anything else is a plain gamepad, which the game only accepts as a vocalist and then asks for
// a microphone (found by the Linux port of this game, its KI-9). Joy-Con and the Pro Controller are
// plain gamepads, so by default every player is presented as a guitar.
//
// The SDK's XamInputGetCapabilities is wrapped at link time (--wrap, see cmake/switch.cmake): this
// calls the real one and rewrites the subtype byte. GetState/SetState are serialized with the same
// mutex, because the game polls input from its own thread while the SDK refreshes its device list.
//
// The game reads a guitar as an Xbox 360 Rock Band guitar: green A, red B, yellow Y, blue X, orange
// LB, strum on the D-pad, overdrive on Back, whammy on the right stick X axis, which rests at -32768
// (the PC port of this game, src/physical_input.cpp). The SDK gives each Switch button the Xbox
// button with its letter; GetState is rewritten here for guitar and bass players:
//
//   tbrb_controls = "triggers" (default): ZL green, L red, R yellow, ZR blue, B orange, as Guitar
//     Hero played with a PS2 pad (L2 L1 R1 R2 and the bottom face button). A is green too and Y red
//     too, for the menus; X and Minus overdrive; D-pad strums.
//   "original": the Switch letters as the Xbox ones (A green, B red, Y yellow, X blue, L orange).
//   "custom": the tbrb_map_* settings, chosen in Settings > Controls > Button Mapping by pressing the
//     button (TbrbCaptureStart below) or in tbrb.toml. A and Y, when no action uses them, are green
//     and red too, as in "triggers"; when A is a fret button, it still selects (green, no strum) in
//     menus, as B goes back there (tbrb_menu_back_b).
//
// Auto strum (tbrb_auto_strum): Rock Band only counts a note when the strum bar moves while the frets
// are held. Guitar Hero on the PS2 with a pad had no strum: pressing the fret on time was the note.
// With auto strum, pressing one of the fret buttons (the shoulder buttons and B in "triggers"; not A
// and Y, which the menus use) also sends a short strum. In menus that strum moves the cursor, so
// use A, Y and the D-pad there.
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <mutex>

#include "tbrb_usb_instruments.h"
#include "tbrb_strum.h"
#include <string>
#include <string_view>

#include <rex/cvar.h>
#include <rex/ui/keybinds.h>
#include <rex/logging.h>
#include <rex/ppc/context.h>
#include <rex/ppc/func.h>

#ifdef __SWITCH__
#include <switch.h>
#endif

// Settings shown in the settings overlay (F4, opened with Minus+Plus and a D-pad direction): the
// text before '|' is the label there, the rest the explanation.
REXCVAR_DEFINE_STRING(tbrb_instruments, "guitar", "TBRB/Gameplay",
                      "Instrument|Instrument of each controller, comma-separated per player: "
                      "guitar, bass, drums or gamepad (vocalist, needs a microphone). Missing "
                      "entries repeat the last one. Takes effect at once (SETTINGS > CONTROLS > "
                      "Instrument also tells the game)");

REXCVAR_DEFINE_STRING(tbrb_controls, "triggers", "TBRB/Controls",
                      "Layout|triggers: ZL green, L red, R yellow, ZR blue, B orange (Guitar Hero "
                      "on PS2). original: the Switch letters as the Xbox ones. custom: the buttons "
                      "chosen below")
    .allowed({"triggers", "original", "custom"});
REXCVAR_DEFINE_BOOL(tbrb_auto_strum, true, "TBRB/Gameplay",
                    "Fret buttons strum|Pressing a fret button also strums, so a note counts "
                    "without the D-pad (Guitar Hero on PS2). Off: hold the frets and strum with "
                    "D-pad up/down, as on the guitar");
float TbrbEmulateFps();
bool TbrbInSong();
bool TbrbSongStateKnown();
bool TbrbSongMenu();
double TbrbSongNowMs();
tbrb::strum::Target TbrbChartTarget(int pad, uint32_t frets);  // tbrb_song_chart.cpp
void TbrbChartNoNote(int pad);
void TbrbChartStrummed(int pad, const tbrb::strum::Out& out, uint8_t target_frets,
                       uint32_t strummed_frets);
REXCVAR_DECLARE(bool, tbrb_chart_strum);
REXCVAR_DECLARE(uint32_t, tbrb_chord_limit_ms);
std::string TbrbLayoutButton(int action);
bool TbrbSongStateKnown();
void TbrbRumbleStrum(int pad);
uint64_t TbrbGameFrames();
uint64_t TbrbVenueLastFrame();
REXCVAR_DEFINE_BOOL(tbrb_menu_back_b, true, "TBRB/Gameplay",
                    "B goes back in menus|In menus and in a song's pause menu the B button is "
                    "\"back\" (the red fret); while a song is played it is the orange fret. Y "
                    "still goes back too");
REXCVAR_DEFINE_UINT32(tbrb_chord_window_ms, 40, "TBRB/Gameplay",
                      "Chord window (ms)|With fret buttons strum: how long after the first fret "
                      "press the strum waits for the other frets of a chord. 0 strums at once (a "
                      "chord pressed a few ms unevenly counts only its first fret). A button of the "
                      "note before still held above the new note waits one more window to be let "
                      "go")
    .range(0, 80);
REXCVAR_DEFINE_STRING(tbrb_whammy, "right stick", "TBRB/Gameplay",
                      "Whammy|Which stick bends sustained notes (how far it is pushed, any "
                      "direction)")
    .allowed({"right stick", "left stick", "off"});

// 1.1.0: drums played with buttons, as the PlayStation 3 game's button-drum mods do: each pad and
// the kick pedal on a Switch button. The game reads an Xbox 360 Rock Band drum kit: a pad hit is
// its colour's face button (green A, red B, yellow Y, blue X) together with the right stick's click
// (the kit's "pad" flag), the kick pedal is LB; Start, Back and the D-pad as on a gamepad.
REXCVAR_DEFINE_STRING(tbrb_drum_controls, "triggers", "TBRB/Controls",
                      "Drums layout|For a player on drums. triggers: ZL red, L yellow, R blue, ZR "
                      "green (the pads left to right, as on the screen), B or D-pad down the kick "
                      "pedal. face: the Switch letters as the Xbox ones (A green, B red, Y yellow, X "
                      "blue), any shoulder button the kick pedal")
    .allowed({"triggers", "face"});

REXCVAR_DEFINE_STRING(tbrb_real_instruments, "off", "TBRB/Controls",
                      "Real instruments|Which players hold a real Guitar Hero guitar or drum kit "
                      "(a Wii one, on a Wii Remote paired with MissionControl): \"on\" or \"off\" per "
                      "player, comma-separated; missing entries repeat the last one. On: the frets "
                      "are the guitar's own, notes need the strum bar (no auto strum), and the "
                      "drums' orange cymbal plays green");
#define TBRB_BUTTONS                                                                         \
  {"ZL", "L", "R", "ZR", "A", "B", "X", "Y", "Up", "Down", "Left", "Right", "Plus", "Minus",   \
   "LStick", "RStick", "none"}
REXCVAR_DEFINE_STRING(tbrb_map_green, "ZL", "TBRB/Controls",
                      "Custom: green|Green fret with the custom layout").allowed(TBRB_BUTTONS);
REXCVAR_DEFINE_STRING(tbrb_map_red, "L", "TBRB/Controls",
                      "Custom: red|Red fret with the custom layout").allowed(TBRB_BUTTONS);
REXCVAR_DEFINE_STRING(tbrb_map_yellow, "R", "TBRB/Controls",
                      "Custom: yellow|Yellow fret with the custom layout").allowed(TBRB_BUTTONS);
REXCVAR_DEFINE_STRING(tbrb_map_blue, "ZR", "TBRB/Controls",
                      "Custom: blue|Blue fret with the custom layout").allowed(TBRB_BUTTONS);
REXCVAR_DEFINE_STRING(tbrb_map_orange, "B", "TBRB/Controls",
                      "Custom: orange|Orange fret with the custom layout").allowed(TBRB_BUTTONS);
REXCVAR_DEFINE_STRING(tbrb_map_strum_up, "Up", "TBRB/Controls",
                      "Custom: strum up|Strum up (and menu up) with the custom layout")
    .allowed(TBRB_BUTTONS);
REXCVAR_DEFINE_STRING(tbrb_map_strum_down, "Down", "TBRB/Controls",
                      "Custom: strum down|Strum down (and menu down) with the custom layout")
    .allowed(TBRB_BUTTONS);
REXCVAR_DEFINE_STRING(tbrb_map_overdrive, "X", "TBRB/Controls",
                      "Custom: overdrive|Overdrive with the custom layout (Minus always works too)")
    .allowed(TBRB_BUTTONS);
#undef TBRB_BUTTONS

#if defined(TBRB_PC_TEST)
// Defined by the SDK's Switch input driver; the PC test build has no such driver.
REXCVAR_DEFINE_BOOL(input_xbox_layout, false, "TBRB/Controls",
                    "Xbox layout|PC test build: the test pad's buttons by position");
#else
REXCVAR_DECLARE(bool, input_xbox_layout);
#endif

REX_EXTERN(__real___imp__XamInputGetCapabilities);
REX_EXTERN(__real___imp__XamInputGetState);
REX_EXTERN(__real___imp__XamInputSetState);

#if defined(TBRB_PC_TEST)
bool TbrbChartTestPlayer(int pad, uint32_t* frets, bool* strum);  // tbrb_song_chart.cpp
#endif

namespace {
constexpr uint32_t kMaxUsers = 4;
constexpr uint32_t kUserIndexAny = 0xFF;
constexpr uint8_t kKeep = 0;

std::mutex& InputMutex() {
  static std::mutex mutex;
  return mutex;
}

std::atomic<uint64_t> g_polls{0};
std::atomic<uint64_t> g_auto_strums{0};
// The last three fret-button presses (ZL, L, R, ZR): three within 2 s is a song being played.
uint64_t g_fret_ns[3] = {};
// B as "back" (tbrb_menu_back_b): the pause menu of a song, opened with + (Start) while a song plays,
// and how many B presses became "back" (menus, pause menu), for the heartbeat.
bool g_pause_menu = false;
// Where the pause menu's cursor is (it opens on its first item, RESUME, then RESTART) and whether a
// screen was opened from it (achievements, a confirmation, ...). Up to 0.0.18 the pause menu only
// ended with + or a fret button: choosing RESUME with A, or "return to game" with B, left B as
// "back" in the song until a fret button was pressed, and the next + then counted as closing it.
int g_pause_item = 0;
int g_pause_depth = 0;
uint16_t g_pause_last_out[4] = {};
bool g_b_swallow[4] = {};
constexpr int kPauseItems = 7;
std::atomic<uint64_t> g_back_menu{0};
std::atomic<uint64_t> g_back_pause{0};
// Per fret button (ZL, L, R, ZR, B in the trigger layout's order): presses the port saw and strums
// that showed that fret, for the heartbeat. A fret pressed often but rarely strummed points at the
// strum logic; one pressed rarely points at the button or the hardware.
constexpr uint32_t kCountedFrets[5] = {1u << 6, 1u << 4, 1u << 5, 1u << 7, 1u << 1};
std::atomic<uint64_t> g_fret_presses[5];
std::atomic<uint64_t> g_fret_strums[5];
uint32_t g_last_sw[4] = {};
uint32_t g_last_sw_raw[4] = {};  // the Switch buttons before B became "back"

uint8_t SubTypeFor(std::string_view name) {
  if (name == "guitar") return 0x06;
  if (name == "bass") return 0x0B;
  if (name == "drums") return 0x08;
  if (name != "gamepad" && !name.empty()) {
    REXLOG_WARN("tbrb_instruments: unknown instrument '{}', using gamepad", name);
  }
  return kKeep;
}

// Each controller's instrument (subtype), from tbrb_instruments. Since 1.1.0 it changes while the
// game runs (SETTINGS > CONTROLS > Instrument): the port's own mapping follows at once, and the menu
// tells the game the new controller type (tbrb_menu_patch.cpp, tbrb_apply_instrument).
uint64_t NowNs();
// A controller whose instrument changed is shown to the game as unplugged for a moment, then
// plugged in again: the game reads a controller's type when it connects (as when a guitar is plugged
// into a console), so it reads the new one. The game's main menu only refreshes its TRAINING entries
// on a reconnect; a lobby checks the instruments again.
constexpr uint64_t kReplugNs = 400000000ull;
std::array<std::atomic<uint64_t>, kMaxUsers> g_replug_until{};

bool Unplugged(uint32_t slot) {
  if (slot >= kMaxUsers) return false;
  const uint64_t until = g_replug_until[slot].load(std::memory_order_relaxed);
  return until && NowNs() < until;
}

std::array<std::atomic<uint8_t>, kMaxUsers> g_sub_types;
std::atomic<bool> g_sub_types_ready{false};

// The four controllers' instrument names from tbrb_instruments: a missing entry repeats the last
// one ("gamepad", which keeps the controller's own type, when empty). Also read by the Settings
// menu (TbrbInstrumentsByPlayer).
std::array<std::string, kMaxUsers> InstrumentNames(std::string_view spec) {
  std::string_view rest = spec;
  std::string last = "gamepad";
  std::array<std::string, kMaxUsers> names;
  for (uint32_t i = 0; i < kMaxUsers; ++i) {
    if (!rest.empty()) {
      const size_t comma = rest.find(',');
      std::string_view item = rest.substr(0, comma);
      while (!item.empty() && item.front() == ' ') item.remove_prefix(1);
      while (!item.empty() && item.back() == ' ') item.remove_suffix(1);
      last = item.empty() ? "gamepad" : std::string(item);
      rest = comma == std::string_view::npos ? std::string_view{} : rest.substr(comma + 1);
    }
    names[i] = last;
  }
  return names;
}

void ParseInstruments(bool replug = false) {
  const std::string spec = REXCVAR_GET(tbrb_instruments);
  const auto names = InstrumentNames(spec);
  uint8_t last = kKeep;
  uint8_t t[kMaxUsers] = {};
  for (uint32_t i = 0; i < kMaxUsers; ++i) {
    if (i == 0 || names[i] != names[i - 1]) last = SubTypeFor(names[i]);
    t[i] = last;
    const uint8_t was = g_sub_types[i].exchange(last, std::memory_order_relaxed);
    if (replug && was != last) g_replug_until[i].store(NowNs() + kReplugNs, std::memory_order_relaxed);
  }
  g_sub_types_ready.store(true, std::memory_order_release);
  REXLOG_INFO("instruments ({}): subtypes {:#x} {:#x} {:#x} {:#x}", spec, t[0], t[1], t[2], t[3]);
}

// A real instrument on USB (tbrb_usb_instruments.cpp) is what its player plays while it is plugged
// in, whatever SETTINGS says; plugging it in or out is a replug, so the game reads the type again.
std::atomic<uint8_t> g_usb_types[kMaxUsers] = {};

bool UsbInstrument(uint32_t slot, tbrb::instruments::State* s) {
  const bool here = slot < kMaxUsers && TbrbUsbInstrument(slot, s);
  if (slot < kMaxUsers) {
    const uint8_t now = here ? s->sub_type : 0;
    const uint8_t was = g_usb_types[slot].exchange(now, std::memory_order_relaxed);
    if (now != was) {
      g_replug_until[slot].store(NowNs() + kReplugNs, std::memory_order_relaxed);
      REXLOG_INFO("USB instrument: player {} plays {}", slot + 1,
                  now == 0x08 ? "real drums" : now ? "a real guitar" : "with the controller again");
    }
  }
  return here;
}

uint8_t SubTypeOf(uint32_t slot) {
  if (slot < kMaxUsers) {
    // A bass chosen in SETTINGS stays a bass: the same guitar plays both.
    const uint8_t usb = g_usb_types[slot].load(std::memory_order_relaxed);
    if (usb == 0x08) return usb;
    if (usb) {
      if (!g_sub_types_ready.load(std::memory_order_acquire)) ParseInstruments();
      return g_sub_types[slot].load(std::memory_order_relaxed) == 0x0B ? 0x0B : usb;
    }
  }
  if (!g_sub_types_ready.load(std::memory_order_acquire)) ParseInstruments();
  return slot < kMaxUsers ? g_sub_types[slot].load(std::memory_order_relaxed) : kKeep;
}

// X_INPUT_GAMEPAD buttons (big-endian u16 in guest memory).
constexpr uint16_t kDpadUp = 0x0001;
constexpr uint16_t kDpadDown = 0x0002;
constexpr uint16_t kDpadLeft = 0x0004;
constexpr uint16_t kDpadRight = 0x0008;
constexpr uint16_t kStart = 0x0010;
constexpr uint16_t kBack = 0x0020;
constexpr uint16_t kLeftThumb = 0x0040;
constexpr uint16_t kRightThumb = 0x0080;
constexpr uint16_t kLeftShoulder = 0x0100;
constexpr uint16_t kRightShoulder = 0x0200;
constexpr uint16_t kGuide = 0x0400;
constexpr uint16_t kA = 0x1000;
constexpr uint16_t kB = 0x2000;
constexpr uint16_t kX = 0x4000;
constexpr uint16_t kY = 0x8000;
constexpr uint8_t kTriggerPressed = 0x80;

// Switch buttons, rebuilt from the state the SDK filled in.
enum : uint32_t {
  kSwA = 1u << 0, kSwB = 1u << 1, kSwX = 1u << 2, kSwY = 1u << 3,
  kSwL = 1u << 4, kSwR = 1u << 5, kSwZL = 1u << 6, kSwZR = 1u << 7,
  kSwPlus = 1u << 8, kSwMinus = 1u << 9, kSwUp = 1u << 10, kSwDown = 1u << 11,
  kSwLeft = 1u << 12, kSwRight = 1u << 13, kSwLStick = 1u << 14, kSwRStick = 1u << 15,
};

uint32_t SwitchButton(std::string_view name) {
  static constexpr std::pair<std::string_view, uint32_t> kNames[] = {
      {"ZL", kSwZL}, {"L", kSwL}, {"R", kSwR}, {"ZR", kSwZR}, {"A", kSwA}, {"B", kSwB},
      {"X", kSwX}, {"Y", kSwY}, {"Up", kSwUp}, {"Down", kSwDown}, {"Left", kSwLeft},
      {"Right", kSwRight}, {"Plus", kSwPlus}, {"Minus", kSwMinus}, {"LStick", kSwLStick},
      {"RStick", kSwRStick}};
  for (const auto& [n, bit] : kNames) {
    if (n == name) return bit;
  }
  return 0;  // "none" or unknown
}

// Game actions, the Xbox guitar button each one is.
enum Action { kGreen, kRed, kYellow, kBlue, kOrange, kStrumUp, kStrumDown, kOverdrive,
              kStartAction, kMenuLeft, kMenuRight, kActions };
constexpr uint16_t kActionBits[kActions] = {kA, kB, kY, kX, kLeftShoulder, kDpadUp, kDpadDown,
                                            kBack, kStart, kDpadLeft, kDpadRight};

struct Layout {
  uint32_t buttons[kActions] = {};  // Switch buttons for each action
  uint32_t strum_frets = 0;         // fret buttons that strum with tbrb_auto_strum
  bool remap = true;                // false: leave the SDK's mapping ("original" for drums etc.)
  std::string name;
};

Layout BuildLayout(const std::string& mode) {
  Layout l;
  l.name = mode;
  if (mode == "original") {
    l.buttons[kGreen] = kSwA;
    l.buttons[kRed] = kSwB;
    l.buttons[kYellow] = kSwY;
    l.buttons[kBlue] = kSwX;
    l.buttons[kOrange] = kSwL;
    l.buttons[kOverdrive] = kSwMinus;
    l.strum_frets = 0;  // as the Xbox: strum with the D-pad
  } else if (mode == "custom") {
    l.buttons[kGreen] = SwitchButton(REXCVAR_GET(tbrb_map_green));
    l.buttons[kRed] = SwitchButton(REXCVAR_GET(tbrb_map_red));
    l.buttons[kYellow] = SwitchButton(REXCVAR_GET(tbrb_map_yellow));
    l.buttons[kBlue] = SwitchButton(REXCVAR_GET(tbrb_map_blue));
    l.buttons[kOrange] = SwitchButton(REXCVAR_GET(tbrb_map_orange));
    l.strum_frets = l.buttons[kGreen] | l.buttons[kRed] | l.buttons[kYellow] |
                    l.buttons[kBlue] | l.buttons[kOrange];
    l.buttons[kOverdrive] = SwitchButton(REXCVAR_GET(tbrb_map_overdrive)) | kSwMinus;
    uint32_t used = l.strum_frets | l.buttons[kOverdrive];
    if (!(used & kSwA)) l.buttons[kGreen] |= kSwA;  // menus' select, as in "triggers"
    if (!(used & kSwY)) l.buttons[kRed] |= kSwY;    // and back
  } else {
    l.name = "triggers";
    l.buttons[kGreen] = kSwZL | kSwA;
    l.buttons[kRed] = kSwL | kSwY;
    l.buttons[kYellow] = kSwR;
    l.buttons[kBlue] = kSwZR;
    l.buttons[kOrange] = kSwB;
    l.buttons[kOverdrive] = kSwX | kSwMinus;
    l.strum_frets = kSwZL | kSwL | kSwR | kSwZR | kSwB;
  }
  if (mode == "custom") {
    l.buttons[kStrumUp] = SwitchButton(REXCVAR_GET(tbrb_map_strum_up));
    l.buttons[kStrumDown] = SwitchButton(REXCVAR_GET(tbrb_map_strum_down));
  } else {
    l.buttons[kStrumUp] = kSwUp;
    l.buttons[kStrumDown] = kSwDown;
  }
  l.buttons[kStartAction] = kSwPlus;
  l.buttons[kMenuLeft] = kSwLeft;
  l.buttons[kMenuRight] = kSwRight;
  return l;
}

uint64_t NowNs() {
#ifdef __SWITCH__
  return armTicksToNs(armGetSystemTick());
#else
  return uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(
                      std::chrono::steady_clock::now().time_since_epoch())
                      .count());
#endif
}

// The layout, rebuilt from the settings at most every 250 ms so a change in the overlay applies
// while playing. Only the input thread uses it (GetState is serialized).
const Layout& CurrentLayout() {
  static Layout layout;
  static uint64_t built_ns = 0;
  static bool logged = false;
  const uint64_t now = NowNs();
  if (!logged || now - built_ns > 250000000ull) {
    Layout fresh = BuildLayout(REXCVAR_GET(tbrb_controls));
    bool changed = !logged || fresh.name != layout.name;
    for (int a = 0; a < kActions && !changed; ++a) changed = fresh.buttons[a] != layout.buttons[a];
    if (changed) {
      // 1.1.0: with the buttons, so a player's log says what each fret was on.
      REXLOG_INFO("controls: {} layout, auto strum {} (green {}, red {}, yellow {}, blue {}, orange "
                  "{}, overdrive {})",
                  fresh.name, REXCVAR_GET(tbrb_auto_strum) ? "on" : "off", TbrbLayoutButton(0),
                  TbrbLayoutButton(1), TbrbLayoutButton(2), TbrbLayoutButton(3), TbrbLayoutButton(4),
                  TbrbLayoutButton(5));
      if (fresh.name == "custom") {
        for (int a = 1; a < 5; ++a) {
          for (int b = 0; b < a; ++b) {
            const uint32_t both = SwitchButton(TbrbLayoutButton(a)) & SwitchButton(TbrbLayoutButton(b));
            if (both) {
              REXLOG_WARN("controls: frets {} and {} are on the same button ({}): set them apart in "
                          "SETTINGS > CONTROLS > Button Mapping",
                          a, b, TbrbLayoutButton(a));
            }
          }
        }
      }
    }
    layout = std::move(fresh);
    built_ns = now;
    logged = true;
  }
  return layout;
}

// Whether this player holds a real instrument (tbrb_real_instruments). MissionControl shows a Wii
// guitar as a Pro Controller with green A, red B, yellow Y, blue X, orange L, the strum bar on the
// D-pad and the whammy bar on the right stick, which is the "original" layout; and Wii drums with the
// pads on the same letters, the kick on L and the orange cymbal on R.
bool RealInstrument(uint32_t slot) {
  std::string_view rest = REXCVAR_GET(tbrb_real_instruments);
  bool on = false;
  for (uint32_t i = 0; i <= slot && !rest.empty(); ++i) {
    const size_t comma = rest.find(',');
    std::string_view item = rest.substr(0, comma);
    while (!item.empty() && item.front() == ' ') item.remove_prefix(1);
    while (!item.empty() && item.back() == ' ') item.remove_suffix(1);
    on = item == "on";
    rest = comma == std::string_view::npos ? std::string_view{} : rest.substr(comma + 1);
  }
  return on;
}
const Layout& RealGuitarLayout() {
  static const Layout layout = BuildLayout("original");
  return layout;
}

// Auto strum, per player (tbrb_strum.h): with the song's chart a single note strums at once and a
// chord when all its frets are down; without it a press waits the chord window for a chord.
std::array<tbrb::strum::State, kMaxUsers> g_strum;

tbrb::strum::Target ChartLookup(void* context, uint32_t frets) {
  return TbrbChartTarget(int(*static_cast<const uint32_t*>(context)), frets);
}

int16_t LoadI16(const uint8_t* p) { return int16_t(uint16_t(p[0] << 8 | p[1])); }
void StoreI16(uint8_t* p, int16_t v) {
  p[0] = uint8_t(uint16_t(v) >> 8);
  p[1] = uint8_t(uint16_t(v));
}

// The Switch buttons of the gamepad the SDK filled in (by letter, or by position with
// input_xbox_layout).
uint32_t SwitchButtonsOf(const uint8_t* gamepad) {
  const uint16_t in = uint16_t(gamepad[0] << 8 | gamepad[1]);
  const bool by_position = REXCVAR_GET(input_xbox_layout);
  uint32_t sw = 0;
  if (in & (by_position ? kB : kA)) sw |= kSwA;
  if (in & (by_position ? kA : kB)) sw |= kSwB;
  if (in & (by_position ? kY : kX)) sw |= kSwX;
  if (in & (by_position ? kX : kY)) sw |= kSwY;
  if (in & kLeftShoulder) sw |= kSwL;
  if (in & kRightShoulder) sw |= kSwR;
  if (gamepad[2] >= kTriggerPressed) sw |= kSwZL;
  if (gamepad[3] >= kTriggerPressed) sw |= kSwZR;
  if (in & kStart) sw |= kSwPlus;
  if (in & kBack) sw |= kSwMinus;
  if (in & kDpadUp) sw |= kSwUp;
  if (in & kDpadDown) sw |= kSwDown;
  if (in & kDpadLeft) sw |= kSwLeft;
  if (in & kDpadRight) sw |= kSwRight;
  if (in & kLeftThumb) sw |= kSwLStick;
  if (in & kRightThumb) sw |= kSwRStick;
  return sw;
}

// Rewrites the gamepad the SDK filled in into the guitar the game expects.
void ApplyGuitar(uint8_t* gamepad, uint32_t slot) {
  const Layout& layout = RealInstrument(slot) ? RealGuitarLayout() : CurrentLayout();
  const uint16_t in = uint16_t(gamepad[0] << 8 | gamepad[1]);
  uint32_t sw = SwitchButtonsOf(gamepad);

  // B goes back in menus. In the triggers layout B is also the orange fret, so it is "back" (the
  // red fret, XInput B, as on a guitar) wherever no song is being played:
  // - menus: since 1.1.0 the game itself says when a song's screen is entered and left
  //   (TbrbInSong, tbrb_world_rate.cpp). Up to 1.0.0 this was the stage's emulate_fps, which some
  //   stages keep at 0 through the song: there B was "back" (the red fret's button) whenever fewer
  //   than three other fret buttons had been pressed in the last 2 s, so orange notes came out red
  //   and were missed (players' logs: hundreds of "B as back in menus" during songs). The 2 s rule
  //   is only left for when the game has not said (a menu patch that could not be made);
  // - a song's pause menu: from + (Start) pressed during a song until + again or another fret
  //   button (ZL, L, R, ZR: playing again), or until the song is left.
  bool menu_back = false;
  bool menu_select = false;
  if (REXCVAR_GET(tbrb_menu_back_b) && slot < 4) {
    const uint64_t now = NowNs();
    const uint32_t pressed = sw & ~g_last_sw_raw[slot];
    g_last_sw_raw[slot] = sw;
    const bool in_song = TbrbInSong();
    const bool known = TbrbSongStateKnown();
    // A menu over the song (its pause menu, or the results and choices at its end): B goes back
    // and A selects there, as in the pause menu tracked from + below.
    const bool song_menu = in_song && TbrbSongMenu();
    if (pressed & layout.strum_frets & ~(kSwB | kSwA)) {
      g_fret_ns[0] = g_fret_ns[1];
      g_fret_ns[1] = g_fret_ns[2];
      g_fret_ns[2] = now;
      g_pause_menu = false;
    }
    const bool playing = !known && g_fret_ns[0] && now - g_fret_ns[0] < 2000000000ull;
    if (!in_song) g_pause_menu = false;
    if ((pressed & kSwPlus) && in_song) {
      g_pause_menu = !g_pause_menu;
      g_pause_item = 0;
      g_pause_depth = 0;
    }
    if (!(sw & kSwB)) g_b_swallow[slot] = false;
    if (sw & kSwB) {
      if (g_b_swallow[slot]) {
        // This press closed the pause menu ("return to game"): while it is held it is neither
        // "back" nor the orange fret (it used to strum an orange note as the song came back).
        sw &= ~kSwB;
      } else if (g_pause_menu || song_menu) {
        menu_back = true;
        if (pressed & kSwB) g_back_pause.fetch_add(1, std::memory_order_relaxed);
      } else if (!in_song && !playing) {
        menu_back = true;
        if (pressed & kSwB) g_back_menu.fetch_add(1, std::memory_order_relaxed);
      }
      if (menu_back) sw &= ~kSwB;
    }
    // A as "select" (green, without a strum) where B is "back", when A is a fret button that
    // strums (a custom layout): the menus keep A to select and B to go back.
    if ((sw & kSwA) && (layout.strum_frets & kSwA) &&
        (g_pause_menu || song_menu || (!in_song && !playing))) {
      menu_select = true;
      sw &= ~kSwA;
    }
  }
  bool strum = false;
  if (slot < 4) {
    const uint32_t pressed_now = sw & ~g_last_sw[slot];
    g_last_sw[slot] = sw;
    for (int f = 0; f < 5; ++f) {
      if (pressed_now & kCountedFrets[f]) g_fret_presses[f].fetch_add(1, std::memory_order_relaxed);
    }
  }
  if (REXCVAR_GET(tbrb_auto_strum) && layout.strum_frets && slot < kMaxUsers) {
    tbrb::strum::Settings settings;
    settings.window_ns = uint64_t(REXCVAR_GET(tbrb_chord_window_ms)) * 1000000ull;
    settings.chord_limit_ns = uint64_t(REXCVAR_GET(tbrb_chord_limit_ms)) * 1000000ull;
    uint32_t fret_buttons[5];
    for (int f = 0; f < 5; ++f) fret_buttons[f] = layout.buttons[kGreen + f] & layout.strum_frets;
    // The chart only in a song, outside its pause menu.
    const bool by_chart =
        REXCVAR_GET(tbrb_chart_strum) && TbrbInSong() && !g_pause_menu && !TbrbSongMenu();
    tbrb::strum::State& state = g_strum[slot];
    const tbrb::strum::Out r = tbrb::strum::Step(state, sw & layout.strum_frets, NowNs(), fret_buttons,
                                                 settings, by_chart ? ChartLookup : nullptr, &slot);
    strum = r.strum;
    sw = (sw & ~layout.strum_frets) | r.buttons;
    static uint32_t dropped[kMaxUsers] = {};
    if (state.dropped != dropped[slot]) {  // a press for no note: no strum (for the log)
      dropped[slot] = state.dropped;
      if (TbrbInSong()) TbrbChartNoNote(int(slot));
    }
    if (r.started) {
      g_auto_strums.fetch_add(1, std::memory_order_relaxed);
      for (int f = 0; f < 5; ++f) {
        if (r.strummed & kCountedFrets[f]) g_fret_strums[f].fetch_add(1, std::memory_order_relaxed);
      }
      if (TbrbInSong()) {
        TbrbChartStrummed(int(slot), r, state.target.frets, tbrb::strum::FretSet(r.strummed, fret_buttons));
      }
#if defined(TBRB_PC_TEST)
      REXLOG_INFO("test pad: strum {:04X}{} (target {} frets {:x})", r.strummed,
                  r.by_chart ? " by the chart" : "", r.target_index, state.target.frets);
#endif
    }
  }
  uint16_t out = in & kGuide;
  for (int a = 0; a < kActions; ++a) {
    if (sw & layout.buttons[a]) out |= kActionBits[a];
  }
  if (strum) out |= kDpadDown;
  if (menu_back) out |= kActionBits[kRed];
  if (menu_select) out |= kActionBits[kGreen];
  if (slot < 4) {
    // Follow the pause menu with what the game is about to see (strums move its cursor too).
    const uint16_t rise = out & ~g_pause_last_out[slot];
    g_pause_last_out[slot] = out;
    // HD Rumble: a strum in a song (not in its pause menu) vibrates even when the game does not
    // judge it (tbrb_rumble.cpp).
    if ((rise & (kDpadDown | kDpadUp)) && !g_pause_menu && TbrbInSong() && !TbrbSongMenu()) {
      TbrbRumbleStrum(int(slot));
    }
    if (g_pause_menu) {
      if (g_pause_depth == 0) {
        if (rise & kDpadDown) g_pause_item = std::min(g_pause_item + 1, kPauseItems - 1);
        if (rise & kDpadUp) g_pause_item = std::max(g_pause_item - 1, 0);
        if (rise & kA) {
          // RESUME and RESTART go back to playing; LEFTY MODE stays; the rest open a screen.
          if (g_pause_item <= 1) {
            g_pause_menu = false;
          } else if (g_pause_item != 3) {
            g_pause_depth = 1;
          }
        } else if (rise & kB) {
          g_pause_menu = false;  // "return to game"
          g_b_swallow[slot] = true;
        }
      } else if (rise & kB) {
        g_pause_depth = 0;
      }
    }
  }
#if defined(TBRB_PC_TEST)
  {
    // Whether the venue keeps updating while the song is paused (to detect a pause from the game).
    static bool venue_idle = false;
    const bool idle = TbrbInSong() && TbrbGameFrames() >= TbrbVenueLastFrame() + 3;
    if (idle != venue_idle) {
      venue_idle = idle;
      REXLOG_INFO("test pad: venue {} (frame {}, last venue update {}, pause flag {})",
                  idle ? "stopped" : "running", TbrbGameFrames(), TbrbVenueLastFrame(), g_pause_menu);
    }
  }
  {
    static uint16_t last_out[4] = {};
    if (slot < 4 && out != last_out[slot]) {
      last_out[slot] = out;
      REXLOG_INFO("test pad: game sees {:04X}{} (song {}, emulate_fps {:.0f}; pause menu {}, item {}, depth {})",
                  out, menu_back ? ", B as back" : "", TbrbInSong(), TbrbEmulateFps(), g_pause_menu,
                  g_pause_item, g_pause_depth);
    }
  }
#endif

  // Whammy on the right stick's X axis, resting at -32768 like the guitar's bar: how far the chosen
  // stick is pushed in any direction. The other axes (tilt, pickup switch) stay centred.
  const std::string& whammy = REXCVAR_GET(tbrb_whammy);
  int32_t push = 0;
  if (whammy != "off") {
    const size_t at = whammy == "left stick" ? 4 : 8;
    const int32_t x = std::abs(int32_t(LoadI16(gamepad + at)));
    const int32_t y = std::abs(int32_t(LoadI16(gamepad + at + 2)));
    push = std::min<int32_t>(std::max(x, y), 32767);
    if (push < 4000) push = 0;  // stick drift
  }
  const int32_t whammy_value = -32768 + push * 65535 / 32767;

  gamepad[0] = uint8_t(out >> 8);
  gamepad[1] = uint8_t(out);
  gamepad[2] = 0;  // the guitar has no triggers
  gamepad[3] = 0;
  StoreI16(gamepad + 4, 0);   // left X
  StoreI16(gamepad + 6, 0);   // left Y
  StoreI16(gamepad + 8, int16_t(std::clamp<int32_t>(whammy_value, -32768, 32767)));
  StoreI16(gamepad + 10, 0);  // right Y (tilt)
}
// Drums (tbrb_drum_controls): rewrites the gamepad the SDK filled in (Switch letters as the Xbox
// ones) into the Xbox 360 drum kit the game reads. Only while a song is played: in menus, and in
// the menus over a song (its pause menu, the results and choices at its end: TbrbSongMenu, from the
// game's scripts), the pad is left as the SDK made it, so A selects, B goes back, the D-pad moves
// and L is the kick pedal (LB: "next category" in the song list), as on the kit. Up to 1.1.0's
// first final build the pause menu was told from the venue stopping, which it does not always do,
// and the end of a song not at all: D-pad down stayed the kick pedal there and the cursor could not
// go down. Returns whether the gamepad was changed.
std::atomic<uint64_t> g_drum_hits{0};
bool ApplyDrums(uint8_t* gamepad, uint32_t slot) {
  const bool in_song = TbrbInSong();
  // The game says when a menu is over the song; if its scripts could not be patched, a stopped
  // venue is the old sign of the pause menu.
  const bool paused = in_song && (TbrbSongStateKnown()
                                      ? TbrbSongMenu()
                                      : TbrbGameFrames() >= TbrbVenueLastFrame() + 3);
#if defined(TBRB_PC_TEST)
  {
    static uint32_t last = 0xFFFFFFFF;
    const uint32_t now = uint32_t(gamepad[0] << 8 | gamepad[1]) | (in_song ? 0x10000u : 0) |
                         (paused ? 0x20000u : 0);
    if (now != last) {
      last = now;
      REXLOG_INFO("test pad: drums read {:04X} (song {}, menu over it {}, song time {:.0f} ms)",
                  now & 0xFFFF, in_song, paused, TbrbSongNowMs());
    }
  }
#endif
  if (!in_song || paused) return false;
  const uint32_t sw = SwitchButtonsOf(gamepad);
  const uint16_t in = uint16_t(gamepad[0] << 8 | gamepad[1]);
  const bool face = REXCVAR_GET(tbrb_drum_controls) == "face";
  uint16_t pads = 0, out = in & (kStart | kBack | kGuide | kDpadUp | kDpadLeft | kDpadRight);
  bool kick = false;
  if (RealInstrument(slot)) {
    if (sw & (kSwA | kSwR)) pads |= kA;  // green, and the orange cymbal
    if (sw & kSwB) pads |= kB;
    if (sw & kSwY) pads |= kY;
    if (sw & kSwX) pads |= kX;
    kick = (sw & kSwL) != 0;
    if (sw & kSwDown) out |= kDpadDown;
  } else if (face) {
    if (sw & kSwA) pads |= kA;
    if (sw & kSwB) pads |= kB;
    if (sw & kSwY) pads |= kY;
    if (sw & kSwX) pads |= kX;
    kick = (sw & (kSwL | kSwR | kSwZL | kSwZR)) != 0;
    if (sw & kSwDown) out |= kDpadDown;
  } else {
    if (sw & kSwZL) pads |= kB;              // red
    if (sw & (kSwL | kSwY)) pads |= kY;      // yellow
    if (sw & (kSwR | kSwX)) pads |= kX;      // blue
    if (sw & (kSwZR | kSwA)) pads |= kA;     // green
    kick = (sw & (kSwB | kSwDown)) != 0;
  }
  out |= pads;
  if (pads) out |= kRightThumb;  // the kit's "pad" flag
  if (kick) out |= kLeftShoulder;
  if (slot < kMaxUsers) {
    static uint16_t last[kMaxUsers] = {};
    const uint16_t rise = out & ~last[slot] & (kA | kB | kX | kY | kLeftShoulder);
    last[slot] = out;
    if (rise) g_drum_hits.fetch_add(uint64_t(__builtin_popcount(rise)), std::memory_order_relaxed);
#if defined(TBRB_PC_TEST)
    if (rise) REXLOG_INFO("test pad: drums {:04X} (switch {:04X})", out, sw);
#endif
  }
  gamepad[0] = uint8_t(out >> 8);
  gamepad[1] = uint8_t(out);
  gamepad[2] = 0;
  gamepad[3] = 0;
  StoreI16(gamepad + 4, 0);
  StoreI16(gamepad + 6, 0);
  StoreI16(gamepad + 8, 0);
  StoreI16(gamepad + 10, 0);
  return true;
}

// Settings > Controls > Button Mapping: the next button pressed on any controller is taken for an
// action (TbrbCaptureStart). Until it is, and until every button is let go after it, the game sees
// no buttons. Plus keeps the current button; after 20 s nothing pressed keeps it too. Buttons held
// when the capture starts (the one that chose the row) count only once let go and pressed again.
// The buttons a fret can take: not Plus (pause), Minus (overdrive), the D-pad's up and down (strum
// and the menus' cursor) or the sticks. Overdrive can take Minus too (it always has it).
constexpr uint32_t kCaptureFrets = kSwZL | kSwL | kSwR | kSwZR | kSwA | kSwB | kSwX | kSwY |
                                   kSwLeft | kSwRight;
struct Capture {
  bool active = false;     // waiting for a press
  bool releasing = false;  // taken: the game sees nothing until all buttons are let go
  bool started[kMaxUsers] = {};
  uint32_t last[kMaxUsers] = {};
  uint64_t start_ns = 0;
  uint64_t taken_ns = 0;
  uint32_t allowed = 0;
  int result = 0;  // 0 waiting, 1 taken, 2 kept
  uint32_t button = 0;
};
Capture g_capture;  // under InputMutex

// While a capture runs: reads this controller's buttons and blanks what the game sees. True if the
// game must see nothing.
bool CaptureStep(uint8_t* gamepad, uint32_t slot) {
  if (!g_capture.active && !g_capture.releasing) return false;
  const uint32_t sw = SwitchButtonsOf(gamepad);
  if (g_capture.active && slot < kMaxUsers) {
    if (!g_capture.started[slot]) {
      g_capture.started[slot] = true;
      g_capture.last[slot] = sw;
    }
    const uint32_t pressed = sw & ~g_capture.last[slot];
    g_capture.last[slot] = sw;
    if (pressed & kSwPlus) {
      g_capture.result = 2;
    } else if (pressed & g_capture.allowed) {
      const uint32_t p = pressed & g_capture.allowed;
      g_capture.button = p & (~p + 1);  // one button, if several came at once
      g_capture.result = 1;
    } else if (NowNs() - g_capture.start_ns > 20000000000ull) {
      g_capture.result = 2;
    }
    if (g_capture.result) {
      g_capture.active = false;
      g_capture.releasing = true;
      g_capture.taken_ns = NowNs();
    }
  }
  if (g_capture.releasing && !g_capture.active) {
    if (slot < kMaxUsers) g_capture.last[slot] = sw;
    bool held = false;
    for (uint32_t k = 0; k < kMaxUsers; ++k) held = held || (g_capture.started[k] && g_capture.last[k]);
    // A controller that stopped answering does not keep the game waiting.
    if (!held || NowNs() - g_capture.taken_ns > 2000000000ull) g_capture.releasing = false;
  }
  std::fill(gamepad, gamepad + 12, uint8_t(0));
  return true;
}

// When each controller last pressed a button (HD Rumble sends a hit to the one that pressed last).
std::array<std::atomic<uint64_t>, kMaxUsers> g_press_ns{};
uint32_t g_press_last[kMaxUsers] = {};

void RecordPress(uint32_t slot, const uint8_t* gamepad) {
  const uint32_t sw = SwitchButtonsOf(gamepad);
  if (sw & ~g_press_last[slot]) g_press_ns[slot].store(NowNs(), std::memory_order_relaxed);
  g_press_last[slot] = sw;
}

constexpr std::pair<std::string_view, uint32_t> kButtonNames[] = {
    {"ZL", kSwZL}, {"L", kSwL}, {"R", kSwR}, {"ZR", kSwZR}, {"A", kSwA}, {"B", kSwB},
    {"X", kSwX}, {"Y", kSwY}, {"Left", kSwLeft}, {"Right", kSwRight}, {"Minus", kSwMinus}};

}  // namespace

// The buttons of the current layout for green, red, yellow, blue, orange and overdrive (action
// 0-5), named as in the tbrb_map_* settings; overdrive "none" is Minus alone.
std::string TbrbLayoutButton(int action) {
  static const char* const kTriggers[6] = {"ZL", "L", "R", "ZR", "B", "X"};
  static const char* const kOriginal[6] = {"A", "B", "Y", "X", "L", "none"};
  const std::string mode = REXCVAR_GET(tbrb_controls);
  if (action < 0 || action > 5) return {};
  if (mode == "original") return kOriginal[action];
  if (mode == "custom") {
    switch (action) {
      case 0: return REXCVAR_GET(tbrb_map_green);
      case 1: return REXCVAR_GET(tbrb_map_red);
      case 2: return REXCVAR_GET(tbrb_map_yellow);
      case 3: return REXCVAR_GET(tbrb_map_blue);
      case 4: return REXCVAR_GET(tbrb_map_orange);
      default: return REXCVAR_GET(tbrb_map_overdrive);
    }
  }
  return kTriggers[action];
}

// The controller that pressed a button most recently, if within `window_ns`; else -1.
int TbrbRecentPresser(uint64_t window_ns) {
  const uint64_t now = NowNs();
  int best = -1;
  uint64_t best_ns = 0;
  for (uint32_t k = 0; k < kMaxUsers; ++k) {
    const uint64_t t = g_press_ns[k].load(std::memory_order_relaxed);
    if (t && now - t <= window_ns && t > best_ns) {
      best = int(k);
      best_ns = t;
    }
  }
  return best;
}

void TbrbCaptureStart(bool overdrive) {
  std::lock_guard<std::mutex> guard(InputMutex());
  g_capture = Capture{};
  g_capture.active = true;
  g_capture.allowed = kCaptureFrets | (overdrive ? kSwMinus : 0);
  g_capture.start_ns = NowNs();
}

// 0 while waiting; 1 with the button's name once one was pressed; 2 when the current one is kept.
int TbrbCapturePoll(std::string* button) {
  std::lock_guard<std::mutex> guard(InputMutex());
  if (g_capture.result == 1) {
    for (const auto& [name, bit] : kButtonNames) {
      if (bit == g_capture.button) *button = name;
    }
  }
  return g_capture.result;
}

// SETTINGS > CONTROLS > Instruments changed one or more controllers (tbrb_settings_menu.cpp).
void TbrbInstrumentsChanged() { ParseInstruments(/*replug=*/true); }

// The Settings menu's per-player instrument rows (tbrb_settings_menu.cpp).
std::array<std::string, kMaxUsers> TbrbInstrumentsByPlayer() {
  return InstrumentNames(REXCVAR_GET(tbrb_instruments));
}

// Whether this player holds a Wii instrument (tbrb_real_instruments), for the menu's row
// (tbrb_settings_menu.cpp). The Wii instruments are the ones on a Wii Remote (tbrb_input.cpp).
bool TbrbRealInstrument(uint32_t slot) { return RealInstrument(slot); }

void TbrbLogInstrumentConfig() {
  ParseInstruments();
  rex::cvar::RegisterChangeCallback("tbrb_instruments", [](std::string_view, std::string_view) {
    ParseInstruments(/*replug=*/true);
  });
  CurrentLayout();
}

// For the heartbeat: pad reads by the game and auto strums since the start.
void TbrbInputCounts(uint64_t* polls, uint64_t* strums) {
  *polls = g_polls.load(std::memory_order_relaxed);
  *strums = g_auto_strums.load(std::memory_order_relaxed);
}

// For the heartbeat: B presses that became "back" in menus and in a song's pause menu.
void TbrbBackCounts(uint64_t* menus, uint64_t* pause) {
  *menus = g_back_menu.load(std::memory_order_relaxed);
  *pause = g_back_pause.load(std::memory_order_relaxed);
}

// For the heartbeat and the debug menu: drum pad and pedal hits sent to the game since the start.
uint64_t TbrbDrumHits() { return g_drum_hits.load(std::memory_order_relaxed); }

// For the heartbeat: presses and strums per fret button since the start (ZL, L, R, ZR, B).
void TbrbFretCounts(uint64_t presses[5], uint64_t strums[5]) {
  for (int f = 0; f < 5; ++f) {
    presses[f] = g_fret_presses[f].load(std::memory_order_relaxed);
    strums[f] = g_fret_strums[f].load(std::memory_order_relaxed);
  }
}

#if defined(TBRB_PC_TEST)
// PC test build only: player 1 is a pad whose buttons are read from the file named by
// TBRB_TEST_PAD (Switch button names separated by spaces, e.g. "ZL R" or "B"; empty = nothing held).
// It is filled in the way the SDK fills a Switch pad (each Switch button gives the Xbox button with
// its letter, ZL and ZR the triggers), so ApplyGuitar and the B-as-back logic run unchanged.
namespace {
const char* TestPadPath() {
  static const char* path = std::getenv("TBRB_TEST_PAD");
  return path;
}
// Guest memory copies on request: each line of $TBRB_DUMP_DIR/dumpmem.req is "ADDRESS SIZE NAME"
// (hex physical address, hex size); the bytes go to $TBRB_DUMP_DIR/NAME.bin. Used to read the
// SDK's own resolve results (with resolve readback on) next to the native renderer's dumps.
void TestDumpGuestMemory(const uint8_t* base) {
  static uint64_t check_ns = 0;
  const uint64_t now = NowNs();
  if (now - check_ns < 250000000ull) return;
  check_ns = now;
  static const char* dir = std::getenv("TBRB_DUMP_DIR");
  if (!dir) return;
  const std::string request = std::string(dir) + "/dumpmem.req";
  FILE* f = std::fopen(request.c_str(), "r");
  if (!f) return;
  char line[256];
  while (std::fgets(line, sizeof(line), f)) {
    unsigned address = 0, size = 0;
    char name[128] = {};
    if (std::sscanf(line, "%x %x %127s", &address, &size, name) != 3) continue;
    if (address >= 0x20000000u || size > 0x2000000u) continue;
    const std::string out_name = std::string(dir) + "/" + name + ".bin";
    if (FILE* out = std::fopen(out_name.c_str(), "wb")) {
      std::fwrite(base + 0xA0000000ull + address, 1, size, out);
      std::fclose(out);
      REXLOG_INFO("test dump: {:08X} +{:X} -> {}", address, size, out_name);
    }
  }
  std::fclose(f);
  std::remove(request.c_str());
}

// The robot player on a controller: "wii" and "wiidrums" hold what MissionControl makes of a Guitar
// Hero instrument on a Wii Remote, "pad" plays the frets on the triggers with no strum of its own.
uint16_t TestBotPad(uint8_t* lt, uint8_t* rt) {
  static const char* env = std::getenv("TBRB_TEST_USB_BOT");
  static const std::string kind = env ? env : "";
  if (kind != "wii" && kind != "wiidrums" && kind != "pad") return 0;
  uint32_t f = 0;
  bool strum = false;
  if (!TbrbChartTestPlayer(0, &f, &strum)) return 0;
  uint16_t b = 0;
  if (kind == "wii") {
    if (f & 1) b |= kA;
    if (f & 2) b |= kB;
    if (f & 4) b |= kY;
    if (f & 8) b |= kX;
    if (f & 16) b |= kLeftShoulder;
    if (strum) b |= kDpadDown;
  } else if (kind == "wiidrums") {
    if (!strum) return 0;
    if (f & 1) b |= kLeftShoulder;
    if (f & 2) b |= kB;
    if (f & 4) b |= kY;
    if (f & 8) b |= kX;
    if (f & 16) b |= kA;
  } else {
    if (!strum) return 0;  // pressed as the note comes
    if (f & 1) *lt = 255;
    if (f & 2) b |= kLeftShoulder;
    if (f & 4) b |= kRightShoulder;
    if (f & 8) *rt = 255;
    if (f & 16) b |= kB;
  }
  return b;
}

uint16_t TestPadXbox(uint8_t* lt, uint8_t* rt) {
  static uint64_t read_ns = 0;
  static uint16_t buttons = 0;
  static uint8_t ltv = 0, rtv = 0;
  const uint64_t now = NowNs();
  if (now - read_ns > 4000000ull) {
    read_ns = now;
    uint16_t b = 0;
    uint8_t l = 0, r = 0;
    if (FILE* f = std::fopen(TestPadPath(), "r")) {
      char text[256] = {};
      const size_t n = std::fread(text, 1, sizeof(text) - 1, f);
      std::fclose(f);
      std::string_view rest(text, n);
      while (!rest.empty()) {
        const size_t sp = rest.find_first_of(" \n\t");
        const std::string_view name = rest.substr(0, sp);
        rest = sp == std::string_view::npos ? std::string_view{} : rest.substr(sp + 1);
        if (name == "A") b |= kA;
        else if (name == "B") b |= kB;
        else if (name == "X") b |= kX;
        else if (name == "Y") b |= kY;
        else if (name == "L") b |= kLeftShoulder;
        else if (name == "R") b |= kRightShoulder;
        else if (name == "ZL") l = 255;
        else if (name == "ZR") r = 255;
        else if (name == "Plus") b |= kStart;
        else if (name == "Minus") b |= kBack;
        else if (name == "Up") b |= kDpadUp;
        else if (name == "Down") b |= kDpadDown;
        else if (name == "Left") b |= kDpadLeft;
        else if (name == "Right") b |= kDpadRight;
      }
    }
    if (b != buttons || l != ltv || r != rtv) {
      REXLOG_INFO("test pad: buttons {:04X} triggers {} {}", b, l, r);
    }
    buttons = b;
    ltv = l;
    rtv = r;
  }
  *lt = ltv;
  *rt = rtv;
  return buttons;
}
}  // namespace
#endif

// The band lobby (tbrb_menu_patch.cpp's script calls {printf tbrb lobby 1|0} as it opens and
// leaves): Minus there is the game's No Fail toggle and, held, the per-player instruments' shortcut.
std::atomic<bool> g_in_lobby{false};
void TbrbSetLobby(bool on) { g_in_lobby.store(on, std::memory_order_relaxed); }

// A held Minus in the band lobby opens the per-player instruments instead of toggling No Fail.
// The lobby's script opens them on X (ShellOption) for a plain gamepad and the guitars, and on LB
// (Option) for drums, whose button map has no ShellOption; Minus is Back, which the game toggles
// No Fail on. Hide Back while it is held: a short press sends the Back tap when the button goes
// up (the No Fail toggle as before); held long enough it sends one short open button instead (no
// Back, so No Fail stays as it was).
constexpr uint64_t kLobbyHoldNs = 500000000ull;
constexpr uint64_t kLobbyPulseNs = 50000000ull;
struct LobbyMinus {
  uint64_t held_ns = 0;     // Minus went down in the lobby; 0 when it is up
  uint64_t pulse_until = 0; // a synthetic button press still being emitted
  uint16_t pulse_bit = 0;   // kX/kLeftShoulder after a hold, kBack after a short press
};
std::array<LobbyMinus, kMaxUsers> g_lobby_minus;

bool FilterLobbyMinus(uint32_t slot, uint8_t* gamepad, bool minus_down, bool drums) {
  LobbyMinus& s = g_lobby_minus[slot];
  const bool lobby = g_in_lobby.load(std::memory_order_relaxed);
  if (!lobby && !s.held_ns && !s.pulse_until) return false;
  const uint64_t now = NowNs();
  const uint16_t in = uint16_t(gamepad[0] << 8 | gamepad[1]);
  const uint16_t shortcut = drums ? kLeftShoulder : kX;
  uint16_t out = in;
  if (s.held_ns) {
    if (minus_down) {
      if (now - s.held_ns >= kLobbyHoldNs && s.pulse_bit != shortcut) {
        s.pulse_bit = shortcut;
        s.pulse_until = now + kLobbyPulseNs;
      }
    } else {
      if (s.pulse_bit != shortcut) {  // short: the No Fail toggle, as before
        s.pulse_bit = kBack;
        s.pulse_until = now + kLobbyPulseNs;
      } else if (!s.pulse_until) {
        s.pulse_bit = 0;
      }
      s.held_ns = 0;
    }
    out &= ~(kBack | shortcut);
  } else if (lobby) {
    out &= ~shortcut;  // no plain button: only a held Minus opens the instruments
    if (minus_down) {
      s.held_ns = now;
      s.pulse_bit = 0;
      s.pulse_until = 0;
      out &= ~kBack;
    }
  }
  if (s.pulse_until) {
    if (now < s.pulse_until) {
      out = (out & ~shortcut) | s.pulse_bit;
    } else {
      s.pulse_until = 0;
      out &= ~shortcut;
      if (!s.held_ns) s.pulse_bit = 0;
    }
  }
  gamepad[0] = uint8_t(out >> 8);
  gamepad[1] = uint8_t(out);
  return true;  // rewritten: the game needs a new packet number
}

// r3 = user index, r4 = flags, r5 = X_INPUT_STATE* (packet number, then X_INPUT_GAMEPAD)
REX_EXTERN(__wrap___imp__XamInputGetState) {
  const uint32_t user_index = ctx.r3.u32;
  const uint32_t state_ptr = ctx.r5.u32;
  std::lock_guard<std::mutex> guard(InputMutex());
  __real___imp__XamInputGetState(ctx, base);
#if defined(TBRB_PC_TEST)
  if (TestPadPath() && state_ptr != 0 && ((user_index & 0xFF) == 0 || (user_index & 0xFF) == kUserIndexAny)) {
    uint8_t* st = base + state_ptr;
    std::fill(st + 4, st + 16, uint8_t(0));
    uint8_t lt = 0, rt = 0;
    TestDumpGuestMemory(base);
    uint16_t b = TestPadXbox(&lt, &rt);
    b |= TestBotPad(&lt, &rt);
    // As the SDK does for a real controller while the debug menu has the controllers.
    if (rex::ui::GameInputBlocked()) b = 0, lt = rt = 0;
    st[4] = uint8_t(b >> 8);
    st[5] = uint8_t(b);
    st[6] = lt;
    st[7] = rt;
    // A new packet number when the test buttons change, as the SDK does for a real pad (drums and
    // the plain gamepad keep the SDK's number outside a song).
    static uint32_t test_packet = 0x10000;
    static uint32_t last_test = 0xFFFFFFFFu;
    const uint32_t now_test = uint32_t(b) | uint32_t(lt) << 16 | uint32_t(rt) << 24;
    if (now_test != last_test) ++test_packet;
    last_test = now_test;
    st[0] = uint8_t(test_packet >> 24);
    st[1] = uint8_t(test_packet >> 16);
    st[2] = uint8_t(test_packet >> 8);
    st[3] = uint8_t(test_packet);
    ctx.r3.u64 = 0;
  }
#endif
  g_polls.fetch_add(1, std::memory_order_relaxed);
  const uint32_t slot = (user_index & 0xFF) == kUserIndexAny ? 0 : user_index;
  tbrb::instruments::State usb;
  const bool has_usb = state_ptr != 0 && UsbInstrument(slot, &usb);
  if (ctx.r3.u32 != 0 && has_usb) {  // no controller of their own: the instrument alone
    std::fill(base + state_ptr, base + state_ptr + 16, uint8_t(0));
    ctx.r3.u64 = 0;
  }
  if (ctx.r3.u32 != 0 || state_ptr == 0) return;
  if (slot >= kMaxUsers) return;
  if (Unplugged(slot)) {  // a new instrument: unplugged for a moment
    std::fill(base + state_ptr, base + state_ptr + 16, uint8_t(0));
    ctx.r3.u64 = 0x48F;  // ERROR_DEVICE_NOT_CONNECTED
    return;
  }
  uint8_t* gamepad = base + state_ptr + 4;
  RecordPress(slot, gamepad);
  if (CaptureStep(gamepad, slot)) return;
  const uint8_t sub_type = SubTypeOf(slot);
  const bool minus_down = (SwitchButtonsOf(gamepad) & kSwMinus) != 0;
  bool rewritten = false;
  if (sub_type == 0x08) {  // drums
    rewritten = ApplyDrums(gamepad, slot);
  } else if (sub_type == 0x06 || sub_type == 0x0B) {  // guitar or bass
    ApplyGuitar(gamepad, slot);
    rewritten = true;
  }
  // A plain gamepad (vocals) is left as the SDK made it, except for the band lobby's shortcut.
  if (has_usb) {
    // On top of the controller's buttons, as the real guitar or kit sends them.
    if (rex::ui::GameInputBlocked()) usb = {};  // the debug menu has the controls
    const uint16_t out = uint16_t(uint16_t(gamepad[0] << 8 | gamepad[1]) | usb.buttons);
    gamepad[0] = uint8_t(out >> 8);
    gamepad[1] = uint8_t(out);
    if (sub_type != 0x08) {
      StoreI16(gamepad + 8, std::max(LoadI16(gamepad + 8), usb.whammy));
      if (usb.tilt) StoreI16(gamepad + 10, usb.tilt);
    }
    rewritten = true;
  }
  if (FilterLobbyMinus(slot, gamepad, minus_down, sub_type == 0x08)) rewritten = true;
  if (!rewritten) return;
  // The SDK only changes dwPacketNumber when the Switch buttons change, and the game ignores a read
  // whose packet number did not change. The auto strum turns the strum on and off between button
  // changes, so in 0.0.10 (strum 25 ms after the press) the game almost never saw it; in 0.0.9 it
  // only did because it came on the same read as the press. As the PC port of this game does, every
  // rewritten read gets a new packet number.
  static uint32_t packet = 0;
  const uint32_t number = ++packet;
  uint8_t* p = base + state_ptr;
  p[0] = uint8_t(number >> 24);
  p[1] = uint8_t(number >> 16);
  p[2] = uint8_t(number >> 8);
  p[3] = uint8_t(number);
}

REX_EXTERN(__wrap___imp__XamInputSetState) {
  std::lock_guard<std::mutex> guard(InputMutex());
  __real___imp__XamInputSetState(ctx, base);
}

// r3 = user index, r4 = flags, r5 = X_INPUT_CAPABILITIES*
REX_EXTERN(__wrap___imp__XamInputGetCapabilities) {
  const uint32_t user_index = ctx.r3.u32;
  const uint32_t caps_ptr = ctx.r5.u32;
  {
    std::lock_guard<std::mutex> guard(InputMutex());
    __real___imp__XamInputGetCapabilities(ctx, base);
  }
#if defined(TBRB_PC_TEST)
  if (TestPadPath() && caps_ptr != 0 && (user_index == 0 || user_index == kUserIndexAny)) {
    std::fill(base + caps_ptr, base + caps_ptr + 20, uint8_t(0));
    base[caps_ptr] = 1;      // XINPUT_DEVTYPE_GAMEPAD
    base[caps_ptr + 1] = 1;  // gamepad, rewritten below
    ctx.r3.u64 = 0;
  }
#endif
  const uint32_t slot = user_index == kUserIndexAny ? 0 : user_index;
  tbrb::instruments::State usb;
  if (ctx.r3.u32 != 0 && caps_ptr != 0 && UsbInstrument(slot, &usb)) {
    std::fill(base + caps_ptr, base + caps_ptr + 20, uint8_t(0));
    base[caps_ptr] = 1;  // XINPUT_DEVTYPE_GAMEPAD; its subtype below
    ctx.r3.u64 = 0;
  }
  if (ctx.r3.u32 != 0 || caps_ptr == 0) return;  // not connected, or nothing to rewrite
  if (slot >= kMaxUsers) return;
  if (Unplugged(slot)) {
    ctx.r3.u64 = 0x48F;  // ERROR_DEVICE_NOT_CONNECTED
    return;
  }
  const uint8_t sub_type = SubTypeOf(slot);
  if (sub_type != kKeep) base[caps_ptr + 1] = sub_type;  // SubType, one byte
#if defined(TBRB_PC_TEST)
  static uint8_t logged[kMaxUsers] = {0xFF, 0xFF, 0xFF, 0xFF};
  if (logged[slot] != sub_type) {
    logged[slot] = sub_type;
    REXLOG_INFO("test pad: the game read controller {}'s type: subtype {:#x}", slot, sub_type);
  }
#endif
}
