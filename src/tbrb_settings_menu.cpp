// The Settings menu in the game's main menu.
//
// The menu itself is the game's: its main menu list gets one more pop-up entry, Settings, after
// Options, and each setting is a sub-menu of its choices, drawn, animated and navigated by the
// game's own code with its own art and sounds (tbrb_menu_patch.cpp has the script changes). They
// are made in memory as the game reads its files: the archive header (gen/main_xbox.hdr) points the
// changed script files at new copies placed after the end of the last archive file, which reads as
// longer than it is (SDK, VirtualFileSystem::PatchFile). Nothing is written to the game's files.
//
// The scripts reach the port through `printf`, one of the game's script functions that none of
// its scripts use (counted over all 493 of them):
//   {printf tbrb select SETTING CHOICE}  applies a choice, saves it in tbrb.toml, returns 1 when it
//                                        takes effect at the next start (the menu then says so)
//   {printf tbrb current SETTING}        index of the current choice, -1 if none matches
//   {printf tbrb label ENTRY}            index of the value to show in the entry's label, -1 for
//                                        none (Player Name and the groups show no value); for a
//                                        button row, its button in the script's tbrb_button_names
//   {printf tbrb capture ROW}            the next button pressed is taken for that button row
//                                        (tbrb_input.cpp, TbrbCaptureStart)
//   {printf tbrb capture_poll}           0 while waiting, 1 once a button was taken (it is then
//                                        set and saved: the layout becomes "custom"), 2 if the
//                                        current one was kept (+, or 20 s)
//   {printf tbrb lobby 1|0}              the band lobby opened or left: there Minus held opens
//                                        the per-player instruments instead of No Fail
// Any other use of printf runs the game's own function. Arguments are evaluated with the game's own
// evaluator (sub_823A51E8), as its functions do.
//
// Saving changes only the lines of the settings involved in tbrb.toml, so its comments stay.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include <rex/audio/downmix.h>
#include <rex/cvar.h>
#include <rex/filesystem.h>
#include <rex/filesystem/file.h>
#include <rex/filesystem/file_patch.h>
#include <rex/filesystem/vfs.h>
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/ppc/context.h>
#include <rex/ppc/func.h>
#include <rex/runtime.h>
#include <rex/system/xmemory.h>

#include "tbrb_menu_patch.h"
#include "tbrb_update.h"

#ifdef __SWITCH__
#include <switch.h>
#endif

REXCVAR_DEFINE_BOOL(tbrb_settings_menu, true, "TBRB/Gameplay",
                    "Settings in the main menu|A Settings pop-up after Options in the game's main "
                    "menu: frame rate, 3D resolution, brightness, volume, language, player name "
                    "and controls (layout, button mapping, auto strum)")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_BOOL(tbrb_offline_menus, true, "TBRB/Gameplay",
                    "Menus without online features|The game's menus without its Xbox LIVE parts: "
                    "online Quickplay, Player and Ranked Match, Xbox LIVE Story, Leaderboards, "
                    "party options, the Music Store, download counts and texts, the vocals "
                    "intro's chat callout and the online tips. Off: the menus as on the "
                    "disc")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);

// Theater Mode's sounds (SETTINGS > SOUND): the main menu's THEATER MODE picks the theater's mode
// with or without them (tbrb_menu_patch.cpp, TheaterModes).
REXCVAR_DEFINE_BOOL(tbrb_theater_sfx, false, "TBRB/Audio",
                    "Theater Mode sound effects|Theater Mode plays the gameplay sounds as Quickplay "
                    "does: Overdrive (Beatlemania), streaks, the track's and the song's end sounds. "
                    "Off: none of them. Applies when THEATER MODE is chosen in the main menu");
REXCVAR_DEFINE_BOOL(tbrb_theater_crowd, false, "TBRB/Audio",
                    "Theater Mode crowd sounds|Theater Mode plays the venue's crowd as Quickplay "
                    "does: its noise, its cheers and its reactions. Off: no crowd. Applies when "
                    "THEATER MODE is chosen in the main menu");

REXCVAR_DEFINE_UINT32(tbrb_volume, 100, "TBRB/Audio",
                      "Volume|The game's own volume, apart from the console's: 100 is the game's "
                      "full level (its loudest songs already reach the top, so it does not go "
                      "higher), lower values on a curve that sounds even (the gain is the square "
                      "of the value: 70 is about -6 dB, 40 about -16 dB)")
    .range(0, 100);

REXCVAR_DECLARE(uint32_t, tbrb_frame_vblanks_handheld);
REXCVAR_DECLARE(uint32_t, tbrb_frame_vblanks_docked);
REXCVAR_DECLARE(double, tbrb_native_scene_scale);
REXCVAR_DECLARE(bool, tbrb_native_scene_dynamic);
REXCVAR_DECLARE(std::string, tbrb_language);
REXCVAR_DECLARE(std::string, tbrb_player_name);
REXCVAR_DECLARE(std::string, tbrb_controls);
REXCVAR_DECLARE(bool, tbrb_auto_strum);
REXCVAR_DECLARE(bool, tbrb_chart_strum);
REXCVAR_DECLARE(bool, tbrb_theater_awake);
REXCVAR_DECLARE(double, tbrb_display_gamma);
REXCVAR_DECLARE(bool, tbrb_rumble);
REXCVAR_DECLARE(std::string, tbrb_instruments);
REXCVAR_DECLARE(bool, tbrb_menu_back_b);
REXCVAR_DECLARE(std::string, tbrb_whammy);
REXCVAR_DEFINE_BOOL(tbrb_switch_prompts, true, "TBRB/Controls",
                    "Switch button prompts|The game's button prompts (the menus' help bar) show the "
                    "Switch buttons of your controls instead of the Xbox 360 buttons and the "
                    "guitar's coloured frets. Off: as on the Xbox 360")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);
REXCVAR_DECLARE(std::string, tbrb_drum_controls);
REXCVAR_DECLARE(std::string, tbrb_real_instruments);
REXCVAR_DECLARE(bool, tbrb_custom_songs);
REXCVAR_DECLARE(bool, tbrb_discord);
REXCVAR_DECLARE(std::string, tbrb_discord_icon);
REXCVAR_DECLARE(double, tbrb_display_saturation);
REXCVAR_DECLARE(double, tbrb_display_sharpness);
REXCVAR_DECLARE(std::string, tbrb_mic);
REXCVAR_DECLARE(bool, tbrb_dlc);
REXCVAR_DECLARE(std::string, tbrb_cpu_cores);
REXCVAR_DECLARE(uint32_t, tbrb_rumble_strength);
REXCVAR_DECLARE(bool, tbrb_update_check);
REXCVAR_DECLARE(std::string, tbrb_map_green);
REXCVAR_DECLARE(std::string, tbrb_map_red);
REXCVAR_DECLARE(std::string, tbrb_map_yellow);
REXCVAR_DECLARE(std::string, tbrb_map_blue);
REXCVAR_DECLARE(std::string, tbrb_map_orange);
REXCVAR_DECLARE(std::string, tbrb_map_overdrive);

