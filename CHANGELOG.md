# Changelog

The full notes of the recent versions, with what was measured and what was not, are in
[docs/INSTALL.md](docs/INSTALL.md).

## 1.0.0

The first public release, as **Pepperland NX** (github.com/SantiBros/Pepperland-NX): The Beatles: Rock Band for
Nintendo Switch. The app is "Pepperland NX (The Beatles: Rock Band)" in the Homebrew Menu; its SD card folder stays
switch/tbrb-nx/.

- HD Rumble: a light tick when you hit a note, a duller double buzz for a wrong press (a fret that
  isn't in the note, or a strum with no note), subtle by default. SETTINGS > CONTROLS: Vibration (on
  or off) and Vibration Strength (20% to 100%, 40% by default, with a short buzz at the new
  strength). On Joy-Con and the Pro Controller: a Switch Lite's own controls have no rumble motors.
  In tbrb.toml: tbrb_rumble, tbrb_rumble_strength.
- The port's own icons, drawn for it and sharp at 256x256 in the HOME Menu, hbmenu and Sphaira:
  Sunburst (the default), a 1960s TV stage with a drum kit, all in black and white as on early-60s
  television, and Flower, 1967 flower power
  with a vinyl record. The build takes another with -DTBRB_ICON=..., such as the game's own
  made from your nxeart by tools/game_icon.py.
- Updates from inside the game: a little after the start the game asks GitHub for the newest release,
  and the main menu says when a newer one is out; SETTINGS > SYSTEM > Updates looks too. Yes
  downloads its locked .nro from the GitHub release (a download GitHub counts), unlocks it with the
  game's own default.xex on the console, keeps the icon the player chose and installs it (the old one
  kept as tbrb.nro.old); then the game closes and the next start is the new version. SYSTEM >
  Automatic Updates turns the check at start off (tbrb_update_check). Player Name moved into the new
  SYSTEM group.
- No detached threads: libnx has no pthread_detach, so a detached std::thread ends the game on the
  Switch (the first 1.0.0 test build stayed on a black screen at the start). The updater and HD Rumble
  keep one worker thread each, joined when the game closes; tools/check_switch_threads.sh checks the
  Switch executable, and the PC test build can answer like libnx (TBRB_TEST_SWITCH_LIMITS=1).
- Faster translated code: the game's PowerPC code is now translated with its condition, count and
  fixed-point exception registers (CR, CTR, XER) as local variables instead of fields of the shared
  guest context (ctr_as_local, xer_as_local and cr_as_local in config/tbrb_manifest.toml, as in the
  PC port of this game and the GH3 Switch port), so the compiler keeps them in ARM registers. The
  executable's code is 6% smaller (62.9 MB to 58.8 MB) and six busy main-thread functions that were
  compared run 1-22% fewer instructions; it helps every game thread (the main thread, the music
  decoder and refill threads). Checked on the PC build (a whole song at its real speed, the same
  warnings as before, the update, rumble and language tests); not measured on a console yet.
- Recommended clocks: CPU 1581 MHz, GPU 614.4 MHz (was 1428 MHz). In a Switch Lite's 0.0.27 logs,
  12 minutes of songs at 1581 MHz held 30 frames a second with the venue at the full rate in 91% of
  its frames; at 1428 MHz the songs still held 30 a second but the venue fell back to the game's 15
  updates a second in about 30% of its frames, which looks uneven. 1428 MHz stays as the lower, cooler
  choice (README, docs/PERFORMANCE.md).
- The installer page (GitHub Pages): choose your game (default.xex or a disc image, whole or split),
  the icon (Sunburst, Flower, the game's own dashboard icon or art read from your copy's nxeart, or a
  picture of your own) and the version, and it makes the SD card folder in your browser. The releases carry the port locked: it opens only with the game's own
  default.xex.
- The version comes from the VERSION file; tools/make_release.sh makes a release's files, and the
  repository's workflows check that no game file is ever committed.

## 0.0.27

- A Settings menu in the game's own main menu (after Options), in the game's style and its five
  languages: frame rate, 3D resolution, language, player name (Switch keyboard), controls, auto
  strum and brightness. Saved in tbrb.toml at once. Made by changing the game's menu scripts in
  memory as they load, with their entries in the game's checksum table updated; the game's files are
  never written. tbrb_settings_menu = false leaves it out.
- Settings: Volume (the game's own, 100% down to 10%, at once) and a Controls page with Layout,
  Button Mapping (press the button you want for each fret and for Overdrive; A still selects and B
  still goes back in menus) and Auto Strum. Brightness moved up next to the other picture settings.
- No online features in the menus: the Xbox LIVE modes, Leaderboards, the Music Store, party options
  and invites, the online rank, download counts and texts, the online loading tips and the vocals
  intro's chat callout (text and arrow) are gone, with the remaining entries closed up (Quickplay:
  Solo/Band, Tug of War, Score Duel; Extras: Achievements, Credits). tbrb_offline_menus = false
  brings back the menus as on the disc.
- New name: **Pepperland**.
- The game can be an extracted folder, a disc image (whole or split in numbered parts for FAT32
  cards) or a Games on Demand package. Images are read in place, never loaded into memory.
- Language setting: English, French, German, Spanish or Italian, or the Switch's system language.
- The player's name is the Switch profile's name instead of "User"; saves stay where they were.
- Less CPU work, for lower clocks and less heat: the game's wait for the GPU sleeps instead of
  spinning, and the network thread, which spun about 20,000 times a second once a band was formed,
  now waits like on the console (two errors in the SDK's network waits). On the PC: 147% of a CPU
  core down to 63% in the same song.
- Medium clocks to try (docs/PERFORMANCE.md): CPU 1428 MHz, GPU 614.4 MHz; the port still changes
  none.
- Repository: README, build guide, issue template.

## 0.0.26

- Stutter at the start of songs: the log is written by a thread of its own, and the driver's
  pipeline cache is saved off the renderer thread.
- Venue and band animation: one slow frame no longer drops the venue to the game's 15 updates a
  second; a venue that does not fit keeps the game's rhythm until the next song.
- Recommended clocks documented (docs/PERFORMANCE.md); the port changes none.

## 0.0.25

- The automatic overclock is removed; only the system's own 460.8 MHz GPU mode remains.

## 0.0.24

- Back to 0.0.21's screen timing after the start-up freezes of 0.0.22-0.0.23; a watchdog and a log
  flushed every 3 s.

## 0.0.23

- Fix for 0.0.22 staying on the shader window.

## 0.0.22

- No crash when closing through the HOME menu (the clock service ran out of sessions).
- The venue no longer changes size when the dynamic resolution changes; the resolution drops only
  when the GPU is really busy.

## 0.0.21

- Translated shaders made much lighter (texture fetches, constant reads): about 60% fewer
  instructions in pixel shaders.
- SaltyNX frame-rate publishing off by default (it changed a limit shared by every application).

## 0.0.20

- Songs, notes and venues at their real speed (two music tracks refilled late and slowed the song's
  clock).

## 0.0.1 - 0.0.19

- Bring-up on the Switch: the recompiled game, the Horizon layer, the native Vulkan renderer,
  audio, guitar controls, saved shaders and the settings menu.
