# Changelog

The full notes of the recent versions, with what was measured and what was not, are in
[docs/INSTALL.md](docs/INSTALL.md).

## 1.2.1

- Fixed: with many songs installed (custom ones, downloadable content or both), songs froze on their first
  scene, or the whole console stopped responding, in normal play and in Theater Mode, whatever song was
  chosen. The game runs a short task or two for every package, and the port never let go of them when they
  ended: each kept a thread, of the 96 an application can have, and several small pieces of memory, which used up
  the system's own tables for describing memory. Both are now given back. Nothing else changes, except a line in
  the log with how much of those tables is in use.
- Fixed: after RESTART in the pause menu, with the Smart Auto Strum, the fret buttons did nothing until the
  song got back to where it had been. The port kept those notes as already strummed; they now count again
  whenever the song goes back.

## 1.2.0

- Real guitars and drums. Over USB (the dock, or a USB-C OTG adapter in handheld): Guitar Hero and Rock
  Band instruments of the Xbox 360 (their USB cable, or the Xbox 360 wireless receiver), of the PS3, and
  Rock Band's Wii ones (each with its own USB dongle). Nothing to set: they are recognized when plugged
  in, next to any controller in use (tbrb_usb_instruments, tbrb_usb_first_player). Over Bluetooth:
  Guitar Hero's Wii guitars and drums on a Wii Remote, through MissionControl with the change in
  tools/missioncontrol; SETTINGS > CONTROLS > Instrument: Wii Guitar, Wii Guitar (Bass), Wii Drums
  (tbrb_real_instruments). Xbox 360 wireless instruments and Rock Band's Wii ones do not use Bluetooth,
  so they need their USB receiver. Tested with simulated instruments, not with real ones.
- Custom songs in a folder of their own: switch/tbrb-nx/CustomSongs/, read apart from dlc/. Custom
  songs already in dlc/ keep working. SETTINGS > SYSTEM > Downloadable Content: On, Official Only,
  Custom Songs Only or Off (tbrb_custom_songs, tbrb_custom_songs_folder).
- Fixed: downloadable songs in the list that did not start. 1.1.0 searched every package for the song's
  chart on the game's own thread as the song began; packages are now indexed at the start and the
  chart is read on a thread of its own.
- Fixed: pictures of earlier songs left on later ones. The check that notices new data in memory
  already known could miss it for good when the stage was drawn every second frame, so the old
  song's textures and shapes stayed; and pictures the game had drawn into textures were kept for ever
  even after their memory held something else.
- Fixed: a crash or frozen controls in the menus and while loading. Letting go of a content list closed
  another object of the game (a lock's event) by mistake, more often the more songs were installed.
- Fixed: freezes in the middle of songs while the shader cache, 35 MB, was written to the SD card. It is
  now written only in the menus, a little at a time.
- The song list opens sooner with downloads installed: each package waited half a second, twice, for no
  reason. With 70 packages that was about two minutes on the PC build, now ten seconds.
- Packages that are damaged or not for this game are skipped, with the reason in the debug menu and the
  log, and game folders that cannot work say why instead of failing later.

## 1.1.0

- Downloadable content: the songs bought for the game on the Xbox 360. Copy each DLC package (the
  42-character file from the Xbox's Content/0000000000000000/454108B1/00000002/, or the whole 454108B1
  folder) into switch/tbrb-nx/dlc/. The packages are read where they are, never extracted or changed,
  and their songs are in the game's song list as on the Xbox 360. SETTINGS > SYSTEM > Downloadable
  Content (tbrb_dlc); another folder with tbrb_dlc_folder.
- Switch buttons in the game's prompts: the help bar and the game's other button pictures show the
  Switch buttons of your controls (B, A, +, -, the shoulder buttons and sticks), drawn in the game's own
  glossy, coloured style, instead of the Xbox 360 buttons and the guitar's fret colours. They follow
  the layout chosen when the game starts (tbrb_switch_prompts).
- Drums on buttons, as the PS3 game's controller mods play them: "Triggers" (ZL red, L yellow, R blue,
  ZR green, B or D-pad down the kick pedal; A, Y and X also green, yellow and blue) or "Letters" (the
  Switch letters as the Xbox ones, any shoulder button the kick). SETTINGS > CONTROLS > Instrument:
  Drums, and Drums Layout (tbrb_drum_controls).
- Microphone for vocals: the Switch's audio input is the game's USB microphone: a headset with a
  microphone on the 3.5 mm jack, or another input the system offers to applications. SETTINGS >
  CONTROLS > Instrument: Vocals, and Microphone (Headset/USB or Off; tbrb_mic). The game's Mic Gain
  option works on it. Bluetooth headsets (AirPods and the like) can't be used: the Switch's Bluetooth
  carries no microphone audio.
