# Building Pepperland NX

The NRO is made on a Linux PC in three steps: translate your own `default.xex` to C++ (the code
generator of the ReXGlue SDK), then cross-compile that code together with the port and the SDK for
the Switch. The translated code is your game's code: keep it to yourself, and never publish it or an
NRO built from it.

## What you need

- A Linux PC (the steps below were run on Ubuntu 24.04), CMake 3.25 or newer, Ninja, Python 3,
  Git and Clang 20 or newer (for the host tools, which use C++23's `std::expected`: on Ubuntu 24.04
  Clang 18 doesn't offer it).
- devkitPro's devkitA64 and libnx (`dkp-pacman -S switch-dev`) and zlib (`dkp-pacman -S
  switch-zlib`; Mesa needs it too). 1.1.0 was built with all of it built from source on a plain
  Linux machine: `tools/build-toolchain-from-source.sh` (GCC 16.1, binutils 2.46, newlib, libnx
  4.12.0, zlib 1.3.1, devkitPro's rules and tools; the sources and versions are in the script). For
  the PC test build, zlib's headers (`zlib1g-dev` on Ubuntu).
- The ReXGlue SDK at commit `f5337cdc` with this port's changes:

  ```sh
  git clone https://github.com/rexglue/rexglue-sdk sdk
  cd sdk && git checkout f5337cdc && git apply ../pepperland/patches/sdk-rexglue-f5337cdc.diff
  ```

- Mesa's NVK for the Switch: [mesa-switch](https://github.com/danfromtico/mesa-switch) at commit
  `d4a00ea0ab3` with `patches/mesa-switch-d4a00ea0ab3.diff`, built with that tree's own Switch build
  script into a folder with `lib/libvulkan.a` (the "Mesa Horizon SDK"). Without its Docker image,
  `tools/build-mesa-switch.sh` does the same on a plain Linux machine (what it needs is in the
  script, including Rust's aarch64 standard library built from source).
- Your extracted game: `default.xex` (the code generator only reads this one), from *The Beatles:
  Rock Band (World) (En,Fr,De,Es,It)*, SHA-256 `a47cbafb...898b`.

## 1. The code generator

Build the SDK's host tool `rexglue`:

```sh
cmake -G Ninja -S sdk -B sdk/build-host -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
ninja -C sdk/build-host rexglue
```

## 2. Translate default.xex

`config/tbrb_manifest.toml` looks for the game in a folder named `game` next to the repository
folder (`../game/default.xex` seen from the repository). Put your `default.xex` there, or change
`game_root` and `file_path` in the manifest. Then, from the repository folder:

```sh
../sdk/out/linux-amd64/rexglue codegen config/tbrb_manifest.toml
python3 -I tools/patch_generated.py generated/default
```

This writes `generated/default/`, about 140 MB of C++. It is ignored by Git and must stay that way.

## 3. Build the NRO

```sh
cmake -G Ninja -S . -B build/switch -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_TOOLCHAIN_FILE=cmake/switch-rexglue-gcc.cmake \
      -DREXSDK_DIR=$PWD/../sdk -DREXGLUE_SWITCH_NVK_SDK=/path/to/mesa-horizon-sdk
ninja -C build/switch
```

The result is `build/switch/tbrb.nro`. A full build takes a long time (the translated code alone is
about 130 large files); later builds only recompile what changed.

The name and author shown in the Homebrew Menu are set in `CMakeLists.txt` (`TBRB_APP_NAME`,
`TBRB_APP_AUTHOR`) or at configure time with `-DTBRB_APP_NAME=...`. Nothing on the SD card depends
on them.

The icon is `switch/icons/sunburst.jpg` unless you choose another at configure time:
`-DTBRB_ICON=$PWD/switch/icons/flower.jpg`, or a picture of your own as a 256x256 baseline JPEG of
at most 128 KiB (the HOME Menu's limit). The two icons are drawn by `tools/art/make_icons.py`
from SVG (sources in `tools/art/icons/`; it needs Playwright and Pillow to render them).

For your game's own icon, the Xbox 360 dashboard icon or art from the `nxeart` file next to your
`default.xex` (Pillow needed: `pip install pillow`):

```sh
python3 tools/game_icon.py icon ../game/nxeart build/game-icon.jpg   # or: art ... build/game-art.jpg
cmake ... -DTBRB_ICON=$PWD/build/game-icon.jpg
```

Like the translated code, it is made from your game: it stays in `build/`, out of Git.

The version is the `VERSION` file's.

## Install

Copy `build/switch/tbrb.nro` and `switch/tbrb.toml` to `sdmc:/switch/tbrb-nx/`, and your game to
`sdmc:/switch/tbrb-nx/game/` (see the README for the forms it can take).

## Making a release

For the maintainer. On a clean checkout of the commit to be released:

1. Set `VERSION`, add the version to `CHANGELOG.md` and to `installer/versions.json` (its date,
   title and main changes in English and Spanish, shown on the installer page), and build the NRO.
2. `bash tools/make_release.sh source` makes `out/release/Pepperland-NX-<version>-source.zip` and
   refuses it if a game file or a build got in.
3. `bash tools/make_release.sh lock /path/to/default.xex` makes
   `out/release/Pepperland-NX-<version>.nro.locked`: the NRO, compressed and encrypted with a key that
   comes from the game's `default.xex` (`tools/lock_nro.py`). Only someone with the game can open it.
4. Tag the commit `v<version>` and publish a GitHub release with those two files, and say in its
   description which file players download (none: they use the installer page).
5. The **Installer page** workflow then publishes the page with every release's locked port. Once,
   before the first release: Settings > Pages > Source: **GitHub Actions**.

The in-game update looks for assets named exactly `Pepperland-NX-<version>.nro.locked` in the
repository's releases, newest version first, so keep that name. Its own parts are tested on a computer
with `bash tools/test_update.sh /path/to/default.xex build/switch/tbrb.nro` (OpenSSL needed).

libnx has no `pthread_detach` (it answers ENOSYS), so a detached `std::thread` throws on the Switch
and ends the game; the port never detaches a thread. `bash tools/check_switch_threads.sh
build/switch/tbrb` checks the Switch executable for it (`make_release.sh lock` runs it), and the PC
test build answers `pthread_detach` like libnx when run with `TBRB_TEST_SWITCH_LIMITS=1`.

Never attach the unlocked `tbrb.nro`. To try the page before a release:
`python3 tools/make_installer_site.py --local <version>=out/release/Pepperland-NX-<version>.nro.locked`
makes it in `out/site/`; serve that folder (`python3 -m http.server -d out/site`) and open it.

## PC test build

The same sources build for Linux (Clang, a Vulkan driver such as lavapipe), which is how changes are
tested before they reach the console:

```sh
cmake -G Ninja -S . -B build/linux -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DREXSDK_DIR=$PWD/../sdk
ninja -C build/linux
build/linux/tbrb --game_data_root=/path/to/your/game --user_data_root=/path/to/user-data
```

With `REX_TEST_AUDIO_CAPTURE=/path/file` set, the PC build also writes the sound it sends out
(32-bit float samples, interleaved, after the volume) to that file, to measure levels.

`tools/checks/` holds small host checks of parts of the port (frame pacing, the venue rule, the
asynchronous log, player names, reading game images, the game menus' changes: the Settings menu,
the online features taken out, the vocals intro's picture, the three/four CPU core rule); each file
says how to build it.
