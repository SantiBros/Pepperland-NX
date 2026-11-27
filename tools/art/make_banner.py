#!/usr/bin/env python3
"""make_banner.py: the GitHub page's banner and social preview: the project's name, what it is and
who made it on a 1960s sunburst, beside a real capture of the port running on a Switch Lite
(docs/images/screenshots/abbey-road.jpg unless another is given).

    python3 tools/art/make_banner.py [capture.jpg [x0 y0 x1 y1]]

x0 y0 x1 y1 is the part of the 1280x720 capture to show (default: below the song title and score,
right of the game's meter).

Writes docs/images/banner.jpg (1600x525) and docs/images/social-preview.jpg (1280x640, for the
repository's Settings > Social preview). Renders in headless Chrome (pip install playwright pillow).
The capture must be a clean one: no frame-rate box, no build line.
"""
import base64
import io
import os
import sys

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
ART = os.path.join(R, "tools", "art")
SHOT = os.path.join(R, "docs", "images", "screenshots", "ed-sullivan-band.jpg")


def data(path, mime):
    return "data:%s;base64,%s" % (mime, base64.b64encode(open(path, "rb").read()).decode())


CROP = (150, 115, 1280, 720)   # of a 1280x720 capture: no song title, score or meter


def cropped(path):
    from PIL import Image
    im = Image.open(path).convert("RGB")
    im = im.resize((1280, 720)).crop(CROP if len(sys.argv) < 6 else tuple(int(v) for v in sys.argv[2:6]))
    buf = io.BytesIO()
    im.save(buf, "JPEG", quality=94)
    return "data:image/jpeg;base64," + base64.b64encode(buf.getvalue()).decode(), im.size


def page(w, h, shot, stacked):
    font = data(os.path.join(ART, "fonts", "Shrikhand-Regular.woff2"), "font/woff2")
    s = h / 525.0 if not stacked else h / 640.0
    url, (cw, ch) = cropped(shot)
    shot_w = h * cw // ch
    shot_left = w - shot_w
    if stacked:   # social preview: the text sits on the sunburst over the capture's left part
        panel, ts = int(w * 0.56), int(74 * s)
    else:
        panel, ts = shot_left + 60, int(70 * s)
    css = dict(font=font, shot=url, w=w, h=h, pw=panel, sl=shot_left,
               ts=ts, h2=int(ts * 0.36), ps=int(ts * 0.235), by=int(ts * 0.26), ch=int(ts * 0.2),
               pad=int(56 * s), gap=int(18 * s), band=max(8, int(10 * s)), note=int(15 * s))
    return """<!doctype html><html><head><style>
@font-face { font-family: Shrikhand; src: url(%(font)s) format('woff2'); }
* { margin: 0; box-sizing: border-box; }
body { width: %(w)dpx; height: %(h)dpx; overflow: hidden; position: relative; background: #1b0d33;
  font-family: 'DejaVu Sans', sans-serif; }
/* the capture: cropped below the song title and score, a touch brighter, darker towards the edges */
.shot { position: absolute; top: 0; bottom: 0; left: %(sl)dpx; right: 0;
  background: url(%(shot)s) no-repeat 0 0 / 100%% 100%%; filter: brightness(1.12) contrast(1.06) saturate(1.1); }
.shot { -webkit-mask-image: linear-gradient(90deg, transparent 0, #000 90px); }
.vig { position: absolute; top: 0; bottom: 0; left: %(sl)dpx; right: 0;
  background: radial-gradient(120%% 95%% at 62%% 45%%, rgba(0,0,0,0) 55%%, rgba(10,4,24,.55) 100%%); }
/* the sunburst panel */
.panel { position: absolute; left: 0; top: 0; bottom: 0; width: %(pw)dpx; overflow: hidden;
  -webkit-mask-image: linear-gradient(90deg, #000 calc(100%% - 170px), transparent 100%%); }
.rays { position: absolute; left: -60%%; top: 40%%; width: 220%%; aspect-ratio: 1; transform: translateY(-50%%);
  background: repeating-conic-gradient(from 0deg, #f5821f 0deg 9deg, #e8406b 9deg 18deg, #f6c21c 18deg 27deg, #8a2be2 27deg 36deg); }
.shade { position: absolute; inset: 0;
  background: radial-gradient(75%% 85%% at 30%% 52%%, rgba(27,13,51,.80) 0%%, rgba(27,13,51,.92) 55%%, rgba(27,13,51,.97) 100%%); }
.stars { position: absolute; inset: 0;
  background:
    radial-gradient(2px 2px at 40px 50px, #fff 50%%, transparent 51%%),
    radial-gradient(1.6px 1.6px at 170px 120px, #ffe9a8 50%%, transparent 51%%),
    radial-gradient(1.4px 1.4px at 260px 30px, #fff 50%%, transparent 51%%),
    radial-gradient(1.2px 1.2px at 90px 190px, #ffd0e6 50%%, transparent 51%%);
  background-size: 320px 230px; opacity: .8; }
.flower { position: absolute; width: 64px; height: 64px; }
.text { position: absolute; left: %(pad)dpx; top: 0; bottom: %(band)dpx; width: %(pw)dpx; display: flex;
  flex-direction: column; justify-content: center; color: #fff; }
h1 { font-family: Shrikhand; font-weight: 400; font-size: %(ts)dpx; line-height: 1.02; color: #ffd84a;
  white-space: nowrap; -webkit-text-stroke: 3px #2a0a1f; paint-order: stroke;
  text-shadow: 0 5px 0 #e8406b, 0 10px 0 #2a0a1f, 0 18px 30px rgba(0,0,0,.55); }
h2 { margin-top: %(gap)dpx; font-size: %(h2)dpx; font-weight: 700; line-height: 1.18; text-shadow: 0 2px 6px rgba(0,0,0,.6); }
.by { margin-top: 10px; font-size: %(by)dpx; color: #ffd84a; font-weight: 700; letter-spacing: .3px;
  text-shadow: 0 2px 6px rgba(0,0,0,.6); }
.by span { color: #fff; font-weight: 400; }
.chips { margin-top: %(gap)dpx; display: flex; gap: 9px; flex-wrap: wrap; }
.chip { padding: 6px 14px; border-radius: 999px; font-size: %(ch)dpx; font-weight: 700; letter-spacing: .5px;
  color: #fff; background: rgba(255,255,255,.13); border: 1px solid rgba(255,255,255,.32); }
.chip.hot { background: #e0303c; border-color: #ff6b74; }
.chip.ver { background: #ffd84a; border-color: #ffd84a; color: #2a0a1f; }
.band { position: absolute; left: 0; right: 0; bottom: 0; height: %(band)dpx;
  background: linear-gradient(90deg, #2eb85c 0 20%%, #e0303c 20%% 40%%, #f6c21c 40%% 60%%, #2f7de1 60%% 80%%, #f5821f 80%% 100%%); }
.note { position: absolute; right: 16px; bottom: calc(%(band)dpx + 12px); font-size: %(note)dpx; color: rgba(255,255,255,.9);
  text-shadow: 0 1px 4px #000; }
</style></head><body>
<div class="shot"></div><div class="vig"></div>
<div class="panel"><div class="rays"></div><div class="shade"></div><div class="stars"></div>
  %(flowers)s
</div>
<div class="text">
  <h1>Pepperland NX</h1>
  <h2>The Beatles: Rock Band<br>for Nintendo Switch</h2>
  <div class="by">A homebrew port by <span>SantiBros</span></div>
  <div class="chips"><span class="chip ver">1.0.0</span><span class="chip hot">SWITCH HOMEBREW</span><span class="chip">BRING YOUR OWN GAME</span></div>
</div>
<div class="note">Real gameplay on a Switch Lite</div>
<div class="band"></div>
</body></html>""" % dict(css, flowers=flowers(panel, h, s, stacked))


