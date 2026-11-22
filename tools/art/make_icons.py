#!/usr/bin/env python3
"""make_icons.py: the port's own icons and the GitHub page's banner, drawn here as SVG: a 1960s TV
stage in black and white ("Sunburst") and 1967 flower power with a vinyl record ("Flower"). Original
designs: no game art, and no likeness, logo or album art of the band.

    python3 tools/art/make_icons.py

Writes the SVG sources to tools/art/icons/ (edit them here), renders them in headless Chrome
(Playwright: pip install playwright pillow) at 1024x1024 and scales them down with a Lanczos filter:
switch/icons/*.jpg for the .nro (256x256 baseline JPEG of at most 128 KiB, what the HOME Menu's
forwarders, hbmenu and Sphaira show) and docs/images/icons/*.png.
Fonts: tools/art/fonts/ (Shrikhand and Monoton, SIL Open Font License).
"""
import base64
import math
import os
import random

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
ART = os.path.join(R, "tools", "art")
INK = "#24081c"  # the outline colour of everything, poster style


def n(v):
    return ("%.1f" % v).rstrip("0").rstrip(".")


def svg(w, h, body, defs=""):
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">\n'
            "<defs>%s</defs>\n%s\n</svg>\n" % (w, h, w, h, defs, body))


# ---- pieces ------------------------------------------------------------------------------------

def rays(cx, cy, count, r, fill, opacity):
    out = []
    for k in range(count):
        a0, a1 = 2 * math.pi * k / count, 2 * math.pi * (k + 0.5) / count
        out.append("M%s,%s L%s,%s L%s,%s Z" % (n(cx), n(cy), n(cx + r * math.cos(a0)), n(cy + r * math.sin(a0)),
                                               n(cx + r * math.cos(a1)), n(cy + r * math.sin(a1))))
    return '<path d="%s" fill="%s" opacity="%s"/>' % (" ".join(out), fill, opacity)


def velvet(id_, x0, x1, folds, dark="#4a0612", mid="#a8122a", light="#e23a4a"):
    """a horizontal gradient that reads as the folds of a velvet curtain"""
    stops = []
    for k in range(folds):
        a, w = k / folds, 1 / folds
        stops += [(a, dark), (a + w * 0.35, mid), (a + w * 0.55, light), (a + w * 0.8, mid)]
    stops.append((1, dark))
    return ('<linearGradient id="%s" gradientUnits="userSpaceOnUse" x1="%s" y1="0" x2="%s" y2="0">%s</linearGradient>'
            % (id_, n(x0), n(x1), "".join('<stop offset="%s" stop-color="%s"/>' % (n(o), c) for o, c in stops)))


