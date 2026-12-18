// The Settings menu's changes to the game's script files (see tbrb_settings_menu.cpp).
//
// The game's main menu is a list in its data (config/main_menu.dta): each entry is a button, a
// nested list is a sub-menu, and an entry marked "popup" opens the framed pop-up the game uses for
// Training, Options and Extras. The menu's script (ui/main/main.dta) draws the buttons, moves
// between the screens, plays the sounds and animations and calls on_select for a final choice.
//
// So the Settings menu is one more popup entry in that list, after Options:
//   ((tbrb_settings popup) (tbrb_frame_rate tbrb_fps_auto tbrb_fps_30 tbrb_fps_60) ...
//    (tbrb_controls_menu (tbrb_controls ...) (tbrb_button_mapping tbrb_map_green ...) ...))
// Each setting is a sub-menu of its choices, drawn by the game's own code in the game's own pop-up.
// What the port adds to the menu's script: on_select cases for the choices (they call the port
// through the bridge, tbrb_settings_menu.cpp), labels that show each setting's current value
// ("Frame Rate: Auto", with the game's set_token_fmt and localize), the cursor starting on the
// current choice, the Options art behind the pop-up, and a notice for changes that apply at the
// next start. The language files get the new texts in English, French, German, Spanish and Italian.
//
// Build() works on bytes only, so a host check runs it on the real files (tools/checks).
#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace tbrb::menu {

// The menu's entries, in the order shown: a setting (a sub-menu of its choices), a group (a
// sub-menu of more entries, Controls) or a button row (its button is chosen by pressing it), or an
// action row (Updates: it opens a dialog, tbrb_update.cpp). The
// game's popup has 7 buttons, so every list has at most 7 entries. The game's main menu has one
// popup level below the first (main_screen_3_popup); the port adds a fourth level
// (main_screen_4_popup) for the Controls group's sub-menus.
struct Setting {
  const char* token;
  std::vector<const char*> choices;  // a setting
  std::vector<Setting> items;        // a group
  bool button = false;               // a button row
  bool action = false;               // an action row
};
const std::vector<Setting>& Settings();
// The entry with this token anywhere in the tree, or null.
const Setting* FindSetting(const std::string& token);
// False, with why, if a list of the tree has more entries than the menu has buttons (7) or is
// deeper than its screens.
bool CheckSettingsTree(std::string* error);

// Reads `size` bytes at `offset` of an archive file of the game ("gen/main_xbox_3.ark").
using ReadArchive = std::function<bool(const std::string& archive, uint64_t offset, uint32_t size,
                                       std::vector<uint8_t>* out)>;

// A changed script file: SHA-1 of its stored (encrypted) bytes before and after.
struct Changed {
  std::string path;
  std::array<uint8_t, 20> old_sha1;
  std::array<uint8_t, 20> new_sha1;
};

struct Result {
  std::vector<uint8_t> header;   // the new main_xbox.hdr, same size as the original
  std::string last_archive;      // the archive file the new script files are appended to
  uint64_t last_archive_size = 0;
  std::vector<uint8_t> appended; // bytes after the original end of last_archive
  std::vector<Changed> files;      // the script files that were changed
  // For checks: the changed files, decrypted.
  std::vector<std::pair<std::string, std::vector<uint8_t>>> plain;
};

// Which changes to make. settings_menu: the Settings pop-up. offline_menus: the game's online
// features taken out of its menus (Xbox LIVE modes, leaderboards, the Music Store, party options,
// online tips), with the remaining entries closed up (tbrb_settings_menu.cpp has the list).
struct Options {
  bool settings_menu = true;
  bool offline_menus = true;
  bool rumble_events = true;  // the game tells the port of each hit and miss (HD Rumble)
  bool song_events = true;    // the game tells the port when a song's screen is entered and left
  bool theater = true;        // 1.1.0: Quickplay > Theater Mode (TheaterMode in the .cpp)
  // 1.1.0: the Switch button shown for each of the button font's 20 pictures, "NAME@TINT" (NAME
  // as the tbrb_map_* settings name buttons, TINT one of switch_button_glyphs.h's colours; "" keeps
  // the game's picture), in the font's order
  // "ABXYgrby1234RSFsGDd0" (SwitchButtonGlyphs in tbrb_menu_patch.cpp).
  std::array<std::string, 20> button_glyphs;
};

bool Build(const std::vector<uint8_t>& header, const ReadArchive& read, const Options& options,
           Result* out, std::string* error);

// The game checks the SHA-1 of the script files it loads against a table in its executable:
// entries of a pointer to the file's name ("./config/gen/main_menu.dtb") and 20 bytes of SHA-1 of
// the stored bytes. A changed file needs its entry changed too, or the game stops with its "disc
// unreadable" message. Finds, in the loaded executable image (`image` at guest address
// `image_base`), the entry of each changed file whose name and current SHA-1 both match, and
// returns where to write the new SHA-1. False if a file has no such entry (then nothing may be
// changed).
struct ChecksumWrite {
  uint32_t address;  // guest address of the 20 bytes
  std::array<uint8_t, 20> sha1;
};
bool FindChecksums(const uint8_t* image, size_t size, uint32_t image_base, const Result& result,
                   std::vector<ChecksumWrite>* writes, std::string* error);

}  // namespace tbrb::menu
