#!/usr/bin/env bash
# make_release.sh: the files of a GitHub release, in out/release/. Run it on a clean checkout of the
# commit to be tagged v<VERSION>.
#
#   bash tools/make_release.sh source               Pepperland-NX-<v>-source.zip: the repository at HEAD
#   bash tools/make_release.sh lock <default.xex>   Pepperland-NX-<v>.nro.locked (build/switch/tbrb.nro) and
#                                                   Pepperland-NX-<v>.elf.locked (build/switch/tbrb, the ELF with
#                                                   symbols, for crash reports), locked with the game
#                                                   (tools/lock_nro.py)
#
# The release carries those three files and SHA256SUMS.txt only. The installer page's workflow
# (.github/workflows/installer-page.yml) then publishes the locked port on the page, where each player
# unlocks it with their own game. The unlocked .nro is never published: it is made from the game.
set -euo pipefail
R=$(cd "$(dirname "$0")/.." && pwd)
cd "$R"
V=$(tr -d ' \r\n' < VERSION)
mkdir -p out/release
case "${1:-}" in
source)
    [ -z "$(git status --porcelain --untracked-files=no)" ] || { echo "commit your changes first"; exit 1; }
    Z="out/release/Pepperland-NX-$V-source.zip"
    rm -f "$Z"
    git archive --format=zip --prefix="Pepperland-NX-$V/" -o "$Z" HEAD
    LIST=$(unzip -Z1 "$Z")
    BAD='\.(xex|nro|locked|elf|iso|ark|hdr|milo_xbox|dtb|mogg|zbm)$|(^|/)nxeart$|^[^/]*/(generated|build|out|logs)/'
    if grep -qiE "$BAD" <<< "$LIST"; then
        echo "$Z holds a game file or a build of one: not releasing it"
        grep -iE "$BAD" <<< "$LIST" | head
        rm -f "$Z"
        exit 1
    fi
    echo "$Z: $(grep -vc '/$' <<< "$LIST") files, $(du -h "$Z" | cut -f1)"
    ;;
lock)
    XEX=${2:?usage: make_release.sh lock <default.xex>}
    NRO=build/switch/tbrb.nro
    [ -f "$NRO" ] || { echo "no $NRO: build it first (docs/BUILDING.md)"; exit 1; }
    # the .nro must be this version's build
    python3 - "$NRO" "$V" <<'PY'
import struct, sys
d = open(sys.argv[1], 'rb').read()
a = struct.unpack_from('<I', d, 0x18)[0]
off, size = struct.unpack_from('<2Q', d, a + 24)
nacp = d[a + off:a + off + size]
version = nacp[0x3060:0x3070].split(b'\0')[0].decode()
if version != sys.argv[2]:
    sys.exit('%s is version %s, not %s: build it again' % (sys.argv[1], version, sys.argv[2]))
PY
    # no detached threads: libnx has no pthread_detach, and a detached std::thread ends the game
    [ -f build/switch/tbrb ] && bash tools/check_switch_threads.sh build/switch/tbrb
    python3 tools/lock_nro.py lock "$NRO" "$XEX" "out/release/Pepperland-NX-$V.nro.locked"
    [ -f build/switch/tbrb ] && python3 tools/lock_nro.py lock build/switch/tbrb "$XEX" "out/release/Pepperland-NX-$V.elf.locked"
    ;;
*)
    sed -n '2,15p' "$0"
    exit 1
    ;;
esac
(cd out/release && sha256sum Pepperland-NX-$V* | grep -v SHA256SUMS > SHA256SUMS.txt && cat SHA256SUMS.txt)