- Theater Mode, in the main menu with the other modes (under QUICKPLAY): watch a song's performance
  and hear its music with nobody playing. The band, the stage and its effects play as in Quickplay
  while every part plays itself, with the note track, score and crowd meter hidden. By default only
  the song's own audio plays: no gameplay sounds (no Overdrive: no gold phrases, no "ready" or deploy
  cues; no star, streak, track or miss sounds) and no crowd (no crowd noise, reactions or cheer at
  the end). Its own group in SETTINGS, THEATER MODE: Gameplay Sounds and Crowd Sounds turn each back
  on by itself, as in Quickplay (tbrb_theater_sfx, tbrb_theater_crowd; they apply when THEATER MODE
  is chosen), and Keep Screen On (tbrb_theater_awake, on by default) keeps the Switch from dimming
  the screen or going to sleep while a song plays with nobody touching the controls. Only what
  watching needs: after the band lobby (+ goes on, as in Quickplay) and the song list, the chosen
  song loads at once, with no part and difficulty screen (each player's part comes from the
  controller and the track is hidden anyway), and the pause menu has no Lefty Flip, vocal options
  or Change Difficulty (Resume, Restart, New Song and Quit stay). A setlist plays its songs one
  after another. At the end it goes back to the song list, without results, and nothing is
  recorded as played. Back in the main menu, THEATER MODE is the choice selected. (With the online
  menus turned back on, tbrb_offline_menus = false, the main menu has no room left and it is in
  QUICKPLAY's pop-up instead.)
- Discord status with Switch Discord Activity: Discord shows "The Beatles: Rock Band" and whether you
  are in the menus, playing a song or watching one in Theater Mode, instead of "Homebrew", with the
  port's icon. It needs a version of that module that reads homebrew status files (the change is in
  docs/INSTALL.md). SETTINGS > SYSTEM > Discord Status (tbrb_discord, tbrb_discord_icon).
