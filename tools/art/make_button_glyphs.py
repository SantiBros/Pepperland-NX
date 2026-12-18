#!/usr/bin/env python3
"""make_button_glyphs.py: the Switch button pictures the game's own prompts show (1.1.0).

    pip install cairocffi
    python3 tools/art/make_button_glyphs.py [--preview sheet.png]

The game draws its button prompts (the bar at the bottom of the menus: "(A) Select  (B) Back", and
a few texts) with a font whose letters are pictures: glossy round Xbox 360 buttons and the guitar's
and drums' coloured frets and pads. The port redraws those pictures in memory as the game loads them
(src/tbrb_menu_patch.cpp, SwitchButtonGlyphs) with the Switch button each prompt means in the
controls chosen in Settings. The pictures come from here.

They are drawn to sit with the game's own: a domed, glossy button with a dark outline, a light rim,
a highlight on top and a soft shadow under it, and a bold dark letter, as the game's prompts have.
Each picture is three layers so the port can colour it for what it stands for (the game's colour
language: green selects, red goes back, the fret and pad colours):
  under   the shadow, the outline and the rim (never coloured)
  body    the button's face in light grey shades, coloured by the port (multiplied)
  over    the highlight and the letter or symbol (never coloured)
Original drawings, no Nintendo or Microsoft art. Letters in DejaVu Sans Bold (free licence; only
the rendered shapes are kept).

Writes src/switch_button_glyphs.h: 85x85 RGBA layers (the game's cell size), deflated, as C arrays.
Run it again after changing a drawing and commit the header.
"""
import math
import os
import sys
import zlib

import cairocffi as cairo

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(R, "src", "switch_button_glyphs.h")
SIZE = 85
FONT = "DejaVu Sans"

OUTLINE = (0.10, 0.07, 0.09)   # the game's dark ink
RIM = (0.97, 0.95, 0.90)       # a warm white
LETTER = (0.10, 0.07, 0.09)

# The colours the port uses (also written to the header): the game's own colour language.
TINTS = {
    "green": (0x3E, 0xB2, 0x3A), "red": (0xDB, 0x2E, 0x2A), "yellow": (0xF6, 0xC9, 0x1E),
    "blue": (0x2F, 0x72, 0xDE), "orange": (0xF2, 0x84, 0x1C), "cream": (0xF1, 0xE7, 0xCF),
}


# ---- shapes -------------------------------------------------------------------------------------

def circle_path(cr, cx, cy, r):
    cr.new_path()
    cr.arc(cx, cy, r, 0, 2 * math.pi)
    cr.close_path()


def pill_path(cr, cx, cy, w, h):
    r = h / 2
    x0, x1 = cx - w / 2 + r, cx + w / 2 - r
    cr.new_path()
    cr.arc(x1, cy, r, -math.pi / 2, math.pi / 2)
    cr.arc(x0, cy, r, math.pi / 2, 3 * math.pi / 2)
    cr.close_path()


class Shape:
    """A button outline: a circle or a pill, centred in the cell (a little high, for the shadow)."""

    def __init__(self, kind, w, h):
        self.kind, self.w, self.h = kind, w, h
        self.cx, self.cy = SIZE / 2, SIZE / 2 - 1.5

    def path(self, cr, inset=0.0, dx=0.0, dy=0.0):
        if self.kind == "circle":
            circle_path(cr, self.cx + dx, self.cy + dy, self.w / 2 - inset)
        else:
            pill_path(cr, self.cx + dx, self.cy + dy, self.w - 2 * inset, self.h - 2 * inset)


