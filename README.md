<div align="center">

[![English](https://img.shields.io/badge/lang-English-f57c1f?style=for-the-badge)](README.md)
[![Español](https://img.shields.io/badge/idioma-Espa%C3%B1ol-26163f?style=for-the-badge)](README.es.md)

<img src="docs/images/banner.jpg" alt="Pepperland NX: The Beatles: Rock Band for Nintendo Switch, a homebrew port by SantiBros, beside a real capture of the port on a Switch Lite: the band recording a song in a studio, with the note highway" width="100%">

# Pepperland NX

### The Beatles: Rock Band for Nintendo Switch

**A homebrew port by [SantiBros](https://github.com/SantiBros)**

**Pepperland NX is an unofficial Nintendo Switch port of *The Beatles: Rock Band*, the 2009 music game by Harmonix, made from its Xbox 360 version.**<br>
The game's own code, translated ahead of time for the Switch's processor and drawn by a native Vulkan renderer. Bring
your own copy of the game, unlock the port with it in your browser (on your phone too), and play.

[![Latest release](https://img.shields.io/github/v/release/SantiBros/Pepperland-NX?style=for-the-badge&label=download&color=f57c1f&logo=github&logoColor=white)](../../releases)
[![Downloads](https://img.shields.io/github/downloads/SantiBros/Pepperland-NX/total?style=for-the-badge&label=downloads&color=26163f)](../../releases)
![Nintendo Switch homebrew](https://img.shields.io/badge/Nintendo%20Switch-homebrew-26163f?style=for-the-badge)
![The Beatles: Rock Band, Xbox 360](https://img.shields.io/badge/game-The%20Beatles%3A%20Rock%20Band%20(Xbox%20360)-26163f?style=for-the-badge)
![Atmosphère](https://img.shields.io/badge/CFW-Atmosph%C3%A8re-26163f?style=for-the-badge)
[![License: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-26163f?style=for-the-badge)](LICENSE)
[![Ko-fi](https://img.shields.io/badge/Ko--fi-support%20the%20port-FF5E5B?style=for-the-badge&logo=ko-fi&logoColor=white)](https://ko-fi.com/santibros)

**[⬇ Installer page](https://santibros.github.io/Pepperland-NX/)** · [What it is](#what-it-is) · [See it running](#see-it-running) · [What has been tested](#tested) · [Install](#how-to-install) · [Updating](#updating) · [Controls](#controls) · [Settings](#settings) · [Four CPU cores](#four-cores) · [Recommended clocks](#clocks) · [FAQ](#faq) · [Credits](#credits) · [Changelog](CHANGELOG.md)

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/santibros)

</div>

> [!IMPORTANT]
> **No game files are included, not in this repository and not in the releases.** You need your own copy of
> *The Beatles: Rock Band* for the **Xbox 360**. The releases hold the port **locked**: it only opens with your
> game's `default.xex`, on the [installer page](https://santibros.github.io/Pepperland-NX/) in your browser, or you
> build it from your game on a computer. Please don't ask for game files in issues, and never upload them, or the
> unlocked `.nro`, anywhere: it contains code made from the game.

## What it is

| | |
|---|---|
| **The port** | Made by **[SantiBros](https://github.com/SantiBros)**, building on the projects in [Credits](#credits) |
| **The game** | *The Beatles: Rock Band* (Harmonix, MTV Games, 2009), the Rock Band game made with the band's music |
| **The version it's made from** | The **Xbox 360** release, *The Beatles: Rock Band (World)* in English, French, German, Spanish and Italian |
| **Where it runs** | A **Nintendo Switch** with custom firmware (Atmosphère), as homebrew from the Homebrew Menu |
| **How** | The game's PowerPC code is translated to ARM64 ahead of time with the [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) and built for the Switch; its graphics go through a native Vulkan renderer on Mesa's NVK driver. Nothing is emulated at run time |
| **What you need** | Your own copy of the game: the port is unlocked with it, and reads the songs, venues and art from it |
| **What it is not** | Not an official release, not affiliated with Harmonix, MTV Games, Apple Corps, Microsoft or Nintendo, and not made from the PlayStation 3 or Wii versions, which don't work with it |

## See it running

<table>
  <tr>
    <td width="50%"><img src="docs/images/clips/cavern.webp" alt="A few seconds of a song in a small brick-walled club: the band on a low stage, the crowd in front, notes coming down the highway"></td>
    <td width="50%"><img src="docs/images/clips/studio.webp" alt="A few seconds of a song on guitar: the band plays on a TV studio stage while notes come down the highway and are hit"></td>
  </tr>
  <tr>
    <td align="center"><sub>The Cavern Club (silent; <a href="docs/images/clips/cavern.mp4">MP4</a>)</sub></td>
    <td align="center"><sub>The Ed Sullivan Show (silent; <a href="docs/images/clips/studio.mp4">MP4</a>)</sub></td>
  </tr>
</table>

<table>
  <tr>
    <td colspan="2" align="center"><img src="docs/images/screenshots/ed-sullivan-band.jpg" alt="All four members playing on the Ed Sullivan Show's stage, behind the guitar's note highway" width="100%"></td>
  </tr>
  <tr>
    <td colspan="2" align="center"><sub>The Ed Sullivan Show: the whole band</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/ed-sullivan-drums.jpg" alt="The drummer on his riser among the stage's big white arrows, notes hit with sparks"></td>
    <td width="50%"><img src="docs/images/screenshots/ed-sullivan-vocals.jpg" alt="A guitarist singing at his microphone, the bass drum with the band's name behind him"></td>
  </tr>
  <tr>
    <td align="center"><sub>Behind the drums at the Ed Sullivan Show</sub></td>
    <td align="center"><sub>Close cameras on the singers</sub></td>
  </tr>
  <tr>
    <td colspan="2" align="center"><img src="docs/images/screenshots/cavern-band.jpg" alt="The band on the Cavern Club's low stage, under spotlights, against the brick wall, the crowd in front" width="100%"></td>
  </tr>
  <tr>
    <td colspan="2" align="center"><sub>The Cavern Club in Liverpool</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/cavern-front.jpg" alt="Three guitarists at the front of the Cavern's stage, the drummer behind them"></td>
    <td width="50%"><img src="docs/images/screenshots/cavern-guitars.jpg" alt="A close view of a guitar neck and a violin-shaped bass at the Cavern, notes hit with sparks"></td>
  </tr>
  <tr>
    <td align="center"><sub>Up front at the Cavern</sub></td>
    <td align="center"><sub>Guitar and bass up close</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/cavern-duet.jpg" alt="Two members sharing a microphone at the Cavern"></td>
    <td width="50%"><img src="docs/images/screenshots/cavern-singer.jpg" alt="A guitarist singing at the Cavern, the brick wall lit behind him"></td>
  </tr>
  <tr>
    <td align="center"><sub>Sharing a microphone</sub></td>
    <td align="center"><sub>A song at the brick wall</sub></td>
  </tr>
  <tr>
    <td colspan="2" align="center"><img src="docs/images/screenshots/budokan-drums.jpg" alt="The drummer in front of a huge sign of light bulbs on a purple backdrop, a guitar note highway in front" width="100%"></td>
  </tr>
  <tr>
    <td colspan="2" align="center"><sub>The Budokan stage and its wall of lights</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/abbey-road.jpg" alt="The band recording in a studio: one at a grand piano, one with an acoustic guitar, one at the drums, behind the note highway"></td>
    <td width="50%"><img src="docs/images/screenshots/abbey-road-band.jpg" alt="The drummer and a guitarist in bright patterned shirts in the studio, notes coming down the highway"></td>
  </tr>
  <tr>
    <td align="center"><sub>The recording studio of the later years</sub></td>
    <td align="center"><sub>The colourful later years</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/ed-sullivan-guitar.jpg" alt="A guitarist in a suit, close up, in the Ed Sullivan stage's warm light"></td>
    <td width="50%"><img src="docs/images/screenshots/cavern-close.jpg" alt="Three members close together at the Cavern, a vocal phrase sung in time"></td>
  </tr>
  <tr>
    <td align="center"><sub>Lead guitar at the Ed Sullivan Show</sub></td>
    <td align="center"><sub>Harmonies at the Cavern</sub></td>
  </tr>
</table>

<p align="center"><sub>All captured on a Switch Lite while the port was tested. The Budokan and studio shots come from early test builds, before later fixes to the lighting.</sub></p>

### More from version 1.2.0

<table>
  <tr>
    <td colspan="2" align="center"><img src="docs/images/screenshots/1.2.0/rooftop-band.jpg" alt="The band playing on a wooden rooftop stage in the open air, people watching behind, a guitar note highway in front" width="100%"></td>
  </tr>
  <tr>
    <td colspan="2" align="center"><sub>The rooftop concert</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/shea-stadium.jpg" alt="A singer with an acoustic guitar in a huge blue-lit stadium, red and blue notes hit with sparks"></td>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/budokan-duet.jpg" alt="Two members sharing a microphone in front of a sign of light bulbs, a 4x multiplier on the highway"></td>
  </tr>
  <tr>
    <td align="center"><sub>A stadium full of fans</sub></td>
    <td align="center"><sub>Harmonies at the Budokan</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/cavern-chords.jpg" alt="Two members either side of a microphone at the Cavern Club, a red and yellow chord hit"></td>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/rooftop-drums.jpg" alt="The drummer in a red jacket on the rooftop, green notes hit with sparks"></td>
  </tr>
  <tr>
    <td align="center"><sub>Chords at the Cavern Club</sub></td>
    <td align="center"><sub>The drummer on the roof</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/sgt-pepper.jpg" alt="The band in bright uniforms on a dark stage, coloured curtains lit behind them"></td>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/dreamscape-red.jpg" alt="The band among giant red flowers in a red dreamlike place"></td>
  </tr>
  <tr>
    <td align="center"><sub>Costumes and coloured curtains</sub></td>
    <td align="center"><sub>One of the studio dreamscapes</sub></td>
  </tr>
</table>

**Playing the drum part**, with its four pads and the kick pedal's orange bar:

<table>
  <tr>
    <td colspan="2" align="center"><img src="docs/images/screenshots/1.2.0/drums-track.jpg" alt="The drum note highway with red, yellow, blue and green pads, a turquoise drummer behind it" width="100%"></td>
  </tr>
  <tr>
    <td colspan="2" align="center"><sub>The drum part in a dreamscape</sub></td>
  </tr>
</table>

**Theater Mode**: the whole performance with nobody playing and nothing over the picture.

<table>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/theater-galaxy.jpg" alt="Two members playing among pink and blue stars, with no note highway or score on the screen"></td>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/theater-singers.jpg" alt="A singer close up, the others behind him among golden lights, with nothing else on the screen"></td>
  </tr>
  <tr>
    <td align="center"><sub>Theater Mode among the stars</sub></td>
    <td align="center"><sub>Every camera, uncovered</sub></td>
  </tr>
  <tr>
    <td colspan="2" align="center"><img src="docs/images/screenshots/1.2.0/theater-studio.jpg" alt="A member playing an acoustic guitar in the recording studio, the drummer behind, with nothing else on the screen" width="100%"></td>
  </tr>
  <tr>
    <td colspan="2" align="center"><sub>In the studio</sub></td>
  </tr>
</table>

**The menus**, with THEATER MODE and SETTINGS in the game's own main menu, and the Wii instruments new in 1.2.0:

<table>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/menu-main.jpg" alt="The game's main menu: Quickplay, Theater Mode, Story, Training, Options, Settings and Extras"></td>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/menu-settings.jpg" alt="The SETTINGS list: Performance, Picture, Sound, Language, Controls, System and Theater Mode"></td>
  </tr>
  <tr>
    <td align="center"><sub>The main menu</sub></td>
    <td align="center"><sub>SETTINGS</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/menu-controls.jpg" alt="The CONTROLS list: Instrument, Layout, Button Mapping, Auto Strum, Whammy Bar, Drums Layout and Vibration"></td>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/menu-instrument.jpg" alt="The INSTRUMENT list: Guitar, Bass, Drums, Vocals, Wii Guitar, Wii Guitar (Bass) and Wii Drums"></td>
  </tr>
  <tr>
    <td align="center"><sub>SETTINGS &gt; CONTROLS</sub></td>
    <td align="center"><sub>SETTINGS &gt; CONTROLS &gt; Instrument</sub></td>
  </tr>
</table>

<p align="center"><sub>Captured from 1.2.0's PC test build, which runs the same game code and renderer, with a simulated player hitting the notes.</sub></p>

<a id="tested"></a>

## What has been tested

**The port has been tested successfully on original Nintendo Switch hardware (a Switch Lite), and it works correctly.**

**Real instruments have not been tested yet.** SantiBros doesn't own any of them. The port is prepared for them, and that
part was checked only on a PC with simulated instruments, so nobody can say yet that they work with the physical ones:

| Feature | Status |
| --- | --- |
| The port on original Nintendo Switch hardware (Switch Lite), played with its own controls | ✅ Tested successfully |
| Xbox 360 USB guitars, drums and microphones | 🧪 Prepared, waiting for community testing |
| PlayStation 3 USB guitars, drums and microphones | 🧪 Prepared, waiting for community testing |
| Nintendo Wii USB guitars, drums and microphones | 🧪 Prepared, waiting for community testing |
| Wii instruments through MissionControl (Bluetooth) | 🧪 Prepared, waiting for community testing |

USB microphones have no driver of their own in the port: it uses them only if the Switch offers them as an audio input.

**Do you have one of these instruments? You can help!** 🎸🥁🎤 Please try it and tell everyone how it went, even if it
simply worked: your help is greatly appreciated. If you find a bug, a connection problem, an instrument that isn't
recognized or anything unexpected, please [report it](../../issues/new/choose) so it can be looked into and fixed. Say which
instrument it is, how you connected it and which Switch you have, and attach the newest file from `switch/tbrb-nx/logs/`.

## Features

- **The game's real code, not an emulator**, translated to ARM64, built for the Switch and drawn by its GPU through a
  native Vulkan renderer. In 1.0.0 the translation keeps more of the game's processor state in the Switch's own
  registers: 6 % less code, and less work for the CPU on every game thread.
- **30 frames a second, with a smoother stage than the original.** The band and the venue move at 30 updates a second,
  where the game itself moves them 15 times a second, whenever the frame has room for it (91 % of the frames at the
  [recommended clocks](#clocks) in a Switch Lite test of 0.0.27).
- **Guitar and bass on a controller.** The frets on the shoulder buttons and B, Auto Strum (press a fret on time and
  the note plays), whammy on the right stick, or strum with the D-pad yourself. In 1.1.0 Auto Strum follows the song's
  chart: each press plays its note on time, a chord when all its frets are down, long notes stay held, and nothing
  plays that you didn't press.
- **Real guitars and drums** *(new in 1.2.0)*. Guitar Hero and Rock Band instruments of the Xbox 360, the PS3 and the
  Wii: see [Real guitars and drums](#instruments) for which connect how. Prepared, but **not tested with real
  instruments yet**.
- **Custom songs** *(new in 1.2.0)*. Packages made for the Xbox 360 game go in their own `CustomSongs` folder, read apart
  from the official songs in `dlc`; **SETTINGS > SYSTEM > Downloadable Content** chooses either or both.
- **Change instrument at once** *(new in 1.1.0)*. Guitar, bass, drums or vocals in **SETTINGS > CONTROLS >
  Instrument** works as soon as you choose it, without restarting the game.
- **Drums and vocals** *(new in 1.1.0)*. Drums on buttons, as the PS3 game's controller mods play them (pads on the
  triggers and shoulders, the kick on B), or on the letters. Sing with a headset that has a microphone on the 3.5 mm
  jack: the Switch's audio input is the game's USB microphone, with the game's own pitch detection and Mic Gain.
- **Downloadable content** *(new in 1.1.0)*. Copy the songs you bought for the game on the Xbox 360 into the `dlc`
  folder and they are in the song list, read from their packages as they are.
- **Switch buttons in the game's prompts** *(new in 1.1.0)*. The help bar and every button picture show the Switch
  button you press (B, A, +, -, the shoulder buttons), drawn in the game's own glossy style.
- **Theater Mode** *(new in 1.1.0)*. In the main menu, under QUICKPLAY: watch a song's performance and hear its music
  with nobody playing, the note track and HUD hidden. Choose a song (or a setlist) and it plays: no part or difficulty
  to pick. By default only the song's own audio plays: no gameplay sounds (Overdrive, streaks, the track's cues) and
  no crowd. **SETTINGS > THEATER MODE** turns each back on by itself (**Gameplay Sounds**, **Crowd Sounds**) and has
  **Keep Screen On**, so the Switch doesn't dim or sleep during a song. Nothing is recorded as played.
- **Discord status** *(new in 1.1.0)*. With Switch Discord Activity, Discord shows *The Beatles: Rock Band* and what you
  are doing instead of "Homebrew" (it needs a small change to that module, in `tools/discord/`).
- **Your own button layout.** In the game's own menu, choose a fret (or Overdrive) and press the button you want for
  it: face buttons, shoulder buttons, triggers or the D-pad's sides.
- **HD Rumble.** A light tick when you hit a note, a duller double buzz when you press wrong, subtle by default, with
  its strength from 20 % to 100 % or off. On Joy-Con and the Pro Controller.
- **A Settings menu in the game's main menu**, in the game's own style and its five languages: Performance (frame
  rate, 3D resolution, CPU cores), Picture (brightness, color, sharpness, button prompts), Sound (volume, microphone),
  language, Controls (instrument, layout, button mapping, Auto Strum, whammy bar, drums layout, vibration), System
  (player name with the Switch's keyboard, updates, Discord status and picture, downloadable content, B goes back) and
  Theater Mode. See [Settings](#settings).
- **A debug menu with categories** *(redesigned in 1.1.0)*, after the GTA IV and Prototype Switch ports' menus, for
  testing and tuning: live performance (frame rate, frame times with a graph, GPU time, clocks, memory) and every
  thread's CPU, then the renderer, audio, fine controls, game, diagnostics and every advanced setting, opened with
  L + R + D-pad right. The player's own options are in SETTINGS. It is in the language chosen in SETTINGS and changes
  with it at once.
- **The game's main thread first** *(new in 1.1.0)*: the thread that limits the frame rate now runs before the game's
  other threads. Not measured on a console yet; the debug menu shows the numbers to compare.
- **Three or four CPU cores** *(new in 1.1.0)*. Started with four cores (a [Sphaira](https://github.com/ITotalJustice/sphaira)
  forwarder with CPU Cores: 4), the port moves its audio and shader work to the fourth core and leaves the other three
  to the game, as the GTA IV and Prototype Switch ports do. 4 by default; choose 3 in **SETTINGS > PERFORMANCE**. See
  [Four CPU cores](#four-cores).
- **Menus without the online features.** The Xbox LIVE parts, leaderboards and the Music Store are taken out and the
  rest of each menu closes up.
- **In your language.** The game's text in English, French, German, Spanish or Italian, following the Switch's
  language, and your Switch profile's name as the player name.
- **Shaders kept between sessions**, prepared before the game starts, so venues don't stutter after the first time.
- **Your copy in the form you have it:** the disc's files, a disc image (whole, trimmed or split into parts for a FAT32
  card) or a Games on Demand package.
- **Updates from inside the game.** A little after the game starts it asks GitHub whether a newer version is out,
  and the main menu tells you. Say yes and it downloads the new version from its GitHub release, unlocks it with your
  own game and installs it, keeping your icon, saves and settings; open the game again and it's the new version. Or
  look yourself in **SETTINGS > SYSTEM > Updates**.
- **Installed from your phone.** The [installer page](https://santibros.github.io/Pepperland-NX/) unlocks the port
  with your own game in your browser and gives you the SD card folder, for the newest version or an earlier one, with
  the icon you like: the port's Sunburst or Flower, your game's own dashboard icon or art (read from your copy, like
  the port itself), or a picture of your own.

<p align="center">
  <img src="docs/images/icons/sunburst.png" alt="The Sunburst icon: a 1960s TV stage with a drum kit, in black and white" width="150">
  &nbsp;&nbsp;
  <img src="docs/images/icons/flower.png" alt="The Flower icon: a vinyl record on psychedelic swirls with flowers" width="150">
</p>
<p align="center"><sub>The port's two icons for the HOME Menu, hbmenu and Sphaira: Sunburst and Flower</sub></p>

## What you need

| | What |
|---|---|
| **Console** | A Nintendo Switch, Switch OLED or Switch Lite running [Atmosphère](https://github.com/Atmosphere-NX/Atmosphere) with the Homebrew Menu. Use emuMMC and keep a backup of your SD card. |
| **Game** | Your own *The Beatles: Rock Band* for the **Xbox 360**: *The Beatles: Rock Band (World) (En,Fr,De,Es,It)*, title ID `454108B1`, whose `default.xex` has the SHA-256 `a47cbafbc7fc81e4e6cc9bd3ce317db5eaa9e57fe46aa5ebe09e153c37ca898b`. The installer page and the port check it. |
| **Phone or computer** | A recent web browser (Android, Windows, macOS, Linux; iPhone and iPad untested) for the [installer page](https://santibros.github.io/Pepperland-NX/), and a way to copy files to the SD card. Or a Linux computer (WSL on Windows) to [build the port yourself](docs/BUILDING.md). |
| **SD card** | Room for your game. FAT32 or exFAT (on FAT32, a disc image over 4 GB must be split, or use the disc's files). |

## How to install

> [!TIP]
> **New to Switch homebrew?** First set up your console with custom firmware (Atmosphère) and the Homebrew Menu:
> the community guide [switch.hacks.guide](https://switch.hacks.guide/) explains it step by step.

1. **Get your game as files**: a disc image of your own disc, the files from it, or your Games on Demand package.
2. **Open the [installer page](https://santibros.github.io/Pepperland-NX/)** on your phone or computer. Choose your
   game (its `default.xex` with `nxeart` next to it, or the disc image with all its parts if it is split), choose the
   icon, leave the newest version picked and download **`Pepperland-NX-SD.zip`**. Your game is not uploaded anywhere:
   the page unlocks the port with it in your browser.
3. **Copy to the SD card.** Extract the zip to the root of the SD card (it makes `switch/tbrb-nx/`), then put your game
   in `switch/tbrb-nx/game/`:

   | Your game as | What goes in `game/` |
   | --- | --- |
   | The disc's files | `default.xex`, `charnames.zbm` and the `gen` folder (also fine one folder down) |
   | A disc image | one `.iso` (a whole disc image or a trimmed XISO) |
   | A split image | `game.iso.001`, `game.iso.002`, … (as 7-Zip splits a file) |
   | Games on Demand | the `454108B1` folder (`454108B1/00007000/…`) |

   Downloadable content, if you have it, goes in `switch/tbrb-nx/dlc/`: the DLC packages from your Xbox 360 (the
   42-character files in `Content/0000000000000000/454108B1/00000002/`, or that whole `454108B1` folder). Custom songs
   (packages for the Xbox 360 game) go in `switch/tbrb-nx/CustomSongs/` (if you updated from inside the game, make that
   folder yourself); ones already in `dlc/` keep working.

4. **Play.** Hold **R** while you start any game to open the Homebrew Menu, then choose **Pepperland NX**. Not from the
   Album: it doesn't have enough memory. For the fourth CPU core, start it from a Sphaira forwarder instead: see
   [Four CPU cores](#four-cores).

The first time a venue appears, its shaders are made while it plays, so it can stutter once. They are saved, and from
then on prepared before the game's first frame.

For songs to play smoothly, set the [recommended clocks](#clocks) with a clock tool.

## Updating

### From inside the game

From 1.0.0 on, Pepperland NX updates itself from this repository's [Releases](../../releases). The new version is
downloaded straight from its GitHub release (so it counts as a download there), unlocked on your Switch with your own
game and put in place of the old one. No computer, no installer page, no copying files.

**You need:** the Switch connected to the internet, and about 70 MB free on the SD card.

1. **Start Pepperland NX** as usual. About 20 seconds after it starts, it asks GitHub whether a newer version is out.
2. **The main menu asks you.** If there is one, the next time you're in the main menu it says *"Pepperland NX x.y.z is
   out! Download it from GitHub and install it now? Your saves and settings stay."* Choose **Yes**. With **No** the
   message closes, and you can install it later from **SETTINGS > SYSTEM > Updates**.
3. **Wait for the download.** The message shows how far it is, in percent. Keep the game open and the SD card in.
4. **Close and open it again.** At *"Pepperland NX x.y.z is installed. Close the game now, then open it again from the
   Homebrew Menu to play it?"* choose **Yes**: the game closes, as from the HOME menu. Anything you haven't saved is
   lost, so finish your song first. With **No** you keep playing.
5. **Open Pepperland NX again** from the Homebrew Menu (hold **R** while starting a game): it's the new version.

**To look yourself,** open **SETTINGS > SYSTEM** in the main menu. **Updates** says where things stand; select it to
look now, or to install a version it found:

| Updates: | What it means |
|---|---|
| Check now | It hasn't looked yet: select it to ask GitHub |
| Checking... | It's asking GitHub |
| Up to date | You have the newest version |
| New version! | A newer version is out: select it to install it |
| Downloading... | It's downloading and unlocking the new version |
| Reopen to play it | The new version is installed: select it to close the game, then open it again |
| Try again | The last try failed (see below): select it to try again |
| Not available | The game wasn't started from its `.nro` in the Homebrew Menu |

**Automatic Updates,** in the same SYSTEM menu, turns the look at start on or off (`tbrb_update_check` in
`tbrb.toml`). **Updates** still works when it's off.

**What stays:** your game, your settings (`tbrb.toml`), saves, saved shaders, logs and the icon you chose. The version
you had stays next to it as `tbrb.nro.old`.

**Going back:** in `switch/tbrb-nx/` on the SD card, delete `tbrb.nro` and rename `tbrb.nro.old` to `tbrb.nro`. The
installer page also makes any earlier version.

**If an update fails,** nothing is changed, and the message says why:

| The message | What to do |
|---|---|
| The Switch isn't connected to the internet. | Connect to Wi-Fi (airplane mode off) and select **Updates** again. |
| GitHub could not be reached. | Try again later. If you block Nintendo's servers with DNS (90DNS or an Atmosphère hosts file), keep `github.com`, `api.github.com` and `release-assets.githubusercontent.com` reachable. |
| The download stopped before the end. | Select **Updates** to try again. If it keeps happening, the `update:` lines in the newest log in `switch/tbrb-nx/logs/` say why. |
| The new version could not be written to the SD card (is it full?). | Free about 70 MB on the SD card and try again. |
| Your game's default.xex could not be read, so the new version can't be unlocked. | Your game must still be in `switch/tbrb-nx/game/`. |

> [!NOTE]
> The updater was tested from start to finish on the port's PC build. The first real update on a console comes with
> the first version after 1.0.0: if it doesn't work on yours, update from the installer page instead, and please open an
> [issue](../../issues/new/choose) with your log.

### From the installer page

Make the new version's zip on the [installer page](https://santibros.github.io/Pepperland-NX/) with **"I am updating:
keep my settings"** ticked, and extract it over the old folder.

## Controls

The default layout ("Triggers") for guitar and bass:

| Switch | Game |
| --- | --- |
| ZL (or A) | green fret |
| L (or Y) | red fret |
| R | yellow fret |
| ZR | blue fret |
| B | orange fret |
| D-pad up / down | strum (Auto Strum strums for you when you press a fret) |
| X or Minus | Overdrive |
| Plus | start / pause |
| right stick | whammy |

In menus, **A** selects and **B** goes back. Change the layout, map each fret and Overdrive to the button you want, or
choose how Auto Strum works in **SETTINGS > CONTROLS**:

- **Smart** (the default): the port reads the song's chart. A press plays the note it is for, on the note's time:
  a press made a little early waits for its note instead of counting as a miss. A chord plays when all its frets are
  down (they can land up to 90 ms apart, as two thumbs do). A press that is for no note does nothing, so putting the
  next fret down early, even while a long note is still held, doesn't end the long note. A button you still hold
  from the note before is left out of the next one, and the game never sees a fret change without its strum, so it
  can't take a press or a release as a hammer-on or pull-off.
- **Simple**: without the chart, as in 1.1.0's test build: every press waits 40 ms for the other frets of a chord.
- **Off**: hold the frets and strum with the D-pad, as Rock Band is played on a guitar controller.

If you calibrated the delay with 1.1.0's test build, calibrate again.

**Drums** (SETTINGS > CONTROLS > Instrument: Drums): with the default **Triggers** layout, ZL red, L (or Y) yellow,
R (or X) blue, ZR (or A) green, and B or D-pad down the kick pedal; with **Letters**, A green, B red, X blue, Y yellow
and any shoulder button the kick.

**Vocals** (SETTINGS > CONTROLS > Instrument: Vocals, and SETTINGS > SOUND > Microphone): plug a headset with a
microphone into the 3.5 mm jack; the controller moves in the menus. Bluetooth headsets (AirPods and the like) can't be used as a microphone: the Switch's
Bluetooth carries no microphone audio. Other inputs the system offers to applications, such as a USB microphone in
the dock, are used if it lists them (untested).

<a id="instruments"></a>

### Real guitars and drums

| Instrument | How it connects | What it needs |
| --- | --- | --- |
| Xbox 360 guitars and drums, wired | USB | The dock, or a USB-C OTG adapter in handheld |
| Xbox 360 guitars and drums, wireless | USB, with the Xbox 360 wireless receiver | The receiver. They use Microsoft's own radio, not Bluetooth, so a Switch can't pair with them |
| PS3 guitars and drums | USB, with the dongle each came with | The dongle |
| Rock Band guitars and drums for Wii | USB, with the dongle each came with | The dongle. These aren't Bluetooth either |
| Guitar Hero guitars and World Tour drums for Wii | **Bluetooth**, plugged into a Wii Remote | [MissionControl](https://github.com/ndeadly/MissionControl) with the change in [`tools/missioncontrol`](tools/missioncontrol) |

**Over USB** there is nothing to set: plug it in, before or during the game, and it plays for player 1 next to that
player's controller (the next instrument for player 2). Strum with the bar; Auto Strum doesn't touch it. The debug menu's
Controls tab shows what is connected. If sys-con is installed it may take the Xbox 360 devices first; turn it off for them.

**Over Bluetooth**, pair the Wii Remote, then choose **SETTINGS > CONTROLS > Instrument: Wii Guitar**, **Wii Guitar (Bass)** or
**Wii Drums**.

**None of these has been tested with the real instrument yet**, only with simulated ones on a PC. If you have one,
[your test would help a lot](#tested).
Microphones over Bluetooth remain impossible: the Switch only sends sound to Bluetooth headsets.

## Settings

**In the game:** **SETTINGS** in the main menu, after OPTIONS. Every list in it has at most seven entries, as the
game's menu has room for:

| SETTINGS | What is in it |
|---|---|
| **Performance** | **Frame Rate** (Auto: 30 handheld, 60 docked; 30 or 60); **3D Resolution** (Dynamic, 100 %, 85 %, 75 % or 60 %); **CPU Cores** (4 or 3, see [Four CPU cores](#four-cores)) |
| **Picture** | **Brightness**; **Color** (natural, vivid or very vivid); **Sharpness** (off, low, medium or high); **Button Prompts** (Switch or Xbox 360) |
| **Sound** | **Volume**; **Microphone** (headset/USB or off) |
| **Language** | Auto (the Switch's) or English, French, German, Spanish, Italian |
| **Controls** | **Instrument** (guitar, bass, drums or vocals, and the Wii guitar, bass and drums for [MissionControl](#instruments); at once); **Layout**; **Button Mapping**; **Auto Strum** (Smart, Simple or Off, see [Controls](#controls)); **Whammy Bar** (right stick, left stick or off); **Drums Layout**; **Vibration** (off, or 20 % to 100 %, 40 % by default; choosing it gives a short buzz at the new strength) |
| **System** | **Player Name**; **Updates** and **Automatic Updates** (whether the game looks for a newer version when it starts); **Discord Status**; **Discord Picture**; **Downloadable Content**; **B Goes Back** (B is "back" in menus; off: only Y) |
| **Theater Mode** | **Gameplay Sounds** and **Crowd Sounds** (on or off, both off by default: whether Theater Mode plays the gameplay sounds and the venue's crowd as Quickplay does; they apply when THEATER MODE is chosen); **Keep Screen On** (on by default: the Switch doesn't dim the screen or sleep while a song plays) |

A choice is saved in `tbrb.toml` at once, changing only its own line. Those that apply at the next start say so.

**Vibration** works on Joy-Con (attached or detached) and the Pro Controller. A Switch Lite's own controls have no
rumble motors, so on a Lite it needs a paired Pro Controller or Joy-Con.

**The debug menu**, for testing and tuning: hold **L + R** (or **Minus + Plus**) and press **D-pad right**. It is in the
language chosen in SETTINGS, and changes as soon as you choose another. Its tabs: Performance (a live card with the
frame rate, frame times and their graph, GPU time, clocks and memory, then the venue's full rate, the CPU layout and
the four-core tuning), Threads (every thread's CPU, live), Graphics (the renderer's quality and tests), Audio (how the
songs' audio is fed, and what the microphone gets), Controls (fine-tuning), Game (the DLC found, the Discord status,
the menus and this menu's look), Diagnostics, Advanced, and All settings (save, and the SDK's own full list, which
stays in English, where the port's options are under **TBRB**). The player's options are in SETTINGS, not here. L and R change tabs, the D-pad moves and changes values, A chooses, Y saves, B closes it. While it is open
the game does not get your buttons. Its colour (orange, yellow, red, blue, green, pink, white or rainbow) and
background are set in its Game tab. Every setting is also in `tbrb.toml`, next to `tbrb.nro`, with a note on each.

<table>
  <tr>
    <td width="50%"><img src="docs/images/debug-menu/performance.png" alt="The debug menu's Performance tab: the full-rate venue and its fallback (off), then CPU and GPU with Audio on core 3 selected and its explanation at the bottom"></td>
    <td width="50%"><img src="docs/images/debug-menu/graphics.png" alt="The debug menu's Graphics tab: texture filtering, multisampling, the 3D scene upscaler and its sharpening, the depth buffer and two test switches"></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/debug-menu/controls.png" alt="The debug menu's Controls tab: the chord window, the chord limit of Smart Auto Strum (selected, with its explanation), the custom layout's strum buttons, the instruments of several players and the Xbox layout option"></td>
    <td width="50%"><img src="docs/images/debug-menu/spanish-blue-theme.png" alt="The same Performance tab in Spanish with the menu's blue colour, because the game is set to Spanish: Audio en el núcleo 3 selected, its explanation in Spanish"></td>
  </tr>
</table>

<p align="center"><sub>The debug menu (1.1.0), captured from the port's PC test build with its live numbers hidden: on a Switch
the Performance tab also has the live card (frame rate, frame times, GPU time, clocks, memory). Bottom right: in
Spanish, with the blue colour.</sub></p>

<a name="four-cores"></a>

## Three or four CPU cores

The Switch's CPU has four cores. A game gets three of them (0, 1 and 2); core 3 belongs to the system. A homebrew
started from the Homebrew Menu (holding **R** on a game) also gets three. Started with four, Pepperland NX 1.1.0 uses
the fourth the way the GTA IV and Prototype Switch ports do:

- **Cores 0-2 stay for the game's own threads**, as always, above all the main thread that limits the frame rate.
- **Core 3 takes the port's background work:** the song's music and audio threads, the SDK's Audio Worker, the shader
  and pipeline compiles, and the microphone, Discord, rumble and update threads. Each of them prefers core 3 but may
  still run on the others, so none can get stuck behind the system there. The SDK's XMA Decoder stays with the game
  (`tbrb_core3_xma` moves it too): the GTA IV port's audio stuttered with it on core 3.

**How to start it with four cores:** with [Sphaira](https://github.com/ITotalJustice/sphaira), install a forwarder for
`switch/tbrb-nx/tbrb.nro` with **CPU Cores: 4** and start the game from it (from the HOME Menu). Or, in a Sphaira that
was itself started from its forwarder, set the .nro's **CPU Cores** launch option to 4. Sphaira grants the cores; the
port writes no launcher files of its own.

**The setting:** **SETTINGS > PERFORMANCE > CPU Cores** (`tbrb_cpu_cores` in `tbrb.toml`):

| CPU Cores | What it does |
|---|---|
| **4** (default) | Uses core 3 as above whenever the game was started with four cores |
| **3** | Every thread on cores 0-2 even when four are given, core 3 left to the system, as before 1.1.0 |

It applies at the next start. Started from the Homebrew Menu (three cores) both are the same. The debug menu's
Performance tab says how many cores the game was started with and how many it uses, the Threads tab shows each
thread's cores, and the log has `cpu cores:` lines.

> [!NOTE]
> New in 1.1.0 and **not tested on a console yet** (a PC has no core 3 to give). Whether four cores raise the frame
> rate or let songs play smoothly at a lower CPU clock is what the first tests on a Switch will show. If the sound
> crackles with four cores, first turn **Audio on core 3** off in the debug menu (Performance tab, `tbrb_core3_audio`):
> the audio then stays with the game and only the shader compiles and the small threads use core 3. If that doesn't
> help, choose **3**, and please report it in an [issue](../../issues/new/choose) with your log.

<a name="clocks"></a>

## Recommended clocks (overclock)

Pepperland NX **never changes the console's clocks by itself**: it runs at the clocks your Switch already has. It plays
there, but on a Switch Lite at the normal clocks the first seconds of each song ran slow, and the stage moved at the
game's own 15 updates a second for about the first minute. For songs to play smoothly from the first note, raise the
clocks yourself with a clock tool such as [sys-clk](https://github.com/retronx-team/sys-clk) or hoc-clk. That is
optional, and at your own risk.

| | CPU | GPU | Memory | |
|---|---|---|---|---|
| **Recommended** | **1581 MHz** | **614.4 MHz** | **leave it at the default** | Measured on a Switch Lite with test build 0.0.27, 12 minutes of songs: 30 frames a second, the stage at the full rate in 91 % of its frames, the songs at their real speed. 1.0.0 runs the game's code with fewer instructions than 0.0.27, so it should have a little room to spare (not measured on a console yet) |
| Lower, less heat | 1428 MHz | 614.4 MHz | leave it at the default | In the same 0.0.27 test the songs held 30 frames a second, but the stage fell back to the game's own 15 updates a second in about 30 % of its frames, which looks uneven. 1.0.0 may do better here; not measured yet |
| **Tested smooth** | 1785 MHz | 614.4 MHz | leave it at the default | Measured on a Switch Lite (test build 0.0.26): every song at 30 frames a second, the stage at the full rate in 98 % of its frames, the songs at their real speed. The hottest of these |
| Without an overclock | 1020 MHz | 460.8 MHz | the default | The console's own clocks, with the port's 460.8 MHz handheld GPU mode: 30 frames a second, but the slow start above |

**For your console:**

- **Switch Lite, Switch OLED and the 2019 Switch** (the newer "Mariko" chip): the values above. sys-clk allows the GPU
  614 MHz in handheld on these.
- **Docked** (Switch and Switch OLED): the GPU already runs at 768 MHz there; set only the CPU.
- **The original 2017 Switch** (the older "Erista" chip): in handheld, sys-clk keeps the GPU at 460 MHz at most unless
  the console is charging, and the port already asks for 460.8 MHz; set only the CPU.
- **Never raise the memory clock.** A test build raised it, and on a Switch Lite that crashed the system's clock
  service and froze the console.

These clocks were tested on a Switch Lite only, not in the dock or on the first Switch model (2017).

### Setting them with sys-clk

1. Install [sys-clk](https://github.com/retronx-team/sys-clk), and its overlay if you want to change clocks during a
   game (the overlay needs the Tesla menu), following its own instructions. Restart the console.
2. Start Pepperland NX as usual, holding **R** while you start a game. sys-clk chooses the clocks by the title ID of
   the running game, and the port runs under the title ID of **the game you held R on** (the host game).
3. Give the host game a profile, in one of two ways:
   - **From the overlay,** while Pepperland NX is running: open the Tesla menu, then sys-clk, and set the running
     app's profile to CPU 1581 and GPU 614 in handheld (CPU 1581 docked).
   - **In `/config/sys-clk/config.ini`** on the SD card, with the host game's title ID as the section name (the sys-clk
     overlay shows it while the port runs):

     ```ini
     [0100000000000000]
     handheld_cpu=1581
     handheld_gpu=614
     docked_cpu=1581
     ```

     Put your host game's title ID in place of `0100000000000000`. Leave out the `_mem` lines, so the memory clock
     stays at its default.

   The profile also applies when you play the host game itself. Pick a host game you don't mind that for, or remove
   the profile when you're done.
4. Start Pepperland NX again. Its newest log (`switch/tbrb-nx/logs/tbrb_*.log`) has a line
   `clocks: CPU ... MHz, GPU ... MHz at start` with the clocks it got.

Other clock tools, such as hoc-clk, work the same way: a profile for the host game's title ID.

### Is it enough?

- **Smooth:** the song plays at its normal speed from the first note, and the band and the stage move smoothly.
- **Not enough:** the first seconds of a song sound and scroll slow, or the band and the stage look choppy. Raise the
  CPU to 1785 MHz. The GPU stays at 614.4 MHz.
- **Want less heat?** Try CPU 1428 MHz. If the band and the stage move unevenly there, go back to 1581 MHz.
- **The log says it exactly:** `song clock: ... (1.000 of real time)` is a song at its real speed (below 1.000 is
  slow), and `world rate: the full-rate venue did not fit` means the stage fell back to the game's own rhythm.
- **To see the frame rate,** hold **L + R** (or **Minus + Plus**) and press **D-pad up**. Close it again for playing:
  it costs a little speed while it's open.

Overclocking makes the console run hotter and the battery last less, and not every console is stable at high clocks.
If the game crashes or freezes only with an overclock, go back to the default clocks before reporting it. More details
and measurements are in [docs/PERFORMANCE.md](docs/PERFORMANCE.md).

## Status

1.2.1 fixes songs, or the whole console, freezing when many custom songs or downloadable packages are installed. It was
reproduced and checked on a PC with the Switch's thread limit and a collection of 97 packages; it has not been tried on
a console yet.

1.2.0 adds real guitars and drums and a folder for custom songs, and fixes songs that did not start, scenery left from
earlier songs, a crash in the menus and while loading, and freezes in songs. The port has been tested
successfully on original Nintendo Switch hardware (a Switch Lite). The instruments were checked only on a PC, with simulated ones: **no real
instrument has been tested yet**. See [What has been tested](#tested).

1.1.0 added DLC, Switch button prompts, drums, vocals, Theater Mode, Discord status, a new debug menu, the main thread
first and the use of a fourth CPU core, and fixes buttons not read in songs and settings lost after a restart. Its
changes were checked on a PC build of the same port. A test build was then played on a Switch Lite: four cores, DLC and
Theater Mode worked there, and the crash it found in SETTINGS > CONTROLS and Theater Mode's extra sounds are fixed in
this release, with what that test asked for: chords, long notes and stray notes with Auto Strum, drums in the menus over a song, the instrument changed at once,
the stage's speed in the heaviest songs and a simpler Theater Mode (these were checked on the PC build and, for Auto
Strum, against the songs' charts; not yet on a console). [docs/INSTALL.md](docs/INSTALL.md) says what each change
still needs on a console.
1.0.0 was developed and tested on a Switch Lite (Mariko, Atmosphère 1.11.2, firmware 22.5.0) with a CPU overclock,
where songs played at about 30 frames a second.

- **Help wanted:** how it runs on your console (model, docked or handheld, the clocks you use), with the newest files
  from `switch/tbrb-nx/logs/`, in an [issue](../../issues/new/choose).
- **Do you have a real guitar, drum kit or USB microphone?** They still need their first test: see
  [What has been tested](#tested).
- New in 1.1.0 and waiting for console reports: the microphone with a real headset (and which inputs your Switch
  lists, in the log), how drums feel, chords and fast runs with Smart Auto Strum, changing the instrument without a
  restart, Theater Mode on screen, the Switch buttons in the prompts, how the heaviest songs (All You Need Is Love)
  run with the stage at the full rate, and how songs run with four CPU cores and with the main thread first.
- HD Rumble and button mapping on detached Joy-Con are new in 1.0.0: reports on how they feel are welcome.
- Also not measured on a console yet: 1.0.0's faster translated code, docked play, the first Switch model (2017), and an
  update from inside the game (the first one comes with the version after 1.0.0).
- Only the Xbox 360 World edition is supported, and only offline: there are no online features.

## FAQ

**Which game is this?** *The Beatles: Rock Band*, the Xbox 360 version, on the Nintendo Switch. "Pepperland NX" is the
port's name; the game is Harmonix's.

**Where do I get the game?** From your own disc or your own Games on Demand purchase. This project can't help you get
it otherwise.

**The installer page says my game is not the supported one.** The port is made for one release of the game's program
(`default.xex`, SHA-256 above). Another release would need its own port.

**Can the icon be the game's own?** Yes: choose **Game icon** or **Game art** on the installer page. They are the Xbox
360 dashboard's icon and art, read from your own copy (its `nxeart` file, on the disc and next to `default.xex`), so
the repository holds no art from the game. Or choose a picture of your own.

**Do I need to overclock?** No, it plays at the normal clocks. But the start of each song runs slow there, so for
smooth songs set the [recommended clocks](#clocks): CPU 1581 MHz and GPU 614.4 MHz, memory left alone.

**How do I update?** From the game: when a new version is out the main menu asks, or look in **SETTINGS > SYSTEM >
Updates**. See [Updating](#updating).

**Can I share my `tbrb.nro`?** No: it is made from your copy of the game. Point people to the installer page.

**Can I use a guitar controller?** The port is prepared for them since 1.2.0 (see
[Real guitars and drums](#instruments)), but no real one has been tested yet. If you have one, please
[try it and tell us](#tested).

**Can I sing with AirPods or another Bluetooth headset?** No. The Switch's Bluetooth sends sound to them but has no
microphone audio from them, for any game, and a homebrew can't add it. Use a headset with a microphone on the 3.5 mm
jack.

**Where do the DLC songs go?** In `switch/tbrb-nx/dlc/`, as the packages from your Xbox 360. They are read as they are.
Custom songs go in `switch/tbrb-nx/CustomSongs/`. A package that is skipped is listed with the reason in the debug menu's
Game tab.

**Does it use all four CPU cores?** When it is started with four: from a Sphaira forwarder installed with CPU Cores: 4
(see [Four CPU cores](#four-cores)). From the Homebrew Menu every homebrew gets three.

## Building from source

See [docs/BUILDING.md](docs/BUILDING.md). You need your own `default.xex`; the translated code is made on your computer
and stays there. The icon is a build option: `-DTBRB_ICON=switch/icons/flower.jpg`, your game's own
(`tools/game_icon.py` makes it from your `nxeart`), or any 256×256 JPEG of your own.

## More from SantiBros

Other free homebrew projects for Nintendo Switch by the same author:

- 🏎️ **[NFS Most Wanted 2012 (Android)](https://github.com/SantiBros/NFSMostWanted2012-Android-Switch)**: racing in Fairhaven, with Game Settings, achievements and save states
- 🕷️ **[Spider-Man 2 (Xbox, 2004)](https://github.com/SantiBros/SpiderMan2-2004-NX)**: swinging through New York, in Original or Remaster mode, with photo mode and achievements
- 🃏 **[Compendium](https://github.com/SantiBros/Compendium-NX)**: a Persona 5 Royal mod manager that builds the game's CPK on the console, no PC

All of them on [my GitHub profile](https://github.com/SantiBros).

## Support

If you enjoy the port, you can support it on [Ko-fi](https://ko-fi.com/santibros).

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/santibros)

## Credits

**Pepperland NX is made by [SantiBros](https://github.com/SantiBros).** What is the port's own: the port itself and its
changes to the game, the native renderer's work for this game, the Settings menu, HD Rumble, the installer page and
the in-game updater (adapted from SantiBros's Spider-Man 2 port), and in 1.1.0 the DLC loading, the Switch button
pictures, drums and the microphone, Theater Mode, the Discord status file, the debug menu's tabs and translations and
the three/four-core option. Each of those is built on the work below, and every row says what came from where, so
nothing from another project is presented as the port's own. [NOTICE](NOTICE) lists the licenses and exactly which
files come from where. Thank you to everyone below.

**The foundation**

| Project | By | What Pepperland NX uses from it |
|---|---|---|
| [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) | the ReXGlue developers | The static recompiler that translates the game's code, and the Xbox 360 runtime and Vulkan backend linked into the NRO (BSD-3-Clause). Its content manager and STFS package reader are what read the DLC packages |
| [Xenia](https://github.com/xenia-project/xenia) | the Xenia team | The Xbox 360 research and code the ReXGlue SDK is derived from, the STFS reader included (BSD-3-Clause) |
| [mesa-switch](https://github.com/danfromtico/mesa-switch) | danfromtico | Mesa's NVK Vulkan driver for the Switch (MIT) |
| [libnx](https://github.com/switchbrew/libnx) and [devkitPro](https://devkitpro.org/) | switchbrew, devkitPro | The Switch homebrew library and toolchain (the toolchain is built from their sources, see [docs/BUILDING.md](docs/BUILDING.md)) |
| [Dear ImGui](https://github.com/ocornut/imgui) | Omar Cornut and contributors | Draws the debug menu and the shader window (MIT, part of the SDK) |

**Other Xbox 360 ports to the Switch**

| Project | By | What Pepperland NX uses from it |
|---|---|---|
| [gh3-nx](https://github.com/guillermedev75/gh3-nx) (Guitar Hero III) | guillermedev75 | The port this one was built on: the native renderer, frame pacing, the Horizon layer, the GPU-wait yield and two SDK patches |
| [project8-sw](https://github.com/R-drg/project8-sw) | R-drg | The native renderer and Horizon layer gh3-nx took, and the SDK's 16-patch series |
| [nfsmw-nx](https://github.com/StevensND/nfsmw-nx) (Need for Speed: Most Wanted) | StevensND | Where the native renderer began |
| [F.E.A.R. NX](https://github.com/infriker/fear-nx) | infriker | The per-frame upload of the game's video planes |
| [NFS Carbon NX](https://github.com/zofo007/NFS-Carbon-NX) | zofo007 | The audio queue refill after a gap |
| [nfscarbon-nx](https://github.com/Kaays/nfscarbon-nx) | Kaays | Guest spinlocks that sleep after 64 tries |
| [Max Payne 3 NX](https://github.com/VasilkovND/mp3-nx) | VasilkovND | The ARM fences for PowerPC barriers, and the gamma ramp |
| [Gears of War 2 NX](https://github.com/VasilkovND/gears2-nx) | VasilkovND | The GPU-wait yield |
| [BigTheftNX-4](https://github.com/TheGabr0-AI/BigTheftNX-4) (GTA IV) | TheGabr0-AI | *1.1.0:* the look and handling of the debug menu, adapted from its game menu (GPL-3.0); the main-thread-first CPU layout, from its CPU notes; and the four-core layout, from its "system core" (the game's threads kept on cores 0-2, the audio and shader compiles on core 3, every core mask filtered in one place), including its finding that the XMA Decoder made the audio stutter on core 3. The four-core code here is written separately, following that approach |
| [blacklight_reswitch](https://github.com/lemasterxar5/blacklight_reswitch) (Prototype) | lemasterxar5 | *1.1.0:* the look and handling of the debug menu, adapted from its game menu (GPL-3.0), and the same four-core layout, on by default with a setting to turn it off, as this port's CPU Cores option is |

**Switch homebrew the port works with or learned from**

| Project | By | What it is to Pepperland NX |
|---|---|---|
| [NetherSX2_nx](https://github.com/NaGaa95/NetherSX2_nx) | NaGaa95 | Where the four-core layout of the GTA IV and Prototype ports comes from (MIT): this port follows it through them (approach only, no code copied) |
| [Sphaira](https://github.com/ITotalJustice/sphaira) | ITotalJustice | The launcher that gives the port four cores: its forwarders installed with CPU Cores: 4, and its CPU Cores launch option. The port's documentation follows its warning that core 3 is shared with system services. No code from it is in the port |
| [Switch Discord Activity](https://github.com/saekaze/switch-discord-activity) | saekaze | Shows the port on Discord (MIT). `tools/discord/` holds the port's small change to it, so it reads the status file the port writes |
| [SaltyNX](https://github.com/masagrator/SaltyNX), [Status Monitor Overlay](https://github.com/masagrator/Status-Monitor-Overlay) and [ReverseNX-RT](https://github.com/masagrator/ReverseNX-RT) | masagrator | Their shared-memory formats, which the SDK layer follows to show the port's frame rate in Status Monitor and follow ReverseNX-RT's mode (formats only, no code copied) |
| [nx-hbloader](https://github.com/switchbrew/nx-hbloader) | switchbrew | How a Homebrew Menu launch is set up (the three cores it grants), as a reference |
| [sys-clk](https://github.com/retronx-team/sys-clk) | retronx-team | The clock tool the [recommended clocks](#clocks) are set with (the port never changes clocks itself) |

**Other ports of this game**

| Project | By | What Pepperland NX learned from it |
|---|---|---|
| [The Beatles: Rock Band PC port](https://github.com/mercurialw0rld/thebeatlesrockband-pcport) | mercurialw0rld | How the music refill and audio threads, the whammy axis and the worker barrier behave (facts and approach; no code copied) |
| [magical-mystery-recomp](https://github.com/pedrohenrique505/magical-mystery-recomp) | pedrohenrique505 | The game's function list, and how its network and input imports behave (facts; no code copied) |

**And also**

| Project | What it is used for |
|---|---|
| [Spider-Man 2 (Xbox) for Nintendo Switch](https://github.com/SantiBros/SpiderMan2-2004-NX) | SantiBros's earlier port: the model for the installer page, the locked releases and this page, and the in-game updater, adapted from its own |
| [AMD FidelityFX CAS](https://github.com/GPUOpen-Effects/FidelityFX-CAS) | The sharpening filter, written here from its published algorithm (MIT) |
| [Shrikhand](https://fonts.google.com/specimen/Shrikhand) and [Monoton](https://fonts.google.com/specimen/Monoton) | The fonts of the port's icons and the installer page (SIL Open Font License), by Jonny Pinhorn and Vernon Adams |
| [DejaVu fonts](https://dejavu-fonts.github.io/) | The letters on the Switch button pictures in the game's prompts (DejaVu Sans Bold, rendered into the pictures; free license). The buttons themselves are the port's own drawings: no Nintendo or Microsoft art |
| The PlayStation 3 game's controller mods | The idea of playing the drums on buttons (1.1.0 follows how they play). The layouts and code are the port's own |

The debug menu is drawn in the Switch's own shared system font, read from the console at run time (not included).

And to **Harmonix** and **The Beatles**, for the game.

## License

Pepperland NX © 2026 SantiBros. GPL-3.0-or-later (see [LICENSE](LICENSE)); third-party parts keep their own licenses
(see [NOTICE](NOTICE)).

## Disclaimer

Pepperland NX is an unofficial fan project, not affiliated with or endorsed by Harmonix, MTV Games, Apple Corps,
Microsoft or Nintendo. *The Beatles: Rock Band* and related names and marks belong to their owners. Nintendo Switch is a
trademark of Nintendo. No game content is distributed: the screenshots and clip on this page are captures of the port
running, for documentation.