- Debug menu redesigned (L + R + D-pad right, or F4): tabs for Performance (the frame rate, the
  venue's full-rate share, the clocks and memory; FPS in Status Monitor), Graphics, Audio (with the
  microphone's state), Controls, Game (DLC found, Discord), Diagnostics, Advanced and All settings.
  Every option it had is still there.
- The debug menu redrawn after the game menus of the GTA IV and Prototype Switch ports (same SDK):
  rows drawn one by one in the console's own font and the game's colours, values between arrows,
  groups in every tab, the chosen row's explanation at the bottom, Y to save, a colour and a
  background setting for the menu itself. While it is open the controllers belong to the menu and
  no button reaches the game. New: a live Performance card (frame rate, frame times and their
  graph, GPU time, the venue's full-rate share, the song's speed, clocks, memory, the main thread's
  CPU) and a Threads tab (every thread's CPU, priority and cores). Everything the earlier menu had
  is still there.
- The game's main thread first (tbrb_cpu_layout = main_first, the default): it runs before the
  game's other threads, as the console profiles show it is the thread that limits the frame rate.
  main_core also keeps it on core 0; game is the layout before. Not measured on a console yet: the
  Threads tab is there to compare them.
- Three or four CPU cores (tbrb_cpu_cores; SETTINGS > PERFORMANCE > CPU Cores and the debug menu's
  Performance tab). 4, the default: when the game is started with four cores (a Sphaira forwarder
  installed with CPU Cores: 4, or Sphaira's CPU Cores launch option), the port's background work
  runs on core 3, as in the GTA IV and Prototype Switch ports: the music and audio threads, the
  SDK's Audio Worker, the shader and pipeline compiles and the port's helper threads, while the
  game's own threads keep cores 0-2. 3: every thread on cores 0-2, as before. From the Homebrew Menu
  a homebrew gets three cores and both are the same. tbrb_core3_audio = false keeps the audio threads
  on cores 0-2 too (only the shader compiles and the small threads move); the XMA Decoder stays on
  cores 0-2 unless tbrb_core3_xma is on. Not tested on a console yet.
- The SETTINGS menu reorganized, so every list fits the game's menu (at most seven entries: a list of
  eight crashed the game) and the player's options of the debug menu are there: Performance (Frame
  Rate, 3D Resolution, CPU Cores), Picture (Brightness, Color, Sharpness, Button Prompts), Sound
  (Volume, Microphone), Language, Controls (Instrument, Layout, Button Mapping, Auto Strum: Smart,
  Simple or Off, Whammy Bar, Drums Layout, Vibration: off or 20-100 % in one list), System (Player
  Name, Updates, Automatic Updates, Discord Status, Discord Picture, Downloadable Content, B Goes
  Back) and Theater Mode (Gameplay Sounds, Crowd Sounds, Keep Screen On). The debug menu keeps the
  tuning and test settings and points to SETTINGS for the rest. A check (in the menu patch and
  tools/checks/menu_patch_check.cpp) refuses any list over seven entries.
- The instrument changes at once: Guitar, Bass, Drums or Vocals in SETTINGS > CONTROLS > Instrument
  takes effect when it is chosen, without starting the game again, as with the PS3 game's controller
  mods. The game reads a controller's instrument only when the controller connects, so the port
  shows the game that controller unplugged for 0.4 s and plugged in again as the new instrument;
  its buttons follow at the same moment (frets and Auto Strum for guitar and bass, the pads and the
  kick for drums, the microphone for vocals). SETTINGS is in the main menu, so it is changed
  between songs, before joining a band lobby.
- Chords, long notes and notes that played themselves: Auto Strum now strums by the song's chart
  (Smart, the default). The port reads the notes of each player's part and difficulty, from the
  game's archive or the DLC package as the game does, and matches each press to the note it is
  for: a note near now with one of the pressed frets, or else the next note coming (up to 400 ms
  ahead: a fret put down early, often while a long note is still held). The strum comes when the
  note's frets are down and not before the note's time, so a press made early strums on the note
  (the first final build strummed at once, and the game took early presses as misses); a chord
  strums as soon as all its frets are down (two thumbs up to 90 ms apart, tbrb_chord_limit_ms). A
  press that is for no note does not strum: that strum was a miss to the game and ended a long
  note that was still being held (the long-note problem of the console test). A button still held
  from the note before is left out of the next one, and the game sees frets only with their strum:
  pressing or letting go of a fret between strums used to show the game a fret change, which it
  could take as a hammer-on or a pull-off (a note played that wasn't pressed). Simple is the way
  before, without the chart; Off strums with the D-pad (tbrb_auto_strum, tbrb_chart_strum).
  Measured with tools/checks/strum_check.cpp, which plays six songs' real charts at every
  difficulty with simulated players (uneven chords, early presses, frets put down early over long
  notes, the clock 40 ms off) against the test build and the first final build: with early presses
  95.8 % of the notes hit before and 100 % now; with frets put down early over long notes, 92 % of
  the long notes held to their end before and 100 % now; notes hit as high or higher in every
  case. The log says every 10 s how the strums went and, for each miss after a strum, how far from
  its note it was and with which frets. Not played on a console yet. If you calibrated the delay
  with the test build, calibrate again.
- The stage at its speed in heavy songs: in songs with many effects, such as All You Need Is Love,
  the venue (its animation and the screens' video) slowed to half speed while the notes kept time,
  with the frame rate steady. The game steps the venue a fixed amount per update, and on frames
  over budget the port fell back to updating it every other frame. That fallback is off now
  (tbrb_full_rate_venue_fallback = false): the venue is updated on every frame, so it stays in time
  with the song. Not measured on a console yet: if the heaviest songs then drop frames, the debug
  menu's Performance tab can turn the fallback back on.
- B Goes Back (SETTINGS > SYSTEM, tbrb_menu_back_b), moved from the debug menu: B is "back" in the
  menus and the pause menu, as on the Switch (on, the default), or only Y (off).
- Drums in the menus over a song: in the pause menu and in the results and choices after a song,
  a drummer's buttons were still the drum kit's, so D-pad down (the kick pedal) could not move the
  cursor and only the first choice could be taken. The game's scripts now say when a menu is over
  the song (the pause menu's screens, the song's end, back to the song), and there the buttons are
  the menu's: A selects, B goes back, the D-pad moves. The same goes for guitar and bass (B goes
  back there too). In the song list, "Next Category" showed B (the kick pedal in a song) for
  drummers, while B goes back in menus: it now shows L, the pedal in the menus.
- The microphone's log says what the input gives: when it first gives sound, and every 10 s how much
  came in, how loud, and whether the game has the microphone.
- The port's own menus in the game's five languages (English, French, German, Spanish, Italian),
  following the language setting: Theater Mode and every text of the SETTINGS menu (as since 1.0.0),
  and now also the debug menu (its tabs, every setting's name and explanation, the choices, the
  microphone and Discord status lines) and the shader precompilation window. Only the SDK's full
  settings list (All settings) stays in English. The port's own menus (the debug menu, the shader
  window, the Discord status) follow a new language at once; the game's own text, as before, when it
  starts again.
- Fixes from a player's logs:
  - Buttons not read during a song: the port knew a song was on from the stage's frame rate, which is
    0 for the first seconds of a song and in some songs; there it treated B as "back" and the fret
    buttons as in menus. It now goes by the game's own song screen, from the moment it opens.
  - Button settings lost or wrong after a restart: saving from the settings list rewrote tbrb.toml with
    only the changed values, wrote names unescaped (one quote made the file unreadable) and could be
    cut short. Saves now change only their own lines, keep every comment, escape text and are written
    to a temporary file first; a save cut short is taken back at the next start, and a broken line is
    skipped instead of losing the whole file.
  - The stage's full-rate rule no longer counts the first 25 seconds of a scene (loading) against it,
    and tries the full rate again later instead of giving up for the session.
- Build: the toolchain (devkitA64, libnx, zlib, Mesa NVK) can be built from source on a plain Linux
  machine (docs/BUILDING.md). New host check: tools/checks/cores_check.cpp (the three/four core rule).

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