def draw_under(cr, s):
    # soft shadow below and to the right
    for i, a in enumerate((0.10, 0.10, 0.12, 0.14)):
        s.path(cr, inset=-1.5 + i * 0.9, dx=1.5, dy=3.2)
        cr.set_source_rgba(0, 0, 0, a)
        cr.fill()
    # outline, then the light rim
    s.path(cr)
    cr.set_source_rgb(*OUTLINE)
    cr.fill()
    s.path(cr, inset=2.6)
    cr.set_source_rgb(*RIM)
    cr.fill()
    # the rim's own shading: darker at the bottom
    s.path(cr, inset=2.6)
    g = cairo.LinearGradient(0, s.cy - s.h / 2, 0, s.cy + s.h / 2)
    g.add_color_stop_rgba(0.0, 1, 1, 1, 0.0)
    g.add_color_stop_rgba(1.0, 0.35, 0.30, 0.25, 0.45)
    cr.set_source(g)
    cr.fill()


def draw_body(cr, s):
    # the face: a dome, light at the top left, darker at the bottom right (grey, coloured later)
    s.path(cr, inset=6.0)
    g = cairo.RadialGradient(s.cx - s.w * 0.16, s.cy - s.h * 0.22, 2,
                             s.cx, s.cy, max(s.w, s.h) * 0.62)
    g.add_color_stop_rgb(0.0, 1.0, 1.0, 1.0)
    g.add_color_stop_rgb(0.55, 0.86, 0.86, 0.86)
    g.add_color_stop_rgb(1.0, 0.58, 0.58, 0.58)
    cr.set_source(g)
    cr.fill()
    # a thin dark line inside the rim
    s.path(cr, inset=6.0)
    cr.set_line_width(1.4)
    cr.set_source_rgba(0, 0, 0, 0.30)
    cr.stroke()


def draw_highlight(cr, s):
    # the gloss: a soft white band over the top of the face
    cr.save()
    s.path(cr, inset=7.5)
    cr.clip()
    top = s.cy - s.h / 2 + 7.5
    cr.new_path()
    cr.save()
    cr.translate(s.cx, top + s.h * 0.20)
    cr.scale(s.w * 0.40, s.h * 0.24)
    cr.arc(0, 0, 1, 0, 2 * math.pi)
    cr.restore()
    g = cairo.LinearGradient(0, top, 0, top + s.h * 0.45)
    g.add_color_stop_rgba(0.0, 1, 1, 1, 0.75)
    g.add_color_stop_rgba(1.0, 1, 1, 1, 0.0)
    cr.set_source(g)
    cr.fill()
    cr.restore()