def flowers(panel, h, s, stacked):
    """a few simple five-petal flowers (drawn here, 1960s poster style) along the panel's edges"""
    out = []
    spots = [(0.06, 0.10, 1.0, "#f6c21c"), (0.80, 0.12, 0.7, "#e8406b"), (0.88, 0.80, 0.9, "#f5821f"),
             (0.03, 0.86, 0.75, "#e8406b")]
    if stacked:   # the capture shows under most of the panel there: keep to its outer corners
        spots = [spots[0], spots[1], spots[3]]
    for fx, fy, k, col in spots:
        size = int(64 * k * s)
        x, y = int(fx * panel) - size // 2, int(fy * h) - size // 2
        petals = "".join('<ellipse cx="32" cy="16" rx="9" ry="14" fill="%s" transform="rotate(%d 32 32)"/>' % (col, a)
                         for a in range(0, 360, 72))
        out.append('<svg class="flower" style="left:%dpx;top:%dpx;width:%dpx;height:%dpx;opacity:.9" viewBox="0 0 64 64">'
                   '%s<circle cx="32" cy="32" r="8" fill="#fff4c2"/><circle cx="32" cy="32" r="4" fill="#2a0a1f"/></svg>'
                   % (x, y, size, size, petals))
    return "".join(out)


def main():
    from PIL import Image
    from playwright.sync_api import sync_playwright
    shot = sys.argv[1] if len(sys.argv) > 1 else SHOT
    outs = [("banner.jpg", 1600, 525, False), ("social-preview.jpg", 1280, 640, True)]
    with sync_playwright() as p:
        browser = p.chromium.launch(channel="chrome", headless=True)
        for name, w, h, stacked in outs:
            pg = browser.new_page(viewport={"width": w, "height": h})
            pg.set_content(page(w, h, shot, stacked))
            pg.evaluate("document.fonts.ready")
            pg.wait_for_timeout(250)
            im = Image.open(io.BytesIO(pg.screenshot())).convert("RGB")
            path = os.path.join(R, "docs", "images", name)
            im.save(path, "JPEG", quality=90, optimize=True, progressive=True)
            print("%s: %dx%d, %d bytes" % (path, w, h, os.path.getsize(path)))
            pg.close()
        browser.close()


if __name__ == "__main__":
    main()
