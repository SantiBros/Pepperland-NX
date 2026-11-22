#!/usr/bin/env python3
"""game_icon.py: an icon for your own build, from your own copy of the game: its Xbox 360 dashboard icon
or dashboard art, both in the game's nxeart file (next to default.xex). Nothing of it is in this
repository; like the translated code, the icon you make from it stays on your computer.

    python3 tools/game_icon.py icon /path/to/game/nxeart build/game-icon.jpg
    python3 tools/game_icon.py art  /path/to/game/nxeart build/game-art.jpg
    cmake ... -DTBRB_ICON=$PWD/build/game-icon.jpg

icon: the 64x64 dashboard icon, scaled to 256x256. art: the dashboard art (nxeslot.jpg) whole, on a
blurred copy of itself. Both are 256x256 baseline JPEGs of at most 128 KiB, what the HOME Menu,
hbmenu and Sphaira take; the installer page makes the same two. Needs Pillow (pip install pillow).
"""
import io
import struct
import sys

from PIL import Image, ImageEnhance, ImageFilter


def stfs(d):
    """the title icon (PNG bytes) and nxeslot.jpg of an STFS package (CON, LIVE or PIRS)"""
    if d[:4] not in (b"CON ", b"LIVE", b"PIRS"):
        sys.exit("not an nxeart file (an Xbox 360 STFS package)")
    be = lambda o: struct.unpack_from(">I", d, o)[0]
    icon = d[0x571A:0x571A + be(0x1716)] or d[0x171A:0x171A + be(0x1712)]
    first = (be(0x340) + 0xFFF) & ~0xFFF
    sex = (~d[0x37B]) & 1

    def block(b):
        r = (((b + 0xAA) // 0xAA) << sex) + b
        if b < 0xAA:
            return r
        if b < 0x70E4:
            return r + (((b + 0x70E4) // 0x70E4) << sex)
        return (1 << sex) + r + (((b + 0x70E4) // 0x70E4) << sex)

    def read(start, count, size):
        return b"".join(d[block(start + i) * 0x1000 + first:][:0x1000] for i in range(count))[:size]

    count = struct.unpack_from("<H", d, 0x37C)[0]
    table = read(int.from_bytes(d[0x37E:0x381], "little"), count, count * 0x1000)
    art = None
    for e in range(0, len(table) - 0x3F, 0x40):
        flags = table[e + 0x28]
        n = flags & 0x3F
        if not n:
            break
        if table[e:e + n].lower() == b"nxeslot.jpg" and flags & 0x40:
            art = read(int.from_bytes(table[e + 0x2F:e + 0x32], "little"),
                       int.from_bytes(table[e + 0x29:e + 0x2C], "little"),
                       struct.unpack_from(">I", table, e + 0x34)[0])
    return icon, art


def main():
    if len(sys.argv) != 4 or sys.argv[1] not in ("icon", "art"):
        sys.exit(__doc__)
    icon, art = stfs(open(sys.argv[2], "rb").read())
    if sys.argv[1] == "icon":
        if not icon:
            sys.exit("this nxeart has no dashboard icon")
        out = Image.open(io.BytesIO(icon)).convert("RGB").resize((256, 256), Image.BICUBIC)
    else:
        if not art:
            sys.exit("this nxeart has no dashboard art")
        im = Image.open(io.BytesIO(art)).convert("RGB")
        s = min(im.size)
        back = im.crop(((im.width - s) // 2, (im.height - s) // 2, (im.width + s) // 2, (im.height + s) // 2))
        back = back.resize((288, 288), Image.LANCZOS).filter(ImageFilter.GaussianBlur(10))
        out = ImageEnhance.Brightness(back).enhance(0.7).crop((16, 16, 272, 272))
        h = round(256 * im.height / im.width)
        out.paste(im.resize((256, h), Image.LANCZOS), (0, (256 - h) // 2))
    for q in (92, 85, 75, 60):
        buf = io.BytesIO()
        out.save(buf, "JPEG", quality=q, subsampling=0, progressive=False, optimize=True)
        if buf.tell() <= 0x20000:
            open(sys.argv[3], "wb").write(buf.getvalue())
            print("%s: 256x256, %d bytes, from your game's dashboard %s" % (sys.argv[3], buf.tell(), sys.argv[1]))
            return
    sys.exit("could not make the icon small enough")


if __name__ == "__main__":
    main()
