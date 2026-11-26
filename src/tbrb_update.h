// Updates from inside the game: SETTINGS > SYSTEM > Updates, and a check at start. GitHub is asked
// for the newest release of SantiBros/Pepperland-NX; a newer one's locked .nro is downloaded from the
// release (its browser download link, as the installer page does, so GitHub counts the download),
// unlocked and unpacked on the console with the game's own default.xex, given the icon this .nro has,
// and put in place of this .nro, the old one kept as tbrb.nro.old. Then the game closes, and the
// next start from the Homebrew Menu is the new version. Saves, settings and shaders are left alone.
//
// The work runs on one worker thread kept for the whole run and joined at the end: never a detached
// thread, which libnx doesn't support (std::thread::detach throws there).
//
// The network, TLS, AES and SHA are the Switch's own (libnx); the PC test build reaches a local test
// server instead (TBRB_TEST_UPDATE_URL, TBRB_TEST_UPDATE_NRO; tools/test_update_server.py).
#pragma once

#include <filesystem>
#include <functional>

// Where the game is (default.xex unlocks a release): from OnConfigurePaths.
void TbrbUpdateConfigure(const std::filesystem::path& game_data_root);
// After setup: `quit` closes the game (from any thread). The check at start runs if
// tbrb_update_check is on.
void TbrbUpdateStart(std::function<void()> quit);
// At shutdown: ends the worker (a download in progress stops).
void TbrbUpdateStop();

// For the Settings menu (tbrb_settings_menu.cpp's bridge). The states, in the order of the menu's
// texts (tbrb_menu_patch.cpp): 0 not available, 1 idle, 2 checking, 3 up to date, 4 a newer version
// found, 5 downloading, 6 installed, 7 failed: offline, 8 failed: GitHub, 9 failed: download,
// 10 failed: SD card, 11 failed: the game's default.xex.
int TbrbUpdateState();
// The menu's Updates row was chosen: checks unless a check, a download or an install is there.
void TbrbUpdateOpen();
// Yes in the dialog: installs what was found, or closes the game after an install. 0: nothing to
// do (the dialog closes), 1: working.
int TbrbUpdateAct();
// 1 once, when the check at start found a newer version (the main menu then says so).
int TbrbUpdateNotify();
int TbrbUpdatePercent();
// 0..2: the found version's parts, 3..5: this version's.
int TbrbUpdateVersionPart(int index);
