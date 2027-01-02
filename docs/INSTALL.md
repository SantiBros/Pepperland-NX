# Pepperland NX: The Beatles: Rock Band (Xbox 360) for Nintendo Switch — 1.2.1

English below, español más abajo.

## What changed in 1.2.1

One fix, for freezes with many songs installed: a song that stayed on its first scene for ever, or a
console that stopped responding until it was turned off with the power button. It happened with any song
(custom, downloadable or from the disc), when playing and in Theater Mode.

- **The cause.** For every package installed, the game asks the system to run a short task or two, each in a
  thread of its own. The port's SDK never let go of them when they ended, and two small pools of the Switch ran out:
  - Threads. An application can have 96, and one that has ended counts until the program gives it back. 1.2.0 ran
    out with 97 packages, and the game could not start the threads that play a song.
  - Kernel memory for describing memory. Each task left six or seven separate 4 KB pieces of the game's memory, and
    each piece takes a page table from a pool that every program of the console shares. With those gone, nothing could
    map memory, the graphics driver included, and the whole console froze (2001-0103, `0xCE01` in the log).
- **The fix.** A thread that ends is given back when the next one is made, once, and its object goes with it: the task's
  handle, which the game never receives, is closed, and the last reference goes once the thread is really out (newlib's
  `pthread_exit` runs no destructors). The small blocks the game's library asks for share pages
  (`patches/sdk-rexglue-f5337cdc.diff`: `threading_posix.cpp`, `xthread.cpp`, `xam_task.cpp`, `xam_info.cpp`).
- **Checked on the PC build**, with the songs, song cache and save of the console that froze (97 packages, 122 songs), its
  limit of 96 threads, and threads that end as the Switch's do. `tools/checks/hos_blocks` replays the memory calls of the
  session through the SDK's own Switch code, over an emulated kernel: giving
  back only the threads, it needed 1401 page tables; now it needs 269, 8 more than before any package is opened.
  `tools/checks/thread_join_check.cpp` makes 12,000 threads from four at once: 19 at most at a time, none lost.
- **New line in the log**, every 15 seconds: `diag: kernel memory`, with the blocks and page tables in use.
- **Checked on a console** (SantiBros's, with that same collection): custom songs, downloadable ones and the disc's play.

A second fix, for the buttons after a restart: with the Smart Auto Strum, after RESTART in the pause menu the song
played but pressing the frets did nothing.

- **The cause.** So that one press never strums the same note twice, the port remembers the last note it strummed. It forgot
  it when a song's screen opened, and a restart doesn't open it again: every note up to where the song had been stayed as
  already strummed (since 1.1.0). The console's log shows it: 14 presses in five seconds, no strum.
- **The fix.** When the song's time goes back, its notes count again (`tbrb_song_chart.cpp`, `tbrb_audio_threads.cpp`).
- **Checked on the PC build**, with a simulated player on the buttons, on Hard and Expert: before, no note hit after a
  restart; now, restarts one after another in custom, downloadable and disc songs with every fret, no miss. Pausing and resuming, and CHANGE
  DIFFICULTY, work as before. Not checked yet on a console.

## What changed in 1.2.0

The port has been tested successfully on original Nintendo Switch hardware (a Switch Lite). The details under each item
below are from the PC build, with the game, by its logs and the game's own judgements, and from the
check programs in `tools/checks`. **No real guitar, drum kit or USB microphone has been tested yet**:
what the instruments did, they did simulated. If you have one, please try it and report how it went.

- **Real guitars and drums.** The table of what connects how is in the README ("Real guitars and drums").
  - Over USB the port reads the instruments itself (usb:hs), decodes each family's own report and gives
    the game what an Xbox 360 guitar or Rock Band kit sends. A second instrument plays for the next
    player. A controller that is not an instrument is left alone. `tbrb_usb_instruments`,
    `tbrb_usb_first_player`.
  - Over Bluetooth, Guitar Hero's Wii instruments come through MissionControl, which needs the change
    in `tools/missioncontrol`, and SETTINGS > CONTROLS > Instrument set to the Wii one.
  - Not possible: Xbox 360 wireless instruments without the Xbox 360 receiver, Rock Band's Wii ones
    without their dongle (neither uses Bluetooth), and microphones over Bluetooth (the Switch only
    sends sound to a headset).
  - Checked: a simulated player sent each instrument's raw reports, from the song's chart, and the game
    judged the notes. Guitar on Easy: Xbox 360 wired and wireless, Guitar Hero PS3, Rock Band PS3/Wii
    and Guitar Hero Wii, no miss in 144 to 435 judged hits each. On Expert, with chords and all five
    frets: 1 to 3 misses in about 680. Drums: 1 to 3 misses in about 370. `instrument_check.cpp`
    decodes known and damaged reports. Left to see: the real instruments, their whammy and tilt, and
    sys-con next to them.
- **Custom songs in `CustomSongs`**, read apart from `dlc`; those already in `dlc` keep working.
  Damaged packages, ones for another game and repeated ones are skipped, with the reason in the debug
  menu's Game tab. Checked with 40 packages in `dlc` and 30 in `CustomSongs`, six of them damaged on
  purpose.
- **Downloadable songs that did not start.** 1.1.0 looked for the song's chart in every package, on the
  game's own thread, as the song began. Packages are now indexed as the port starts and the chart is
  read on another thread.
- **Pictures of an earlier song on later ones.** Two causes, both of which added up song after song:
  - The renderer looks at known textures and shapes only now and then, and chose those frames by the
    frame number. While the game draws the stage every second frame, half of them never fell on such a
    frame: a new song's stage in the same memory was drawn with the old one's. `hash_check.cpp` shows
    it: noticed never in half of the cases before, within 16 looks in every case now. A run
    of the game with the earlier check also caught a stage texture stuck that way.
  - Pictures the game had drawn into a texture were kept for good, and with them the layout that says
    where a picture belongs. They are now forgotten when the game puts something else in their memory
    (17 in a setlist of seven songs).
- **The song list opens sooner with downloads installed.** Opening or listing a package waited a fixed
  100 ms in the runtime, about five times per package, and the game goes through them all twice. The
  1.1.0 console logs show that half second per package too. With 70 packages on the PC build: about two
  minutes before, ten seconds now.
- **A crash or frozen controls** in the menus and while loading. When the game let go of a content list
  the runtime took it for an event, wrote over it, and later closed whatever object had that number by
  then: once, the event of a lock, and the controller thread crashed on leaving the lock. The game makes
  such lists for its downloads again and again, so more songs meant more risk. The right object is
  now released, and the game's own locks cannot be closed.
- **Freezes in songs.** In a 1.1.0 console log, 6 of the 8 freezes inside songs, one of 2.4 seconds, came
  while the 35 MB shader cache was being written to the SD card. It is now written only outside songs, in
  small pieces. Left to see: the next console log.

## What changed in 1.1.0

How it was checked: on the PC build of the port, with the game, its DLC and the Switch's thread
limits, by its logs and the game's own state. The PC here draws a song at about one frame a second
(software graphics), so the song tests check that things start and reach the game, not whole
songs. A test build of 1.1.0 was then played on a Switch Lite (Atmosphère 1.11.2, firmware 22.5.0);
what its logs showed is under each item as **On a Switch Lite**. That test found a crash in
SETTINGS > CONTROLS and sounds that Theater Mode should not play, and asked for chords and stray
notes with Auto Strum to be fixed, the instrument to change without a restart, the stage to keep
its speed in heavy songs and Theater Mode to be simpler; those fixes and the other changes made
after it (the first two items below, and the parts marked "after the console test") were checked
on the PC build only. What still needs the console is said under each item.

- **The last changes before the release** (after the console test; checked on the PC build and,
  for Auto Strum, against the songs' charts; **none of them played on a console yet**):
  - **Chords, long notes, and notes that played themselves or didn't count (Auto Strum).** What
    the console tests reported: a chord pressed right was marked wrong; repeated notes, quick runs
    and even single notes were sometimes played without being pressed, or not counted when they
    were; and a long note was dropped although its fret stayed held. The causes, in the way Auto
    Strum decided when to strum. The test build strummed as soon as one fret was down and waited
    only 40 ms for the others, so two thumbs 50 ms apart gave a wrong one-fret strum and a second
    strum; and the game saw every press and release between strums, which Rock Band takes as
    hammer-ons and pull-offs (notes played that nobody pressed). The first final build read the
    chart and fixed those, but strummed at the moment of the press: a press made a little early
    became an early strum, which the game counts as a miss, and every press strummed, so putting
    the next fret down while still holding a long note was a strum for no note, which the game
    counts as a miss and which ends the long note. Its console log points that way: on Nowhere Man
    (Hard), 33 chords strummed with all their frets in 10 s with 15 misses right after strums, and
    presses for no note in nearly every 10 s of the song. **What 1.1.0 does now (Auto Strum: Smart, the
    default):** the port reads the song's chart (the notes of each player's part and difficulty,
    from the game's archive or the DLC package, `tbrb_chart_strum`) and matches each press to the
    note it is for: a note near now (130 ms before to 160 ms after) with one of the pressed frets,
    or else the next note coming, up to 400 ms ahead. The strum comes when the note's frets are
    down, and not before the note's time (less 25 ms), so an early press strums on its note. A
    chord strums as soon as all its frets are down, up to 90 ms apart (`tbrb_chord_limit_ms`). A
    press that is for no note does not strum at all, so a long note keeps going while the next fret
    is put down. A button still held from the note before that isn't part of the new note is left
    out of it, and the game sees the frets only with their strum. **Simple** is the way before,
    without the chart; **Off** strums with the D-pad. If you calibrated the delay with the test
    build, calibrate again.
    - Checked with `tools/checks/strum_check.cpp`, which reads a song's real chart and plays it as
      a player on buttons would, judges each strum as Rock Band does (the nearest note within its
      100 ms, a single note by its highest fret, a chord by exactly its frets), keeps a long note
      while its frets show and no other strum comes, and counts the fret changes the game would see
      without a strum. Day Tripper, Helter Skelter, I Want to Hold Your Hand, Revolution, Taxman and
      Twist and Shout, guitar at all four difficulties and bass on Expert, the test build, the first
      final build and today's Smart, with the same simulated players:
      - presses about 60 ms early: notes hit 99.8 % / 95.8 % / 100 %, wrong strums 873 / 3126 / 6;
      - the next fret put down early over long notes: notes hit 94.9 % / 96.1 % / 100 %, long notes
        held to their end 93 % / 92 % / 100 %;
      - unevenly pressed chords: notes hit 96.0 % / 99.5 % / 99.5 %, wrong strums 7563 / 571 / 372;
      - the song's clock 40 ms off either way: notes hit 96.0 % / 97.2-98.0 % / 99.5-99.9 %;
      - a tidy player and late releases: 99.1-100 % for all three.
      Every case passes (today's never worse, never a fret change without a strum).
    - Checked on the PC build: the chart is found and read when a song starts (from the game's
      archive in a few milliseconds, and from a DLC package, as All You Need Is Love's: 96,522
      bytes, 626 notes on Expert guitar); a press is matched to its note and strummed at its time;
      a press for no note does not strum. The log now says every 10 s how the strums went, how far
      from their notes the hits were, and for each miss after a strum how far it was and with which
      frets. **Not played on a console yet**: the next test should say how it feels, and its log
      will show any miss that is left.
  - **The instrument changes at once.** SETTINGS > CONTROLS > Instrument (Guitar, Bass, Drums or
    Vocals) no longer needs a restart, as the PS3 game's controller mods do it. The game reads a
    controller's instrument only when the controller connects, so the port shows the game that
    controller unplugged for 0.4 s and plugged in again as the new instrument, and the buttons
    follow it at the same moment (frets and Auto Strum, the drum pads and kick, or the
    microphone). SETTINGS is in the main menu, so it is changed between songs, before a band
    lobby is joined.
    - Checked on the PC build: Drums chosen in SETTINGS, and the game read controller 0 again as drums
      half a second later, with no restart and no crash; that player then joined Quickplay's lobby
      as the drummer, the song started on the drum part, and every pad press (ZL, L, R, ZR, B)
      reached the game as its drum pad. **Not tested on a console yet**, nor vocals with a real
      microphone after a switch.
  - **Drums in the menus over a song.** In the pause menu and in the results and choices after a
    song, a drummer's buttons were still the drum kit's: D-pad down was the kick pedal, so the
    cursor could not go down and only the first choice could be taken. The drum kit layout is now
    used only while the song is played: the game's scripts say when a menu is over the song (the
    pause menu's screens, the song's end, back to the song), and there A selects, B goes back and
    the D-pad moves. Guitar and bass get the same (B goes back there too). In the song list, "Next
    Category" showed B for drummers (the kick pedal in a song), while B goes back in menus: it now
    shows L, the pedal in the menus, and L does it.
    - Checked on the PC build, on drums: in the pause menu three presses of D-pad down move the
      cursor from Resume to Lefty Mode; after the song, the choices (New Song, Replay,
      Achievements, Change Band Members, Exit) can be reached with the D-pad; in the song list the
      help bar says "Next Category" with L, L goes to the next category and B goes back; a Theater
      Mode song still ends back in the song list. **Not tested on a console yet.**
  - **The stage at its speed in heavy songs.** In "All You Need Is Love" the stage (its animation
    and the video on its screens) slowed down while the notes kept time and the frame rate stayed
    steady. The game moves the stage a fixed step per update, and on frames over their time the
    port updated the stage every other frame, so in a heavy song it moved at half its speed. That
    fallback is off now (`tbrb_full_rate_venue_fallback = false`): the stage is updated on every
    frame and stays in time with the song. **Not measured on a console yet:** if the heaviest songs
    then lose frames, turn the fallback back on in the debug menu's Performance tab and say so in
    an issue.
  - **Theater Mode, simpler.** Only what watching needs: after the band lobby (+ goes on, as in
    Quickplay) and the song list, the chosen song loads at once, without the part and difficulty
    screen (each player gets the part of their controller: drums, vocals, the first guitar on
    guitar and another on bass; the track is hidden anyway). The pause menu has no Lefty Flip,
    vocal options or Change Difficulty; Resume, Restart, New Song and Quit stay. A setlist now
    plays all its songs, one after another (the test build played only the first). Its settings
    have their own group, SETTINGS > THEATER MODE: Gameplay Sounds, Crowd Sounds, and **Keep
    Screen On** (`tbrb_theater_awake`, on by default), which keeps the Switch from dimming the
    screen and going to sleep while a song plays and nobody touches the controls.
    - Checked on the PC build: from the main menu through the lobby and the song list straight
      to the song, with no part screen; at its end back to the song list; the pause menu with
      Resume, Restart, Achievements, New Song and Quit, and New Song back to the song list; a
      setlist of two songs played both, each with the track hidden, every part on autoplay and
      no gameplay sounds or crowd; the save file unchanged. Keep Screen On calls the Switch's own
      "media playing" switch, which a PC doesn't have: **not tested on a console yet.**
  - **New settings in SETTINGS:** Auto Strum's Smart and Simple, Keep Screen On, and **B Goes Back**
    (SYSTEM, `tbrb_menu_back_b`, moved from the debug menu). The groups: Performance (Frame Rate,
    3D Resolution, CPU Cores), Picture, Sound (Volume, Microphone), Language, Controls, System and
    Theater Mode, each with at most seven entries.
    - Checked on the PC build: every entry of SETTINGS, of each of its seven groups and of Button
      Mapping opened and closed again, with no crash; every port text in all five languages as the game shows
      it (144 texts, none wrong), and the debug menu's tabs in each language.
- **SETTINGS reorganized, and the crash in CONTROLS fixed** (after the console test). The test
  build closed with a crash as soon as SETTINGS > CONTROLS was opened. The game's menu pop-up has
  seven buttons, and CONTROLS had eight entries: the game's own script that fills the buttons asked
  for an eighth one, which isn't there, and read memory at address 0 (the same stack in both crash
  logs; reproduced on the PC build). Every list now has at most seven entries, the port checks the
  whole SETTINGS menu before it patches it in, and `tools/checks/menu_patch_check.cpp` fails on a
  list that is too long or nested too deep. SETTINGS now has: **Performance** (Frame Rate, 3D
  Resolution, CPU Cores), **Picture** (Brightness, Color, Sharpness, Button Prompts), **Sound**
  (Volume, Microphone), Language, **Controls** (Instrument, Layout, Button Mapping, Auto Strum,
  Whammy Bar, Drums Layout, Vibration), **System** (Player Name, Updates, Automatic Updates, Discord
  Status, Discord Picture, Downloadable Content, B Goes Back) and **Theater Mode** (Gameplay Sounds,
  Crowd Sounds, Keep Screen On). Vibration and its
  strength are now one list (Off, or 20% to 100%). The player's options that were only in the debug
  menu are here now (Color, Sharpness, Button Prompts, Whammy Bar, Discord Picture), and the debug
  menu keeps the testing and tuning settings (below).
  - Checked on the PC build: every entry of SETTINGS and of each of its groups opened and closed
    again, CONTROLS included, with no crash; each new choice chosen and saved in `tbrb.toml`, with
    the "next start" notice where it applies. **Not tested on a console yet.**
- **Downloadable content.** Copy each DLC package into `sdmc:/switch/tbrb-nx/dlc/`: the
  42-character file from the Xbox's `Content/0000000000000000/454108B1/00000002/`, or the whole
  `454108B1` folder (folders up to five levels down are searched). The packages are read where they
  are (STFS), never extracted or changed; the game lists them as on the Xbox 360 and reads their
  `songs.dta`. Only packages of this game (title 454108B1, marketplace content) are taken; the log
  says what was taken or left out and why, and the debug menu's Game tab lists them. SETTINGS >
  SYSTEM > Downloadable Content (`tbrb_dlc`, on by default); another folder with `tbrb_dlc_folder`.
  - Checked on the PC build with "All You Need Is Love": found, mounted and its song list read by
    the game.
  - **On a Switch Lite:** "All You Need Is Love" was found and played in Theater Mode, with the song
    at its normal speed (song clock 1.00) and the venue at its full frame rate. **Not checked:** a
    DLC song played by a player to its end.
- **Switch buttons in the prompts.** The game draws its button pictures (the help bar, "press A",
  the lobby, the pause menu) from one icon font; the port now draws Switch buttons into it when the
  game loads it: A, B, X and Y in the colours they have on the help bar (green, red, blue, yellow),
  +, -, L, R, ZL, ZR and the sticks in cream, and the guitar's fret marks and the drums' pads as the
  Switch button that plays each one in your layout. They are drawn in the game's own glossy style
  (a rim, a highlight and a shadow), the port's own art (`tools/art/make_button_glyphs.py`). They
  follow the layout chosen when the game starts; `tbrb_switch_prompts = false` keeps the Xbox ones.
  - Checked: the new icon font is read back from the patched file and shows the Switch buttons in
    every cell, at every size the game uses. **Not seen in the game yet** (on a console screen).
- **Drums on buttons.** SETTINGS > CONTROLS > Instrument: Drums, then Drums Layout:
  - **Triggers** (default): ZL red, L (or Y) yellow, R (or X) blue, ZR (or A) green, B or D-pad down
    the kick pedal, the way the PS3 game's controller mods play drums.
  - **Letters**: the Switch letters as the Xbox ones (A green, B red, X blue, Y yellow) and any
    shoulder button the kick.
  Saved as `tbrb_drum_controls`. In menus the buttons are the usual ones.
  - Checked on the PC build: a Quickplay song on drums; every button reached the game as its pad,
    and the game judged them (hits and misses, through HD Rumble's events). **Not tested on a
    console:** how it feels to play.
- **Microphone for vocals.** The Switch's audio input is now the game's USB microphone. SETTINGS >
  CONTROLS > Instrument: **Vocals** (a controller for the menus), and SETTINGS > SOUND >
  **Microphone**: Headset/USB (default) or Off. Saved as `tbrb_mic`.
  - What can be used: a headset with a microphone on the 3.5 mm jack (the Switch Lite's jack takes
    one), or any other input the system offers to applications; the log lists what it offers
    ("inputs listed by the system"). A USB microphone in the dock is used if the system lists it.
  - **Bluetooth headsets and earbuds (AirPods and the like) can't be used as a microphone.** The
    Switch's Bluetooth only sends sound to them: it has no microphone profile (hands-free), and an
    application can't add one. Their sound output still works as for any game.
  - How: the game looks for USB microphones with a thread per USB port, through the Xbox 360's
    microphone driver, which no emulator or port has. The port takes over the first port's thread
    and gives the game the Switch's input exactly as that driver gave it (16-bit samples at
    48000 Hz) with the game's own calls, so the game's mic handling, pitch detection and options
    are its own. The game sees a microphone while the input gives sound, and loses it after 3
    seconds of complete silence (nothing plugged in gives zeros). OPTIONS > Vocal > Mic Gain works:
    the default is the input as it comes, the top of the slider up to 4 times louder.
  - Checked on the PC build with a test tone as the input: the game takes it as a connected
    microphone (a player joins as vocalist without "connect a microphone", and the vocals and
    harmony parts are offered), starts it in the song, and its analysis buffer holds the tone at
    its full level. **Not tested on a console:** a real headset's sound reaching the game, and how
    well the game follows your singing.
  - **On a Switch Lite:** the system listed its input (`BuiltInHeadset`) and the port opened it and
    captured from it, but no sound came from it in that session, as when nothing is plugged into
    the jack, so the game had no microphone. To check yours (after the console test the log says
    more): plug in a headset with a microphone before starting the game, choose Vocals, and look in
    `logs/` for `mic: the input gives sound (peak N%): a microphone is there`, then every 10 seconds
    `mic: last 10 s: N samples/s from the input, A of B buffers with sound, peak P%; the game has
    the microphone`. About 48000 samples/s with buffers with sound while you sing means it works;
    0 buffers with sound means the headset's microphone is not reaching the Switch.
- **Theater Mode** (THEATER MODE in the main menu, right under QUICKPLAY, with the other modes).
  The band, the stage, its effects and the song play
  as in Quickplay, with nobody playing: every part plays itself (the game's autoplay, which its
  tutorials use), and the note track, score and crowd meter are hidden. **Its sounds** (after the
  console test, where the test build still played gameplay sounds): by default only the song's own
  audio plays. **Gameplay sounds** are off: no Overdrive (Beatlemania) phrases, so no "ready",
  deploy or spent cues, no star, streak or track sounds, no miss sounds, no song-end sound. The
  **crowd** is off: the venue's crowd noise (its intro, the loops that follow the band and the
  venue's intro and outro), its reactions and its cheer at the end. SETTINGS > THEATER MODE turns
  each back on by itself, as Quickplay plays it: **Gameplay Sounds** (`tbrb_theater_sfx`) and
  **Crowd Sounds** (`tbrb_theater_crowd`), both Off by default. They apply when THEATER MODE
  is chosen in the main menu (choose it again after changing them). How: Theater Mode is a game
  mode of its own (below) in four forms, one for each pair of settings, with the game's own mode
  switches (the ones practice and head-to-head use); the few sounds the game's scripts play
  themselves (the Overdrive meter's "ready" cue, the miss, deploy and save cues, the crowd's cheer)
  are skipped while their setting is off, and the venue's crowd is switched off as the game's own
  debug cheat does it. The song's audio and the venue's picture are not touched. Players join as
  in Quickplay (any instrument: vocals need no microphone here); since the release there is no part
  and difficulty screen (above). Leave with + and the pause menu, as any song; at its end it goes back to the song list, with no results screen, and the song is not
  recorded as played (no scores, stars or unlocks). It is a game mode of its own, a copy of local
  Quickplay that cannot fail and sends nothing to leaderboards. Back in the main menu, THEATER
  MODE is the choice selected. The main menu has room for seven choices: with the online menus
  turned back on (`tbrb_offline_menus = false`, which brings back the Music Store) there is none
  left, and Theater Mode is in QUICKPLAY's pop-up instead.
  - Checked on the PC build: THEATER MODE chosen from the main menu itself, every player on
    autoplay (its share of notes hit rises with no input), the track hidden and still hidden 20
    seconds in, the end of the song back to the song list, back through the band screen to the
    main menu with THEATER MODE selected (A there starts it again), Quickplay still starting its
    songs, and the save file unchanged. **Not seen on a screen yet:** how it looks with the HUD
    hidden. Leaving through the pause menu was not checked: the PC build runs songs at about one
    frame a second, too slow for the pause menu's buttons.
  - Checked on the PC build, with the sound recorded at its real speed: with both settings Off,
    every mode switch for those sounds is off, the crowd is off from the song's first moment to
    its end, and the start of the song (before the music) measured about -60 dBFS against -40
    with the crowd (on different songs: the PC test picks the song); with Crowd Sounds On the crowd plays and reacts, with Sound
    Effects On the gameplay sounds' switches are on, each without the other; in every case the
    note track stays hidden, every part on autoplay, and the song's audio plays. A Quickplay song
    after these changes still has its crowd and sounds. **Not heard on a console yet.**
  - **On a Switch Lite** (the test build): Theater Mode played "All You Need Is Love" (DLC) with the
    song at its normal speed and the venue at its full frame rate.
- **Discord status.** With [Switch Discord Activity](https://github.com/saekaze/switch-discord-activity)
  a homebrew shows as "Homebrew". The port now writes what it is in `sdmc:/config/switchrpc_presence`
  (its name, "In the menus", "Playing a song" or "Watching a song in Theater Mode", the port's
  icon, and its process number so it is not mistaken for another homebrew), and deletes it when it
  closes. **That module needs a change to read it**, which is in
  `tools/discord/switch-discord-activity-homebrew-presence.patch`; it works with hbmenu and with a
  forwarder. SETTINGS > SYSTEM > Discord Status (`tbrb_discord`) and Discord Picture
  (`tbrb_discord_icon`: Sunburst, Flower or none).
  - Checked: the file on the PC build, in the menus and in Theater Mode; the module with the change
    builds.
    **Not tested on a console:** the module reading it and Discord showing it.
- **Debug menu, redesigned** (L + R + D-pad right, or Minus + Plus + D-pad right). Its look and
  handling follow the game menus of the GTA IV and Prototype Switch ports (same SDK), adapted to
  this game: drawn in the console's own font and the game's colours, L and R go through the tabs,
  the D-pad through the rows, left and right change a value between its arrows, A chooses (a text
  setting opens the keyboard), Y saves to tbrb.toml, B or + closes it, and the chosen row's
  explanation stays at the bottom. While it is open the controllers belong to the menu, not to the
  game, and they go back to the game once every button is up. It is for testing and tuning; the
  player's options are in the game's SETTINGS menu (after the console test, the ones it had moved
  there, and a line at the top of its tabs says so). Its tabs, each in groups: Performance (a live
  card with the frame rate, the frame times and their graph, the GPU time, the venue's full-rate
  share, the song's speed, the clocks, memory and the main thread's CPU; then the venue's full
  rate, the CPU layout and the four-core tuning), Threads (every thread's CPU, priority and cores,
  live), Graphics (the renderer's quality and tests), Audio (the microphone's state and how the
  songs' audio is fed), Controls (the chord window, the custom layout's strum buttons, the
  instruments of several players, the menu buttons), Game (DLC found, Discord's state, the menus,
  and the menu's own colour and background), Diagnostics (with live counters), Advanced (every
  other port setting) and All settings (save, and the SDK's full list as before; + comes back). A
  "next start" setting has a `*` and shows when a change is waiting for the next start. **Its
  language** (after the console test): the one chosen in SETTINGS > Language, and it changes as
  soon as another is chosen, without a restart.
  - Checked on the PC build: it opens on the main menu, goes through every tab, changes a value with
    the arrows, saves, opens the SDK's full list and comes back with +, and closes; the Threads tab
    lists the PC's threads; the tabs fit in German; after Spanish was chosen in SETTINGS, the next
    time it opened it was in Spanish in a session started in English; every setting's name has its
    translation. **Not seen on a console**, where it uses the
    console's shared font (the PC uses another font) and reads each thread's CPU from the system.
- **The game's main thread first (CPU layout).** The console profiles of earlier versions show the
  game's main thread using 88-96% of a core at the system's clocks while every other thread stays
  far below: it is the one that limits the frame rate and the venue's full rate. It shared the same
  priority with four busy game threads, which the system rotates every 10 ms, so a frame could lose
  a slice of its core to a thread that could have waited. Now (`tbrb_cpu_layout = main_first`, the
  default) the main thread runs before the other game threads; the audio and the renderer still
  come before it. `main_core` also keeps it on core 0 and the renderer's threads on cores 1 and 2
  (from the next start); `game` is the layout before 1.1.0. All three can be switched live in the
  debug menu (Performance > CPU layout) and compared in its Threads tab.
  - Checked on the PC build: the main thread is found when it presents its first frame and the
    setting changes live. **Not measured on a console:** whether it raises the frame rate or the
    venue's full-rate share, or lets the game hold them at lower clocks, is what a test on the
    Switch has to show. If songs stutter or the audio crackles with it, set it to Game.
- **Three or four CPU cores** (`tbrb_cpu_cores`, SETTINGS > PERFORMANCE > CPU Cores). A homebrew started from the Homebrew Menu (holding R on a game) gets
  three of the Switch's four cores; the fourth (core 3) is the system's. Started with four, the
  port now uses it the way the GTA IV and Prototype Switch ports do (their "system core", itself
  from NetherSX2_nx): the game's own threads stay on cores 0-2 as always, and the port's
  background work moves to core 3: the song's music and audio threads, the SDK's Audio Worker, the
  shader and pipeline compiles, the microphone, Discord, rumble, update and heartbeat threads. They
  used to share cores 0-2 with the game's main thread, the one that limits the frame rate. Each of
  them prefers core 3 but may still run on the others, so none can be stuck behind the system
  there. The SDK's XMA Decoder stays with the game unless `tbrb_core3_xma = true`: the GTA IV port's
  audio stuttered with it on core 3.
  - **4** (the default) uses core 3 whenever the game was started with four cores; **3** keeps every
    thread on cores 0-2 even then, core 3 left to the system, as before 1.1.0. It applies at the next
    start. With three cores given (the Homebrew Menu) both are the same.
  - **How to start it with four cores:** with [Sphaira](https://github.com/ITotalJustice/sphaira),
    install a forwarder for `tbrb.nro` with **CPU Cores: 4**, and start the game from it; or, in
    a Sphaira that was itself started from its forwarder, set the .nro's **CPU Cores** launch
    option to 4. The port does not write a launcher file of its own: Sphaira grants the cores.
  - What the port did with them is in the log (`cpu cores:` lines) and in the debug menu: the
    Performance tab says how many cores it was started with, the live card how many it uses, and
    the Threads tab each thread's cores.
  - Checked on the PC build: both settings, saved from the game's SETTINGS menu and shown in the
    debug menu, and the rule every core-mask call goes through (`tools/checks/cores_check.cpp`:
    the game's threads never get core 3 in a mask of several cores, and with 3 never core 3 at
    all). **Not tested on a console:** a PC has no core 3 to give, so whether four cores raise the
    frame rate or let songs run at lower clocks, and whether the audio holds there, is for a test
    on the Switch. If the sound crackles with four cores, first set the debug menu's **Audio on core
    3** (`tbrb_core3_audio`) to Off: the audio threads stay with the game and only the shader
    compiles and the small threads use core 3. If that doesn't help, set CPU Cores to 3.
  - **On a Switch Lite:** started with four cores, the log shows the four cores granted and the
    threads placed as described. Whether that raises the frame rate was not compared yet.
- **The port's menus in every language of the game.** Theater Mode and the SETTINGS menu (as
  before) and now the debug menu too follow the game's language (English, French, German, Spanish,
  Italian): the debug menu's tabs, every setting's name and explanation, the choices in its lists,
  the microphone, Discord and CPU lines, and the shader precompilation window. Only All settings,
  the SDK's own full list, stays in English, and the values typed into a text setting (such as
  `tbrb_instruments`) stay the English words. Like the game's own text, the SETTINGS menu takes a
  new language when the game starts again; the debug menu takes it at once.
  - Checked on the PC build in each of the five languages: every one of the port's 138 menu texts
    as the game itself shows it (its `localize`) is the translation for that language, and the
    debug menu opens with its tabs and settings in that language. **Not seen on a console**, where
    the same files and code run.
- **Fixes from a player's logs.**
  - **Buttons not read in a song.** The port knew that a song was on from the stage's update rate,
    which is 0 for the first seconds of a song and in some songs. Then B went back as in menus and
    the frets were not set up: the logs show 198 B presses taken as "back" in one session. It now
    goes by the game's own song screen, from the moment it opens to the moment it closes.
    Checked on the PC build: in a song B is the orange fret and the frets are frets from the start.
  - **Button settings lost or wrong after a restart.** "Save to config" in the settings list
    rewrote `tbrb.toml` with only the values that differ from the defaults (the rest of the file,
    and every note, went away), wrote names without escaping (one quote and the file could not be
    read, so every setting went back to default) and could be cut short. Now a save changes only
    its own lines and keeps every other line and note, escapes text, and writes a temporary file
    first; a save cut short is taken back at the next start, and a line that can't be read is
    skipped (and logged) instead of losing the whole file. The SETTINGS menu saves the same way.
    Checked on the PC build: a save changes nothing when nothing changed, a custom layout is the
    same after a restart, a broken line is skipped with the rest kept, and a lost `tbrb.toml` comes
    back from its temporary file.
  - **The venue's full rate.** It gave up for the whole session when a scene's first seconds
    (loading) didn't fit. Those 25 seconds no longer count, and it tries again later (after 45
    seconds, then up to every 3 minutes). Checked with the simulations in `tools/checks/`.