def letter(cr, s, text, size, dy=0.0):
    cr.select_font_face(FONT, cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
    cr.set_font_size(size)
    xb, yb, w, h, _, _ = cr.text_extents(text)
    x = s.cx - w / 2 - xb
    y = s.cy - h / 2 - yb + dy
    # a light edge under the letter, as if pressed into the button
    cr.move_to(x + 0.8, y + 1.2)
    cr.text_path(text)
    cr.set_source_rgba(1, 1, 1, 0.55)
    cr.fill()
    cr.move_to(x, y)
    cr.text_path(text)
    cr.set_source_rgb(*LETTER)
    cr.fill()


def symbol_plus_minus(cr, s, plus):
    t = 7.0
    L = 30.0
    bars = [(L, t), (t, L)] if plus else [(L, t)]
    for (w, h) in bars:
        cr.rectangle(s.cx - w / 2 + 0.8, s.cy - h / 2 + 1.2, w, h)
        cr.set_source_rgba(1, 1, 1, 0.55)
        cr.fill()
    for (w, h) in bars:
        cr.rectangle(s.cx - w / 2, s.cy - h / 2, w, h)
        cr.set_source_rgb(*LETTER)
        cr.fill()


def symbol_dpad(cr, s, direction):
    angle = {"Up": -math.pi / 2, "Down": math.pi / 2, "Left": math.pi, "Right": 0.0}[direction]
    # the cross, faint, and the pressed arm as a dark arrow
    cr.set_source_rgba(*LETTER, 0.28)
    cr.rectangle(s.cx - 8, s.cy - 24, 16, 48)
    cr.rectangle(s.cx - 24, s.cy - 8, 48, 16)
    cr.fill()
    cr.save()
    cr.translate(s.cx, s.cy)
    cr.rotate(angle)
    cr.move_to(26, 0)
    cr.line_to(6, -13)
    cr.line_to(6, 13)
    cr.close_path()
    cr.set_source_rgb(*LETTER)
    cr.fill()
    cr.restore()


def symbol_stick(cr, s, text):
    # the stick: a dished cap, four small arrows for its directions, its letter on the cap
    circle_path(cr, s.cx, s.cy + 1, 19)
    g = cairo.RadialGradient(s.cx + 4, s.cy + 6, 2, s.cx, s.cy, 21)
    g.add_color_stop_rgba(0.0, 0, 0, 0, 0.05)
    g.add_color_stop_rgba(1.0, 0, 0, 0, 0.30)
    cr.set_source(g)
    cr.fill()
    cr.set_source_rgba(*LETTER, 0.80)
    for k in range(4):
        cr.save()
        cr.translate(s.cx, s.cy)
        cr.rotate(k * math.pi / 2)
        cr.move_to(31, 0)
        cr.line_to(25, -5)
        cr.line_to(25, 5)
        cr.close_path()
        cr.fill()
        cr.restore()
    letter(cr, s, text, 26)


# ---- the glyphs ---------------------------------------------------------------------------------

def face(text):
    return Shape("circle", 78, 78), lambda cr, s: letter(cr, s, text, 46)


def shoulder(text):
    wide = len(text) > 1
    return Shape("pill", 82 if wide else 74, 50), lambda cr, s: letter(cr, s, text, 31 if wide else 36)


GLYPHS = [
    ("A",) + face("A"), ("B",) + face("B"), ("X",) + face("X"), ("Y",) + face("Y"),
    ("L",) + shoulder("L"), ("R",) + shoulder("R"), ("ZL",) + shoulder("ZL"), ("ZR",) + shoulder("ZR"),
    ("Plus", Shape("circle", 72, 72), lambda cr, s: symbol_plus_minus(cr, s, True)),
    ("Minus", Shape("circle", 72, 72), lambda cr, s: symbol_plus_minus(cr, s, False)),
    ("Up", Shape("circle", 78, 78), lambda cr, s: symbol_dpad(cr, s, "Up")),
    ("Down", Shape("circle", 78, 78), lambda cr, s: symbol_dpad(cr, s, "Down")),
    ("Left", Shape("circle", 78, 78), lambda cr, s: symbol_dpad(cr, s, "Left")),
    ("Right", Shape("circle", 78, 78), lambda cr, s: symbol_dpad(cr, s, "Right")),
    ("LStick", Shape("circle", 78, 78), lambda cr, s: symbol_stick(cr, s, "L")),
    ("RStick", Shape("circle", 78, 78), lambda cr, s: symbol_stick(cr, s, "R")),
]


def render_layer(fn):
    surface = cairo.ImageSurface(cairo.FORMAT_ARGB32, SIZE, SIZE)
    cr = cairo.Context(surface)
    cr.set_antialias(cairo.ANTIALIAS_BEST)
    fn(cr)
    surface.flush()
    data = bytes(surface.get_data())
    stride = surface.get_stride()
    out = bytearray()
    for y in range(SIZE):
        row = data[y * stride:y * stride + SIZE * 4]
        for x in range(SIZE):
            b, g, r, a = row[4 * x:4 * x + 4]  # premultiplied BGRA (little-endian ARGB32)
            if a:
                r, g, b = (min(255, (v * 255 + a // 2) // a) for v in (r, g, b))
            out += bytes((r, g, b, a))
    return bytes(out)


def layers(shape, mark):
    under = render_layer(lambda cr: draw_under(cr, shape))
    body = render_layer(lambda cr: draw_body(cr, shape))
    over = render_layer(lambda cr: (draw_highlight(cr, shape), mark(cr, shape)))
    return under, body, over


def compose(under, body, over, tint):
    """What the port does (SwitchButtonGlyphs): body multiplied by the tint, layers over each other."""
    out = bytearray(SIZE * SIZE * 4)
    for i in range(SIZE * SIZE):
        acc = [0.0, 0.0, 0.0, 0.0]  # premultiplied
        for layer, t in ((under, None), (body, tint), (over, None)):
            r, g, b, a = layer[4 * i:4 * i + 4]
            if t:
                r, g, b = r * t[0] // 255, g * t[1] // 255, b * t[2] // 255
            af = a / 255.0
            acc = [c * af + acc[k] * (1 - af) for k, c in enumerate((r, g, b))] + [af + acc[3] * (1 - af)]
        a = acc[3]
        out[4 * i:4 * i + 4] = bytes((int(acc[0] / a + 0.5) if a else 0, int(acc[1] / a + 0.5) if a else 0,
                                      int(acc[2] / a + 0.5) if a else 0, int(a * 255 + 0.5)))
    return bytes(out)


def c_array(name, data):
    body = ", ".join("0x%02x" % b for b in data)
    lines, line = [], "   "
    for part in body.split(", "):
        if len(line) + len(part) + 2 > 100:
            lines.append(line.rstrip())
            line = "   "
        line += " " + part + ","
    lines.append(line.rstrip())
    return ["inline constexpr uint8_t %s[] = {" % name] + lines + ["};"]


def main():
    preview = sys.argv[sys.argv.index("--preview") + 1] if "--preview" in sys.argv else None
    lines = [
        "// Generated by tools/art/make_button_glyphs.py: the Switch button pictures for the game's",
        "// prompts (original drawings). Each glyph is three 85x85 RGBA layers (not premultiplied),",
        "// deflated together (zlib): under, body (multiplied by the tint), over.",
        "#pragma once",
        "",
        "#include <cstddef>",
        "#include <cstdint>",
        "",
        "namespace tbrb::glyphs {",
        "",
        "constexpr int kSize = %d;" % SIZE,
        "",
        "struct Glyph {",
        "  const char* name;  // as the tbrb_map_* settings name the buttons",
        "  const uint8_t* data;",
        "  size_t size;",
        "};",
        "",
        "struct Tint {",
        "  const char* name;",
        "  uint8_t r, g, b;",
        "};",
        "",
        "inline constexpr Tint kTints[] = {",
    ]
    for name, (r, g, b) in TINTS.items():
        lines.append('    {"%s", 0x%02X, 0x%02X, 0x%02X},' % (name, r, g, b))
    lines += ["};", ""]
    entries = []
    rendered = {}
    for name, shape, mark in GLYPHS:
        under, body, over = layers(shape, mark)
        rendered[name] = (under, body, over)
        lines += c_array("kGlyph" + name, zlib.compress(under + body + over, 9))
        entries.append('    {"%s", kGlyph%s, sizeof(kGlyph%s)},' % (name, name, name))
    lines += ["", "inline constexpr Glyph kGlyphs[] = {"] + entries + ["};", "", "}  // namespace tbrb::glyphs"]
    with open(OUT, "w") as f:
        f.write("\n".join(lines) + "\n")
    print("wrote", OUT, os.path.getsize(OUT), "bytes")

    if preview:
        from PIL import Image
        shown = [("A", "green"), ("B", "red"), ("X", "blue"), ("Y", "yellow"), ("Plus", "cream"),
                 ("Minus", "cream"), ("L", "cream"), ("R", "yellow"), ("ZL", "green"), ("ZR", "blue"),
                 ("B", "orange"), ("RStick", "cream"), ("Up", "cream"), ("Down", "cream"), ("LStick", "cream"),
                 ("ZR", "cream")]
        cols = 8
        sheet = Image.new("RGBA", (cols * (SIZE + 10) + 10, 2 * (SIZE + 10) + 10), (58, 32, 66, 255))
        for i, (name, tint) in enumerate(shown):
            im = Image.frombytes("RGBA", (SIZE, SIZE), compose(*rendered[name], TINTS[tint]))
            sheet.alpha_composite(im, (10 + (i % cols) * (SIZE + 10), 10 + (i // cols) * (SIZE + 10)))
        sheet.save(preview)
        print("preview", preview)


if __name__ == "__main__":
    main()
