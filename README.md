<div align="center">

[![English](https://img.shields.io/badge/lang-English-f57c1f?style=for-the-badge)](README.md)
[![Español](https://img.shields.io/badge/idioma-Espa%C3%B1ol-26163f?style=for-the-badge)](README.es.md)

<img src="docs/images/banner.jpg" alt="Pepperland, an unofficial homebrew port for Nintendo Switch" width="100%">

# Pepperland

**The Beatles: Rock Band (Xbox 360) on the Nintendo Switch: an unofficial homebrew port.**<br>
The game's own code, translated ahead of time for the Switch's processor, with its graphics drawn by a native
Vulkan renderer. Bring your own copy of the game, unlock the port with it in your browser (on your phone too),
and play.

[![Latest release](https://img.shields.io/github/v/release/SantiBros/Pepperland-NX?style=for-the-badge&label=download&color=f57c1f&logo=github&logoColor=white)](../../releases)
[![Downloads](https://img.shields.io/github/downloads/SantiBros/Pepperland-NX/total?style=for-the-badge&label=downloads&color=26163f)](../../releases)
![Nintendo Switch homebrew](https://img.shields.io/badge/Nintendo%20Switch-homebrew-26163f?style=for-the-badge)
![Xbox 360](https://img.shields.io/badge/from-Xbox%20360-26163f?style=for-the-badge)
![Atmosphère](https://img.shields.io/badge/CFW-Atmosph%C3%A8re-26163f?style=for-the-badge)
[![License: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-26163f?style=for-the-badge)](LICENSE)
[![Ko-fi](https://img.shields.io/badge/Ko--fi-support%20the%20port-FF5E5B?style=for-the-badge&logo=ko-fi&logoColor=white)](https://ko-fi.com/santibros)

**[⬇ Installer page](https://santibros.github.io/Pepperland-NX/)** · [Install](#how-to-install) · [Controls](#controls) · [Settings](#settings) · [Clocks](#clocks) · [Status](#status) · [FAQ](#faq) · [Changelog](CHANGELOG.md) · [Building](docs/BUILDING.md)

</div>

> [!IMPORTANT]
> **No game files are included, not in this repository and not in the releases.** You need your own copy of
> *The Beatles: Rock Band* for the **Xbox 360**. The releases hold the port **locked**: it only opens with your
> game's `default.xex`, on the [installer page](https://santibros.github.io/Pepperland-NX/) in your browser, or you
> build it from your game on a computer. Please don't ask for game files in issues, and never upload them, or the
> unlocked `.nro`, anywhere: it contains code made from the game.
>
> This port is for the **Xbox 360 version** only, the World edition (English, French, German, Spanish and
> Italian). The PlayStation 3 and Wii versions are different programs and don't work.

## Features

- **The game's real code, not an emulator.** Its PowerPC code is translated to ARM64 ahead of time with the
  [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) and built for the Switch; its graphics go through a native
  Vulkan renderer on Mesa's NVK driver.
- **Guitar and bass on a controller.** The frets on the shoulder buttons and B, Auto Strum (press a fret on time
  and the note plays), whammy on the right stick, or strum with the D-pad yourself.
- **Your own button layout.** In the game's own menu, choose a fret (or Overdrive) and press the button you want
  for it: face buttons, shoulder buttons, triggers or the D-pad's sides.
- **HD Rumble.** A light tick when you hit a note, a duller double buzz when you press wrong, subtle by default,
  with its strength from 20 % to 100 % or off. On Joy-Con and the Pro Controller.
- **A Settings menu in the game's main menu**, in the game's own style and its five languages: frame rate, 3D
  resolution, brightness, volume, language, player name (with the Switch's keyboard) and controls.
- **Menus without the online features.** The Xbox LIVE parts, leaderboards and the Music Store are taken out
  and the rest of each menu closes up.
- **In your language.** The game's text in English, French, German, Spanish or Italian, following the Switch's
  language, and your Switch profile's name as the player name.
- **Shaders kept between sessions**, prepared before the game starts, so venues don't stutter after the first time.
- **Your copy in the form you have it:** the disc's files, a disc image (whole, trimmed or split into parts for a
  FAT32 card) or a Games on Demand package.
- **Installed from your phone.** The [installer page](https://santibros.github.io/Pepperland-NX/) unlocks the port
  with your own game in your browser and gives you the SD card folder, for the newest version or an earlier one,
  with the icon you like: the port's Sunburst or Flower, your game's own dashboard icon or art (read from your
  copy, like the port itself), or a picture of your own.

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
   game (its `default.xex` with `nxeart` next to it, or the disc image with all its parts if it is split), choose
   the icon (Sunburst, Flower, the game's own icon or art, or a picture of your own), leave the newest version picked
   and download **`Pepperland-SD.zip`**. Your game is not uploaded anywhere: the page unlocks the port with it in your
   browser.
3. **Copy to the SD card.** Extract the zip to the root of the SD card (it makes `switch/tbrb-nx/`), then put your
   game in `switch/tbrb-nx/game/`:

   | Your game as | What goes in `game/` |
   | --- | --- |
   | The disc's files | `default.xex`, `charnames.zbm` and the `gen` folder (also fine one folder down) |
   | A disc image | one `.iso` (a whole disc image or a trimmed XISO) |
   | A split image | `game.iso.001`, `game.iso.002`, … (as 7-Zip splits a file) |
   | Games on Demand | the `454108B1` folder (`454108B1/00007000/…`) |

4. **Play.** Hold **R** while you start any game to open the Homebrew Menu, then choose **Pepperland**. Not from
   the Album: it doesn't have enough memory.

The first time a venue appears, its shaders are made while it plays, so it can stutter once. They are saved, and
from then on prepared before the game's first frame.

### Updating

Make the new version's zip on the installer page with **"I am updating: keep my settings"** ticked, and extract it
over the old folder. Your game, settings (`tbrb.toml`), saves and saved shaders stay.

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

In menus, **A** selects and **B** goes back. Change the layout, map each fret and Overdrive to the button you want,
or turn Auto Strum off in **SETTINGS > CONTROLS**. With Auto Strum off, hold the frets and strum with the D-pad, as
Rock Band is played on a guitar controller.

## Settings

**In the game:** **SETTINGS** in the main menu, after OPTIONS. Frame rate, 3D resolution, brightness, volume,
language, player name and **CONTROLS**: layout, button mapping, Auto Strum, **Vibration** (on or off) and
**Vibration Strength** (20 % to 100 %, 40 % by default; changing it gives a short buzz at the new strength). A choice
is saved in `tbrb.toml` at once.

**Vibration** works on Joy-Con (attached or detached) and the Pro Controller. A Switch Lite's own controls have no
rumble motors, so on a Lite it needs a paired Pro Controller or Joy-Con.

**All the settings:** hold **L + R** (or **Minus + Plus**) and press **D-pad right**. The port's own options are
under **TBRB**: controls, gameplay, picture and performance. Every setting is also in `tbrb.toml`, next to
`tbrb.nro`, with a note on each.

## Clocks

The port never changes the console's clocks. If songs run slow, raise them yourself with a clock tool such as
sys-clk or hoc-clk (at your own risk):

| | CPU | GPU | Memory |
|---|---|---|---|
| **To try first** | **1428 MHz** | **614.4 MHz** | **leave it at the default** |
| If that is not enough | 1581 MHz, then 1785 MHz | 614.4 MHz | leave it at the default |

Never raise the memory clock: on a Switch Lite that crashed the system's clock service in testing. More in
[docs/PERFORMANCE.md](docs/PERFORMANCE.md).

## Status

1.0.0 is the first public release. It was developed on a Switch Lite (Mariko, Atmosphère 1.11.2, firmware 22.5.0),
with each change also checked on a PC build of the same port.

- **Help wanted:** how it runs on your console (model, docked or handheld, the clocks you use), with the newest
  files from `switch/tbrb-nx/logs/`, in an [issue](../../issues/new/choose).
- How HD Rumble feels on Joy-Con and the Pro Controller, and button mapping on detached Joy-Con, are new in 1.0.0:
  reports are welcome.
- Only the Xbox 360 World edition is supported, and only offline: there are no online features.

## FAQ

**Where do I get the game?** From your own disc or your own Games on Demand purchase. This project can't help you
get it otherwise.

**The installer page says my game is not the supported one.** The port is made for one release of the game's
program (`default.xex`, SHA-256 above). Another release would need its own port.

**Can the icon be the game's own?** Yes: choose **Game icon** or **Game art** on the installer page. They are the
Xbox 360 dashboard's icon and art, read from your own copy (its `nxeart` file, on the disc and next to
`default.xex`), so the repository holds no art from the game. Or choose a picture of your own.

**Can I share my `tbrb.nro`?** No: it is made from your copy of the game. Point people to the installer page.

**Can I use a guitar controller?** The port is made for the Switch's own controllers (Joy-Con and the Pro
Controller); other controllers are untested.

## Building from source

See [docs/BUILDING.md](docs/BUILDING.md). You need your own `default.xex`; the translated code is made on your
computer and stays there. The icon is a build option: `-DTBRB_ICON=switch/icons/flower.jpg`, your game's own
(`tools/game_icon.py` makes it from your `nxeart`), or any 256×256 JPEG of your own.

## Support

If you enjoy the port, you can support it on [Ko-fi](https://ko-fi.com/santibros).

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/santibros)

## Credits

Pepperland is built on the work of many people. [NOTICE](NOTICE) lists every project and license involved, among
them:

- the [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) and [Xenia](https://github.com/xenia-project/xenia);
- project8-sw, gh3-nx and nfsmw-nx, the Switch ports whose native renderer and Horizon layer this port builds on, and
  F.E.A.R. NX, NFS Carbon NX, Max Payne 3 NX and Gears of War 2 NX;
- [Mesa](https://www.mesa3d.org/) NVK for the Switch (mesa-switch), libnx and devkitPro;
- the Linux and PC ports of the game (magical-mystery-recomp, thebeatlesrockband-pcport), for what they found about
  the game.

## License

GPL-3.0-or-later (see [LICENSE](LICENSE)); third-party parts keep their own licenses (see [NOTICE](NOTICE)).

## Disclaimer

Pepperland is an unofficial fan project, not affiliated with or endorsed by Harmonix, MTV Games, Apple Corps,
Microsoft or Nintendo. *The Beatles: Rock Band* and related names and marks belong to their owners. Nintendo Switch
is a trademark of Nintendo. No game content is included or distributed.