- **Performance:** everything from 1.0.0 is kept; the renderer is unchanged. New for the CPU: the
  main thread first and the use of a fourth core (above).

## What changed in 1.0.0

- **HD Rumble.** A light, short tick when you hit a note (a chord gives one tick, not one per fret)
  and a duller double buzz when you press wrong: the game's own "miss" for a fret that isn't in the
  note, or a strum with no note to play, which the game doesn't count as a miss (that one is a little
  softer). In SETTINGS > CONTROLS: **Vibration** (on or off) and **Vibration Strength** (20%, 40%,
  60%, 80% or 100%; 40% by default, and choosing one gives a short buzz at that strength). Saved as
  `tbrb_rumble` and `tbrb_rumble_strength` in `tbrb.toml`. Each player's controller vibrates for that
  player. It works on Joy-Con (attached in handheld mode or detached) and the Pro Controller; **a
  Switch Lite's own controls have no rumble motors**, so on a Lite it needs a paired controller.
  The hits and misses come from the game's own note scripts, changed in memory as they load like the
  Settings menu.
  - Checked on the PC build: every hit and miss reaches the rumble with the right player, the strum
    with no note is caught, the two settings show in each language and are saved, and the strength
    buzz plays. **Not tested on a console yet:** the feel of the two patterns on real Joy-Con and the
    Pro Controller (they are first guesses, easy to tune), and the controllers' vibration handles.
- **Icons:** the port's own Sunburst (default) and Flower icons, 256x256 for the HOME Menu, hbmenu and
  Sphaira. The installer page can also use your game's own dashboard icon or art, read from your copy's
  `nxeart` file, or a picture of your own.
- **The installer page** makes the SD card folder from your own game in your browser.
- **Updates from inside the game.** About 20 seconds after the start the game asks GitHub for the newest
  release (SETTINGS > SYSTEM > Automatic Updates turns that off); when a newer one is out, the main menu
  asks whether to install it, and SETTINGS > SYSTEM > Updates shows and does the same. Yes downloads the
  release's locked .nro, unlocks it with your game's default.xex on the console, keeps your icon, puts it
  in place of `tbrb.nro` (the old one stays as `tbrb.nro.old`); then it offers to close the game, and the
  next start from the Homebrew Menu is the new version. Player Name is now under SYSTEM too.
  - Checked on the PC build against a local copy of GitHub's answers, with the Switch's thread limits
    (below): the check at start, the main menu's question, the download's progress, the install (the
    new .nro byte for byte, with the icon kept and the old one kept as `tbrb.nro.old`), the game closing
    after Yes, a look from SYSTEM > Updates with Automatic Updates off, and a quiet failed check with no
    network. **Not tested on a console yet:** the Switch's own network and TLS to GitHub.
  - Why it closes instead of starting again by itself: this runtime ends the whole process when the
    game closes (going back to hbloader in the same process is what crashed hbmenu in the SDK's first
    tests), so nothing is left to start the new .nro. Open it again from the Homebrew Menu.
- **The first 1.0.0 test build stayed on a black screen at the start.** The updater started its check
  at start on a detached thread, and HD Rumble did the same at the first vibration. libnx has no
  `pthread_detach` (it answers "Function not implemented"), so `std::thread::detach` threw and the
  game stopped right after setting up, before anything was drawn: your log ends at that point, a few
  lines after `tbrb-nx 1.0.0`. Spider-Man 2's port met the same thing in its 0.0.3.
  - Now both keep one worker thread for the whole run, made with `pthread_create` (which answers with
    a code instead of throwing) and joined when the game closes; nothing detaches a thread.
  - The PC test build can now answer `pthread_detach` the way libnx does (`TBRB_TEST_SWITCH_LIMITS=1`).
    With it, the first build stops at start on the PC too ("terminate called after throwing an
    instance of 'std::system_error': Function not implemented"), and the fixed one starts, reaches
    the main menu, plays a song with 173 note vibrations and 97 strums with no note, and runs the
    whole update. `tools/check_switch_threads.sh` reads the Switch executable itself: it finds the
    three detaches in the first build and none in this one, and the release script runs it.
- **Less CPU work in every game thread.** The game's PowerPC code is now translated with its
  condition, count and carry registers (CR, CTR, XER) kept in local variables, which the compiler
  keeps in ARM registers, instead of in the shared guest context in memory (`ctr_as_local`,
  `xer_as_local` and `cr_as_local` in `config/tbrb_manifest.toml`; the PC port of this game and the
  GH3 Switch port translate the same way). The executable's code is 6% smaller (62.9 MB to 58.8 MB),
  and six busy functions of the main thread that were compared run 1-22% fewer instructions.
  - Checked on the PC build: a whole song at its real speed (song clock 1.005-1.009), the same
    warnings as the old build, and the update, HD Rumble and Spanish start tests with the Switch's
    thread limits. **Not measured on a console yet:** how much faster songs run there.
- **Recommended clocks: CPU 1581 MHz, GPU 614.4 MHz.** Your 0.0.27 logs (about 14 minutes of songs)
  show 30 frames a second at every clock you used. At 1581 MHz the venue ran at the full rate in 91%
  of its frames; at 1428 MHz it fell back to the game's 15 updates a second in about 30% of them,
  switching every few seconds, which shows as uneven movement. The GPU took the same 14 ms per
  frame at both, so the CPU is the limit. The song clock only dropped while the game was paused, and
  nothing crashed. 1428 MHz stays as the cooler choice; see docs/PERFORMANCE.md.

## What changed in 0.0.27

- **New name: Pepperland.** The app is now "Pepperland (The Beatles: Rock Band)" in the Homebrew
  Menu. Its folder on the SD card stays `sdmc:/switch/tbrb-nx/`, with the same `tbrb.nro`,
  `tbrb.toml`, `game/`, saved shaders and saves.
- **Less work for the CPU, for lower clocks and less heat.** Two loops kept CPU cores busy while
  waiting:
  - The game's wait for the GPU checked a counter over and over (on the console: 32 checks, then
    short yields and sleeps). It now sleeps until the GPU reports progress, at most 2 ms at a time.
    Setting: `tbrb_gpu_wait_sleeps` in `tbrb.toml` (on). If songs run worse than in 0.0.26, set it to
    `false` and say so in your report.
  - The network thread. There is no network, and on the Xbox 360 that thread waits 10 ms at a time
    for its sockets. Two errors in the SDK's network wait made it return at once: the 10 ms were
    read as a moment in the past, and a timeout was reported as "one socket is ready". From the
    moment a band was formed, the thread went round its loop about 20,000 times a second. It now
    waits like on the console. In your 0.0.26 profile (CPU 1785 MHz), one game thread used about a
    quarter of a CPU core during songs, which matches.
  - Measured on the PC, the same song (Boys) at the same frame rate and song speed: the whole port
    went from 147% of one CPU core to 63%, and the game's main thread from 92% to 16%.