def curtain(mirror=False, w=1024, bottom=1034):
    """the left curtain (or the right, mirrored): gathered at the top, tied back, flaring to the floor"""
    body = ('<path d="M-10,-10 L238,-10 C214,170 170,380 112,560 C150,700 206,880 218,%d L-10,%d Z" '
            'fill="url(#velvet)" stroke="%s" stroke-width="8"/>' % (bottom, bottom, INK))
    for x0, x1 in ((40, 22), (95, 60), (150, 118), (196, 176)):  # fold shadows
        body += ('<path d="M%d,-10 C%d,300 %d,420 %d,560" stroke="#3a0410" stroke-width="7" fill="none" opacity=".45"/>'
                 % (x0, x0 - 10, x1 + 10, x1 - 30))
    # the gold tie-back and its tassel
    body += ('<path d="M-10,548 C40,582 90,580 128,556" stroke="%s" stroke-width="26" fill="none" stroke-linecap="round"/>'
             '<path d="M-10,548 C40,582 90,580 128,556" stroke="url(#gold)" stroke-width="16" fill="none" stroke-linecap="round"/>'
             '<circle cx="124" cy="572" r="20" fill="url(#gold)" stroke="%s" stroke-width="6"/>'
             '<path d="M108,586 L96,668 L152,668 L140,586 Z" fill="url(#gold)" stroke="%s" stroke-width="6"/>'
             % (INK, INK, INK))
    body += "".join('<line x1="%d" y1="600" x2="%d" y2="664" stroke="#8a5a00" stroke-width="3"/>' % (x, x + (x - 124) // 4)
                    for x in range(106, 146, 9))
    if mirror:
        return '<g transform="translate(%d,0) scale(-1,1)">%s</g>' % (w, body)
    return "<g>%s</g>" % body


def valance(w=1024, swags=5, depth=150, top=70):
    """the scalloped pelmet across the top, with a gold fringe"""
    step = w / swags
    edge = "M0,%d " % top + " ".join("Q%s,%d %s,%d" % (n(step * k + step / 2), top + depth, n(step * (k + 1)), top)
                                      for k in range(swags))
    shape = edge + " L%d,-10 L0,-10 Z" % (w + 10)
    return ('<path d="%s" fill="url(#velvetTop)" stroke="%s" stroke-width="8"/>'
            '<path d="%s" fill="none" stroke="url(#gold)" stroke-width="22" stroke-dasharray="5 4" transform="translate(0,12)"/>'
            '<path d="%s" fill="none" stroke="url(#gold)" stroke-width="10"/>' % (shape, INK, edge, edge)
            + "".join('<circle cx="%s" cy="%d" r="15" fill="url(#gold)" stroke="%s" stroke-width="5"/>' % (n(step * k), top + 2, INK)
                      for k in range(1, swags)))


def cymbal(cx, cy, rx, ry, tilt, stand_to):
    g = ('<line x1="%d" y1="%d" x2="%d" y2="%d" stroke="%s" stroke-width="16" stroke-linecap="round"/>'
         '<line x1="%d" y1="%d" x2="%d" y2="%d" stroke="url(#chromeV)" stroke-width="8" stroke-linecap="round"/>'
         % (cx, cy, cx, stand_to, INK, cx, cy, cx, stand_to))
    for dx in (-46, 46):  # tripod legs
        g += ('<line x1="%d" y1="%d" x2="%d" y2="%d" stroke="%s" stroke-width="14" stroke-linecap="round"/>'
              '<line x1="%d" y1="%d" x2="%d" y2="%d" stroke="url(#chromeV)" stroke-width="6" stroke-linecap="round"/>'
              % (cx, stand_to - 50, cx + dx, stand_to + 18, INK, cx, stand_to - 50, cx + dx, stand_to + 18))
    grooves = "".join('<ellipse cx="0" cy="0" rx="%s" ry="%s" fill="none" stroke="#7a4a05" stroke-width="2.5" opacity=".55"/>'
                      % (n(rx * f), n(ry * f)) for f in (0.92, 0.82, 0.72, 0.62, 0.52, 0.42, 0.33))
    g += ('<g transform="translate(%d,%d) rotate(%s)">'
          '<ellipse cx="0" cy="6" rx="%d" ry="%d" fill="%s"/>'
          '<ellipse cx="0" cy="0" rx="%d" ry="%d" fill="url(#cymbal)" stroke="%s" stroke-width="7"/>%s'
          '<ellipse cx="0" cy="-2" rx="%s" ry="%s" fill="url(#gold)" stroke="#7a4a05" stroke-width="3"/>'
          '<path d="M%s,-4 Q0,%s %s,-4" stroke="#fff6c8" stroke-width="6" fill="none" opacity=".8" stroke-linecap="round"/>'
          "</g>" % (cx, cy, n(tilt), rx, ry, INK, rx, ry, INK, grooves, n(rx * 0.2), n(ry * 0.45),
                    n(-rx * 0.75), n(-ry * 0.95), n(-rx * 0.15)))
    return g


def lugs(cx, cy, r, count):
    out = []
    for k in range(count):
        a = 360 * (k + 0.5) / count
        out.append('<g transform="rotate(%s %d %d)"><rect x="%d" y="%d" width="30" height="48" rx="10" '
                   'fill="url(#chromeH)" stroke="%s" stroke-width="5"/><rect x="%d" y="%d" width="10" height="26" rx="4" '
                   'fill="#ffffff" opacity=".7"/></g>' % (n(a), cx, cy, cx - 15, cy - r - 30, INK, cx - 9, cy - r - 22))
    return "".join(out)


def pearl(id_, x, y, w, h, seed):
    """a sparkle-pearl drum finish: a deep red with light flecks"""
    rnd = random.Random(seed)
    flecks = []
    for _ in range(70):
        cx, cy, rx = rnd.uniform(x, x + w), rnd.uniform(y, y + h), rnd.uniform(6, 20)
        flecks.append('<ellipse cx="%s" cy="%s" rx="%s" ry="%s" fill="#ffd0d8" opacity="%s" transform="rotate(%d %s %s)"/>'
                      % (n(cx), n(cy), n(rx), n(rx * 0.45), n(rnd.uniform(0.08, 0.3)), rnd.randint(0, 180), n(cx), n(cy)))
    return ('<pattern id="%s" patternUnits="userSpaceOnUse" x="%d" y="%d" width="%d" height="%d">'
            '<rect x="%d" y="%d" width="%d" height="%d" fill="#7d0f22"/>%s</pattern>'
            % (id_, x, y, w, h, x, y, w, h, "".join(flecks)))


def daisy(cx, cy, r, petals, colour, centre, rot=0, petal_w=0.42):
    """a flower-power daisy: rounded petals with an ink outline, and a dotted centre"""
    p = "".join('<ellipse cx="0" cy="%s" rx="%s" ry="%s" transform="rotate(%s)"/>'
                % (n(-r * 0.55), n(r * petal_w), n(r * 0.5), n(rot + 360 * k / petals)) for k in range(petals))
    dots = "".join('<circle cx="%s" cy="%s" r="%s" fill="%s" opacity=".55"/>'
                   % (n(r * 0.17 * math.cos(a)), n(r * 0.17 * math.sin(a)), n(r * 0.035), INK)
                   for a in (k * 2 * math.pi / 6 for k in range(6)))
    return ('<g transform="translate(%s,%s)"><g fill="%s" stroke="%s" stroke-width="%s">%s</g><g fill="%s">%s</g>'
            '<circle r="%s" fill="%s" stroke="%s" stroke-width="%s"/>%s</g>'
            % (n(cx), n(cy), INK, INK, n(max(6, r * 0.12)), p, colour, p, n(r * 0.3), centre, INK, n(max(4, r * 0.07)), dots))


def sparkle(cx, cy, r, colour="#fff6d0"):
    q = r * 0.22
    return ('<path d="M%s,%s Q%s,%s %s,%s Q%s,%s %s,%s Q%s,%s %s,%s Q%s,%s %s,%s Z" fill="%s" stroke="%s" stroke-width="4"/>'
            % (n(cx), n(cy - r), n(cx + q), n(cy - q), n(cx + r), n(cy), n(cx + q), n(cy + q), n(cx), n(cy + r),
               n(cx - q), n(cy + q), n(cx - r), n(cy), n(cx - q), n(cy - q), n(cx), n(cy - r), colour, INK))


def heart(cx, cy, s, colour):
    return ('<path transform="translate(%s,%s) scale(%s)" d="M0,30 C-40,0 -40,-34 -16,-38 C-4,-40 0,-30 0,-24 '
            'C0,-30 4,-40 16,-38 C40,-34 40,0 0,30 Z" fill="%s" stroke="%s" stroke-width="%s"/>'
            % (n(cx), n(cy), n(s), colour, INK, n(6 / s)))


def wordmark(x, y, size, length, fill, mid, path=None):
    """'Pepperland' in Shrikhand, 60s poster style: a drop shadow, an ink rim, a coloured rim, a fill"""
    font = ('font-family="Shrikhand" font-size="%d" text-anchor="middle" textLength="%d" lengthAdjust="spacingAndGlyphs"'
            % (size, length))
    if path:
        t = '<text %s><textPath href="#%s" startOffset="50%%">Pepperland</textPath></text>' % (font, path)
    else:
        t = '<text x="%d" y="%d" %s>Pepperland</text>' % (x, y, font)
    rim = size // 4
    return ('<g transform="translate(10,14)" fill="%s" stroke="%s" stroke-width="%d" stroke-linejoin="round" opacity=".55">%s</g>'
            '<g fill="%s" stroke="%s" stroke-width="%d" stroke-linejoin="round">%s</g>'
            '<g fill="%s" stroke="%s" stroke-width="%d" stroke-linejoin="round">%s</g>'
            '<g fill="%s">%s</g>' % (INK, INK, rim, t, INK, INK, rim, t, mid, mid, size // 9, t, fill, t))


COMMON_DEFS = (
    '<linearGradient id="gold" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#fff1a8"/>'
    '<stop offset=".45" stop-color="#f2b632"/><stop offset=".75" stop-color="#c47f12"/><stop offset="1" stop-color="#ffd767"/></linearGradient>'
    '<radialGradient id="cymbal" cx=".4" cy=".35" r=".8"><stop offset="0" stop-color="#fff0b0"/>'
    '<stop offset=".5" stop-color="#e9a92c"/><stop offset="1" stop-color="#a8650c"/></radialGradient>'
    '<linearGradient id="chromeV" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="#6c7280"/>'
    '<stop offset=".4" stop-color="#ffffff"/><stop offset=".7" stop-color="#aab0bb"/><stop offset="1" stop-color="#4c525d"/></linearGradient>'
    '<linearGradient id="chromeH" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="#596070"/>'
    '<stop offset=".35" stop-color="#ffffff"/><stop offset=".65" stop-color="#b9bfc9"/><stop offset="1" stop-color="#5a606b"/></linearGradient>'
    '<linearGradient id="letters" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#fff3a0"/>'
    '<stop offset=".55" stop-color="#ffd23f"/><stop offset="1" stop-color="#ff9a1f"/></linearGradient>'
    '<filter id="blur" x="-30%" y="-30%" width="160%" height="160%"><feGaussianBlur stdDeviation="14"/></filter>'
)


def stage_glow(w, h, cx, cy, r):
    return ('<radialGradient id="glow" cx="%d" cy="%d" r="%d" gradientUnits="userSpaceOnUse"><stop offset="0" stop-color="#ffe7a3"/>'
            '<stop offset=".28" stop-color="#ffab3d"/><stop offset=".6" stop-color="#c2381f"/><stop offset="1" stop-color="#3d0a1c"/></radialGradient>'
            '<radialGradient id="fade" cx="%d" cy="%d" r="%d" gradientUnits="userSpaceOnUse"><stop offset="0" stop-color="#fff"/>'
            '<stop offset="1" stop-color="#fff" stop-opacity="0"/></radialGradient>'
            '<mask id="raymask"><rect width="%d" height="%d" fill="url(#fade)"/></mask>' % (cx, cy, r, cx, cy, r, w, h))


# ---- the icons ---------------------------------------------------------------------------------

def sunburst():
    """a 1960s TV stage, all in black and white like early-60s television and photos: a spotlit drum
    kit between velvet curtains, with the name on the bass drum"""
    W = 1024
    defs = (COMMON_DEFS + velvet("velvet", 0, 240, 4) + velvet("velvetTop", 0, W, 10, "#55071a", "#b01530", "#e8414f")
            + stage_glow(W, W, 512, 330, 700) +
            '<linearGradient id="beam" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#fff8dc" stop-opacity=".55"/>'
            '<stop offset="1" stop-color="#fff8dc" stop-opacity="0"/></linearGradient>'
            '<linearGradient id="floor" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#b8682e"/>'
            '<stop offset="1" stop-color="#4a1d0c"/></linearGradient>'
            '<radialGradient id="pool" cx=".5" cy=".5" r=".5"><stop offset="0" stop-color="#fff4c8" stop-opacity=".85"/>'
            '<stop offset="1" stop-color="#fff4c8" stop-opacity="0"/></radialGradient>'
            '<radialGradient id="head" cx=".42" cy=".36" r=".75"><stop offset="0" stop-color="#fffdf4"/>'
            '<stop offset=".7" stop-color="#f4e8c8"/><stop offset="1" stop-color="#d8c393"/></radialGradient>'
            '<radialGradient id="hoop" cx=".5" cy=".5" r=".5"><stop offset=".88" stop-color="#5a0a18"/><stop offset="1" stop-color="#2a0410"/></radialGradient>'
            + pearl("pearl", 380, 330, 270, 140, 7)
            + '<clipPath id="floorclip"><rect x="0" y="770" width="1024" height="254"/></clipPath>'
            # black and white, with a little more contrast, as on early-60s film and television
            '<filter id="bw" filterUnits="userSpaceOnUse" x="0" y="0" width="1024" height="1024" color-interpolation-filters="sRGB">'
            '<feColorMatrix type="saturate" values="0"/><feComponentTransfer><feFuncR type="linear" slope="1.3" intercept="-.12"/>'
            '<feFuncG type="linear" slope="1.3" intercept="-.12"/><feFuncB type="linear" slope="1.3" intercept="-.12"/>'
            '</feComponentTransfer></filter>')
    b = ['<rect width="1024" height="1024" fill="url(#glow)"/>',
         '<g mask="url(#raymask)">%s</g>' % rays(512, 330, 36, 1100, "#fff1b8", ".35")]
    # the stage floor, its planks running to the back, and the spotlight's pool
    planks = "".join('<line x1="%s" y1="770" x2="%s" y2="1024" stroke="#3a1406" stroke-width="4" opacity=".55"/>'
                     % (n(512 + (x - 512) * 0.62), n(x)) for x in range(-520, 1560, 118))
    b.append('<rect x="0" y="770" width="1024" height="254" fill="url(#floor)"/><g clip-path="url(#floorclip)">%s</g>' % planks)
    b.append('<line x1="0" y1="771" x2="1024" y2="771" stroke="#ffd59a" stroke-width="6" opacity=".7"/>')
    b.append('<ellipse cx="512" cy="860" rx="430" ry="120" fill="url(#pool)"/>')
    # spotlight beams from the top corners
    b.append('<path d="M70,-20 L210,-20 L700,880 L380,880 Z" fill="url(#beam)" opacity=".55"/>'
             '<path d="M954,-20 L814,-20 L324,880 L644,880 Z" fill="url(#beam)" opacity=".55"/>')
    # cymbals on stands behind the kit
    b.append(cymbal(250, 452, 150, 30, -9, 790))
    b.append(cymbal(780, 420, 140, 28, 8, 790))
    # the kit's shadow and the rack tom on top of the bass drum
    b.append('<ellipse cx="512" cy="900" rx="300" ry="34" fill="#1b0508" opacity=".55" filter="url(#blur)"/>')
    b.append('<path d="M392,378 L392,452 A120,34 0 0 0 632,452 L632,378 Z" fill="url(#pearl)" stroke="%s" stroke-width="8"/>'
             '<path d="M392,446 A120,34 0 0 0 632,446" stroke="url(#chromeH)" stroke-width="12" fill="none"/>'
             '<ellipse cx="512" cy="378" rx="120" ry="34" fill="url(#head)" stroke="%s" stroke-width="8"/>'
             '<ellipse cx="512" cy="378" rx="112" ry="29" fill="none" stroke="url(#chromeH)" stroke-width="10"/>'
             '<path d="M420,386 L420,440 M604,386 L604,440" stroke="#ffd0d8" stroke-width="5" opacity=".5"/>' % (INK, INK))
    # the bass drum: hoop, lugs, chrome rim and the front head with the name
    cx, cy, r = 512, 660, 236
    b.append('<circle cx="%d" cy="%d" r="%d" fill="url(#hoop)" stroke="%s" stroke-width="10"/>' % (cx, cy, r, INK))
    b.append(lugs(cx, cy, r - 6, 10))
    b.append('<circle cx="%d" cy="%d" r="%d" fill="none" stroke="url(#chromeH)" stroke-width="16"/>' % (cx, cy, r - 22))
    b.append('<circle cx="%d" cy="%d" r="%d" fill="url(#head)" stroke="%s" stroke-width="6"/>' % (cx, cy, r - 34, INK))
    b.append('<circle cx="%d" cy="%d" r="%d" fill="none" stroke="#c8102e" stroke-width="7"/>'
             '<circle cx="%d" cy="%d" r="%d" fill="none" stroke="#c8102e" stroke-width="3"/>' % (cx, cy, r - 52, cx, cy, r - 64))
    head_text = ('<text x="512" y="652" font-family="Shrikhand" font-size="118" text-anchor="middle" textLength="330" '
                 'lengthAdjust="spacingAndGlyphs">Pepper</text>'
                 '<text x="512" y="770" font-family="Shrikhand" font-size="118" text-anchor="middle" textLength="236" '
                 'lengthAdjust="spacingAndGlyphs">land</text>')
    b.append('<g fill="%s" stroke="%s" stroke-width="22" stroke-linejoin="round">%s</g>'
             '<g fill="#1c1c1c" stroke="#ffffff" stroke-width="7" stroke-linejoin="round" paint-order="stroke">%s</g>'
             '<g fill="#1c1c1c">%s</g>' % (INK, INK, head_text, head_text, head_text))
    b.append(sparkle(352, 735, 24, "#f2b632") + sparkle(672, 735, 24, "#f2b632"))
    b.append('<path d="M330,560 Q380,520 440,532" stroke="#ffffff" stroke-width="14" fill="none" opacity=".55" stroke-linecap="round"/>')
    # bass drum spurs, footlights, and the curtains in front of it all
    b.append('<path d="M300,850 L262,912 M724,850 L762,912" stroke="%s" stroke-width="18" stroke-linecap="round"/>'
             '<path d="M300,850 L262,912 M724,850 L762,912" stroke="url(#chromeV)" stroke-width="8" stroke-linecap="round"/>' % INK)
    b.append("".join('<circle cx="%d" cy="1004" r="22" fill="#ffd66b" opacity=".35" filter="url(#blur)"/>'
                     '<circle cx="%d" cy="1004" r="12" fill="#fff4c8" stroke="%s" stroke-width="5"/>' % (x, x, INK)
                     for x in range(70, 1024, 128)))
    b.append(curtain())
    b.append(curtain(mirror=True))
    b.append(valance())
    # everything in black and white
    return svg(W, W, '<g filter="url(#bw)">%s</g>' % "\n".join(b), defs)


def flower():
    """1967 flower power: a record whose label is a flower, swirls, daisies and the name in an arc"""
    W = 1024
    colours = ["#ff3d8b", "#ff8a1f", "#ffd23f", "#2ec4b6", "#7c3aed", "#ff5ab4", "#ffb02e", "#3bd16f"]
    cx, cy = 512, 640
    rings = []
    for k in range(18):
        r = 900 - k * 50
        pts = []
        for i in range(0, 361, 3):
            a = math.radians(i)
            rr = r + 22 * math.sin(6 * a + k * 0.55)
            pts.append("%s,%s" % (n(cx + rr * math.cos(a)), n(cy + rr * math.sin(a))))
        rings.append('<polygon points="%s" fill="%s" stroke="%s" stroke-width="7"/>' % (" ".join(pts), colours[k % len(colours)], INK))
    defs = COMMON_DEFS + (
        '<radialGradient id="vinyl" cx=".5" cy=".5" r=".5"><stop offset=".3" stop-color="#1b1320"/>'
        '<stop offset=".96" stop-color="#0c080e"/><stop offset="1" stop-color="#2a2030"/></radialGradient>'
        '<linearGradient id="sheen" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#ffffff" stop-opacity="0"/>'
        '<stop offset=".5" stop-color="#ffffff" stop-opacity=".22"/><stop offset="1" stop-color="#ffffff" stop-opacity="0"/></linearGradient>'
        '<path id="arc" d="M96,330 A700,700 0 0 1 928,330"/>')
    b = ["".join(rings)]
    # the record
    rr = 300
    b.append('<circle cx="%d" cy="%d" r="%d" fill="%s" opacity=".6" transform="translate(12,16)"/>' % (cx, cy, rr + 8, INK))
    b.append('<circle cx="%d" cy="%d" r="%d" fill="url(#vinyl)" stroke="%s" stroke-width="10"/>' % (cx, cy, rr, INK))
    b.append("".join('<circle cx="%d" cy="%d" r="%d" fill="none" stroke="#4a3a52" stroke-width="2.5" opacity=".75"/>'
                     % (cx, cy, g) for g in range(140, rr - 10, 11)))

    def at(a, rad):
        return "%s,%s" % (n(cx + rad * math.cos(math.radians(a))), n(cy + rad * math.sin(math.radians(a))))
    for a0 in (-60, 120):  # the light on the grooves
        a1 = a0 + 34
        b.append('<path d="M%s L%s A%d,%d 0 0 1 %s L%s A130,130 0 0 0 %s Z" fill="url(#sheen)"/>'
                 % (at(a0, 130), at(a0, rr - 12), rr - 12, rr - 12, at(a1, rr - 12), at(a1, 130), at(a0, 130)))
    # the label: a flower
    b.append('<circle cx="%d" cy="%d" r="128" fill="#ff5ab4" stroke="%s" stroke-width="8"/>' % (cx, cy, INK))
    b.append(daisy(cx, cy, 120, 10, "#ffd23f", "#ff8a1f", rot=8, petal_w=0.36))
    b.append('<circle cx="%d" cy="%d" r="11" fill="#140a1a"/>' % (cx, cy))
    # daisies, hearts and sparkles around it
    for x, y, r, k, c, ctr, rot in ((150, 860, 120, 9, "#ffffff", "#ffd23f", 10), (880, 880, 118, 11, "#ff8a1f", "#ffd23f", 0),
                                    (118, 520, 70, 8, "#2ec4b6", "#ff5ab4", 20), (912, 540, 76, 8, "#ffd23f", "#7c3aed", 5),
                                    (336, 984, 64, 9, "#ff3d8b", "#ffffff", 15), (690, 990, 60, 8, "#ffffff", "#ff8a1f", 0)):
        b.append(daisy(x, y, r, k, c, ctr, rot))
    b.append(heart(250, 690, 1.25, "#ff3d8b") + heart(790, 700, 1.1, "#ff3d8b"))
    b.append(sparkle(860, 300, 34) + sparkle(170, 340, 28) + sparkle(760, 210, 20) + sparkle(270, 210, 18))
    # the name, arched over the record
    b.append(wordmark(0, 0, 150, 800, "url(#letters)", "#e8177a", path="arc"))
    return svg(W, W, "\n".join(b), defs)


def banner():
    """1600x500: the stage's curtains and spotlights, flowers, and the name"""
    W, H = 1600, 500
    defs = (COMMON_DEFS + velvet("velvet", 0, 240, 4) + velvet("velvetTop", 0, W, 14, "#55071a", "#b01530", "#e8414f")
            + stage_glow(W, H, 800, 260, 900))
    b = ['<rect width="%d" height="%d" fill="url(#glow)"/>' % (W, H),
         '<g mask="url(#raymask)">%s</g>' % rays(800, 300, 48, 1400, "#fff1b8", ".35")]
    for x, y, r, k, c, ctr, rot in ((250, 470, 78, 9, "#ffffff", "#ffd23f", 10), (1350, 466, 82, 10, "#ff8a1f", "#ffd23f", 0),
                                    (400, 494, 48, 8, "#2ec4b6", "#ff5ab4", 20), (1200, 494, 50, 8, "#ffd23f", "#7c3aed", 5),
                                    (800, 500, 40, 8, "#ff3d8b", "#ffffff", 0)):
        b.append(daisy(x, y, r, k, c, ctr, rot))
    b.append(sparkle(560, 120, 26) + sparkle(1050, 110, 22) + sparkle(1200, 250, 18) + sparkle(400, 250, 18))
    b.append(wordmark(800, 290, 200, 900, "url(#letters)", "#e8177a"))
    b.append('<text x="800" y="380" font-family="Shrikhand" font-size="40" text-anchor="middle" fill="#fff6dc" stroke="%s" '
             'stroke-width="10" stroke-linejoin="round" paint-order="stroke">an unofficial homebrew port for Nintendo Switch</text>' % INK)
    b.append('<g transform="scale(.62)">%s</g>' % curtain(bottom=830))
    b.append('<g transform="translate(1600,0) scale(-.62,.62)">%s</g>' % curtain(bottom=830))
    b.append(valance(W, 7, 90, 20))
    return svg(W, H, "\n".join(b), defs)


# ---- rendering ---------------------------------------------------------------------------------

def render(pages):
    """[(svg text, width, height)] -> PNG bytes of each, drawn by headless Chrome"""
    from playwright.sync_api import sync_playwright
    fonts = ""
    for family, f in (("Shrikhand", "Shrikhand-Regular.woff2"), ("Monoton", "Monoton-Regular.woff2")):
        data = base64.b64encode(open(os.path.join(ART, "fonts", f), "rb").read()).decode()
        fonts += "@font-face{font-family:%s;src:url(data:font/woff2;base64,%s) format('woff2');}" % (family, data)
    out = []
    with sync_playwright() as p:
        browser = p.chromium.launch(channel="chrome", headless=True)
        for text, w, h in pages:
            page = browser.new_page(viewport={"width": w, "height": h})
            page.set_content("<html><head><style>%s body{margin:0}svg{display:block}</style></head><body>%s</body></html>"
                             % (fonts, text))
            page.evaluate("document.fonts.ready")
            page.wait_for_timeout(200)
            out.append(page.screenshot(clip={"x": 0, "y": 0, "width": w, "height": h}))
            page.close()
        browser.close()
    return out


def main():
    import io
    from PIL import Image
    os.makedirs(os.path.join(ART, "icons"), exist_ok=True)
    for d in (("switch", "icons"), ("docs", "images", "icons")):
        os.makedirs(os.path.join(R, *d), exist_ok=True)
    # (banner() is the drawn banner of earlier versions; the page's banner is now a real screenshot:
    # tools/art/make_banner.py)
    work = [("sunburst", sunburst(), 1024, 1024), ("flower", flower(), 1024, 1024)]
    for name, text, _, _ in work:
        open(os.path.join(ART, "icons", name + ".svg"), "w").write(text)
    for (name, _, w, h), png in zip(work, render([(t, w, h) for _, t, w, h in work])):
        big = Image.open(io.BytesIO(png)).convert("RGB")
        if name == "banner":
            path = os.path.join(R, "docs", "images", "banner.jpg")
            big.save(path, "JPEG", quality=90, optimize=True, progressive=True)
            print("%s: %d bytes" % (path, os.path.getsize(path)))
            continue
        big.save(os.path.join(R, "docs", "images", "icons", name + ".png"), optimize=True)
        small = big.resize((256, 256), Image.LANCZOS)
        path = os.path.join(R, "switch", "icons", name + ".jpg")
        # Baseline (not progressive) JPEG with no colour subsampling, so edges stay crisp; HOME Menu
        # forwarders take at most 128 KiB.
        for q in (94, 90, 85):
            small.save(path, "JPEG", quality=q, subsampling=0, progressive=False, optimize=True)
            if os.path.getsize(path) <= 0x20000:
                break
        assert os.path.getsize(path) <= 0x20000, path
        print("%s: 256x256, %d bytes" % (path, os.path.getsize(path)))


if __name__ == "__main__":
    main()