void TbrbApplyPlayerName(rex::Runtime* runtime);
std::string TbrbLayoutButton(int action);
void TbrbRumbleEvent(bool miss, int pad);
void TbrbRumbleSample();
void TbrbCaptureStart(bool overdrive);
int TbrbCapturePoll(std::string* button);
void TbrbSetInSong(bool on);
void TbrbSetSongMenu(bool on);
void TbrbSetLobby(bool on);  // tbrb_input.cpp
void TbrbTheaterSet(bool on);
void TbrbInstrumentsChanged();  // tbrb_input.cpp
std::array<std::string, 4> TbrbInstrumentsByPlayer();  // tbrb_input.cpp
bool TbrbRealInstrument(uint32_t slot);  // tbrb_input.cpp
void TbrbTheaterAwakeChanged();  // tbrb_theater.cpp
// tbrb_song_chart.cpp
void TbrbChartInstall(rex::Runtime* runtime);
void TbrbChartSong(const std::string& song);
void TbrbChartPlayer(int pad, const std::string& part, const std::string& difficulty);
void TbrbChartSongEnd();
void TbrbChartJudged(bool miss, int pad);

// printf's script function, and the game's evaluator of a script argument (returns the value's
// node: a command runs, a $variable gives its value, a [property] its value).
extern "C" REX_FUNC(__imp__sub_823BA8D8);
extern "C" REX_FUNC(__imp__sub_823A51E8);