- **Clocks.** The port still changes none. Your 0.0.26 logs: at CPU 1785 MHz and GPU 614.4 MHz
  every song ran at 30 frames a second with the venue at the full rate (98% of its frames); at the
  system's own clocks the frame rate held, but the first 10 s of the song ran at 0.6 of real time and
  the venue stayed at the game's rhythm for about the first minute. 0.0.27 takes work off the CPU,
  not the GPU. So the clocks to try first are **CPU 1428 MHz, GPU 614.4 MHz**, memory left alone
  (`PERFORMANCE.txt` has the details).
- **The game can be a disc image or a Games on Demand package**, besides the extracted folder (see
  Installing below). Images are read from the SD card in place, a piece at a time; nothing is
  loaded whole into memory.
- **Settings in the game's main menu.** A new SETTINGS entry after OPTIONS opens the game's own
  framed pop-up, with the Options art, sounds and animations, in the five languages of the disc:
  - Frame Rate: Auto (30 handheld, 60 docked, as until now), 30 FPS or 60 FPS;
  - 3D Resolution: Dynamic (as until now), 100%, 85%, 75% or 60% (at the next start);
  - Brightness: High, Normal or Low;
  - Volume: the game's own volume, apart from the Switch's: 100% (the game's full level, as until
    now), 85%, 70%, 55%, 40%, 25% or 10%. It changes at once. It does not go above 100%: the
    loudest songs already reach the top of the scale there, so more would distort. The steps
    follow a curve that sounds even (70% is about 6 dB quieter, 40% about 16 dB);
  - Language (at the next start);
  - Player Name: the Switch profile's name, or one typed on the Switch keyboard;
  - Controls, a page of its own:
    - Layout: Triggers (ZL L R ZR B), Xbox (A B Y X L) or Custom;
    - Button Mapping: Green, Red, Yellow, Blue, Orange and Overdrive, each with its button. Choose
      a row and press the button you want for it (the game's own message asks for it); + keeps
      the one it had. The frets can take ZL, L, R, ZR, A, B, X, Y and the D-pad's left and right;
      Overdrive those or Minus (Minus always is Overdrive too). A button another row had goes to
      that row in exchange, so no two rows share one. The first change turns the layout to Custom,
      starting from the layout you were on. With Custom, A still selects and B still goes back in
      the menus and the pause menu, whatever frets they are; during a song they are those frets;
    - Auto Strum: On or Off (it was on the first page before).

  Each line shows its current value, and its list opens on it. Changes are saved in `tbrb.toml`
  straight away; only the lines of that setting change, so the file keeps its comments. A change
  that waits for the next start says so with the game's own message. Everything stays in the
  L + R + right settings too.

  How: the game's menus are its own scripts. The port adds the entry to the copies it reads, in
  memory, as the game loads them; the game's files on the SD card are never written. The game checks
  its script files against checksums kept in its executable, so the port updates those entries for
  the files it changes; every other file is still checked. `tbrb_settings_menu = false` in
  `tbrb.toml` leaves the menu out.
- **No online features in the menus.** The Xbox 360 game was built around Xbox LIVE, which the
  port has no network for. Its online entries are gone and what is left is closed up, in the game's
  own menus and style, with no gaps:
  - Main menu: Quickplay, Story, Training, Options, Settings, Extras. The Music Store entry is gone.
  - Quickplay opens the game's pop-up with Solo/Band Quickplay, Tug of War and Score Duel, each
    going straight to the band setup (their sub-menus only held the local game and the Xbox LIVE
    ones). Story goes straight to the story select.
  - Extras: Achievements and Credits (Leaderboards, party options and invites are gone).
  - The song list shows no leaderboard, and the results no online rank. A category's details show
    its name and song count, without the "Disc Songs" / "Download Songs" lines.
  - Game Settings has no Default Leaderboard row (it was the last one).
  - The loading tips about the Music Store, leaderboards and Xbox LIVE chat are gone. "Loading
    Downloadable Content" reads "Loading...", and the Music Store's wait message the game's own
    "Loading Song List...".
  - The vocals intro (shown the first time someone sings) no longer points the triggers to "Pull to
    chat (in Xbox LIVE games only)": that text and its arrow are gone from the controller picture,
    which keeps Back, Forward, Up and Down.

  Done like the Settings menu: the scripts are changed in memory as they load, with their checksum
  entries updated, and the vocals intro's picture is changed in memory the same way.
  `tbrb_offline_menus = false` in `tbrb.toml` brings back the menus as on the disc (their online
  entries do not work).
- **Language.** In Settings, or TBRB > Gameplay > Language: auto (the Switch's language when the game
  has it, otherwise English), English, French, German, Spanish or Italian, the five languages on the
  disc. It applies at the next start.
- **Your name in the game.** The game shows the Switch profile's nickname instead of "User": the
  user chosen when the host game was started, otherwise the last user who opened a game. Xbox 360
  names allow letters, digits and spaces up to 15 characters, so accents are simplified (é becomes
  e) and other characters are left out; if nothing is left, "Player". Settings > Player Name (or
  TBRB > Gameplay > Player name) sets another name. The band shows a new name from the next start.
  Saves stay in the same folder, so your progress is kept.
- Checked on the PC (the console's drawing code on a software PC GPU, far slower than the console,
  so it says nothing about the console's frame rate):
  - every file of the game read back byte for byte the same as the extracted folder (16 files,
    4424 MB) from an XGD2 disc image, a trimmed XISO, a split image and a Games on Demand package;
  - the game started and played a song from the Games on Demand package, the XGD2 image and the
    split XISO, with about the same CPU use and the same song speed as from the folder;
  - the menus in Spanish, French, German and Italian, and a name set in the settings, shown on the
    band screen;
  - the Settings menu: every choice of every setting, the values shown and saved in `tbrb.toml`
    (with its comments kept), the notice for the next start, Back, and the saved values and the new
    language after a restart, in all five languages; the same from a disc image and a Games on
    Demand package; songs play as before with it, at the same CPU use as with the menu turned off;
  - the menus without online features: every main menu entry and Back; Solo/Band Quickplay, Tug of
    War and Score Duel to their band setup and back; Story from the story select through a chapter's
    song list and back; a song played to its results; the song list's category details; Extras;
    Game Settings; the vocals intro (the PC has no microphone, so a test switch opened it), from the
    folder and from a disc image; and `tbrb_offline_menus` / `tbrb_settings_menu` off, each and
    both, giving the menus as on the disc;
  - a host check: every one of the game's 1185 packed scene files unpacks and packs back byte for
    byte, and the changed one differs from the original only in that picture;
  - Volume: every choice; the sound the PC build sends out, recorded by a test switch, went from a
    peak of 0.08 to 0.25 when 55% was changed to 100% in the menu (x3.3 expected), with no restart;
    the value kept after a restart; and the measure behind the 100% limit (a loud song already
    reaches the top of the scale at 100%);
  - Controls: Layout (every choice), Auto Strum, and Button Mapping: a button pressed for each row
    (X, Y, A, B, R for the frets, L for Overdrive), + keeping a row's button, the exchange when a
    button was taken from another row, the rows and `tbrb.toml` after a restart; then a song played
    with those buttons, each press reaching the game as its fret with its strum (L as Overdrive),
    A selecting and B going back in the menus and the pause menu; the same song with Triggers,
    unchanged from before; and these pages in all five languages;
  - the changed code builds for the Switch.
- **Not tested on the console:** all of the above. Volume and Button Mapping in particular: the
  Switch's own sound output applies the volume the same way (the same setting of the SDK's output
  stage), and the buttons come from the Switch controllers as they do for the frets today, but
  neither was tried on a Switch. In particular, how much the CPU change saves on
  the console (its waits already rested a little), whether CPU 1428 MHz is enough, reading images
  from the SD card (speed, load times), the Switch language and the profile name, and the Switch
  keyboard for Settings > Player Name (on the PC a test stands in for it). The vocals intro shows
  only when the game sees a microphone, so it may never appear on the Switch. Tug of War and Score
  Duel need two players, so on the PC only their setup was checked. Please play a
  song or two at CPU 1428 / GPU 614.4 and send `logs/tbrb_*.log` and `logs/rex/rex_perfil.log`;
  one song at the system's own clocks too, if you can, since the spare CPU may help there as well.
  Also say which form the game was in.

## What changed in 0.0.26

- **No overclock, and the recommended clocks are written down.** The port still never changes the
  clocks. `PERFORMANCE.txt` (in the repository: `docs/PERFORMANCE.md`) says what the port does by
  itself, the clocks the tests used (CPU 1785 MHz, GPU 768 MHz, memory left alone) and how to set
  them with sys-clk or hoc-clk if you want them.
- **Stutter at the start of songs.** In your 0.0.24 log the first seconds of a song had frames of
  169 ms to 1 s in which the renderer waited for neither the game nor the GPU, with no shader,
  pipeline or texture work. What the log does show: lines of one report, written one after another
  by the renderer thread, came out several hundred ms apart. The log was written to the SD card by
  the thread that logs, and at the start of a song the card is busy with the song itself. Each slow
  frame wrote a report of its own, which made the next frame slow too.
  - The log is now written by a thread of its own. The game's threads and the renderer only queue a
    line and never wait for the card (`log_async`, on). If the queue ever fills, the oldest lines are
    dropped instead.
  - The driver's pipeline cache (30 MB on your console) is saved by a thread of its own at low
    priority. Until now the renderer read it out of the driver itself and waited for the previous
    save, 5 s after the last new pipeline, which can be in the first seconds of a song.
  - The per-pass GPU report of slow frames now starts at 25 ms of GPU time (it was 10 ms, which most
    frames passed: 360 long lines in that log) and writes at most 4 lines every 10 s.
- **Character and venue animation.** In 0.0.24 the stage and the band dropped to 15 updates a
  second at the start of two of the three songs in that log, and once in the middle of a song for
  about 6 s after a few slow frames
  (3 over 50 ms, one over 100), with the game still at 30 frames a second. That matches the uneven
  animation in your videos.
  - The rule now leaves out the 3 longest frames of the last second. A real drop still counts: every
    frame is late then.
  - If the full-rate venue still does not fit 5 times in a row (possible at the system's own clocks),
    the game's rhythm stays until the next song instead of switching every 16 s. The log says when
    (`world rate: the full-rate venue did not fit ...`).
  - The song clock lost 0.4 s in the first 20 s of your first song (0.959 of real time), during
    those stalls; the rest of every song ran at 1.000. Whether it is gone is for your next log to
    show (the `song clock:` lines).
- Checked on the PC (the console's drawing code on a software PC GPU, far slower than the console,
  so it says nothing about frame rate or stutter): the game starts, the log begins with
  `log: written by a thread of its own`, and a song plays with the stage, the band and the notes
  drawn. The cache files written by the new writer thread were read back at the next start (the
  prewarm list: 187 pipelines prepared before the first frame). Host checks
  (`tools/checks/log_async_check.cpp`, `pacing_check.cpp`): behind a log that takes 200 ms per line,
  the thread that logs now waits 0.005 ms instead of 200 ms; the venue rule keeps the full rate
  through single hitches of 55-180 ms and a burst of 3 long frames, still drops at 20 frames a
  second, and after 5 failed tries keeps the game's rhythm until the next song.
- **Not measured on the console:** all of the above, and the game at the system's own clocks.
  Please play a song or two at the default clocks and send `logs/tbrb_*.log` and
  `logs/rex/rex_perfil.log`. A run with your overclock is welcome too, to compare.

## What changed in 0.0.25

- **The automatic overclock is gone.** The port no longer changes the CPU or GPU clocks (0.0.12-0.0.24
  kept them at 1785 and 768 MHz while the game was on screen); its three settings are gone from TBRB >
  Performance. If you want higher clocks, set them with a clock tool (sys-clk, hoc-clk).
- What stays: in handheld the port asks the system for its own 460.8 MHz GPU mode, one Nintendo lets
  games use (not an overclock), and gives it back on exit; it is left alone when a clock tool already
  runs the GPU at 460.8 MHz or more. Off: TBRB > Performance > GPU 460 MHz mode.
- The log now says the clocks at start ("clocks: CPU ... MHz, GPU ... MHz at start").
- Not measured yet: the frame rate in songs at the system's own clocks (CPU 1020 MHz, GPU 460.8 MHz).
  In 0.0.21's songs the GPU was busy 11-14 ms per frame at 768 MHz, about 18-23 ms at 460.8.

## What changed in 0.0.24

- **0.0.23 still stayed on the shader window at start.** What is known:
  - 0.0.22's freeze had a clear cause (below, under 0.0.23), and 0.0.23 fixed it. The PC build,
    running the console's exact drawing code with the console's limits, starts normally: the
    shader window closes and the intro plays.
  - The console still froze with 0.0.23, so something on the console that the PC cannot reproduce
    is involved, and it is not found yet. The last log ends before the freeze: until now the log
    was written to the card only on warnings, and a game closed while frozen lost its last lines.
- **What 0.0.24 does:**
  - The screen is drawn with 0.0.21's timing again. Drawing once per game frame (the 0.0.22 change
    for the small stutter with an overlay open) is now a setting, `switch_ui_paint_per_game_frame`,
    off. Note: 0.0.21 took 94 s on the shaders on your console and 0.0.22 3.6 s, so 0.0.21's start
    never ran with this timing there; if 0.0.24 still freezes, the log will show why.
  - A watchdog on its own thread: when nothing reaches the screen for 2 s while something should,
    it writes a warning with the whole drawing state (it works even if the screen thread is the one
    stuck).
  - The log is written to the card every 3 s (`log_flush_interval = 3`), so it survives closing a
    frozen game. It now starts with the version (`tbrb-nx 0.0.24`), and the shader window writes
    when it is drawn as ready and when it closes.
- Please send the newest `logs/tbrb_*.log` and `logs/rex/rex_perfil.log`, whether it starts or not.

## What changed in 0.0.23

- **0.0.22 froze on the shader window at every start.** The screen stayed on "Shaders ready" and
  was never drawn again, while the log shows the game still running behind it. The cause was the 0.0.22 change
  for the stutter with an overlay open: an overlay's paint request was dropped while game frames
  were coming, but the presenter keeps its own "paint requested" mark that only a paint clears, so
  every later game frame was ignored and nothing was painted again. Now the request waits, at most
  50 ms, for the next game frame and is always painted. A model of the paint loop
  (`tools/checks/paint_loop_check.cpp`) freezes with the 0.0.22 rule and not with this one: the
  shader window closes, with the game paused for a second too, and with the debug window open the
  screen is painted about 30 times a second (one per game frame) instead of 62.
- Everything else is 0.0.22 (below), still not tested on a Switch past the shader window.

## What changed in 0.0.22

Fixes for what the console showed with 0.0.21:

- **Crash when closing the game through the HOME menu.** The crash report is from pcv, the system's
  clock service: error 2011-0102 means it ran out of sessions (connections), and the clock
  sysmodule (hoc-clk) crashed 3 s later, most likely because pcv was gone. It is the same error, at the same
  place inside pcv, as the crash of 0.0.13. 0.0.21 held five pcv sessions for the whole run (three
  for the clock readings in the profile log, two for the automatic overclock) and kept raising the
  clocks until the very end. Now the profile log opens one session per reading and closes it, the
  overclock gives the clocks back as soon as the game loses the focus (HOME menu, sleep, closing it)
  and keeps them again when the game is back on screen, and a sys-clk or hoc-clk profile that keeps
  lowering them is no longer fought (after 10 put-backs in 20 s they are left to it).
- **Venue changing size during songs.** When the dynamic 3D resolution changed, the venue picture
  from before the change was scaled up with the new ratio, short of the screen (0.0.21 log:
  "1152x648 -> 1213x682" on a 1280x720 screen), so it shrank and grew back. The scale-up now uses
  the size the picture was drawn at.
- **Resolution going up and down.** The dynamic resolution went down when frames ran late and the
  renderer waited for the GPU. On 0.0.21 the GPU was busy only 11-14 ms of each 33 ms frame in
  songs, so those late frames came from something else, and lowering the resolution never helped:
  it changed 15 times in one song, between 0.75 and 1.0. It now goes down only when the GPU is busy
  at least 3/4 of the frame. The GPU time it reads was also too high: idle time after a finished
  submission counted as busy (19.4 ms per frame on a menu that drew for 0.8 ms).
- **Band and venue moving at an uneven speed.** The venue at the full rate (30 updates a second
  instead of the game's 15) went back to the game's rhythm after 3 frames over 37 ms in 8. On the
  console that happened every few seconds while the game held 30 frames a second (296-301 frames in
  every 10 s), so the band switched between 30 and 15 updates a second. It now goes back only when
  the last second really ran below about 28.6 frames a second.
- **A small regular stutter with an overlay open.** With the debug window (or any overlay) open, the
  screen was redrawn on a 16 ms timer, a little faster than the 60 Hz display, and the two beat:
  the 0.0.21 recording repeats a game frame every 12-13 recorded frames (49 times in 30 s). Now the
  screen is redrawn once per game frame while the game is producing frames, overlays included.

Checked on the PC build (software GPU): eight forced resolution changes during "Boys", every
scale-up logged fills 1280x720 and no screenshot shows a border; a check program
(`tools/checks/pacing_check.cpp`) replays the 0.0.21 numbers through the new rules (no resolution
change and no venue fallback at a steady 30 frames a second with the console's frame times; both
still react to a real slowdown). Not tested on a Switch: the exit through the HOME menu, the
overlay redraw and how smooth the venue looks. Please send the log of a song (one with the debug
window closed, if you can) and, if the console crashes again, the crash reports.

## What changed in 0.0.21

The Switch's GPU spent most of each frame running translated Xbox 360 shaders that did far more
work than the originals. Three causes, all fixed for every screen and song at once:

- **Texture fetches.** Every texture read in a pixel shader also decided at run time, per pixel,
  whether the texture was signed or gamma, unpacked the texture's size, LOD bias and exponent bias
  from the game's texture registers, divided by the size and computed its own gradients. Shaders
  are now built for the textures actually bound (`gpu_specialize_texture_signs`), the renderer
  computes those values once per draw (`gpu_texture_fetch_params`), and the hardware picks the
  mip level itself where the whole pixel quad runs the fetch (`gpu_implicit_lod_sampling`).
- **Constant reads in vertex shaders.** Every read of a shader constant was bounds-checked by the
  driver (a compare, a branch and a memory load each). The checks are now off for constant buffers
  only (`VK_EXT_pipeline_robustness`); the one constant read that can be out of range (relative
  addressing) is clamped by the shader itself, and memory reads stay checked.
- **Song list background.** With dynamic 3D resolution, its layered background now drops in
  resolution with the rest of the scene instead of always drawing at full resolution.
- **Blue screen when opening the homebrew menu.** The crash report from the console shows it happened
  in the homebrew menu (sphaira) while it was starting, before this game ran: the system's clock
  service had no free connections (libnx error 2345-0038), and Atmosphère's own error screen then
  failed for the same reason, which is why the console froze. The one thing this port did that
  reaches beyond its own process is now off by default: publishing the frame rate to SaltyNX for
  Status Monitor-style overlays raised a connection limit shared by every application, until the
  next restart (setting `tbrb_saltynx`, "FPS for console overlays", to turn it back on).

Measured with the Switch's own shader compiler (NVK/NAK for the Tegra X1, built for the PC) over
the shaders this game uses: pixel shaders have 61% fewer instructions and 66% fewer cycles,
vertex shaders 47% fewer instructions and 51% fewer cycles. The full-screen pass behind the
highway in every song (6.8 ms per frame on 0.0.20) went from 2421 to 416 instructions. On the PC
build the picture is the same as 0.0.20 at four moments of "Boys" and on the song list.

The frame rate on the Switch itself is not measured for this build. Please send the log of the
song list and of a song: it shows the GPU time of each pass.

## What changed in 0.0.20

Tested on a PC build of the port (same code, software GPU), not yet on a Switch:

- **Songs, notes and venues at their real speed.** The slow notes and venues were not the frame
  rate. The game streams each song as about ten tracks into a small ring buffer that its mixer
  plays from. Two tracks of every song only refill when the mixer is exactly half the ring ahead,
  and once they fell behind they waited a whole lap, held back every other track, and the mixer
  played old audio again. The song's clock follows the audio that really arrives, so the notes and
  the venue slowed down with it. Those two tracks now refill like the others. In "Boys" (The
  Cavern) the song ran at 0.47-0.52 of real time and took about 8 minutes; now 1.00-1.01 for the
  whole song, it ends on the results screen after its normal length, and none of the music repeats
  old audio (it was 48%). "I Want To Hold Your Hand" (Ed Sullivan) also runs at 1.00-1.01.
- **Music buffer refills.** The audio driver asks for several blocks of sound at once, and the
  game's music thread missed about one refill in five. The refill now also runs right after each
  block is mixed: 172-174 refills a second, as needed.
- **Low frame rates.** The game feeds a song a fixed amount of audio per frame, made for 60 frames
  a second. The port now feeds it at 60 a second when the game runs slower (up to twice a frame),
  so songs keep their speed down to about 11 fps. Below that they still slow down (on the PC build
  at 2 fps, as a test). The log shows the song's speed every 10 s ("song clock:").
- **The Cavern's glow.** When dynamic 3D resolution lowers the venue's resolution, the picture was
  scaled back up with FSR1, which wrote over something the game keeps in the picture's alpha and
  uses for its glow: bright orange halos around the band, the amps and the lights. At 0.65 the
  picture was 11-28% brighter than at full resolution (four moments of "Boys"); now it matches (on the Switch dynamic 3D
  resolution is on by default, which is why the glow showed there).

Performance on the Switch itself is not measured for this build. Please send the log of a song:
it shows the frame rate, every dynamic 3D resolution change and the song's speed.

## Installing

1. Copy the folder `tbrb-nx` to `sdmc:/switch/` on the SD card. If you had an older build, replace
   only `tbrb.nro`: keep `tbrb.toml` (your settings; new ones start at their defaults), `game/`, `dlc/` and
   `tbrb/` (saves and shaders).
2. Put your own Xbox 360 game in `sdmc:/switch/tbrb-nx/game/`, in any of these forms (since 0.0.27):
   - the extracted disc: `default.xex`, `charnames.zbm` and the whole `gen` folder (the header and
     the ten ARK files), directly in `game/` or one folder down;
   - a disc image: one `.iso` file (a whole XGD2 disc image or a trimmed XISO);
   - a disc image split in parts, numbered as 7-Zip splits a file: `game.iso.001`, `game.iso.002`,
     ... (also `.0`, `.1`, ...);
   - Games on Demand: the `454108B1` folder that iso2god makes (`454108B1/00007000/<file>` and its
     `.data` folder of `Data0000`, `Data0001`, ...).
   A FAT32 card cannot hold a file over 4 GB, so there use the extracted disc, Games on Demand or a
   split image; with exFAT a whole ISO works too. If several are there, the extracted disc is used
   first, then an ISO, then Games on Demand. The port checks `default.xex`
   (SHA-256 a47cbafb...898b, title 454108B1, XEX 0.0.0.1), whatever the form, and refuses any
   other.
3. Downloadable content (since 1.1.0), if you have it: the DLC packages from your Xbox 360 (the
   42-character files in `Content/0000000000000000/454108B1/00000002/`, or that whole `454108B1`
   folder) in `sdmc:/switch/tbrb-nx/dlc/`. Custom songs (since 1.2.0), packages made for the Xbox 360
   game, go in `sdmc:/switch/tbrb-nx/CustomSongs/`; make that folder if it isn't there.
4. Start the Homebrew Menu in title takeover mode: hold R while starting any installed game.
   Applet mode (the Album) does not have enough memory.
5. Start "Pepperland (The Beatles: Rock Band)".

The first time a venue, camera or Dreamscape appears, its shaders are compiled while it plays: the
game can stutter and parts of the picture can be missing for a few seconds. They are saved to the
SD card. From the next start on, all the saved ones are precompiled before the game's first frame:
a window in the middle of the black screen shows "Precompiling shaders before the game starts" with
how many are ready and a progress bar, then "Shaders ready" (about 10 to 30 seconds for 400). The
saved list is not tied to the port's version, so it carries over to every later build. To compile
them in the background during the logos instead: Settings > TBRB > Performance > "Precompile
shaders before the game starts".

## Controls (guitar and bass)

| Switch | Game |
| --- | --- |
| ZL | green fret (also A) |
| L | red fret (also Y) |
| R | yellow fret |
| ZR | blue fret |
| B | orange fret |
| D-pad up / down | strum (also automatic, see below) |
| X or Minus | overdrive |
| Plus | start / pause |
| right stick | whammy |

Notes: pressing a fret button on time plays the note (auto strum, as Guitar Hero on the PS2 with a
pad). Rock Band itself wants the frets held and the strum bar moved; with auto strum off
(`tbrb_auto_strum = false`) strum with D-pad up/down while holding the frets. For a chord, press
its buttons together: the strum waits 40 ms for the rest of the chord (TBRB > Gameplay > Chord
window). A fret button still held from the note before that is higher than the new note (yellow on R
still down when you press red on L, for example) would make it a miss, so the strum waits up to one
more window for it to be let go. If notes count but feel early or late, use the game's own
audio/video calibration.

In menus, and in a song's pause menu (opened with +), use A to accept and B or Y to go back; while
a song is played B is the orange fret. Use the D-pad to move: the fret buttons also strum, which
moves the menu cursor down. B in the pause menu returns to the song, as do + and RESUME; after any
of them B is the orange fret again.

## Controls (drums, since 1.1.0)

SETTINGS > CONTROLS > Instrument: Drums. Drums Layout:

| Switch | Triggers (default) | Letters |
| --- | --- | --- |
| ZL | red pad | kick pedal |
| L | yellow pad | kick pedal |
| R | blue pad | kick pedal |
| ZR | green pad | kick pedal |
| A | green pad | green pad |
| B | kick pedal | red pad |
| X | blue pad | blue pad |
| Y | yellow pad | yellow pad |
| D-pad down | kick pedal | — |
| Plus | pause | pause |

## Vocals (since 1.1.0)

SETTINGS > CONTROLS > Instrument: Vocals, with a headset that has a microphone on the 3.5 mm jack
(or another input the system offers). The controller moves in the menus; you sing into the
microphone. SETTINGS > SOUND > Microphone turns it off. Bluetooth headsets can't be used as a
microphone on the Switch. The log says whether sound comes in (`mic:` lines, every 10 seconds).

Overlays, as in the other Xbox 360 ports: hold L + R (or Minus + Plus) and press the D-pad: up for
the frame rate and debug overlay, down for the console, right for the port's debug menu, left for
achievements.

Debug menu (L + R + D-pad right, since 1.1.0), for testing and tuning, in the language chosen in
SETTINGS: tabs for Performance, Threads, Graphics, Audio, Controls, Game, Diagnostics, Advanced and
All settings. The player's options are in the game's SETTINGS menu. The port's settings are also
under TBRB in All settings:
Controls (layout, or your own button for each fret), Gameplay (auto strum, whammy stick,
instrument, language, player name), Picture (gamma, colour saturation, sharpness, texture filtering) and Performance
(GPU 460 MHz mode, anti-aliasing, 3D resolution, dynamic 3D resolution, frame cap, precompile
shaders before the game starts, venue at the full frame rate). "Save to tbrb.toml" keeps them.

Clocks: the port does not change them (since 0.0.25; 0.0.12-0.0.24 had an automatic overclock). In
handheld it asks the system for its own 460.8 MHz GPU mode, one Nintendo lets games use (not an
overclock), and gives it back when the game closes. To run faster, use a clock tool such as sys-clk
or hoc-clk: `PERFORMANCE.txt` has the recommended clocks and how to set them.

Do not use 0.0.13: it raised the memory clock, and on a Switch Lite that crashed the system's clock
service at the MTV logo (Atmosphere fatal error in pcv) and froze the console. Do not use 0.0.15
either: it prepared the saved shaders before the game started, and the screen stayed black with the
console not answering (only HOME worked) for over half a minute.

The debug overlay (L + R + D-pad up) costs some speed while it is open. To watch the frame rate
during a song, Status Monitor (with SaltyNX) shows the port's frame rate without it.

## If something goes wrong

Send back the newest files in `sdmc:/switch/tbrb-nx/logs/`. If a file named `perfil_pilas.flag`
is in `logs/rex/`, delete it unless asked for it: it turns on stack sampling, which slows the game.

---

# Pepperland NX: The Beatles: Rock Band (Xbox 360) para Nintendo Switch — 1.2.1

## Cambios en la 1.2.1

Un arreglo, para las congelaciones con muchas canciones instaladas: una canción que se quedaba para siempre en
su primera escena, o una consola que dejaba de responder hasta apagarla con el botón de encendido. Pasaba con
cualquier canción (personalizada, descargable o del disco), al tocar y en el Modo Cine.

- **La causa.** Por cada paquete instalado, el juego le pide al sistema una o dos tareas cortas, cada una en un hilo
  propio. El SDK del port nunca las soltaba al terminar, y se agotaban dos reservas pequeñas de la Switch:
  - Los hilos. Una aplicación puede tener 96, y uno que ya terminó cuenta hasta que el programa lo devuelve. La 1.2.0 los
    agotaba con 97 paquetes, y el juego no podía iniciar los hilos que reproducen una canción.
  - La memoria del kernel para describir la memoria. Cada tarea dejaba seis o siete trozos sueltos de 4 KB de la memoria
    del juego, y cada trozo gasta una tabla de páginas de una reserva que comparten todos los programas de la consola. Sin
    ellas nada podía asignar memoria, tampoco el controlador gráfico, y se congelaba la consola entera (2001-0103,
    `0xCE01` en el log).
- **El arreglo.** Un hilo que termina se devuelve al crear el siguiente, una sola vez, y su objeto se va con él: se cierra
  el identificador de la tarea, que el juego nunca recibe, y la última referencia se suelta cuando el hilo ya ha salido
  del todo (el `pthread_exit` de newlib no ejecuta destructores). Los bloques pequeños que pide la biblioteca del juego
  comparten páginas (`patches/sdk-rexglue-f5337cdc.diff`: `threading_posix.cpp`, `xthread.cpp`, `xam_task.cpp`,
  `xam_info.cpp`).
- **Comprobado en la versión para PC**, con las canciones, la caché y la partida de la consola que se congelaba (97
  paquetes, 122 canciones), su límite de 96 hilos, e hilos que terminan como los de la Switch. `tools/checks/hos_blocks`
  repite las llamadas de memoria de la sesión con el propio código de Switch del SDK, sobre un kernel emulado: devolviendo
  solo los hilos, necesitaba 1401 tablas de páginas; ahora necesita 269, 8 más que antes de abrir ningún paquete.
  `tools/checks/thread_join_check.cpp` crea 12.000 hilos desde cuatro a la vez: 19 como máximo al mismo tiempo, ninguno
  perdido.
- **Línea nueva en el log**, cada 15 segundos: `diag: kernel memory`, con los bloques y tablas de páginas en uso.
- **Comprobado en una consola** (la de SantiBros, con esa misma colección): suenan las canciones personalizadas, las
  descargables y las del disco.

Un segundo arreglo, para los botones tras reiniciar: con el Rasgueo automático inteligente, después de REINICIAR en el menú de
pausa la canción sonaba pero pulsar los trastes no hacía nada.

- **La causa.** Para que una pulsación no rasguee dos veces la misma nota, el port recuerda la última que rasgueó. La olvidaba
  al abrirse la pantalla de una canción, y un reinicio no la vuelve a abrir: todas las notas hasta donde había llegado la canción
  seguían como ya rasgueadas (desde la 1.1.0). El log de la consola lo muestra: 14 pulsaciones en cinco segundos, ningún rasgueo.
- **El arreglo.** Cuando el tiempo de la canción retrocede, sus notas vuelven a contar (`tbrb_song_chart.cpp`,
  `tbrb_audio_threads.cpp`).
- **Comprobado en la versión para PC**, con un jugador simulado en los botones, en Difícil y Experto: antes, ninguna nota acertada tras
  reiniciar; ahora, un reinicio tras otro en canciones personalizadas, descargables y del disco con todos los trastes, sin fallos.
  Pausar y seguir, y cambiar la dificultad, funcionan como antes. Sin comprobar todavía en una consola.

## Cambios en la 1.2.0

El port se ha probado con éxito en hardware original de Nintendo Switch (una Switch Lite). Los detalles de cada punto
son de la versión para PC, con el juego, por sus logs y lo que el propio juego dio por bueno, y de los
programas de `tools/checks`. **Todavía no se ha probado ninguna guitarra, batería ni micrófono USB real**:
lo que se cuenta de los instrumentos es con simulados. Si tienes uno, pruébalo y cuéntanos cómo te fue.

- **Guitarras y baterías reales.** La tabla de cómo se conecta cada una está en el README ("Guitarras y
  baterías reales").
  - Por USB el port lee los instrumentos él mismo (usb:hs), entiende los datos de cada familia y le da
    al juego lo que envía una guitarra de Xbox 360 o una batería de Rock Band. El segundo instrumento
    toca para el jugador siguiente. Un mando que no es un instrumento se deja en paz.
    `tbrb_usb_instruments`, `tbrb_usb_first_player`.
  - Por Bluetooth, los instrumentos de Guitar Hero de Wii llegan por MissionControl, que necesita el
    cambio de `tools/missioncontrol`, y con AJUSTES > CONTROLES > Instrumento en el de Wii.
  - No es posible: los inalámbricos de Xbox 360 sin su receptor, los de Rock Band de Wii sin el suyo
    (ninguno usa Bluetooth), ni los micrófonos por Bluetooth (la Switch solo envía sonido).
  - Comprobado: un jugador simulado envió los datos de cada instrumento según la partitura y el juego
    juzgó las notas. Guitarra en Fácil: Xbox 360 con cable e inalámbrica, Guitar Hero de PS3, Rock Band
    de PS3/Wii y Guitar Hero de Wii, ningún fallo en 144 a 435 aciertos cada una. En Experto, con
    acordes y los cinco trastes: de 1 a 3 fallos en unas 680. Batería: de 1 a 3 fallos en unas 370.
    Falta ver: los instrumentos reales, su palanca y su inclinación, y sys-con a su lado.
- **Canciones personalizadas en `CustomSongs`**, leída aparte de `dlc`; las que ya estén en `dlc` siguen
  funcionando. Los paquetes dañados, de otro juego o repetidos se omiten, con el motivo en la pestaña
  Juego del menú de depuración. Comprobado con 40 paquetes en `dlc` y 30 en `CustomSongs`, seis de
  ellos dañados a propósito.
- **Canciones descargables que no empezaban.** La 1.1.0 buscaba la partitura en todos los paquetes, en
  el propio hilo del juego, al empezar la canción. Ahora los paquetes se indexan al iniciar y la
  partitura se lee en otro hilo.
- **Imágenes de una canción anterior en las siguientes.** Dos causas, que se acumulaban canción a canción:
  - El renderizador mira las texturas y formas conocidas solo de vez en cuando, y elegía esos momentos
    por el número de fotograma. Cuando el juego dibuja el escenario uno de cada dos fotogramas, a la
    mitad nunca le tocaba: el escenario nuevo, en la misma memoria, se dibujaba con el viejo.
    `hash_check.cpp` lo muestra: antes la mitad de los casos no se notaban nunca; ahora, todos en 16
    miradas como mucho. El juego, con la comprobación anterior, también mostró una textura atascada así.
  - Las imágenes que el juego dibuja en una textura se guardaban para siempre. Ahora se olvidan cuando el
    juego pone otra cosa en su memoria (17 en una lista de siete canciones).
- **La lista de canciones se abre antes con contenido instalado.** Abrir o listar un paquete esperaba 100
  ms fijos, unas cinco veces por paquete, y el juego los recorre todos dos veces. Los logs de consola de
  la 1.1.0 muestran ese medio segundo por paquete. Con 70 paquetes en la versión de PC: antes unos dos
  minutos, ahora diez segundos.
- **Un cierre o los controles bloqueados** en los menús y al cargar. Cuando el juego soltaba una lista de
  contenido, se tomaba por otra cosa y más tarde se cerraba el objeto que tuviera ese número: una vez,
  el de un candado del juego, y el hilo de los mandos se cayó. El juego crea esas listas una y otra vez
  para sus descargas, así que más canciones eran más riesgo. Ahora se suelta el objeto correcto.
- **Congelaciones en las canciones.** En un log de consola de la 1.1.0, 6 de las 8 congelaciones dentro de
  canciones, una de 2,4 segundos, ocurrieron mientras se guardaban los 35 MB de la caché de shaders en la
  SD. Ahora se guarda solo fuera de las canciones, a trozos pequeños. Falta ver: el próximo log de consola.

## Cambios en la 1.1.0

Cómo se comprobó: en la versión de PC del port, con el juego, su DLC y los límites de hilos de la
Switch, por sus logs y el estado del propio juego. Aquí el PC dibuja una canción a cerca de un
fotograma por segundo (gráficos por software), así que las pruebas de canciones comprueban que las
cosas empiezan y llegan al juego, no canciones enteras. Después se jugó una versión de prueba de la
1.1.0 en una Switch Lite (Atmosphère 1.11.2, firmware 22.5.0); lo que mostraron sus logs está en
cada punto como **En una Switch Lite**. Esa prueba encontró un cierre en AJUSTES > CONTROLES y
sonidos que el Modo Cine no debía reproducir, y pidió arreglar los acordes y las notas sueltas con el
Rasgueo automático, cambiar de instrumento sin reiniciar, que el escenario mantenga su velocidad en
las canciones pesadas y un Modo Cine más sencillo; esos arreglos y los demás cambios hechos después
(los dos primeros puntos de abajo, y las partes marcadas "tras la prueba en consola") se
comprobaron solo en la versión de PC. Lo que todavía necesita la consola se dice en cada punto.

- **Los últimos cambios antes de la versión final** (tras la prueba en consola; comprobados en la
  versión de PC y, el Rasgueo automático, contra las partituras de las canciones; **ninguno se ha
  jugado todavía en consola**):
  - **Acordes, notas largas, y notas que se tocaban solas o no contaban (Rasgueo automático).** Lo
    que dijeron las pruebas en consola: un acorde pulsado bien se marcaba como fallo; las notas
    repetidas, las rápidas e incluso notas sueltas a veces sonaban sin pulsarlas, o no contaban al
    pulsarlas; y una nota larga se cortaba aunque su traste seguía pulsado. Las causas, en cómo
    decidía el Rasgueo automático cuándo rasguear. La versión de prueba rasgueaba en cuanto había un
    traste pulsado y solo esperaba 40 ms a los demás, así que dos pulgares con 50 ms de diferencia
    daban un rasgueo de un traste (fallo) y otro más; y el juego veía cada pulsación y cada soltar
    entre rasgueos, que Rock Band toma como hammer-ons y pull-offs (notas tocadas que nadie pulsó).
    La primera versión final leía la partitura y arreglaba eso, pero rasgueaba en el momento de la
    pulsación: una pulsación un poco adelantada era un rasgueo adelantado, que el juego cuenta como
    fallo, y toda pulsación rasgueaba, así que poner el traste siguiente mientras se mantenía una
    nota larga era un rasgueo sin nota, que el juego cuenta como fallo y que corta la nota larga.
    Su log de la consola apunta a eso: en Nowhere Man (Difícil), 33 acordes rasgueados con todos
    sus trastes en 10 s con 15 fallos justo después de rasguear, y pulsaciones sin nota en casi
    cada tramo de 10 s. **Qué hace ahora la 1.1.0 (Rasgueo automático: Inteligente, por
    defecto):** el port lee la partitura de la canción (las notas de la parte y la dificultad de
    cada jugador, del archivo del juego o del paquete DLC, `tbrb_chart_strum`) y empareja cada
    pulsación con la nota a la que va: una nota cercana (de 130 ms antes a 160 ms después) con uno
    de los trastes pulsados, o si no la siguiente nota que viene, hasta 400 ms antes. El rasgueo
    llega cuando están pulsados los trastes de la nota, y no antes del momento de la nota (menos 25
    ms), así que una pulsación adelantada rasguea en su nota. Un acorde rasguea en cuanto están
    todos sus trastes, con hasta 90 ms entre ellos (`tbrb_chord_limit_ms`). Una pulsación que no va
    a ninguna nota no rasguea, así que una nota larga sigue mientras se pone el traste siguiente.
    Un botón que sigue pulsado de la nota anterior y que no es de la nueva se deja fuera, y el
    juego ve los trastes solo con su rasgueo. **Simple** es la forma de antes, sin la partitura;
    **No** rasguea con la cruceta. Si calibraste el retardo con la versión de prueba, vuelve a
    calibrar.
    - Comprobado con `tools/checks/strum_check.cpp`, que lee la partitura real de una canción y la
      toca como lo haría alguien con botones, juzga cada rasgueo como Rock Band (la nota más cercana
      dentro de sus 100 ms, una nota sola por su traste más alto, un acorde por exactamente sus
      trastes), mantiene una nota larga mientras se ven sus trastes y no llega otro rasgueo, y
      cuenta los cambios de traste que el juego vería sin rasgueo. Day Tripper, Helter Skelter, I
      Want to Hold Your Hand, Revolution, Taxman y Twist and Shout, guitarra en las cuatro
      dificultades y bajo en Experto, la versión de prueba, la primera versión final y la
      Inteligente de hoy, con los mismos jugadores simulados:
      - pulsaciones unos 60 ms adelantadas: notas acertadas 99,8 % / 95,8 % / 100 %, rasgueos
        fallados 873 / 3126 / 6;
      - el traste siguiente puesto antes sobre notas largas: notas acertadas 94,9 % / 96,1 % /
        100 %, notas largas mantenidas hasta el final 93 % / 92 % / 100 %;
      - acordes pulsados de forma desigual: notas acertadas 96,0 % / 99,5 % / 99,5 %, rasgueos
        fallados 7563 / 571 / 372;
      - el reloj de la canción 40 ms desviado hacia un lado u otro: notas acertadas 96,0 % /
        97,2-98,0 % / 99,5-99,9 %;
      - alguien ordenado y botones soltados tarde: 99,1-100 % en las tres.
      Todos los casos pasan (la de hoy nunca peor, nunca un cambio de traste sin rasgueo).
    - Comprobado en PC: la partitura se encuentra y se lee al empezar la canción (del archivo del
      juego en unos milisegundos, y de un paquete DLC, como el de All You Need Is Love: 96.522
      bytes, 626 notas en guitarra Experto); una pulsación se empareja con su nota y rasguea en su
      momento; una pulsación sin nota no rasguea. El log dice ahora cada 10 s cómo fueron los
      rasgueos, a qué distancia de sus notas fueron los aciertos, y para cada fallo después de un
      rasgueo a qué distancia estuvo y con qué trastes. **Sin jugar en consola todavía**: la
      próxima prueba tiene que decir cómo se siente, y su log mostrará cualquier fallo que quede.
  - **El instrumento cambia al momento.** AJUSTES > CONTROLES > Instrumento (Guitarra, Bajo,
    Batería o Voz) ya no necesita reiniciar, como lo hacen los mods de mando del juego de PS3. El
    juego lee el instrumento de un mando solo cuando el mando se conecta, así que el port le enseña
    ese mando desconectado durante 0,4 s y conectado otra vez como el nuevo instrumento, y los
    botones lo siguen en el mismo momento (trastes y Rasgueo automático, los parches y el pedal de
    la batería, o el micrófono). AJUSTES está en el menú principal, así que se cambia entre
    canciones, antes de entrar en una sala de grupo.
    - Comprobado en PC: Batería elegida en AJUSTES, y el juego volvió a leer el mando 0 como
      batería medio segundo después, sin reiniciar y sin cierres; ese jugador entró luego en la sala
      de Juego rápido como batería, la canción empezó con la parte de batería, y cada pulsación de
      parche (ZL, L, R, ZR, B) llegó al juego como su parche. **Sin probar en consola todavía**, ni
      la voz con un micrófono real tras un cambio.
  - **La batería en los menús sobre una canción.** En el menú de pausa y en los resultados y
    opciones después de una canción, los botones de quien tocaba la batería seguían siendo los de
    la batería: cruceta abajo era el pedal, así que el cursor no podía bajar y solo se podía elegir
    la primera opción. Ahora la disposición de batería se usa solo mientras suena la canción: los
    scripts del juego dicen cuándo hay un menú sobre la canción (las pantallas del menú de pausa, el
    final de la canción, la vuelta a la canción), y ahí A elige, B vuelve atrás y la cruceta mueve.
    La guitarra y el bajo igual (B vuelve atrás también ahí). En la lista de canciones, "Siguiente
    categoría" mostraba B para la batería (el pedal en una canción), cuando B vuelve atrás en los
    menús: ahora muestra L, el pedal en los menús, y L lo hace.
    - Comprobado en PC, con batería: en el menú de pausa tres pulsaciones de cruceta abajo mueven el
      cursor de Reanudar a Modo zurdo; después de la canción, las opciones (Nueva canción, Repetir,
      Logros, Cambiar miembros del grupo, Salir) se alcanzan con la cruceta; en la lista de canciones la barra
      de ayuda dice "Siguiente categoría" con L, L pasa a la siguiente categoría y B vuelve atrás;
      una canción del Modo Cine sigue terminando en la lista de canciones. **Sin probar en consola
      todavía.**
  - **El escenario a su velocidad en las canciones pesadas.** En "All You Need Is Love" el escenario
    (su animación y el vídeo de sus pantallas) iba más lento mientras las notas seguían a tiempo y
    los fps se mantenían. El juego mueve el escenario un paso fijo por actualización, y en los
    fotogramas que se pasaban de tiempo el port actualizaba el escenario uno de cada dos, así que en
    una canción pesada se movía a la mitad de su velocidad. Esa vuelta atrás está apagada ahora
    (`tbrb_full_rate_venue_fallback = false`): el escenario se actualiza en cada fotograma y va a
    tiempo con la canción. **Sin medir en consola todavía:** si las canciones más pesadas pierden
    fotogramas así, vuelve a activarla en la pestaña Rendimiento del menú de depuración y cuéntalo
    en un issue.
  - **Modo Cine, más sencillo.** Solo lo que hace falta para mirar: después de la sala del grupo
    (+ sigue, como en Juego rápido) y la lista de canciones, la canción elegida se carga al momento,
    sin la pantalla de parte y dificultad (cada jugador recibe la parte de su mando: batería, voz,
    la primera guitarra a la guitarra y otra al bajo; la pista está oculta de todas formas). El menú
    de pausa no tiene Modo zurdo, Opciones de voz ni Cambiar dificultad; Reanudar, Reiniciar, Nueva
    canción y Salir se quedan. Una lista de canciones ahora suena entera, una tras otra (la versión
    de prueba solo tocaba la primera). Sus ajustes tienen su propio grupo, AJUSTES > MODO CINE:
    Sonidos del juego, Sonido del público, y **Pantalla siempre encendida** (`tbrb_theater_awake`,
    sí por defecto), que evita que la Switch atenúe la pantalla y se duerma mientras suena una
    canción y nadie toca los mandos.
    - Comprobado en PC: desde el menú principal por la sala y la lista de canciones directamente a
      la canción, sin pantalla de parte; al terminar, de vuelta a la lista; el menú de pausa con
      Reanudar, Reiniciar, Logros, Nueva canción y Salir, y Nueva canción de vuelta a la lista; una
      lista de dos canciones tocó las dos, cada una con la pista oculta, todas las partes en
      automático y sin sonidos del juego ni público; la partida guardada sin cambios. Pantalla
      siempre encendida usa el interruptor de "reproducción multimedia" de la propia Switch, que un
      PC no tiene: **sin probar en consola todavía.**
  - **Ajustes nuevos en AJUSTES:** Inteligente y Simple del Rasgueo automático, Pantalla siempre
    encendida, y **B para volver** (SISTEMA, `tbrb_menu_back_b`, traído del menú de depuración). Los
    grupos: Rendimiento (Fotogramas, Resolución 3D, Núcleos de CPU), Imagen, Sonido (Volumen,
    Micrófono), Idioma, Controles, Sistema y Modo Cine, cada uno con siete entradas como mucho.
    - Comprobado en PC: cada entrada de AJUSTES, de cada uno de sus siete grupos y de Asignar
      botones abierta y cerrada otra vez, sin cierres; cada texto del port en los cinco idiomas tal como lo muestra el
      juego (144 textos, ninguno mal), y las pestañas del menú de depuración en cada idioma.
- **AJUSTES reorganizado, y arreglado el cierre en CONTROLES** (tras la prueba en consola). La
  versión de prueba se cerraba con un error en cuanto se abría AJUSTES > CONTROLES. La ventana de
  menú del juego tiene siete botones, y CONTROLES tenía ocho entradas: el propio script del juego que
  rellena los botones pedía un octavo, que no existe, y leía la memoria en la dirección 0 (la misma
  pila en los dos logs del cierre; reproducido en la versión de PC). Ahora ninguna lista pasa de
  siete entradas, el port comprueba todo el menú AJUSTES antes de ponerlo en el juego, y
  `tools/checks/menu_patch_check.cpp` falla con una lista demasiado larga o anidada demasiado hondo.
  AJUSTES tiene ahora: **Rendimiento** (Fotogramas, Resolución 3D, Núcleos de CPU), **Imagen**
  (Brillo, Color, Nitidez, Botones en pantalla), **Sonido** (Volumen, Micrófono), Idioma,
  **Controles** (Instrumento, Botones, Asignar botones, Rasgueo automático, Barra de vibrato, Botones
  de batería, Vibración), **Sistema** (Nombre del jugador, Actualizaciones, Buscar al iniciar,
  Estado en Discord, Imagen de Discord, Contenido descargable, B para volver) y **Modo Cine**
  (Sonidos del juego, Sonido del público, Pantalla siempre encendida). La vibración y su
  intensidad son ahora una sola lista (No, o del 20 % al 100 %). Las opciones del jugador que solo
  estaban en el menú de depuración están ahora aquí (Color, Nitidez, Botones en pantalla, Barra de
  vibrato, Imagen de Discord), y el menú de depuración se queda con los ajustes de pruebas y ajuste
  fino (abajo).
  - Comprobado en PC: cada entrada de AJUSTES y de cada uno de sus grupos abierta y cerrada otra
    vez, CONTROLES incluido, sin cierres; cada opción nueva elegida y guardada en `tbrb.toml`, con el
    aviso de "próximo inicio" donde corresponde. **Sin probar en consola todavía.**
- **Contenido descargable.** Copia cada paquete DLC en `sdmc:/switch/tbrb-nx/dlc/`: el archivo de
  42 caracteres de `Content/0000000000000000/454108B1/00000002/` de la Xbox, o toda la carpeta
  `454108B1` (se buscan carpetas hasta cinco niveles más abajo). Los paquetes se leen donde están
  (STFS), nunca se extraen ni se cambian; el juego los lista como en la Xbox 360 y lee su
  `songs.dta`. Solo se toman paquetes de este juego (título 454108B1, contenido de la tienda); el
  log dice qué se tomó o se dejó y por qué, y la pestaña Game del menú de depuración los lista.
  AJUSTES > SISTEMA > Contenido descargable (`tbrb_dlc`, activado por defecto); otra carpeta con
  `tbrb_dlc_folder`.
  - Comprobado en PC con "All You Need Is Love": encontrado, montado y su lista de canciones leída
    por el juego.
  - **En una Switch Lite:** "All You Need Is Love" se encontró y se reprodujo en el Modo Cine, con la
    canción a su velocidad normal (reloj de la canción 1,00) y el escenario a velocidad completa.
    **Sin comprobar:** una canción DLC tocada por un jugador hasta el final.
- **Botones de Switch en las indicaciones.** El juego dibuja sus botones (la barra de ayuda,
  "pulsa A", la sala de la banda, el menú de pausa) con una fuente de iconos; ahora el port dibuja
  en ella botones de Switch cuando el juego la carga: A, B, X e Y con los colores que tienen en la
  barra de ayuda (verde, rojo, azul, amarillo), +, -, L, R, ZL, ZR y los sticks en crema, y las
  marcas de los trastes de la guitarra y los parches de la batería como el botón de Switch que toca
  cada uno en tu esquema. Están dibujados con el estilo brillante del propio juego (un borde, un
  brillo y una sombra), arte propio del port (`tools/art/make_button_glyphs.py`). Siguen el esquema
  elegido al arrancar el juego; `tbrb_switch_prompts = false` deja los de Xbox.
  - Comprobado: la nueva fuente de iconos se vuelve a leer del archivo modificado y muestra los
    botones de Switch en cada celda, en cada tamaño que usa el juego. **Todavía no visto en el juego**
    (en una pantalla de consola).
- **Batería con botones.** AJUSTES > CONTROLES > Instrumento: Batería, y luego Botones de batería:
  - **Gatillos** (por defecto): ZL rojo, L (o Y) amarillo, R (o X) azul, ZR (o A) verde, B o
    cruceta abajo el pedal, como tocan la batería los mods de mando del juego de PS3.
  - **Letras**: las letras de Switch como las de Xbox (A verde, B rojo, X azul, Y amarillo) y
    cualquier botón de hombro el pedal.
  Se guarda como `tbrb_drum_controls`. En los menús los botones son los de siempre.
  - Comprobado en PC: una canción de Juego Rápido con batería; cada botón llegó al juego como su
    parche, y el juego los juzgó (aciertos y fallos, por los eventos de HD Rumble). **Sin probar en
    consola:** cómo se siente al tocar.
- **Micrófono para la voz.** La entrada de audio de la Switch es ahora el micrófono USB del juego.
  AJUSTES > CONTROLES > Instrumento: **Voz** (un mando para los menús), y AJUSTES > SONIDO >
  **Micrófono**: Auriculares/USB (por defecto) o No. Se guarda como `tbrb_mic`.
  - Qué se puede usar: unos auriculares con micrófono en el conector de 3,5 mm (el de la Switch Lite
    lo admite), o cualquier otra entrada que el sistema ofrezca a las aplicaciones; el log lista lo
    que ofrece ("inputs listed by the system"). Un micrófono USB en el dock se usa si el sistema lo
    lista.
  - **Los auriculares Bluetooth (AirPods y similares) no se pueden usar como micrófono.** El
    Bluetooth de la Switch solo les envía sonido: no tiene perfil de micrófono (manos libres), y una
    aplicación no puede añadirlo. Su salida de sonido sigue funcionando como en cualquier juego.
  - Cómo: el juego busca micrófonos USB con un hilo por puerto USB, a través del controlador de
    micrófono de la Xbox 360, que ningún emulador ni port tiene. El port toma el hilo del primer
    puerto y le da al juego la entrada de la Switch tal como se la daba ese controlador (muestras de
    16 bits a 48000 Hz) con las propias llamadas del juego, así que el manejo del micrófono, la
    detección del tono y las opciones son las del juego. El juego ve un micrófono mientras la entrada
    da sonido, y lo pierde tras 3 segundos de silencio total (sin nada conectado llegan ceros).
    OPCIONES > Voz > Ganancia del micrófono funciona: por defecto es la entrada tal cual, y lo más
    alto del control hasta 4 veces más fuerte.
  - Comprobado en PC con un tono de prueba como entrada: el juego lo toma como micrófono conectado
    (un jugador entra como vocalista sin "conecta un micrófono" y se ofrecen las partes de voz y
    armonía), lo inicia en la canción, y su búfer de análisis tiene el tono a su nivel completo.
    **Sin probar en consola:** que el sonido de unos auriculares reales llegue al juego, y lo bien
    que el juego sigue tu canto.
  - **En una Switch Lite:** el sistema listó su entrada (`BuiltInHeadset`) y el port la abrió y
    capturó de ella, pero en esa sesión no llegó sonido, como cuando no hay nada conectado al
    conector, así que el juego no tuvo micrófono. Para comprobar el tuyo (tras la prueba en consola
    el log dice más): conecta unos auriculares con micrófono antes de iniciar el juego, elige Voz y
    busca en `logs/` `mic: the input gives sound (peak N%): a microphone is there`, y luego cada 10
    segundos `mic: last 10 s: N samples/s from the input, A of B buffers with sound, peak P%; the
    game has the microphone`. Unas 48000 muestras/s y búferes con sonido mientras cantas quieren
    decir que funciona; 0 búferes con sonido, que el micrófono de los auriculares no llega a la
    Switch.
- **Modo Cine** (Theater Mode; MODO CINE en el menú principal, justo debajo de JUEGO RÁPIDO, con los
  demás modos). La banda, el escenario, sus efectos y la canción se ven
  como en Juego Rápido, sin que nadie toque: cada parte se toca sola (el autoplay del juego, que usan
  sus tutoriales), y la pista de notas, la puntuación y el medidor del público están ocultos. **Sus
  sonidos** (tras la prueba en consola, donde la versión de prueba aún reproducía sonidos del
  juego): por defecto solo suena el audio de la propia canción. Los **sonidos del juego** están
  apagados: sin frases de Overdrive (Beatlemania), así que sin avisos de "lista", de activación o de
  fin, sin sonidos de estrellas, rachas o pista, sin sonidos de fallo ni de final de canción. El
  **público** está apagado: el ruido del público del escenario (su intro, los bucles que siguen a la
  banda y la intro y el cierre del escenario), sus reacciones y su ovación final. AJUSTES > MODO
  CINE vuelve a activar cada uno por separado, como suena en Juego Rápido: **Sonidos del juego**
  (`tbrb_theater_sfx`) y **Sonido del público** (`tbrb_theater_crowd`), los dos en No por
  defecto. Se aplican al elegir MODO CINE en el menú principal (elígelo otra vez después de
  cambiarlos). Cómo: el Modo Cine es un modo de juego propio (abajo) en cuatro formas, una por cada
  par de ajustes, con los interruptores de modo del propio juego (los que usan la práctica y el cara
  a cara); los pocos sonidos que reproducen los propios scripts del juego (el aviso de "lista" del
  medidor de Overdrive, los de fallo, activación y salvada, la ovación del público) se saltan
  mientras su ajuste está apagado, y el público del escenario se apaga como lo hace el propio truco
  de depuración del juego. El audio de la canción y la imagen del escenario no se tocan. Los
  jugadores entran como en Juego Rápido (cualquier instrumento: la voz no necesita micrófono aquí);
  desde la versión final no hay pantalla de parte y dificultad (arriba). Se sale con + y el menú de
  pausa, como en cualquier canción; al terminar vuelve a la lista de
  canciones, sin pantalla de resultados, y la canción no queda registrada como tocada (sin
  puntuaciones, estrellas ni desbloqueos). Es un modo de juego propio, una copia del Juego Rápido
  local que no se puede perder y no envía nada a las clasificaciones. Al volver al menú principal,
  MODO CINE es la opción seleccionada. El menú principal tiene sitio para siete opciones: con los
  menús online de nuevo activados (`tbrb_offline_menus = false`, que devuelve la Music Store) no
  queda ninguno, y el Modo Cine está entonces en la ventana de JUEGO RÁPIDO.
  - Comprobado en PC: MODO CINE elegido desde el propio menú principal, todos los jugadores en
    autoplay (su parte de notas acertadas sube sin tocar nada), la pista oculta y todavía oculta a
    los 20 segundos, el final de la canción de vuelta a la lista, la vuelta por la pantalla de la
    banda al menú principal con MODO CINE seleccionado (A ahí lo vuelve a empezar), el Juego Rápido
    empezando sus canciones como antes, y el archivo de guardado sin cambios. **Todavía no visto en
    una pantalla:** cómo se ve con la interfaz oculta. No se comprobó salir por el menú de pausa: la
    versión para PC mueve las canciones a un fotograma por segundo, demasiado lento para los botones
    del menú de pausa.
  - Comprobado en PC, con el sonido grabado a su velocidad real: con los dos ajustes en No, todos
    los interruptores de modo de esos sonidos están apagados, el público está apagado desde el
    primer momento de la canción hasta su final, y el principio de la canción (antes de la música)
    medía unos -60 dBFS frente a -40 con el público (en canciones distintas: el PC elige la canción);
    con Público en Sí el público suena y reacciona, con Efectos en Sí los interruptores de los
    sonidos del juego están encendidos, cada uno sin el otro; en todos los casos la pista sigue
    oculta, todas las partes en autoplay, y suena el audio de la canción. Una canción de Juego
    Rápido después de estos cambios sigue teniendo su público y sus sonidos. **Todavía sin oír en
    consola.**
  - **En una Switch Lite** (la versión de prueba): el Modo Cine reprodujo "All You Need Is Love"
    (DLC) con la canción a su velocidad normal y el escenario a velocidad completa.
- **Estado en Discord.** Con [Switch Discord Activity](https://github.com/saekaze/switch-discord-activity)
  un homebrew aparece como "Homebrew". Ahora el port escribe qué es en
  `sdmc:/config/switchrpc_presence` (su nombre, "In the menus", "Playing a song" o "Watching a song
  in Theater Mode", el icono del port y su número de proceso para no confundirse con otro homebrew),
  y lo borra al cerrarse. **Ese módulo necesita un cambio para leerlo**, que está en
  `tools/discord/switch-discord-activity-homebrew-presence.patch`; funciona con hbmenu y con un
  forwarder. AJUSTES > SISTEMA > Estado en Discord (`tbrb_discord`) e Imagen de Discord
  (`tbrb_discord_icon`: Sol, Flor o ninguna).
  - Comprobado: el archivo en PC, en los menús y en el Modo Cine; el módulo con el cambio compila.
    **Sin probar en consola:** que el módulo lo lea y Discord lo muestre.
- **Menú de depuración rediseñado** (L + R + cruceta derecha, o Menos + Más + cruceta derecha). Su
  aspecto y manejo siguen los menús de juego de los ports de GTA IV y Prototype para Switch (el mismo
  SDK), adaptados a este juego: con la fuente de la propia consola y los colores del juego, L y R
  recorren las pestañas, la cruceta las filas, izquierda y derecha cambian un valor entre sus
  flechas, A elige (un ajuste de texto abre el teclado), Y guarda en tbrb.toml, B o + lo cierran, y la
  explicación de la fila elegida queda abajo. Mientras está abierto, los mandos son del menú y no del
  juego, y vuelven al juego cuando se sueltan todos los botones. Es para pruebas y ajuste fino; las
  opciones del jugador están en el menú AJUSTES del juego (tras la prueba en consola, las que tenía
  se movieron allí, y una línea arriba de sus pestañas lo dice). Sus pestañas, cada una por grupos:
  Rendimiento (una tarjeta en vivo con los fps, los tiempos de fotograma y su gráfica, el tiempo de
  GPU, la parte del escenario a velocidad completa, la velocidad de la canción, los relojes, la
  memoria y la CPU del hilo principal; luego la velocidad completa del escenario, el reparto de la
  CPU y el ajuste de los cuatro núcleos), Hilos (la CPU, la prioridad y los núcleos de cada hilo, en
  vivo), Gráficos (la calidad del renderizador y pruebas), Audio (el estado del micrófono y cómo se
  alimenta el audio de las canciones), Controles (la ventana de acordes, los botones de rasgueo del
  esquema propio, los instrumentos de varios jugadores, los botones de los menús), Juego (DLC
  encontrado, el estado de Discord, los menús, y el color y el fondo del propio menú), Diagnóstico
  (con contadores en vivo), Avanzado (todos los demás ajustes del port) y Todos los ajustes (guardar,
  y la lista completa del SDK de antes; + vuelve al menú). Un ajuste de "próximo inicio" lleva `*` y
  muestra cuándo un cambio espera al próximo inicio. **Su idioma** (tras la prueba en consola): el
  elegido en AJUSTES > Idioma, y cambia en cuanto se elige otro, sin reiniciar.
  - Comprobado en PC: se abre en el menú principal, recorre todas las pestañas, cambia un valor con
    las flechas, guarda, abre la lista completa del SDK y vuelve con +, y se cierra; la pestaña Hilos
    muestra los hilos del PC; las pestañas caben en alemán; tras elegir español en AJUSTES, la
    siguiente vez que se abrió estaba en español en una sesión iniciada en inglés; el nombre de cada
    ajuste tiene su traducción. **Sin ver en consola**, donde usa la
    fuente compartida de la consola (el PC usa otra) y lee la CPU de cada hilo del sistema.
- **El hilo principal del juego primero (reparto de la CPU).** Los perfiles de consola de versiones
  anteriores muestran el hilo principal del juego usando el 88-96 % de un núcleo a los relojes del
  sistema, mientras todos los demás hilos quedan muy por debajo: es el que limita los fps y la
  velocidad completa del escenario. Compartía prioridad con cuatro hilos ocupados del juego, que el
  sistema rota cada 10 ms, así que un fotograma podía perder un trozo de su núcleo por un hilo que
  podía esperar. Ahora (`tbrb_cpu_layout = main_first`, por defecto) el hilo principal va antes que
  los demás hilos del juego; el audio y el renderizador siguen yendo antes que él. `main_core`
  además lo deja en el núcleo 0 y los hilos del renderizador en los núcleos 1 y 2 (desde el próximo
  inicio); `game` es el reparto de antes de la 1.1.0. Los tres se cambian en vivo en el menú de
  depuración (Rendimiento > Reparto de la CPU) y se comparan en su pestaña Hilos.
  - Comprobado en PC: el hilo principal se encuentra cuando presenta su primer fotograma y el ajuste
    cambia en vivo. **Sin medir en consola:** si sube los fps o la parte del escenario a velocidad
    completa, o deja al juego mantenerlos con relojes más bajos, es lo que tiene que mostrar una
    prueba en la Switch. Si las canciones dan tirones o el audio cruje con él, ponlo en Juego.
- **Tres o cuatro núcleos de CPU** (`tbrb_cpu_cores`, AJUSTES > RENDIMIENTO > Núcleos de CPU). Un
  homebrew iniciado desde el Homebrew Menu
  (manteniendo R sobre un juego) recibe tres de los cuatro núcleos de la Switch; el cuarto (el
  núcleo 3) es del sistema. Iniciado con cuatro, el port ahora lo usa como los ports de GTA IV y
  Prototype para Switch (su "núcleo del sistema", que viene de NetherSX2_nx): los hilos del juego
  se quedan en los núcleos 0-2 como siempre, y el trabajo de fondo del port pasa al núcleo 3: los
  hilos de música y audio de la canción, el Audio Worker del SDK, la compilación de shaders y de
  pipelines, y los hilos del micrófono, Discord, vibración, actualizaciones y latido. Antes
  compartían los núcleos 0-2 con el hilo principal del juego, el que limita los fps. Cada uno
  prefiere el núcleo 3 pero puede seguir corriendo en los otros, así que ninguno puede quedar
  atascado detrás del sistema allí. El XMA Decoder del SDK se queda con el juego salvo con
  `tbrb_core3_xma = true`: al port de GTA IV se le cortaba el audio con él en el núcleo 3.
  - **4** (por defecto) usa el núcleo 3 siempre que el juego se inició con cuatro núcleos; **3**
    deja todos los hilos en los núcleos 0-2 incluso entonces, con el núcleo 3 para el sistema, como
    antes de la 1.1.0. Se aplica al próximo inicio. Con tres núcleos (el Homebrew Menu) los dos son
    lo mismo.
  - **Cómo iniciarlo con cuatro núcleos:** con [Sphaira](https://github.com/ITotalJustice/sphaira),
    instala un forwarder de `tbrb.nro` con **CPU Cores: 4** e inicia el juego desde él; o, en un
    Sphaira iniciado a su vez desde su forwarder, pon la opción de arranque **CPU Cores** del .nro
    en 4. El port no escribe ningún archivo de arranque propio: los núcleos los da Sphaira.
  - Lo que hizo el port con ellos está en el log (líneas `cpu cores:`) y en el menú de depuración:
    la pestaña Rendimiento dice con cuántos núcleos se inició, la tarjeta en vivo cuántos usa, y la
    pestaña Hilos los núcleos de cada hilo.
  - Comprobado en PC: las dos opciones, guardadas desde el menú AJUSTES del juego y mostradas en el
    menú de depuración, y la regla por la que pasa cada cambio de núcleos
    (`tools/checks/cores_check.cpp`: los hilos del juego nunca reciben el núcleo 3 en una máscara de
    varios núcleos, y con 3 nunca el núcleo 3). **No probado en consola:** un PC no tiene núcleo 3
    que dar, así que si cuatro núcleos suben los fps o dejan las canciones a relojes más bajos, y si
    el audio aguanta allí, lo tiene que decir una prueba en la Switch. Si el sonido chisporrotea con
    cuatro núcleos, primero pon **Audio en el núcleo 3** (`tbrb_core3_audio`) del menú de depuración
    en No: los hilos de audio se quedan con el juego y solo la compilación de shaders y los hilos
    pequeños usan el núcleo 3. Si no basta, pon Núcleos de CPU en 3.
  - **En una Switch Lite:** iniciado con cuatro núcleos, el log muestra los cuatro núcleos
    concedidos y los hilos colocados como se describe. Si eso sube los fps aún no se comparó.
- **Los menús del port en todos los idiomas del juego.** El Modo Cine y el menú AJUSTES (como antes)
  y ahora también el menú de depuración siguen el idioma del juego (inglés, francés, alemán, español,
  italiano): las pestañas del menú de depuración, el nombre y la explicación de cada ajuste, las
  opciones de sus listas, las líneas del micrófono, de Discord y de la CPU, y la ventana de
  precompilación de shaders. Solo Todos los ajustes, la lista completa del propio SDK, sigue en
  inglés, y los valores que se escriben en un ajuste de texto (como `tbrb_instruments`) siguen
  siendo las palabras en inglés. Como el texto del propio juego, el menú AJUSTES toma un idioma nuevo
  al volver a iniciar el juego; el menú de depuración lo toma en el acto.
  - Comprobado en PC en cada uno de los cinco idiomas: cada uno de los 138 textos de menú del port,
    tal como el propio juego los muestra (su `localize`), es la traducción de ese idioma, y el menú
    de depuración se abre con sus pestañas y ajustes en ese idioma. **Sin ver en consola**, donde
    corren los mismos archivos y el mismo código.
- **Arreglos a partir de los logs de un jugador.**
  - **Botones no leídos en una canción.** El port sabía que había una canción por la velocidad de
    actualización del escenario, que es 0 los primeros segundos de una canción y en algunas
    canciones. Entonces B volvía atrás como en los menús y los trastes no se preparaban: los logs
    muestran 198 pulsaciones de B tomadas como "atrás" en una sesión. Ahora se guía por la propia
    pantalla de canción del juego, desde que se abre hasta que se cierra. Comprobado en PC: en una
    canción B es el traste naranja y los trastes son trastes desde el principio.
  - **Ajustes de botones perdidos o mal puestos tras reiniciar.** "Save to config" de la lista de
    ajustes reescribía `tbrb.toml` solo con los valores distintos de los de por defecto (el resto del
    archivo y todas sus notas desaparecían), escribía los nombres sin escapar (una comilla y el
    archivo no se podía leer, así que todo volvía a los valores por defecto) y podía quedar a medias.
    Ahora un guardado cambia solo sus propias líneas y conserva todas las demás y sus notas, escapa
    el texto y escribe primero un archivo temporal; un guardado a medias se recupera en el siguiente
    arranque, y una línea que no se puede leer se salta (y queda en el log) en vez de perder todo el
    archivo. El menú AJUSTES guarda igual. Comprobado en PC: un guardado no cambia nada cuando nada
    cambió, un esquema propio sigue igual tras reiniciar, una línea rota se salta conservando el
    resto, y un `tbrb.toml` perdido vuelve desde su archivo temporal.
  - **La velocidad completa del escenario.** Se rendía para toda la sesión cuando los primeros
    segundos de una escena (la carga) no cabían. Esos 25 segundos ya no cuentan, y lo vuelve a
    intentar más tarde (a los 45 segundos, y luego hasta cada 3 minutos). Comprobado con las
    simulaciones de `tools/checks/`.
- **Rendimiento:** se conserva todo lo de la 1.0.0; el renderizador no cambia. Nuevo para la CPU:
  el hilo principal primero y el uso de un cuarto núcleo (arriba).

## Cambios en la 1.0.0

- **HD Rumble.** Un toque suave y corto al acertar una nota (un acorde da un solo toque, no uno por
  traste) y una vibración doble más sorda al fallar: el propio "fallo" del juego por un traste que no
  está en la nota, o un rasgueo sin nota que tocar, que el juego no cuenta como fallo (ese es un poco
  más suave). En AJUSTES > CONTROLES: **Vibración** (activada o desactivada) e **Intensidad** (20 %,
  40 %, 60 %, 80 % o 100 %; 40 % por defecto, y al elegir una da una vibración corta con esa
  intensidad). Se guardan como `tbrb_rumble` y `tbrb_rumble_strength` en `tbrb.toml`. El mando de
  cada jugador vibra para ese jugador. Funciona en los Joy-Con (puestos en modo portátil o separados)
  y en el Pro Controller; **los controles propios de una Switch Lite no tienen motores de
  vibración**, así que en una Lite hace falta un mando emparejado. Los aciertos y fallos salen de los
  propios scripts de notas del juego, cambiados en memoria al cargarse, como el menú de Ajustes.
  - Comprobado en la versión de PC: cada acierto y fallo llega a la vibración con el jugador
    correcto, se detecta el rasgueo sin nota, los dos ajustes se ven en cada idioma y se guardan, y
    suena la vibración de la intensidad. **Sin probar en una consola todavía:** cómo se sienten los dos
    patrones en unos Joy-Con y un Pro Controller reales (son una primera aproximación, fácil de
    ajustar), y los identificadores de vibración de los mandos.
- **Iconos:** los iconos propios del port, Sunburst (por defecto) y Flower, de 256x256 para el menú
  HOME, hbmenu y Sphaira. La página del instalador también puede usar el icono o el arte del panel de tu
  juego, leídos del archivo `nxeart` de tu copia, o una imagen tuya.
- **La página del instalador** crea la carpeta de la tarjeta SD a partir de tu propio juego en tu
  navegador.
- **Actualizaciones desde el propio juego.** Unos 20 segundos después de arrancar, el juego pregunta a
  GitHub por la versión más reciente (AJUSTES > SISTEMA > Buscar al iniciar lo apaga); cuando hay una más
  nueva, el menú principal pregunta si instalarla, y AJUSTES > SISTEMA > Actualizaciones muestra y hace lo
  mismo. Sí descarga el .nro bloqueado de esa versión, lo desbloquea con el default.xex de tu juego en la
  consola, conserva tu icono y lo pone en lugar de `tbrb.nro` (el anterior queda como `tbrb.nro.old`);
  después ofrece cerrar el juego, y el siguiente arranque desde el Homebrew Menu es la versión nueva.
  Nombre del jugador está ahora también en SISTEMA.
  - Comprobado en la versión de PC contra una copia local de las respuestas de GitHub, con los límites
    de hilos de la Switch (abajo): la búsqueda al arrancar, la pregunta del menú principal, el progreso
    de la descarga, la instalación (el nuevo .nro byte a byte, con el icono conservado y el anterior
    guardado como `tbrb.nro.old`), el cierre del juego tras Sí, una búsqueda desde SISTEMA >
    Actualizaciones con Buscar al iniciar apagado, y una búsqueda fallida sin red que no molesta.
    **Sin probar en una consola todavía:** la red y el TLS propios de la Switch hacia GitHub.
  - Por qué se cierra en vez de volver a abrirse solo: este runtime termina todo el proceso al cerrar
    el juego (volver a hbloader en el mismo proceso es lo que hacía fallar a hbmenu en las primeras
    pruebas del SDK), así que no queda nada que abra el nuevo .nro. Ábrelo otra vez desde el Homebrew
    Menu.
- **La primera versión de prueba de la 1.0.0 se quedaba en pantalla negra al arrancar.** El
  actualizador lanzaba su búsqueda al arrancar en un hilo separado (detach), y el HD Rumble hacía lo
  mismo con la primera vibración. libnx no tiene `pthread_detach` (responde "Function not
  implemented"), así que `std::thread::detach` lanzaba una excepción y el juego se detenía justo
  después de prepararse, antes de dibujar nada: tu registro termina ahí, unas líneas después de
  `tbrb-nx 1.0.0`. El port de Spider-Man 2 se encontró lo mismo en su 0.0.3.
  - Ahora los dos usan un único hilo de trabajo durante toda la partida, creado con `pthread_create`
    (que responde con un código en vez de lanzar una excepción) y esperado al cerrar el juego; nada
    separa un hilo.
  - La versión de PC puede responder a `pthread_detach` como libnx (`TBRB_TEST_SWITCH_LIMITS=1`). Así,
    la primera versión también se detiene al arrancar en el PC ("terminate called after throwing an
    instance of 'std::system_error': Function not implemented"), y la corregida arranca, llega al menú
    principal, toca una canción con 173 vibraciones de notas y 97 rasgueos sin nota, y hace la
    actualización entera. `tools/check_switch_threads.sh` lee el ejecutable de la Switch: encuentra los
    tres detach de la primera versión y ninguno en esta, y el script de publicación lo ejecuta.
- **Menos trabajo de CPU en todos los hilos del juego.** El código PowerPC del juego ahora se traduce
  con sus registros de condición, de cuenta y de acarreo (CR, CTR, XER) en variables locales, que el
  compilador guarda en registros de ARM, en lugar de en el contexto compartido en memoria
  (`ctr_as_local`, `xer_as_local` y `cr_as_local` en `config/tbrb_manifest.toml`; el port de PC de
  este juego y el port de GH3 para Switch lo traducen igual). El código del ejecutable es un 6% más
  pequeño (de 62,9 MB a 58,8 MB), y seis funciones muy usadas del hilo principal que se compararon
  ejecutan entre un 1% y un 22% menos instrucciones.
  - Comprobado en la versión de PC: una canción entera a su velocidad real (reloj de la canción entre
    1,005 y 1,009), los mismos avisos que la versión anterior, y las pruebas de actualización, HD
    Rumble y arranque en español con los límites de hilos de la Switch. **Todavía sin medir en una
    consola:** cuánto más rápido van ahí las canciones.
- **Relojes recomendados: CPU 1581 MHz, GPU 614,4 MHz.** Tus registros de la 0.0.27 (unos 14 minutos
  de canciones) muestran 30 fotogramas por segundo con todos los relojes que usaste. A 1581 MHz el
  escenario fue a ritmo completo en el 91% de sus fotogramas; a 1428 MHz volvió al ritmo del juego,
  15 actualizaciones por segundo, en cerca del 30% de ellos, cambiando cada pocos segundos, y eso se
  ve como un movimiento desigual. La GPU tardó los mismos 14 ms por fotograma con los dos, así que el
  límite es la CPU. El reloj de la canción solo bajó con el juego en pausa, y nada se cerró. 1428 MHz
  queda como opción más fresca; mira docs/PERFORMANCE.md.

## Cambios en la 0.0.27

- **Nuevo nombre: Pepperland.** En el Homebrew Menu la aplicación se llama ahora "Pepperland (The
  Beatles: Rock Band)". Su carpeta en la microSD sigue siendo `sdmc:/switch/tbrb-nx/`, con los mismos
  `tbrb.nro`, `tbrb.toml`, `game/`, shaders guardados y partidas guardadas.
- **Menos trabajo para la CPU, para usar relojes más bajos y que caliente menos.** Dos bucles
  mantenían ocupados núcleos de la CPU mientras esperaban:
  - La espera del juego a la GPU revisaba un contador una y otra vez (en la consola: 32 revisiones y
    luego pausas y esperas cortas). Ahora duerme hasta que la GPU avisa de que avanzó, como mucho
    2 ms cada vez. Ajuste: `tbrb_gpu_wait_sleeps` en `tbrb.toml` (activado). Si las canciones van peor
    que en la 0.0.26, ponlo en `false` y dilo en tu reporte.
  - El hilo de red. No hay red, y en la Xbox 360 ese hilo espera a sus sockets 10 ms cada vez. Dos
    errores en la espera de red del SDK hacían que volviera al instante: los 10 ms se leían como un
    momento ya pasado, y un tiempo agotado se informaba como "un socket está listo". Desde que se
    formaba una banda, el hilo daba unas 20.000 vueltas por segundo. Ahora espera como en la
    consola. En tu perfil de la 0.0.26 (CPU a 1785 MHz), un hilo del juego usaba más o menos un cuarto
    de núcleo durante las canciones, lo que coincide.
  - Medido en el PC, la misma canción (Boys) con los mismos fotogramas por segundo y la misma
    velocidad de canción: el port entero pasó del 147% de un núcleo al 63%, y el hilo principal del
    juego del 92% al 16%.
- **Relojes.** El port sigue sin cambiar ninguno. Tus registros de la 0.0.26: con la CPU a 1785 MHz
  y la GPU a 614,4 MHz todas las canciones iban a 30 fotogramas por segundo con el escenario a ritmo
  completo (el 98% de sus fotogramas); con los relojes propios del sistema los fotogramas se
  mantenían, pero los primeros 10 s de la canción iban a 0,6 del tiempo real y el escenario se quedó
  al ritmo del juego más o menos el primer minuto. La 0.0.27 quita trabajo a la CPU, no a la GPU.
  Por eso los relojes para probar primero son **CPU 1428 MHz, GPU 614,4 MHz**, la memoria sin tocar
  (los detalles están en `PERFORMANCE.txt`).
- **El juego puede estar en una imagen de disco o en un paquete Games on Demand**, además de la
  carpeta extraída (ver Instalación más abajo). Las imágenes se leen desde la microSD tal cual, por
  partes; nada se carga entero en memoria.
- **Ajustes en el menú principal del juego.** Una nueva entrada AJUSTES después de OPCIONES abre el
  recuadro propio del juego, con el arte, los sonidos y las animaciones de Opciones, en los cinco
  idiomas del disco:
  - Fotogramas: Auto (30 en modo portátil, 60 en el dock, como hasta ahora), 30 FPS o 60 FPS;
  - Resolución 3D: Dinámica (como hasta ahora), 100 %, 85 %, 75 % o 60 % (al siguiente arranque);
  - Brillo: Alto, Normal o Bajo;
  - Volumen: el volumen propio del juego, aparte del de la Switch: 100 % (el nivel completo del
    juego, como hasta ahora), 85 %, 70 %, 55 %, 40 %, 25 % o 10 %. Cambia al momento. No pasa del
    100 %: las canciones más fuertes ya llegan al tope de la escala ahí, así que más distorsionaría.
    Los pasos siguen una curva que suena pareja (70 % es unos 6 dB menos, 40 % unos 16 dB);
  - Idioma (al siguiente arranque);
  - Nombre del jugador: el del perfil de la Switch, o uno escrito con el teclado de la Switch;
  - Controles, una página propia:
    - Botones: Gatillos (ZL L R ZR B), Xbox (A B Y X L) o Personalizados;
    - Asignar botones: Verde, Rojo, Amarillo, Azul, Naranja y Overdrive, cada uno con su botón.
      Elige una fila y pulsa el botón que quieras para ella (el propio mensaje del juego lo pide);
      + deja el que tenía. Los trastes pueden usar ZL, L, R, ZR, A, B, X, Y y la cruceta izquierda
      y derecha; el Overdrive esos o Menos (Menos siempre es Overdrive también). Un botón que tenía
      otra fila pasa a esa fila a cambio, así que dos filas nunca comparten uno. El primer cambio
      pone los botones en Personalizados, partiendo de los que tenías. Con Personalizados, A sigue
      eligiendo y B sigue volviendo atrás en los menús y en el menú de pausa, sean los trastes que
      sean; durante una canción son esos trastes;
    - Rasgueo automático: Sí o No (antes estaba en la primera página).

  Cada línea muestra su valor actual, y su lista se abre en él. Los cambios se guardan en `tbrb.toml`
  al momento; solo cambian las líneas de ese ajuste, así que el archivo conserva sus comentarios. Un
  cambio que espera al siguiente arranque lo avisa con el mensaje propio del juego. Todo sigue
  también en los ajustes de L + R + derecha.

  Cómo: los menús del juego son sus propios scripts. El port añade la entrada a las copias que lee,
  en memoria, mientras el juego los carga; los archivos del juego en la microSD nunca se escriben. El
  juego comprueba sus scripts con sumas de verificación guardadas en su ejecutable, así que el port
  actualiza esas entradas para los archivos que cambia; todos los demás se siguen comprobando.
  `tbrb_settings_menu = false` en `tbrb.toml` deja el menú fuera.
- **Sin funciones online en los menús.** El juego de Xbox 360 se hizo en torno a Xbox LIVE, y el
  port no tiene red para ello. Sus entradas online ya no están y lo que queda se cierra, en los
  propios menús y el estilo del juego, sin huecos:
  - Menú principal: Juego rápido, Historia, Entrenamiento, Opciones, Ajustes, Extras. La entrada de
    la Tienda de música ya no está.
  - Juego rápido abre el recuadro del juego con Juego rápido de grupo/en solitario, Duelo de titanes
    y Duelo de puntuación, y cada uno va directo a formar la banda (sus submenús solo tenían la
    partida local y las de Xbox LIVE). Historia va directo a elegir la historia.
  - Extras: Logros y Créditos (Marcadores, las opciones de Xbox LIVE Party y las invitaciones ya no
    están).
  - La lista de canciones no muestra marcador, y los resultados no muestran puesto online. Los
    detalles de una categoría muestran su nombre y su número de canciones, sin las líneas de
    "canciones del disco" y "canciones descargadas".
  - Configuración de juego no tiene la fila del marcador por defecto (era la última).
  - Los consejos de carga sobre la Tienda de música, los marcadores y el chat de Xbox LIVE ya
    no están. "Cargando descarga de contenido" pasa a "Cargando...", y el aviso de espera de la
    Tienda de música, al propio "Cargando lista de canciones..." del juego.
  - La introducción de voz (la primera vez que alguien canta) ya no señala los gatillos con "Tira
    para charla (solo para partidas en Xbox LIVE)": ese texto y su flecha ya no están en el dibujo
    del mando, que conserva Atrás, Adelante, Arriba y Abajo.

  Se hace como el menú Ajustes: los scripts se cambian en memoria mientras se cargan, con sus sumas
  de verificación actualizadas, y el dibujo de la introducción de voz se cambia en memoria igual.
  `tbrb_offline_menus = false` en `tbrb.toml` vuelve a los menús del disco (sus entradas online no
  funcionan).
- **Idioma.** En Ajustes, o TBRB > Gameplay > Language: auto (el idioma de la Switch si el juego lo
  tiene; si no, inglés), inglés, francés, alemán, español o italiano, los cinco idiomas del disco. Se aplica al
  siguiente arranque.
- **Tu nombre en el juego.** El juego muestra el apodo del perfil de la Switch en vez de "User": el
  usuario elegido al abrir el juego anfitrión o, si no, el último usuario que abrió un juego. Los
  nombres de Xbox 360 admiten letras, números y espacios, hasta 15 caracteres, así que los acentos se
  simplifican (é pasa a ser e) y los demás caracteres se omiten; si no queda nada, "Player".
  Ajustes > Nombre del jugador (o TBRB > Gameplay > Player name) pone otro nombre. La banda muestra
  un nombre nuevo desde el siguiente arranque. Las partidas siguen en la misma carpeta, así que tu
  progreso se conserva.
- Comprobado en el PC (el código de dibujo de la consola sobre una GPU de PC por software, mucho más
  lenta que la consola, así que no dice nada de los fotogramas por segundo en la consola):
  - cada archivo del juego se leyó byte a byte igual que en la carpeta extraída (16 archivos,
    4424 MB) desde una imagen de disco XGD2, una XISO recortada, una imagen dividida y un paquete
    Games on Demand;
  - el juego arrancó y tocó una canción desde el paquete Games on Demand, la imagen XGD2 y la XISO
    dividida, con más o menos el mismo uso de CPU y la misma velocidad de canción que desde la
    carpeta;
  - los menús en español, francés, alemán e italiano, y un nombre puesto en los ajustes, que se ve en
    la pantalla de la banda;
  - el menú Ajustes: cada opción de cada ajuste, los valores mostrados y guardados en `tbrb.toml`
    (con sus comentarios intactos), el aviso del siguiente arranque, Atrás, y los valores guardados y
    el nuevo idioma tras reiniciar, en los cinco idiomas; lo mismo desde una imagen de disco y un
    paquete Games on Demand; las canciones suenan igual con él, con el mismo uso de CPU que con el
    menú desactivado;
  - los menús sin funciones online: cada entrada del menú principal y Atrás; Juego rápido de
    grupo/en solitario, Duelo de titanes y Duelo de puntuación hasta formar la banda y de vuelta;
    Historia desde elegir la historia hasta la lista de canciones de un capítulo y de vuelta; una
    canción tocada hasta sus resultados; los detalles de una categoría en la lista de canciones;
    Extras; Configuración de juego; la introducción de voz (el PC no tiene micrófono, así que la abrió
    un interruptor de prueba), desde la carpeta y desde una imagen de disco; y `tbrb_offline_menus` /
    `tbrb_settings_menu` desactivados, cada uno y los dos, que dan los menús del disco;
  - una prueba en el PC: los 1185 archivos de escena comprimidos del juego se descomprimen y se
    vuelven a comprimir byte a byte iguales, y el que cambia solo difiere del original en ese dibujo;
  - Volumen: cada opción; el sonido que saca la versión de PC, grabado con un interruptor de prueba,
    pasó de un pico de 0,08 a 0,25 al cambiar 55 % por 100 % en el menú (se esperaba x3,3), sin
    reiniciar; el valor se mantiene tras reiniciar; y la medida que justifica el tope del 100 % (una
    canción fuerte ya llega al tope de la escala al 100 %);
  - Controles: Botones (cada opción), Rasgueo automático y Asignar botones: un botón pulsado para
    cada fila (X, Y, A, B, R para los trastes, L para el Overdrive), + dejando el botón de una
    fila, el intercambio cuando un botón se quitó a otra fila, las filas y `tbrb.toml` tras
    reiniciar; luego una canción tocada con esos botones, cada pulsación llegando al juego como su
    traste con su rasgueo (L como Overdrive), A eligiendo y B volviendo atrás en los menús y en el
    menú de pausa; la misma canción con Gatillos, igual que antes; y estas páginas en los cinco
    idiomas;
  - el código cambiado compila para la Switch.
- **Sin probar en la consola:** todo lo anterior. En concreto Volumen y Asignar botones: la salida
  de sonido propia de la Switch aplica el volumen de la misma forma (el mismo ajuste de la etapa de
  salida del SDK), y los botones llegan de los mandos de la Switch igual que hoy los trastes, pero
  ninguno de los dos se probó en una Switch. En particular, cuánto ahorra en la consola el
  cambio de CPU (allí sus esperas ya descansaban un poco), si CPU 1428 MHz alcanza, leer imágenes
  desde la microSD (velocidad, tiempos de carga), el idioma de la Switch, el nombre del perfil y el
  teclado de la Switch en Ajustes > Nombre del jugador (en el PC lo sustituye una prueba). La
  introducción de voz solo sale cuando el juego ve un micrófono, así que quizá nunca aparezca en la
  Switch. Duelo de titanes y Duelo de puntuación necesitan dos jugadores, así que en el PC solo se
  comprobó cómo se forma la banda. Por
  favor, toca una o dos canciones con CPU 1428 / GPU 614,4 y manda `logs/tbrb_*.log` y
  `logs/rex/rex_perfil.log`; si puedes, también una canción con los relojes propios del sistema, porque
  la CPU que queda libre puede ayudar también ahí. Di también en qué forma estaba el juego.

## Cambios en la 0.0.26

- **Sin overclock, y los relojes recomendados quedan por escrito.** El port sigue sin cambiar nunca
  los relojes. `PERFORMANCE.txt` (en el repositorio: `docs/PERFORMANCE.md`) explica lo que el port
  hace por su cuenta, los relojes que se usaron en las pruebas (CPU 1785 MHz, GPU 768 MHz, la memoria
  sin tocar) y cómo ponerlos con sys-clk o hoc-clk si los quieres.
- **Tirones al empezar las canciones.** En tu registro de la 0.0.24 los primeros segundos de una
  canción tenían fotogramas de 169 ms a 1 s en los que el renderizador no esperaba ni al juego ni a la
  GPU, sin trabajo de shaders, pipelines ni texturas. Lo que el registro sí muestra: líneas de un mismo
  informe, escritas una tras otra por el hilo del renderizador, salieron con varios cientos de ms entre
  ellas. El registro lo escribía en la SD el mismo hilo que registraba, y al empezar una canción la
  tarjeta está ocupada con la propia canción. Cada fotograma lento escribía su propio informe, lo que
  volvía lento también el siguiente.
  - Ahora el registro lo escribe un hilo propio. Los hilos del juego y el renderizador solo dejan la
    línea en una cola y nunca esperan a la tarjeta (`log_async`, activado). Si la cola llegara a
    llenarse, se descartan las líneas más antiguas.
  - La caché de pipelines del driver (30 MB en tu consola) la guarda un hilo propio de baja
    prioridad. Hasta ahora el renderizador la sacaba del driver él mismo y esperaba al guardado
    anterior, 5 s después del último pipeline nuevo, lo que puede caer en los primeros segundos de una
    canción.
  - El informe de GPU por pasada de los fotogramas lentos ahora empieza en 25 ms de GPU (antes 10 ms,
    que pasaban casi todos los fotogramas: 360 líneas largas en ese registro) y escribe como mucho 4
    líneas cada 10 s.
- **Animación de los personajes y del escenario.** En la 0.0.24 el escenario y la banda bajaban a 15
  actualizaciones por segundo al empezar dos de las tres canciones de ese registro, y una vez a mitad
  de canción durante unos 6 s tras unos pocos fotogramas lentos (3 de más de 50 ms, uno de más de 100), con el juego todavía
  a 30 fotogramas por segundo. Coincide con la animación irregular de tus videos.
  - La regla ahora deja fuera los 3 fotogramas más largos del último segundo. Una caída de verdad
    sigue contando: en ella todos los fotogramas llegan tarde.
  - Si el escenario a ritmo completo sigue sin caber 5 veces seguidas (posible con los relojes del
    sistema), se mantiene el ritmo del juego hasta la siguiente canción en vez de cambiar cada 16 s. El
    registro lo anota (`world rate: the full-rate venue did not fit ...`).
  - El reloj de la canción perdió 0,4 s en los primeros 20 s de tu primera canción (0,959 del tiempo
    real), durante esos parones; el resto de cada canción fue a 1,000. Si eso desapareció lo dirá tu
    próximo registro (las líneas `song clock:`).
- Comprobado en el PC (el código de dibujo de la consola en una GPU de PC por software, mucho más
  lenta que la consola, así que no dice nada de fotogramas por segundo ni de tirones): el juego
  arranca, el registro empieza con `log: written by a thread of its own`, y una canción se juega con
  el escenario, la banda y las notas dibujados. Los archivos de caché que escribe el nuevo hilo se
  volvieron a leer en el siguiente arranque (la lista de prewarm: 187 pipelines preparados antes del
  primer fotograma). Comprobaciones en el PC (`tools/checks/log_async_check.cpp`,
  `pacing_check.cpp`): con un registro que tarda 200 ms por línea, el hilo que registra ahora espera
  0,005 ms en vez de 200 ms; la regla del escenario mantiene el ritmo completo con tirones sueltos de
  55-180 ms y con 3 fotogramas largos seguidos, sigue bajando a 20 fotogramas por segundo, y tras 5
  intentos fallidos mantiene el ritmo del juego hasta la siguiente canción.
- **Sin medir en la consola:** todo lo anterior, y el juego con los relojes del sistema. Por favor
  juega una o dos canciones con los relojes normales y envía `logs/tbrb_*.log` y
  `logs/rex/rex_perfil.log`. Una partida con tu overclock también sirve, para comparar.

## Cambios en la 0.0.25

- **Se quitó el overclock automático.** El port ya no cambia los relojes de la CPU ni de la GPU (de la
  0.0.12 a la 0.0.24 los mantenía a 1785 y 768 MHz mientras el juego estaba en pantalla); sus tres
  ajustes desaparecen de TBRB > Performance. Si quieres relojes más altos, ponlos con una herramienta
  de relojes (sys-clk, hoc-clk).
- Lo que se queda: en modo portátil el port pide al sistema su propio modo de GPU a 460,8 MHz, uno que
  Nintendo permite usar a los juegos (no es un overclock), y lo devuelve al salir; no lo toca si una
  herramienta de relojes ya tiene la GPU a 460,8 MHz o más. Se apaga en TBRB > Performance > GPU 460
  MHz mode.
- El registro ahora anota los relojes al arrancar ("clocks: CPU ... MHz, GPU ... MHz at start").
- Sin medir todavía: los fotogramas por segundo en las canciones con los relojes del sistema (CPU 1020
  MHz, GPU 460,8 MHz). En las canciones de la 0.0.21 la GPU trabajaba 11-14 ms por fotograma a 768
  MHz, unos 18-23 ms a 460,8.

## Cambios en la 0.0.24

- **La 0.0.23 seguía quedándose en la ventana de shaders al arrancar.** Lo que se sabe:
  - El congelamiento de la 0.0.22 tenía una causa clara (abajo, en la 0.0.23), y la 0.0.23 la
    arregló. La versión de PC, con el mismo código de dibujo de la consola y los mismos límites,
    arranca bien: la ventana de shaders se cierra y se reproduce la intro.
  - En la consola la 0.0.23 se siguió congelando, así que interviene algo de la consola que el PC no
    reproduce, y todavía no está encontrado. El último registro termina antes del congelamiento:
    hasta ahora el registro solo se escribía en la tarjeta con avisos, y un juego cerrado mientras
    estaba congelado perdía sus últimas líneas.
- **Qué hace la 0.0.24:**
  - La pantalla se dibuja otra vez con el ritmo de la 0.0.21. Dibujar una vez por fotograma del
    juego (el cambio de la 0.0.22 para el pequeño tirón con una ventana superpuesta abierta) pasa a
    ser un ajuste, `switch_ui_paint_per_game_frame`, desactivado. Ojo: en tu consola la 0.0.21 tardó
    94 s en los shaders y la 0.0.22 3,6 s, así que el arranque de la 0.0.21 nunca se probó ahí con
    este ritmo; si la 0.0.24 se sigue congelando, el registro dirá por qué.
  - Un vigilante en su propio hilo: si durante 2 s no llega nada a la pantalla cuando debería,
    escribe un aviso con todo el estado del dibujo (funciona aunque el hilo de la pantalla sea el
    atascado).
  - El registro se escribe en la tarjeta cada 3 s (`log_flush_interval = 3`), así sobrevive a cerrar
    un juego congelado. Ahora empieza con la versión (`tbrb-nx 0.0.24`), y la ventana de shaders
    anota cuándo se dibuja como lista y cuándo se cierra.
- Por favor, envía el `logs/tbrb_*.log` más reciente y `logs/rex/rex_perfil.log`, arranque o no.

## Cambios en la 0.0.23

- **La 0.0.22 se quedaba congelada en la ventana de shaders en cada arranque.** La pantalla se
  quedaba en "Shaders ready" y no se volvía a dibujar, mientras el registro muestra que el juego
  seguía funcionando detrás. La
  causa fue el cambio de la 0.0.22 para el tirón con una ventana superpuesta abierta: la petición
  de dibujo de la ventana se descartaba mientras llegaban fotogramas del juego, pero el presentador
  guarda su propia marca de "dibujo pedido", que solo se borra al dibujar, así que todos los
  fotogramas siguientes se ignoraban y no se dibujaba nada más. Ahora la petición espera, como mucho
  50 ms, al siguiente fotograma del juego y siempre se dibuja. Un modelo del bucle de dibujo
  (`tools/checks/paint_loop_check.cpp`) se congela con la regla de la 0.0.22 y no con esta: la
  ventana de shaders se cierra, también con el juego parado un segundo, y con la ventana de
  depuración abierta la pantalla se dibuja unas 30 veces por segundo (una por fotograma del juego)
  en vez de 62.
- Todo lo demás es la 0.0.22 (abajo), que sigue sin probarse en una Switch más allá de la ventana
  de shaders.

## Cambios en la 0.0.22

Arreglos para lo que mostró la consola con la 0.0.21:

- **Cuelgue al cerrar el juego desde el menú HOME.** El informe de error es de pcv, el servicio de
  relojes del sistema: el error 2011-0102 significa que se quedó sin sesiones (conexiones), y el
  sysmodule de relojes (hoc-clk) cayó 3 s después, muy probablemente porque pcv ya no estaba. Es el mismo error, en el
  mismo punto de pcv, que el cuelgue de la 0.0.13. La 0.0.21 tenía cinco sesiones con pcv abiertas
  todo el rato (tres para leer los relojes en el registro de perfil y dos para el overclock
  automático) y seguía subiendo los relojes hasta el último momento. Ahora el registro de perfil
  abre una sesión por lectura y la cierra, el overclock devuelve los relojes en cuanto el juego
  pierde el foco (menú HOME, reposo, cerrarlo) y los vuelve a mantener cuando el juego vuelve a la
  pantalla, y ya no pelea con un perfil de sys-clk o hoc-clk que los baje una y otra vez (tras 10
  correcciones en 20 s se los deja).
- **El escenario cambiaba de tamaño durante las canciones.** Cuando cambiaba la resolución 3D
  dinámica, la imagen del escenario de antes del cambio se escalaba con la proporción nueva y no
  llenaba la pantalla (registro de la 0.0.21: "1152x648 -> 1213x682" en una pantalla de 1280x720),
  así que se encogía y volvía a crecer. Ahora el escalado usa el tamaño con el que se dibujó la
  imagen.
- **Resolución que sube y baja.** La resolución dinámica bajaba cuando los fotogramas llegaban
  tarde y el renderizador esperaba a la GPU. En la 0.0.21 la GPU solo trabajaba 11-14 ms de cada
  fotograma de 33 ms en las canciones, así que esos retrasos venían de otra cosa y bajar la
  resolución no servía: cambió 15 veces en una canción, entre 0,75 y 1,0. Ahora solo baja cuando
  la GPU está ocupada al menos 3/4 del fotograma. El tiempo de GPU que lee también salía de más:
  el tiempo ocioso tras un envío ya terminado contaba como ocupado (19,4 ms por fotograma en un
  menú que dibujaba 0,8 ms).
- **La banda y el escenario se movían a velocidad irregular.** El escenario a velocidad completa (30
  actualizaciones por segundo en vez de las 15 del juego) volvía al ritmo del juego tras 3
  fotogramas de más de 37 ms de cada 8. En la consola eso pasaba cada pocos segundos aunque el
  juego mantenía 30 fotogramas por segundo (296-301 en cada 10 s), así que la banda alternaba entre
  30 y 15 actualizaciones por segundo. Ahora solo vuelve cuando el último segundo de verdad fue por
  debajo de unos 28,6 fotogramas por segundo.
- **Un pequeño tirón regular con una ventana superpuesta abierta.** Con la ventana de depuración (o
  cualquier ventana superpuesta) abierta, la pantalla se redibujaba con un temporizador de 16 ms,
  algo más rápido que la pantalla de 60 Hz, y ambos se desfasaban: la grabación de la 0.0.21 repite
  un fotograma del juego cada 12-13 fotogramas grabados (49 veces en 30 s). Ahora la pantalla se
  redibuja una vez por fotograma del juego mientras el juego los produce, ventanas incluidas.

Comprobado en la versión de PC (GPU por software): ocho cambios forzados de resolución durante
"Boys", todos los escalados registrados llenan 1280x720 y ninguna captura muestra borde; un programa
de comprobación (`tools/checks/pacing_check.cpp`) pasa los números de la 0.0.21 por las reglas
nuevas (ningún cambio de resolución ni vuelta al ritmo del juego a 30 fotogramas por segundo con los
tiempos de la consola; ambas reaccionan todavía a una bajada real). Sin probar en una Switch: la
salida por el menú HOME, el redibujado con ventanas abiertas y lo fluido que se ve el escenario. Por
favor, envía el registro de una canción (si puedes, una con la ventana de depuración cerrada) y, si
la consola vuelve a colgarse, los informes de error.

## Cambios en la 0.0.21

La GPU de la Switch pasaba la mayor parte de cada fotograma ejecutando shaders traducidos de Xbox
360 que hacían mucho más trabajo que los originales. Tres causas, corregidas para todas las
pantallas y canciones a la vez:

- **Lecturas de texturas.** Cada lectura de textura en un pixel shader decidía además, píxel por
  píxel, si la textura era con signo o gamma, desempaquetaba el tamaño, el sesgo de LOD y el de
  exponente desde los registros de texturas del juego, dividía por el tamaño y calculaba sus propios
  gradientes. Ahora los shaders se compilan para las texturas que de verdad están puestas
  (`gpu_specialize_texture_signs`), el renderizador calcula esos valores una vez por dibujo
  (`gpu_texture_fetch_params`) y el hardware elige el nivel de mip por sí mismo donde todo el
  grupo de píxeles hace la lectura (`gpu_implicit_lod_sampling`).
- **Lecturas de constantes en los vertex shaders.** El driver comprobaba los límites de cada
  lectura de una constante (una comparación, un salto y una lectura de memoria cada una). Ahora esas
  comprobaciones están desactivadas solo para los búferes de constantes (`VK_EXT_pipeline_robustness`);
  la única lectura que puede salirse del rango (direccionamiento relativo) la limita el propio
  shader, y las lecturas de memoria siguen comprobadas.
- **Fondo de la lista de canciones.** Con la resolución 3D dinámica, el fondo por capas ahora baja
  de resolución junto con el resto de la escena en vez de dibujarse siempre a resolución completa.
- **Pantalla azul al abrir el menú de homebrew.** El informe de la consola muestra que ocurrió en el
  menú de homebrew (sphaira) mientras arrancaba, antes de que este juego se ejecutara: el servicio de
  reloj del sistema no tenía conexiones libres (error de libnx 2345-0038), y luego la propia pantalla
  de error de Atmosphère falló por lo mismo; por eso la consola se quedó congelada. Lo único que este
  port hacía fuera de su propio proceso ahora viene desactivado: publicar los FPS para SaltyNX (para
  overlays tipo Status Monitor) subía un límite de conexiones compartido por todas las aplicaciones
  hasta el siguiente reinicio (opción `tbrb_saltynx`, "FPS for console overlays", para volver a
  activarlo).

Medido con el propio compilador de shaders de la Switch (NVK/NAK para la Tegra X1, compilado para
PC) sobre los shaders que usa este juego: los pixel shaders tienen un 61% menos de instrucciones y
un 66% menos de ciclos, los vertex shaders un 47% menos de instrucciones y un 51% menos de ciclos.
La pasada a pantalla completa detrás de la autopista en cada canción (6,8 ms por fotograma en la
0.0.20) pasó de 2421 a 416 instrucciones. En la versión de PC la imagen es igual a la de la 0.0.20
en cuatro momentos de "Boys" y en la lista de canciones.

Los FPS en la propia Switch no están medidos en esta versión. Por favor, envía el registro de la
lista de canciones y de una canción: muestra el tiempo de GPU de cada pasada.

## Cambios en la 0.0.20

Probado en una compilación de PC del port (el mismo código, GPU por software), todavía no en una
Switch:

- **Canciones, notas y escenarios a su velocidad real.** Las notas y los escenarios lentos no eran
  por los fps. El juego transmite cada canción como unas diez pistas a un pequeño búfer circular del
  que lee su mezclador. Dos pistas de cada canción solo se rellenan cuando el mezclador va
  exactamente media vuelta por delante, y en cuanto se retrasaban esperaban una vuelta entera,
  frenaban a todas las demás pistas y el mezclador volvía a tocar audio viejo. El reloj de la
  canción sigue al audio que llega de verdad, así que las notas y el escenario iban más lentos con
  él. Esas dos pistas ahora se rellenan como las demás. En "Boys" (The Cavern) la canción iba al
  0,47-0,52 del tiempo real y duraba unos 8 minutos; ahora va a 1,00-1,01 toda la canción, termina
  en la pantalla de resultados tras su duración normal y nada de la música repite audio viejo (antes
  un 48%). "I Want To Hold Your Hand" (Ed Sullivan) también va a 1,00-1,01.
- **Rellenos del búfer de música.** El driver de audio pide varios bloques de sonido a la vez, y el
  hilo de música del juego se saltaba uno de cada cinco rellenos. Ahora el relleno también se hace
  justo después de mezclar cada bloque: 172-174 rellenos por segundo, los necesarios.
- **Fps bajos.** El juego da a la canción una cantidad fija de audio por fotograma, pensada para 60
  fotogramas por segundo. El port ahora se la da 60 veces por segundo cuando el juego va más lento
  (hasta dos veces por fotograma), así que las canciones mantienen su velocidad hasta unos 11 fps.
  Por debajo siguen yendo más lentas (en la compilación de PC a 2 fps, como prueba). El log muestra
  la velocidad de la canción cada 10 s ("song clock:").
- **El resplandor de The Cavern.** Cuando la resolución 3D dinámica baja la resolución del
  escenario, la imagen se volvía a escalar con FSR1, que pisaba algo que el juego guarda en el alfa
  de la imagen y usa para su resplandor: halos naranjas muy brillantes alrededor de la banda, los
  amplificadores y las luces. A 0,65 la imagen salía entre un 11% y un 28% más brillante que a
  resolución completa (cuatro momentos de "Boys"); ahora coincide (en la Switch la resolución 3D dinámica viene activada, por eso
  se veía allí).

El rendimiento en la propia Switch no está medido en esta versión. Por favor, envía el log de una
canción: muestra los fps, cada cambio de la resolución 3D dinámica y la velocidad de la canción.

## Instalación

1. Copia la carpeta `tbrb-nx` a `sdmc:/switch/` en la microSD. Si tenías una versión anterior,
   reemplaza solo `tbrb.nro`: conserva `tbrb.toml` (tus ajustes; los nuevos empiezan con su valor por
   defecto), `game/`, `dlc/` y `tbrb/` (partidas y shaders).
2. Pon tu propio juego de Xbox 360 en `sdmc:/switch/tbrb-nx/game/`, de cualquiera de estas formas
   (desde la 0.0.27):
   - el disco extraído: `default.xex`, `charnames.zbm` y toda la carpeta `gen` (la cabecera y los
     diez archivos ARK), directamente en `game/` o una carpeta más abajo;
   - una imagen de disco: un archivo `.iso` (una imagen XGD2 completa o una XISO recortada);
   - una imagen dividida en partes, numeradas como divide 7-Zip: `game.iso.001`, `game.iso.002`,
     ... (también `.0`, `.1`, ...);
   - Games on Demand: la carpeta `454108B1` que crea iso2god (`454108B1/00007000/<archivo>` y su
     carpeta `.data` con `Data0000`, `Data0001`, ...).
   Una microSD en FAT32 no admite archivos de más de 4 GB, así que ahí usa el disco extraído, Games
   on Demand o una imagen dividida; con exFAT también sirve una ISO entera. Si hay varias, se usa
   primero el disco extraído, luego una ISO y luego Games on Demand. El port
   comprueba `default.xex` (SHA-256 a47cbafb...898b, título 454108B1, XEX 0.0.0.1) sea cual sea la
   forma, y rechaza cualquier otro.
3. Contenido descargable (desde la 1.1.0), si lo tienes: los paquetes DLC de tu Xbox 360 (los
   archivos de 42 caracteres de `Content/0000000000000000/454108B1/00000002/`, o toda esa carpeta
   `454108B1`) en `sdmc:/switch/tbrb-nx/dlc/`. Las canciones personalizadas (desde la 1.2.0), paquetes
   hechos para el juego de Xbox 360, van en `sdmc:/switch/tbrb-nx/CustomSongs/`; crea esa carpeta si no está.
4. Abre el Homebrew Menu en modo title takeover: mantén R al abrir cualquier juego instalado.
   El modo applet (el Álbum) no tiene memoria suficiente.
5. Abre "Pepperland (The Beatles: Rock Band)".

La primera vez que aparece un escenario, una cámara o un Dreamscape, sus shaders se compilan
mientras se juega: el juego puede dar tirones y partes de la imagen pueden faltar unos segundos.
Quedan guardados en la microSD. Desde el siguiente arranque, todos los guardados se precompilan
antes del primer fotograma del juego: una ventana en el centro de la pantalla negra muestra
"Precompiling shaders before the game starts" con cuántos están listos y una barra de progreso, y
luego "Shaders ready" (unos 10 a 30 segundos para 400). La lista guardada no depende de la versión
del port, así que sirve para todas las versiones siguientes. Para compilarlos en segundo plano
durante los logos: Ajustes > TBRB > Performance > "Precompile shaders before the game starts".

## Controles (guitarra y bajo)

| Switch | Juego |
| --- | --- |
| ZL | traste verde (también A) |
| L | traste rojo (también Y) |
| R | traste amarillo |
| ZR | traste azul |
| B | traste naranja |
| cruceta arriba / abajo | rasgueo (también automático, ver abajo) |
| X o Menos | overdrive |
| Más | start / pausa |
| stick derecho | palanca (whammy) |

Notas: pulsar un botón de traste a tiempo toca la nota (rasgueo automático, como Guitar Hero en PS2
con mando). Rock Band en sí pide mantener los trastes y mover la barra de rasgueo; con el rasgueo
automático apagado (`tbrb_auto_strum = false`) rasguea con la cruceta arriba/abajo mientras
mantienes los trastes. Para un acorde, pulsa sus botones a la vez: el rasgueo espera 40 ms al resto
del acorde (TBRB > Gameplay > Chord window). Un botón de traste de la nota anterior que sigue
pulsado y es más alto que la nota nueva (por ejemplo, el amarillo en R todavía abajo al pulsar el
rojo en L) la convertiría en fallo, así que el rasgueo espera hasta otra ventana a que se suelte. Si
las notas cuentan pero se sienten adelantadas o atrasadas, usa la calibración de audio/vídeo del
propio juego.

En los menús, y en el menú de pausa de una canción (que se abre con +), usa A para aceptar y B o Y
para volver; mientras se toca una canción, B es el traste naranja. Usa la cruceta para moverte: los botones de traste
también rasguean, y eso baja el cursor del menú. B en el menú de pausa vuelve a la canción, igual que
+ y RESUME; después de cualquiera de ellos, B vuelve a ser el traste naranja.

## Controles (batería, desde la 1.1.0)

AJUSTES > CONTROLES > Instrumento: Batería. Botones de batería:

| Switch | Gatillos (por defecto) | Letras |
| --- | --- | --- |
| ZL | parche rojo | pedal |
| L | parche amarillo | pedal |
| R | parche azul | pedal |
| ZR | parche verde | pedal |
| A | parche verde | parche verde |
| B | pedal | parche rojo |
| X | parche azul | parche azul |
| Y | parche amarillo | parche amarillo |
| cruceta abajo | pedal | — |
| Más | pausa | pausa |

## Voz (desde la 1.1.0)

AJUSTES > CONTROLES > Instrumento: Voz, con unos auriculares con micrófono en el conector de 3,5 mm
(u otra entrada que ofrezca el sistema). El mando se mueve por los menús; se canta al micrófono.
AJUSTES > SONIDO > Micrófono lo desactiva. En la Switch los auriculares Bluetooth no se pueden
usar como micrófono. El log dice si entra sonido (líneas `mic:`, cada 10 segundos).

Menús superpuestos, como en los otros ports de Xbox 360: mantén L + R (o Menos + Más) y pulsa la
cruceta: arriba para los fps y el overlay de depuración, abajo para la consola, derecha para el menú
de depuración del port, izquierda para los logros.

Menú de depuración (L + R + cruceta derecha, desde la 1.1.0), para pruebas y ajuste fino, en el
idioma elegido en AJUSTES: pestañas Rendimiento, Hilos, Gráficos, Audio, Controles, Juego,
Diagnóstico, Avanzado y Todos los ajustes. Las opciones del jugador están en el menú AJUSTES del
juego. Los ajustes del port también están en TBRB dentro de Todos los ajustes: Controls (disposición, o tu propio botón para cada traste), Gameplay (rasgueo automático,
stick de la palanca, instrumento, idioma, nombre del jugador), Picture (gamma, saturación, nitidez,
filtrado de texturas) y Performance (modo de GPU a 460 MHz, antialiasing, resolución 3D, resolución
3D dinámica, límite de fps, precompilar shaders antes de empezar, escenario a la tasa completa de
fotogramas). "Save to tbrb.toml" los guarda.

Relojes: el port no los cambia (desde la 0.0.25; de la 0.0.12 a la 0.0.24 tenía un overclock
automático). En modo portátil pide al sistema su propio modo de GPU a 460,8 MHz, uno que Nintendo
permite usar a los juegos (no es un overclock), y lo devuelve al cerrar el juego. Para ir más rápido,
usa una herramienta de relojes como sys-clk o hoc-clk: `PERFORMANCE.txt` tiene los relojes
recomendados y cómo ponerlos.

No uses la 0.0.13: subía el reloj de la memoria, y en una Switch Lite eso hizo fallar el servicio de
relojes del sistema en el logo de MTV (error fatal de Atmosphere en pcv) y congeló la consola. Tampoco
uses la 0.0.15: preparaba los shaders guardados antes de que empezara el juego, y la pantalla se
quedaba negra con la consola sin responder (solo funcionaba HOME) durante más de medio minuto.

El overlay de depuración (L + R + cruceta arriba) resta algo de velocidad mientras está abierto.
Para ver los fps durante una canción, Status Monitor (con SaltyNX) muestra los fps del port sin él.

## Si algo falla

Envía los archivos más nuevos de `sdmc:/switch/tbrb-nx/logs/`. Si en `logs/rex/` hay un archivo
llamado `perfil_pilas.flag`, bórralo salvo que se te pida: activa el muestreo de pilas, que vuelve
el juego más lento.
