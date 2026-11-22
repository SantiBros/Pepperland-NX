#!/usr/bin/env python3
"""make_banner.py: the GitHub page's banner and social preview, made from a real screenshot of the port
running on a Switch (docs/images/screenshots/studio.jpg) with the project's name and what it is.

    python3 tools/art/make_banner.py

Writes docs/images/banner.jpg (1280x420) and docs/images/social-preview.jpg (1280x640, for the
repository's Settings > Social preview). Renders in headless Chrome (pip install playwright pillow).
"""
import base64
import io
import os

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
ART = os.path.join(R, "tools", "art")
SHOT = os.path.join(R, "docs", "images", "screenshots", "studio.jpg")


def data(path, mime):
    return "data:%s;base64,%s" % (mime, base64.b64encode(open(path, "rb").read()).decode())


def page(w, h, title_size):
    """the name and what it is on a night-sky panel at the left, a real screenshot at the right"""
    font = data(os.path.join(ART, "fonts", "Shrikhand-Regular.woff2"), "font/woff2")
    panel = int(w * 0.44)
    shot_w = w - panel + 60
    shot_h = shot_w * 720 // 1280
    return """<!doctype html><html><head><style>
@font-face { font-family: Shrikhand; src: url(%(font)s) format('woff2'); }
* { margin: 0; box-sizing: border-box; }
body { width: %(w)dpx; height: %(h)dpx; overflow: hidden; background: #0b1033; position: relative; font-family: 'DejaVu Sans', sans-serif; }
.shot { position: absolute; top: 0; right: 0; width: %(sw)dpx; height: %(h)dpx;
  background: url(%(shot)s) no-repeat 62%% 30%% / cover; }
.fade { position: absolute; top: 0; bottom: 0; left: %(fl)dpx; width: 190px;
  background: linear-gradient(90deg, #0b1033 0%%, rgba(11,16,51,.85) 35%%, rgba(11,16,51,0) 100%%); }
.panel { position: absolute; left: 0; top: 0; bottom: 0; width: %(pw)dpx; overflow: hidden;
  background:
    radial-gradient(2px 2px at 30px 40px, #fff 50%%, transparent 51%%),
    radial-gradient(1.5px 1.5px at 120px 150px, #ffeebd 50%%, transparent 51%%),
    radial-gradient(1.5px 1.5px at 200px 70px, #fff 50%%, transparent 51%%),
    radial-gradient(1px 1px at 260px 190px, #cfe3ff 50%%, transparent 51%%),
    linear-gradient(180deg, #0b1033, #1a1d5c 70%%, #3b1f5e);
  background-size: 300px 220px, 300px 220px, 300px 220px, 300px 220px, 100%% 100%%; }
.rainbow { position: absolute; left: -120px; bottom: -%(rb)dpx; width: %(rw)dpx; }
.text { position: absolute; left: 46px; top: 0; bottom: 10px; width: %(tw)dpx; display: flex; flex-direction: column; justify-content: center; color: #fff; }
h1 { font-family: Shrikhand; font-weight: 400; font-size: %(ts)dpx; line-height: 1; color: #ffd84a; white-space: nowrap;
  -webkit-text-stroke: 3px #22081a; paint-order: stroke; text-shadow: 0 5px 0 #e8177a, 0 10px 0 #22081a, 0 16px 26px rgba(0,0,0,.5); }
h2 { margin-top: 18px; font-size: %(h2)dpx; font-weight: 700; line-height: 1.2; }
p { margin-top: 8px; font-size: %(ps)dpx; color: #e8dcf6; line-height: 1.35; }
.chips { margin-top: 14px; display: flex; gap: 8px; }
.chip { padding: 5px 12px; border-radius: 999px; font-size: 14px; font-weight: 700; letter-spacing: .4px; color: #fff; background: rgba(255,255,255,.14); border: 1px solid rgba(255,255,255,.3); }
.chip.hot { background: #e0303c; border-color: #e0303c; }
.band { position: absolute; left: 0; right: 0; bottom: 0; height: 8px;
  background: linear-gradient(90deg, #2eb85c 0 20%%, #e0303c 20%% 40%%, #f6c21c 40%% 60%%, #2f7de1 60%% 80%%, #f5821f 80%% 100%%); }
.note { position: absolute; right: 14px; bottom: 16px; font-size: 13px; color: rgba(255,255,255,.85); text-shadow: 0 1px 3px #000; }
</style></head><body>
<div class="shot"></div>
<div class="panel">
  <svg class="rainbow" viewBox="0 0 760 200" aria-hidden="true">
    <path d="M0,200 C120,30 640,30 760,200 Z" fill="#e0303c"/><path d="M50,200 C160,62 600,62 710,200 Z" fill="#f5821f"/>
    <path d="M100,200 C200,94 560,94 660,200 Z" fill="#f6c21c"/><path d="M150,200 C240,126 520,126 610,200 Z" fill="#0b1033"/>
  </svg>
</div>
<div class="fade"></div>
<div class="text">
  <h1>Pepperland NX</h1>
  <h2>The Beatles: Rock Band<br>for Nintendo Switch</h2>
  <p>An unofficial homebrew port of the Xbox 360 game</p>
  <div class="chips"><span class="chip hot">SWITCH HOMEBREW</span><span class="chip">BRING YOUR OWN GAME</span></div>
</div>
<div class="note">Real gameplay on a Switch Lite</div>
<div class="band"></div>
</body></html>""" % dict(font=font, shot=data(SHOT, "image/jpeg"), w=w, h=h, pw=panel, sw=shot_w, shh=shot_h,
                         sy="%dpx" % -int(shot_h * 0.04), fl=panel - 20, ts=title_size, tw=panel + 140,
                         h2=int(title_size * 0.36), ps=int(title_size * 0.24), rb=int(h * 0.18), rw=int(panel * 1.5))


def main():
    from PIL import Image
    from playwright.sync_api import sync_playwright
    outs = [("banner.jpg", 1280, 420, 62), ("social-preview.jpg", 1280, 640, 66)]
    with sync_playwright() as p:
        browser = p.chromium.launch(channel="chrome", headless=True)
        for name, w, h, ts in outs:
            pg = browser.new_page(viewport={"width": w, "height": h})
            pg.set_content(page(w, h, ts))
            pg.evaluate("document.fonts.ready")
            pg.wait_for_timeout(200)
            im = Image.open(io.BytesIO(pg.screenshot())).convert("RGB")
            path = os.path.join(R, "docs", "images", name)
            im.save(path, "JPEG", quality=90, optimize=True, progressive=True)
            print("%s: %dx%d, %d bytes" % (path, w, h, os.path.getsize(path)))
            pg.close()
        browser.close()


if __name__ == "__main__":
    main()