namespace {

rex::Runtime* g_runtime = nullptr;
std::filesystem::path g_config_path;
bool g_installed = false;

// --- tbrb.toml ---------------------------------------------------------------------------------

std::string TomlString(const std::string& s) {
  std::string out = "\"";
  for (char c : s) {
    if (c == '"' || c == '\\') out += '\\';
    out += c;
  }
  return out + "\"";
}

std::string TomlDouble(double v) {
  char b[32];
  std::snprintf(b, sizeof(b), "%.2f", v);
  std::string s = b;
  while (s.size() > 3 && s.back() == '0' && s[s.size() - 2] != '.') s.pop_back();
  return s;
}

// Sets `key = value` in the settings file: the existing line is replaced (the first one that is
// not a comment), or the line is added at the end. Since 1.1.0 through the SDK
// (rex::cvar::WriteConfigValues): written to tbrb.toml.tmp and then put in place, under the same
// lock as the debug menu's "Save", so a game closed while saving, or two saves at once, can no
// longer leave a cut or mixed file (which at the next start lost every setting).
void SaveSettings(const std::vector<std::pair<std::string, std::string>>& values) {
  if (g_config_path.empty()) return;
  if (!rex::cvar::WriteConfigValues(g_config_path, values)) {
    REXLOG_WARN("settings menu: could not write {}", g_config_path.string());
    return;
  }
  for (const auto& [key, value] : values) REXLOG_INFO("settings menu: saved {} = {}", key, value);
}

// --- the settings ------------------------------------------------------------------------------

constexpr int kNow = 0;        // applied while playing
constexpr int kNextStart = 1;  // applies at the next start

bool Near(double a, double b) { return std::fabs(a - b) < 0.005; }

int FrameRateCurrent() {
  const uint32_t h = REXCVAR_GET(tbrb_frame_vblanks_handheld);
  const uint32_t d = REXCVAR_GET(tbrb_frame_vblanks_docked);
  if (h == 2 && d == 1) return 0;
  if (h == 2 && d == 2) return 1;
  if (h == 1 && d == 1) return 2;
  return -1;
}

int FrameRateSelect(size_t choice) {
  static const uint32_t kVblanks[3][2] = {{2, 1}, {2, 2}, {1, 1}};
  REXCVAR_SET(tbrb_frame_vblanks_handheld, kVblanks[choice][0]);
  REXCVAR_SET(tbrb_frame_vblanks_docked, kVblanks[choice][1]);
  SaveSettings({{"tbrb_frame_vblanks_handheld", std::to_string(kVblanks[choice][0])},
                {"tbrb_frame_vblanks_docked", std::to_string(kVblanks[choice][1])}});
  return kNow;
}

const double kScales[] = {1.0, 1.0, 0.85, 0.75, 0.6};

int ResolutionCurrent() {
  const double scale = REXCVAR_GET(tbrb_native_scene_scale);
  if (REXCVAR_GET(tbrb_native_scene_dynamic)) return Near(scale, 1.0) ? 0 : -1;
  for (int k = 1; k < 5; ++k) {
    if (Near(scale, kScales[k])) return k;
  }
  return -1;
}

int ResolutionSelect(size_t choice) {
  const bool dynamic = choice == 0;
  REXCVAR_SET(tbrb_native_scene_scale, kScales[choice]);
  REXCVAR_SET(tbrb_native_scene_dynamic, dynamic);
  SaveSettings({{"tbrb_native_scene_scale", TomlDouble(kScales[choice])},
                {"tbrb_native_scene_dynamic", dynamic ? "true" : "false"}});
  return kNextStart;
}

const char* const kLanguages[] = {"auto", "english", "french", "german", "spanish", "italian"};

int LanguageCurrent() {
  const std::string v = REXCVAR_GET(tbrb_language);
  for (int k = 0; k < 6; ++k) {
    if (v == kLanguages[k]) return k;
  }
  return -1;
}

int LanguageSelect(size_t choice) {
  REXCVAR_SET(tbrb_language, std::string(kLanguages[choice]));
  SaveSettings({{"tbrb_language", TomlString(kLanguages[choice])}});
  return kNextStart;
}

int NameCurrent() {
  return REXCVAR_GET(tbrb_player_name).empty() ? 0 : 1;
}

// The Switch's keyboard for a name; empty if cancelled.
std::string AskName(const std::string& current) {
#ifdef __SWITCH__
  SwkbdConfig kbd;
  if (R_FAILED(swkbdCreate(&kbd, 0))) {
    REXLOG_WARN("settings menu: the keyboard could not be opened");
    return {};
  }
  swkbdConfigMakePresetUserName(&kbd);
  swkbdConfigSetStringLenMax(&kbd, 15);
  swkbdConfigSetInitialText(&kbd, current.c_str());
  char out[64] = {};
  const Result rc = swkbdShow(&kbd, out, sizeof(out));
  swkbdClose(&kbd);
  return R_SUCCEEDED(rc) ? std::string(out) : std::string();
#else
  (void)current;
#if defined(TBRB_PC_TEST)
  // PC test only: the "keyboard" answers with $TBRB_TEST_KEYBOARD.
  if (const char* v = std::getenv("TBRB_TEST_KEYBOARD")) return v;
#endif
  return {};
#endif
}

int NameSelect(size_t choice) {
  std::string name;
  if (choice == 1) {
    name = AskName(REXCVAR_GET(tbrb_player_name));
    // Trimmed; nothing typed (or cancelled) changes nothing.
    const size_t a = name.find_first_not_of(' ');
    if (a == std::string::npos) return kNow;
    name = name.substr(a, name.find_last_not_of(' ') - a + 1);
  }
  REXCVAR_SET(tbrb_player_name, name);
  SaveSettings({{"tbrb_player_name", TomlString(name)}});
  TbrbApplyPlayerName(g_runtime);
  // The game reads the name when a player signs in, so the band shows it from the next start.
  return kNextStart;
}

const char* const kLayouts[] = {"triggers", "original", "custom"};

int ControlsCurrent() {
  const std::string v = REXCVAR_GET(tbrb_controls);
  for (int k = 0; k < 3; ++k) {
    if (v == kLayouts[k]) return k;
  }
  return -1;
}

int ControlsSelect(size_t choice) {
  REXCVAR_SET(tbrb_controls, std::string(kLayouts[choice]));
  SaveSettings({{"tbrb_controls", TomlString(kLayouts[choice])}});
  return kNow;
}

// Auto Strum: Smart (by the song's chart), Simple (every press waits the chord window) or Off.
int StrumCurrent() {
  if (!REXCVAR_GET(tbrb_auto_strum)) return 2;
  return REXCVAR_GET(tbrb_chart_strum) ? 0 : 1;
}

int StrumSelect(size_t choice) {
  REXCVAR_SET(tbrb_auto_strum, choice != 2);
  if (choice != 2) REXCVAR_SET(tbrb_chart_strum, choice == 0);
  SaveSettings({{"tbrb_auto_strum", choice != 2 ? "true" : "false"},
                {"tbrb_chart_strum", (choice == 2 ? REXCVAR_GET(tbrb_chart_strum) : choice == 0)
                                         ? "true"
                                         : "false"}});
  return kNow;
}

// B goes back in menus: the buttons at once, the on-screen prompt of "back" at the next start.
int MenuBackCurrent() { return REXCVAR_GET(tbrb_menu_back_b) ? 0 : 1; }

int MenuBackSelect(size_t choice) {
  REXCVAR_SET(tbrb_menu_back_b, choice == 0);
  SaveSettings({{"tbrb_menu_back_b", choice == 0 ? "true" : "false"}});
  return kNextStart;
}

// Theater Mode keeps the screen on (tbrb_theater.cpp).
int TheaterAwakeCurrent() { return REXCVAR_GET(tbrb_theater_awake) ? 0 : 1; }

int TheaterAwakeSelect(size_t choice) {
  REXCVAR_SET(tbrb_theater_awake, choice == 0);
  SaveSettings({{"tbrb_theater_awake", choice == 0 ? "true" : "false"}});
  TbrbTheaterAwakeChanged();
  return kNow;
}

// Higher gamma darkens the mid-tones (tbrb_display_gamma), so "High" brightness is the lowest.
const double kGammas[] = {1.0, 1.15, 1.3};

int BrightnessCurrent() {
  for (int k = 0; k < 3; ++k) {
    if (Near(REXCVAR_GET(tbrb_display_gamma), kGammas[k])) return k;
  }
  return -1;
}

int BrightnessSelect(size_t choice) {
  REXCVAR_SET(tbrb_display_gamma, kGammas[choice]);
  SaveSettings({{"tbrb_display_gamma", TomlDouble(kGammas[choice])}});
  return kNow;
}

const uint32_t kVolumes[] = {100, 85, 70, 55, 40, 25, 10};

void ApplyVolume() {
  const double v = std::min<uint32_t>(REXCVAR_GET(tbrb_volume), 100) / 100.0;
  rex::audio::SetOutputGain(float(v * v));
}

int VolumeCurrent() {
  for (int k = 0; k < 7; ++k) {
    if (REXCVAR_GET(tbrb_volume) == kVolumes[k]) return k;
  }
  return -1;
}

int VolumeSelect(size_t choice) {
  REXCVAR_SET(tbrb_volume, kVolumes[choice]);
  ApplyVolume();
  SaveSettings({{"tbrb_volume", std::to_string(kVolumes[choice])}});
  return kNow;
}

int UpdateCheckCurrent() { return REXCVAR_GET(tbrb_update_check) ? 0 : 1; }

int UpdateCheckSelect(size_t choice) {
  REXCVAR_SET(tbrb_update_check, choice == 0);
  SaveSettings({{"tbrb_update_check", choice == 0 ? "true" : "false"}});
  return 0;
}

// Vibration: Off, or on at a strength (tbrb_rumble and tbrb_rumble_strength in one list).
const uint32_t kStrengths[] = {20, 40, 60, 80, 100};

int RumbleCurrent() {
  if (!REXCVAR_GET(tbrb_rumble)) return 0;
  for (int k = 0; k < 5; ++k) {
    if (REXCVAR_GET(tbrb_rumble_strength) == kStrengths[k]) return k + 1;
  }
  return -1;
}

int RumbleSelect(size_t choice) {
  const bool on = choice > 0;
  REXCVAR_SET(tbrb_rumble, on);
  std::vector<std::pair<std::string, std::string>> values = {{"tbrb_rumble", on ? "true" : "false"}};
  if (on) {
    REXCVAR_SET(tbrb_rumble_strength, kStrengths[choice - 1]);
    values.push_back({"tbrb_rumble_strength", std::to_string(kStrengths[choice - 1])});
  }
  SaveSettings(values);
  TbrbRumbleSample();  // a tick at the new strength; nothing when off
  return kNow;
}

// Picture (1.1.0): colour saturation and sharpening of the final picture, read every frame.
const double kSaturations[] = {1.0, 1.15, 1.3};

int SaturationCurrent() {
  for (int k = 0; k < 3; ++k) {
    if (Near(REXCVAR_GET(tbrb_display_saturation), kSaturations[k])) return k;
  }
  return -1;
}

int SaturationSelect(size_t choice) {
  REXCVAR_SET(tbrb_display_saturation, kSaturations[choice]);
  SaveSettings({{"tbrb_display_saturation", TomlDouble(kSaturations[choice])}});
  return kNow;
}

const double kSharpness[] = {0.0, 0.2, 0.4, 0.6};

int SharpnessCurrent() {
  for (int k = 0; k < 4; ++k) {
    if (Near(REXCVAR_GET(tbrb_display_sharpness), kSharpness[k])) return k;
  }
  return -1;
}

int SharpnessSelect(size_t choice) {
  REXCVAR_SET(tbrb_display_sharpness, kSharpness[choice]);
  SaveSettings({{"tbrb_display_sharpness", TomlDouble(kSharpness[choice])}});
  return kNow;
}

// The game's button prompts: Switch buttons or the Xbox 360 ones (drawn when the game loads them).
int PromptsCurrent() { return REXCVAR_GET(tbrb_switch_prompts) ? 0 : 1; }

int PromptsSelect(size_t choice) {
  REXCVAR_SET(tbrb_switch_prompts, choice == 0);
  SaveSettings({{"tbrb_switch_prompts", choice == 0 ? "true" : "false"}});
  return kNextStart;
}

const char* const kWhammy[] = {"right stick", "left stick", "off"};

int WhammyCurrent() {
  const std::string v = REXCVAR_GET(tbrb_whammy);
  for (int k = 0; k < 3; ++k) {
    if (v == kWhammy[k]) return k;
  }
  return -1;
}

int WhammySelect(size_t choice) {
  REXCVAR_SET(tbrb_whammy, std::string(kWhammy[choice]));
  SaveSettings({{"tbrb_whammy", TomlString(kWhammy[choice])}});
  return kNow;
}

// --- button mapping ----------------------------------------------------------------------------

// The button rows: green, red, yellow, blue, orange, overdrive (TbrbLayoutButton's actions).
const char* const kButtonRows[6] = {"tbrb_map_green",  "tbrb_map_red",    "tbrb_map_yellow",
                                    "tbrb_map_blue",   "tbrb_map_orange", "tbrb_map_overdrive"};
// The script's tbrb_button_names, by the settings' button names.
const char* const kButtonNames[] = {"ZL",   "L",    "R",     "ZR",   "A",     "B",
                                    "X",    "Y",    "Up",    "Down", "Left",  "Right",
                                    "Plus", "Minus", "LStick", "RStick", "none"};
// Buttons a fret takes when it must give up its own and none is left over, in this order.
const char* const kFretButtons[] = {"ZL", "L", "R", "ZR", "A", "B", "X", "Y", "Left", "Right"};

int ButtonRow(const std::string& token) {
  for (int k = 0; k < 6; ++k) {
    if (token == kButtonRows[k]) return k;
  }
  return -1;
}

int ButtonLabel(int row) {
  std::string name = TbrbLayoutButton(row);
  if (row == 5 && name == "none") name = "Minus";  // Minus always is overdrive
  for (size_t k = 0; k < std::size(kButtonNames); ++k) {
    if (name == kButtonNames[k]) return int(k);
  }
  return -1;
}

// Gives `button` to a row. The layout becomes "custom", starting from the current one's buttons;
// a row that had the button takes this row's old one (a fret with nothing to take gets the first
// fret button no row uses).
void AssignButton(int row, std::string button) {
  if (row == 5 && button == "Minus") button = "none";
  std::string names[6];
  for (int k = 0; k < 6; ++k) names[k] = TbrbLayoutButton(k);
  const std::string old = names[row];
  for (int k = 0; k < 6; ++k) {
    if (k == row || names[k] != button || button == "none") continue;
    names[k] = old;
    if (k < 5 && (old == "none" || old.empty())) {
      for (const char* b : kFretButtons) {
        if (std::find(std::begin(names), std::end(names), b) == std::end(names) && b != button) {
          names[k] = b;
          break;
        }
      }
    }
  }
  names[row] = button;
  REXCVAR_SET(tbrb_map_green, names[0]);
  REXCVAR_SET(tbrb_map_red, names[1]);
  REXCVAR_SET(tbrb_map_yellow, names[2]);
  REXCVAR_SET(tbrb_map_blue, names[3]);
  REXCVAR_SET(tbrb_map_orange, names[4]);
  REXCVAR_SET(tbrb_map_overdrive, names[5]);
  REXCVAR_SET(tbrb_controls, std::string("custom"));
  std::vector<std::pair<std::string, std::string>> values = {{"tbrb_controls", TomlString("custom")}};
  for (int k = 0; k < 6; ++k) values.push_back({kButtonRows[k], TomlString(names[k])});
  SaveSettings(values);
  REXLOG_INFO("settings menu: buttons green {}, red {}, yellow {}, blue {}, orange {}, overdrive {}",
              names[0], names[1], names[2], names[3], names[4], names[5]);
}

int g_capture_row = -1;

int CapturePoll() {
  std::string button;
  const int result = TbrbCapturePoll(&button);
  if (result == 0 || g_capture_row < 0) return result;
  const int row = g_capture_row;
  g_capture_row = -1;
  if (result == 1 && !button.empty()) {
    REXLOG_INFO("settings menu: {} = {}", kButtonRows[row], button);
    AssignButton(row, button);
    return 1;
  }
  REXLOG_INFO("settings menu: {} kept", kButtonRows[row]);
  return 2;
}

struct Actions {
  const char* token;
  int (*current)();
  int (*select)(size_t);
  bool label_shows_value;
};

// 1.1.0: each controller's instrument (tbrb_instruments; since the console test it changes
// at once: the port's mapping, and each changed controller shown to the game as unplugged for a
// moment and plugged in again, so the game reads its new type, tbrb_input.cpp), the drums' buttons,
// the Discord status and the downloadable content.
// "gamepad" is the vocalist's controller (the game offers vocals when a microphone is connected).
const char* const kInstruments[] = {"guitar", "bass", "drums", "gamepad"};

// 1.2.0: after them, the same played on a Guitar Hero Wii instrument (tbrb_real_instruments). USB
// instruments need no choice: they are found when they are plugged in.
int InstrumentChoice(const std::string& instrument, bool wii) {
  for (int k = 0; k < 4; ++k) {
    if (instrument == kInstruments[k]) return wii && k < 3 ? k + 4 : k;
  }
  return -1;
}

void SaveInstruments(const std::array<std::string, 4>& instruments,
                     const std::array<bool, 4>& wii) {
  std::string spec, reals;
  for (size_t i = 0; i < instruments.size(); ++i) {
    if (i) {
      spec += ',';
      reals += ',';
    }
    spec += instruments[i];
    reals += wii[i] ? "on" : "off";
  }
  REXCVAR_SET(tbrb_instruments, spec);
  REXCVAR_SET(tbrb_real_instruments, reals);
  SaveSettings({{"tbrb_instruments", TomlString(spec)},
                {"tbrb_real_instruments", TomlString(reals)}});
  TbrbInstrumentsChanged();  // the port's mapping now, and a replug so the game reads the new type
}

template <size_t Player>
int PlayerInstrumentCurrent() {
  return InstrumentChoice(TbrbInstrumentsByPlayer()[Player], TbrbRealInstrument(Player));
}

template <size_t Player>
int PlayerInstrumentSelect(size_t choice) {
  auto instruments = TbrbInstrumentsByPlayer();
  std::array<bool, 4> wii = {};
  for (size_t i = 0; i < wii.size(); ++i) wii[i] = TbrbRealInstrument(i);
  const bool wii_choice = choice >= 4;
  instruments[Player] = kInstruments[wii_choice ? choice - 4 : choice];
  wii[Player] = wii_choice;
  SaveInstruments(instruments, wii);
  return kNow;
}

const char* const kDrumLayouts[] = {"triggers", "face"};

int DrumLayoutCurrent() {
  const std::string v = REXCVAR_GET(tbrb_drum_controls);
  for (int k = 0; k < 2; ++k) {
    if (v == kDrumLayouts[k]) return k;
  }
  return -1;
}

int DrumLayoutSelect(size_t choice) {
  REXCVAR_SET(tbrb_drum_controls, std::string(kDrumLayouts[choice]));
  SaveSettings({{"tbrb_drum_controls", TomlString(kDrumLayouts[choice])}});
  return kNow;
}

int MicCurrent() { return REXCVAR_GET(tbrb_mic) == "off" ? 1 : 0; }

int MicSelect(size_t choice) {
  REXCVAR_SET(tbrb_mic, std::string(choice == 0 ? "auto" : "off"));
  SaveSettings({{"tbrb_mic", TomlString(choice == 0 ? "auto" : "off")}});
  return kNextStart;  // the game's microphone threads start with the game
}

int DiscordCurrent() { return REXCVAR_GET(tbrb_discord) ? 0 : 1; }

int DiscordSelect(size_t choice) {
  REXCVAR_SET(tbrb_discord, choice == 0);
  SaveSettings({{"tbrb_discord", choice == 0 ? "true" : "false"}});
  return kNow;  // tbrb_discord.cpp writes or removes its file within 2 s
}

const char* const kDiscordIcons[] = {"sunburst", "flower", "none"};

int DiscordIconCurrent() {
  const std::string v = REXCVAR_GET(tbrb_discord_icon);
  for (int k = 0; k < 3; ++k) {
    if (v == kDiscordIcons[k]) return k;
  }
  return -1;
}

int DiscordIconSelect(size_t choice) {
  REXCVAR_SET(tbrb_discord_icon, std::string(kDiscordIcons[choice]));
  SaveSettings({{"tbrb_discord_icon", TomlString(kDiscordIcons[choice])}});
  return kNow;  // tbrb_discord.cpp writes the file again within 2 s
}

int DlcCurrent() {
  const bool official = REXCVAR_GET(tbrb_dlc), custom = REXCVAR_GET(tbrb_custom_songs);
  return official ? (custom ? 0 : 1) : (custom ? 2 : 3);
}

int DlcSelect(size_t choice) {
  const bool official = choice < 2, custom = choice == 0 || choice == 2;
  REXCVAR_SET(tbrb_dlc, official);
  REXCVAR_SET(tbrb_custom_songs, custom);
  SaveSettings({{"tbrb_dlc", official ? "true" : "false"},
                {"tbrb_custom_songs", custom ? "true" : "false"}});
  return kNextStart;  // the packages are registered as the game starts
}

// Theater Mode's gameplay sounds and crowd: read when THEATER MODE is chosen in the main menu.
int TheaterSfxCurrent() { return REXCVAR_GET(tbrb_theater_sfx) ? 0 : 1; }

int TheaterSfxSelect(size_t choice) {
  REXCVAR_SET(tbrb_theater_sfx, choice == 0);
  SaveSettings({{"tbrb_theater_sfx", choice == 0 ? "true" : "false"}});
  return kNow;
}

int TheaterCrowdCurrent() { return REXCVAR_GET(tbrb_theater_crowd) ? 0 : 1; }

int TheaterCrowdSelect(size_t choice) {
  REXCVAR_SET(tbrb_theater_crowd, choice == 0);
  SaveSettings({{"tbrb_theater_crowd", choice == 0 ? "true" : "false"}});
  return kNow;
}

// Three or four cores (tbrb_cores.cpp): the threads are placed when they start.
int CoresCurrent() { return REXCVAR_GET(tbrb_cpu_cores) == "3" ? 1 : 0; }

int CoresSelect(size_t choice) {
  const char* value = choice == 0 ? "4" : "3";
  REXCVAR_SET(tbrb_cpu_cores, std::string(value));
  SaveSettings({{"tbrb_cpu_cores", TomlString(value)}});
  return kNextStart;
}

const Actions kActions[] = {
    {"tbrb_frame_rate", FrameRateCurrent, FrameRateSelect, true},
    {"tbrb_resolution", ResolutionCurrent, ResolutionSelect, true},
    {"tbrb_brightness", BrightnessCurrent, BrightnessSelect, true},
    {"tbrb_volume", VolumeCurrent, VolumeSelect, true},
    {"tbrb_language", LanguageCurrent, LanguageSelect, true},
    {"tbrb_player_name", NameCurrent, NameSelect, false},
    {"tbrb_controls", ControlsCurrent, ControlsSelect, true},
    {"tbrb_strum", StrumCurrent, StrumSelect, true},
    {"tbrb_rumble", RumbleCurrent, RumbleSelect, true},
    {"tbrb_update_check", UpdateCheckCurrent, UpdateCheckSelect, true},
    {"tbrb_instrument_player_1", PlayerInstrumentCurrent<0>, PlayerInstrumentSelect<0>, true},
    {"tbrb_instrument_player_2", PlayerInstrumentCurrent<1>, PlayerInstrumentSelect<1>, true},
    {"tbrb_instrument_player_3", PlayerInstrumentCurrent<2>, PlayerInstrumentSelect<2>, true},
    {"tbrb_instrument_player_4", PlayerInstrumentCurrent<3>, PlayerInstrumentSelect<3>, true},
    {"tbrb_drum_layout", DrumLayoutCurrent, DrumLayoutSelect, true},
    {"tbrb_mic", MicCurrent, MicSelect, true},
    {"tbrb_discord", DiscordCurrent, DiscordSelect, true},
    {"tbrb_dlc", DlcCurrent, DlcSelect, true},
    {"tbrb_cpu_cores", CoresCurrent, CoresSelect, true},
    {"tbrb_saturation", SaturationCurrent, SaturationSelect, true},
    {"tbrb_sharpness", SharpnessCurrent, SharpnessSelect, true},
    {"tbrb_prompts", PromptsCurrent, PromptsSelect, true},
    {"tbrb_whammy", WhammyCurrent, WhammySelect, true},
    {"tbrb_discord_icon", DiscordIconCurrent, DiscordIconSelect, true},
    {"tbrb_theater_sfx", TheaterSfxCurrent, TheaterSfxSelect, true},
    {"tbrb_theater_crowd", TheaterCrowdCurrent, TheaterCrowdSelect, true},
    {"tbrb_theater_awake", TheaterAwakeCurrent, TheaterAwakeSelect, true},
    {"tbrb_menu_back", MenuBackCurrent, MenuBackSelect, true},
};

// The menu table's setting and the port's actions for it, by token.
bool Lookup(const std::string& token, const tbrb::menu::Setting** setting, const Actions** actions) {
  const tbrb::menu::Setting* s = tbrb::menu::FindSetting(token);
  if (!s || s->choices.empty()) return false;
  for (const Actions& a : kActions) {
    if (token == a.token) {
      *setting = s;
      *actions = &a;
      return true;
    }
  }
  return false;
}

// --- the bridge --------------------------------------------------------------------------------

uint32_t Load32(const uint8_t* base, uint32_t a) {
  uint32_t v;
  std::memcpy(&v, base + a, 4);
  return __builtin_bswap32(v);
}

uint16_t Load16(const uint8_t* base, uint32_t a) {
  uint16_t v;
  std::memcpy(&v, base + a, 2);
  return __builtin_bswap16(v);
}

void Store32(uint8_t* base, uint32_t a, uint32_t v) {
  v = __builtin_bswap32(v);
  std::memcpy(base + a, &v, 4);
}

constexpr uint32_t kNodeInt = 0x00, kNodeSymbol = 0x05;

std::string CString(const uint8_t* base, uint32_t a) {
  std::string s;
  if (!a) return s;
  for (uint32_t k = 0; k < 256; ++k) {
    const char c = char(base[a + k]);
    if (!c) break;
    s += c;
  }
  return s;
}

// A literal symbol node (unevaluated): its text, or empty.
std::string LiteralSymbol(const uint8_t* base, uint32_t node) {
  if (Load32(base, node + 4) != kNodeSymbol) return {};
  return CString(base, Load32(base, node));
}

// Evaluates a script argument with the game's evaluator; the symbol it gives, or empty.
std::string EvaluatedSymbol(PPCContext& ctx, uint8_t* base, uint32_t node) {
  ctx.r3.u64 = node;
  __imp__sub_823A51E8(ctx, base);
  const uint32_t value = ctx.r3.u32;
  if (!value || Load32(base, value + 4) != kNodeSymbol) return {};
  return CString(base, Load32(base, value));
}

// Evaluates a script argument; the integer it gives, or `fallback`.
int EvaluatedInt(PPCContext& ctx, uint8_t* base, uint32_t node, int fallback) {
  ctx.r3.u64 = node;
  __imp__sub_823A51E8(ctx, base);
  const uint32_t value = ctx.r3.u32;
  if (!value || Load32(base, value + 4) != kNodeInt) return fallback;
  return int(Load32(base, value));
}

int Command(PPCContext& ctx, uint8_t* base, uint32_t nodes, int size) {
  const std::string command = size > 2 ? LiteralSymbol(base, nodes + 16) : std::string();
  if (command == "capture_poll") return CapturePoll();
#if defined(TBRB_PC_TEST)
  if (command == "test_screen") {
    static std::string last;
    const std::string screen = size > 3 ? EvaluatedSymbol(ctx, base, nodes + 24) : std::string();
    if (screen != last) REXLOG_INFO("ui test: screen {}", screen);
    last = screen;
    return 0;
  }
  if (command == "test_log") {
    // {printf tbrb test_log WHAT ARG...}: each argument evaluated, a symbol or an integer.
    std::string line = size > 3 ? LiteralSymbol(base, nodes + 24) : std::string();
    for (int k = 4; k < size; ++k) {
      const uint32_t node = nodes + 8 * uint32_t(k);
      ctx.r3.u64 = node;
      __imp__sub_823A51E8(ctx, base);
      const uint32_t value = ctx.r3.u32;
      const uint32_t type = value ? Load32(base, value + 4) : 0xFFFFFFFFu;
      if (type == kNodeSymbol) {
        line += " " + CString(base, Load32(base, value));
      } else if (type == 0x12) {  // a string: its node holds an array whose first word is the text
        const uint32_t array = Load32(base, value);
        line += " \"" + (array ? CString(base, Load32(base, array)) : std::string()) + "\"";
      } else if (type == kNodeInt) {
        line += " " + std::to_string(int32_t(Load32(base, value)));
      } else {
        line += " <type " + std::to_string(type) + ">";
      }
    }
    REXLOG_INFO("ui test: {}", line);
    return 0;
  }
#endif
  // Updates (tbrb_update.cpp): {printf tbrb update_state}, update_open, update_act, update_notify,
  // update_percent, {printf tbrb update_version N}
  if (command == "update_state") return TbrbUpdateState();
  if (command == "update_open") {
    TbrbUpdateOpen();
    return 0;
  }
  if (command == "update_act") return TbrbUpdateAct();
  if (command == "update_notify") return TbrbUpdateNotify();
  if (command == "update_percent") return TbrbUpdatePercent();
  if (command == "update_version") return TbrbUpdateVersionPart(size > 3 ? EvaluatedInt(ctx, base, nodes + 24, 0) : 0);
  if (command == "song") {  // {printf tbrb song 1|0}: a gameplay screen entered or left
    const bool on = size > 3 && EvaluatedInt(ctx, base, nodes + 24, 0) != 0;
    TbrbSetInSong(on);
    if (!on) TbrbChartSongEnd();
    return 0;
  }
  if (command == "song_menu") {  // {printf tbrb song_menu 1|0}: a menu over the song, or back to it
    TbrbSetSongMenu(size > 3 && EvaluatedInt(ctx, base, nodes + 24, 0) != 0);
    return 0;
  }
  if (command == "lobby") {  // {printf tbrb lobby 1|0}: the band lobby is the current screen
    TbrbSetLobby(size > 3 && EvaluatedInt(ctx, base, nodes + 24, 0) != 0);
    return 0;
  }
  // The song's chart for the auto strum (tbrb_song_chart.cpp): {printf tbrb chart_song SONG} and
  // {printf tbrb chart_player PAD PART DIFFICULTY} as a song's screen opens.
  if (command == "chart_song") {
    TbrbChartSong(size > 3 ? EvaluatedSymbol(ctx, base, nodes + 24) : std::string());
    return 0;
  }
  if (command == "chart_player" && size > 5) {
    const int pad = EvaluatedInt(ctx, base, nodes + 24, -1);
    const std::string part = EvaluatedSymbol(ctx, base, nodes + 32);
    const std::string difficulty = EvaluatedSymbol(ctx, base, nodes + 40);
    TbrbChartPlayer(pad, part, difficulty);
    return 0;
  }
  if (command == "theater") {  // {printf tbrb theater 1|0}: Theater Mode's song started or ended
    TbrbTheaterSet(size > 3 && EvaluatedInt(ctx, base, nodes + 24, 0) != 0);
    return 0;
  }
  if (command == "rumble") {
    // {printf tbrb rumble hit} or {printf tbrb rumble miss PAD}
    const std::string kind = size > 3 ? LiteralSymbol(base, nodes + 24) : std::string();
    if (kind == "miss" && size > 4) {
      const int pad = EvaluatedInt(ctx, base, nodes + 32, -1);
      TbrbChartJudged(true, pad);
      TbrbRumbleEvent(true, pad);
    } else if (kind == "hit") {
      TbrbChartJudged(false, -1);
      TbrbRumbleEvent(false, -1);
    }
    return 0;
  }
  const std::string setting = size > 3 ? EvaluatedSymbol(ctx, base, nodes + 24) : std::string();
  const tbrb::menu::Setting* entry = tbrb::menu::FindSetting(setting);
  if (entry && !entry->items.empty()) return -1;  // a group shows no value
  if (entry && entry->action) return command == "label" ? TbrbUpdateState() : -1;
  if (entry && entry->button) {
    const int row = ButtonRow(setting);
    if (row < 0) return -1;
    if (command == "label") return ButtonLabel(row);
    if (command == "capture") {
      g_capture_row = row;
      TbrbCaptureStart(row == 5);
      REXLOG_INFO("settings menu: waiting for a button for {}", setting);
      return 0;
    }
    return -1;
  }
  const tbrb::menu::Setting* s = nullptr;
  const Actions* a = nullptr;
  if (!Lookup(setting, &s, &a)) {
    REXLOG_WARN("settings menu: {} for unknown setting \"{}\"", command, setting);
    return -1;
  }
  if (command == "current") return a->current();
  if (command == "label") return a->label_shows_value ? a->current() : -1;
  if (command == "select" && size > 4) {
    const std::string choice = EvaluatedSymbol(ctx, base, nodes + 32);
    for (size_t k = 0; k < s->choices.size(); ++k) {
      if (choice == s->choices[k]) {
        const int result = a->select(k);
        REXLOG_INFO("settings menu: {} = {}{}", setting, choice,
                    result == kNextStart ? " (next start)" : "");
        return result;
      }
    }
    REXLOG_WARN("settings menu: unknown choice \"{}\" for {}", choice, setting);
    return 0;
  }
  REXLOG_WARN("settings menu: unknown command \"{}\"", command);
  return -1;
}

}  // namespace

// 1.1.0: the Switch button each of the button font's pictures stands for, with the controls at
// start (tbrb_menu_patch.cpp, SwitchButtonGlyphs; the font's order is "ABXYgrby1234RSFsGDd0").
// The menus' meaning wins where a picture means two buttons: A selects and B goes back there.
std::array<std::string, 20> SwitchPromptGlyphs() {
  // Each picture keeps the game's colour for what it means (green selects, red goes back, the
  // frets' and pads' colours), drawn as the Switch button that does it.
  auto named = [](std::string b, const char* tint) {
    return b == "none" || b.empty() ? std::string() : b + "@" + tint;
  };
  std::array<std::string, 20> g;
  g[0] = "A@green";  // a plain pad (vocals): the SDK gives each Switch letter the Xbox one
  g[1] = "B@red";
  g[2] = "X@blue";
  g[3] = "Y@yellow";
  g[4] = "A@green";  // the green fret: A selects in every layout
  g[5] = REXCVAR_GET(tbrb_menu_back_b) ? "B@red" : named(TbrbLayoutButton(1), "red");  // back
  g[6] = named(TbrbLayoutButton(3), "blue");
  g[7] = named(TbrbLayoutButton(2), "yellow");
  g[8] = "A@green";  // the drum pads: in menus the Switch letters as the Xbox ones
  g[9] = "B@red";
  g[10] = "X@blue";
  g[11] = "Y@yellow";
  g[12] = "R@cream";
  g[13] = "Plus@cream";
  // The kick pedal: its picture is in the menus' help bar (the song list's "next category"), where
  // a drummer's L is the pedal (LB) in both layouts. (In a song it is B or D-pad down with the
  // triggers layout; up to 1.1.0's first final build the picture said B, which goes back in menus.)
  g[14] = "L@orange";
  g[15] = "Minus@cream";
  const std::string whammy = REXCVAR_GET(tbrb_whammy);
  g[16] = whammy == "left stick" ? "LStick@cream" : whammy == "off" ? "" : "RStick@cream";
  return g;
}

// printf's script function: r3 = the result node, r4 = the call's array (nodes at +0, count at
// +8; node 0 is the function's name).
REX_HOOK_RAW(sub_823BA8D8) {
  const uint32_t result = ctx.r3.u32;
  const uint32_t args = ctx.r4.u32;
  const uint32_t nodes = Load32(base, args);
  const int size = int16_t(Load16(base, args + 8));
  if (!g_installed || size < 3 || LiteralSymbol(base, nodes + 8) != "tbrb") {
    __imp__sub_823BA8D8(ctx, base);
    return;
  }
  const uint64_t lr = ctx.lr;
  const int value = Command(ctx, base, nodes, size);
  ctx.lr = lr;
  Store32(base, result, uint32_t(value));
  Store32(base, result + 4, kNodeInt);
  ctx.r3.u64 = result;
}

// After the game's executable is loaded and before it starts (TbrbApp::OnPostLaunchModule):
// builds the script changes from the game's own files, puts their checksums in the game's table
// and serves them.
void TbrbSettingsMenuInstall(rex::Runtime* runtime, const std::filesystem::path& config_path,
                             uint32_t image_base, uint32_t image_size) {
  g_runtime = runtime;
  g_config_path = config_path;
  TbrbChartInstall(runtime);
  // The volume applies whether or not the menu is there; a change in the settings overlay too.
  ApplyVolume();
  rex::cvar::RegisterChangeCallback("tbrb_volume",
                                    [](std::string_view, std::string_view) { ApplyVolume(); });
  if (REXCVAR_GET(tbrb_volume) != 100) {
    REXLOG_INFO("volume: {}%", REXCVAR_GET(tbrb_volume));
  }
  tbrb::menu::Options options;
  options.settings_menu = REXCVAR_GET(tbrb_settings_menu);
  options.offline_menus = REXCVAR_GET(tbrb_offline_menus);
  // The hit and miss events for HD Rumble: when vibration is on, or can be turned on in the menu.
  options.rumble_events = options.settings_menu || REXCVAR_GET(tbrb_rumble);
  if (REXCVAR_GET(tbrb_switch_prompts)) options.button_glyphs = SwitchPromptGlyphs();
  const bool glyphs = !options.button_glyphs[0].empty();
  if (!options.settings_menu && !options.offline_menus && !options.rumble_events && !glyphs &&
      !options.song_events) {
    REXLOG_INFO("game menus: as on the disc (tbrb_settings_menu, tbrb_offline_menus and "
                "tbrb_rumble off)");
    return;
  }
  auto* vfs = runtime ? runtime->file_system() : nullptr;
  if (!vfs) return;
  auto read_file = [vfs](const std::string& path, uint64_t offset, uint64_t size,
                         std::vector<uint8_t>* out) -> bool {
    rex::filesystem::Entry* entry = vfs->ResolvePath(path);
    if (!entry) return false;
    rex::filesystem::File* file = nullptr;
    if (XFAILED(entry->Open(rex::filesystem::FileAccess::kGenericRead |
                                rex::filesystem::FileAccess::kFileReadData,
                            &file)) ||
        !file) {
      return false;
    }
    out->resize(size_t(size));
    size_t done = 0;
    bool ok = true;
    while (done < out->size()) {
      size_t got = 0;
      const rex::X_STATUS status =
          file->ReadSync(std::span<uint8_t>(out->data() + done, out->size() - done),
                         size_t(offset + done), &got);
      if (XFAILED(status) || got == 0) {
        ok = false;
        break;
      }
      done += got;
    }
    file->Destroy();
    return ok;
  };
  auto game_path = [](const std::string& relative) {
    std::string p = "game:\\" + relative;
    for (char& c : p) {
      if (c == '/') c = '\\';
    }
    return p;
  };

  const std::string header_path = game_path("gen/main_xbox.hdr");
  rex::filesystem::Entry* header_entry = vfs->ResolvePath(header_path);
  std::vector<uint8_t> header;
  if (!header_entry || !read_file(header_path, 0, header_entry->size(), &header)) {
    REXLOG_WARN("settings menu: the game's archive header could not be read; menu not added");
    return;
  }
  tbrb::menu::Result result;
  std::string error;
  const bool built = tbrb::menu::Build(
      header,
      [&](const std::string& archive, uint64_t offset, uint32_t size, std::vector<uint8_t>* out) {
        return read_file(game_path(archive), offset, size, out);
      },
      options, &result, &error);
  if (!built) {
    REXLOG_WARN("game menus: left as on the disc ({})", error);
    return;
  }
  // The game's checksums of the changed files (tbrb_menu_patch.h, FindChecksums).
  auto* memory = runtime->memory();
  std::vector<tbrb::menu::ChecksumWrite> writes;
  if (!memory ||
      !tbrb::menu::FindChecksums(memory->TranslateVirtual<const uint8_t*>(image_base), image_size,
                                 image_base, result, &writes, &error)) {
    REXLOG_WARN("game menus: left as on the disc ({})", memory ? error : std::string("no memory"));
    return;
  }
  for (const auto& w : writes) {
    auto* heap = memory->LookupHeap(w.address);
    uint32_t protect = 0;
    if (!heap || !heap->QueryProtect(w.address, &protect)) {
      REXLOG_WARN("settings menu: not added (checksum table not mapped)");
      return;
    }
    const bool read_only = !(protect & rex::memory::kMemoryProtectWrite);
    if (read_only) {
      heap->Protect(w.address, 20, rex::memory::kMemoryProtectRead | rex::memory::kMemoryProtectWrite);
    }
    std::memcpy(memory->TranslateVirtual<uint8_t*>(w.address), w.sha1.data(), w.sha1.size());
    if (read_only) heap->Protect(w.address, 20, protect);
  }
  auto header_patch = std::make_shared<rex::filesystem::FilePatch>();
  header_patch->base_size = header.size();
  header_patch->size = result.header.size();
  header_patch->ranges.emplace_back(0, std::move(result.header));
  auto archive_patch = std::make_shared<rex::filesystem::FilePatch>();
  archive_patch->base_size = result.last_archive_size;
  archive_patch->size = result.last_archive_size + result.appended.size();
  archive_patch->ranges.emplace_back(result.last_archive_size, std::move(result.appended));
  if (!vfs->PatchFile(game_path(result.last_archive), archive_patch) ||
      !vfs->PatchFile(header_path, header_patch)) {
    REXLOG_WARN("settings menu: the game's files could not be patched; menu not added");
    return;
  }
  g_installed = true;  // the bridge answers the Settings menu and the HD Rumble events
  std::string what;
  if (options.settings_menu) what += "Settings added";
  if (options.offline_menus) what += std::string(what.empty() ? "" : ", ") + "online features taken out";
  if (options.rumble_events) what += std::string(what.empty() ? "" : ", ") + "note events for HD Rumble";
  REXLOG_INFO("game menus: {} ({} script files, {} other, {} bytes after {})", what,
              result.files.size(),
              result.plain.size() - result.files.size(),
              archive_patch->size - archive_patch->base_size, result.last_archive);
}
