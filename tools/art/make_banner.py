#!/usr/bin/env python3
"""make_banner.py: the GitHub page's banner and social preview, made from a real screenshot of the port
running on a Switch (docs/images/screenshots/stage.jpg) with the project's name and what it is.

    python3 tools/art/make_banner.py

Writes docs/images/banner.jpg (1280x400) and docs/images/social-preview.jpg (1280x640, for the
repository's Settings > Social preview). Renders in headless Chrome (pip install playwright pillow).
"""
import base64
import io
import os

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
ART = os.path.join(R, "tools", "art")
SHOT = os.path.join(R, "docs", "images", "screenshots", "stage.jpg")


def data(path, mime):
    return "data:%s;base64,%s" % (mime, base64.b64encode(open(path, "rb").read()).decode())


def page(w, h, shot_y, title_size):
    font = data(os.path.join(ART, "fonts", "Shrikhand-Regular.woff2"), "font/woff2")
    return """<!doctype html><html><head><style>
@font-face { font-family: Shrikhand; src: url(%(font)s) format('woff2'); }
* { margin: 0; box-sizing: border-box; }
body { width: %(w)dpx; height: %(h)dpx; overflow: hidden; background: #000; }
.shot { position: absolute; inset: 0; background: url(%(shot)s) no-repeat 0 -%(y)dpx / 1280px 720px; }
.shade { position: absolute; inset: 0; background: linear-gradient(90deg, rgba(0,0,0,0) 0%%, rgba(0,0,0,0) 38%%, rgba(10,6,16,.82) 58%%, rgba(10,6,16,.94) 100%%); }
.band { position: absolute; left: 0; right: 0; bottom: 0; height: 8px;
  background: linear-gradient(90deg, #2eb85c 0 20%%, #e0303c 20%% 40%%, #f6c21c 40%% 60%%, #2f7de1 60%% 80%%, #f5821f 80%% 100%%); }
.text { position: absolute; right: 54px; top: 0; bottom: 8px; width: 720px; display: flex; flex-direction: column;
  justify-content: center; align-items: flex-end; text-align: right; color: #fff; font-family: 'DejaVu Sans', sans-serif; }
h1 { font-family: Shrikhand; font-weight: 400; font-size: %(ts)dpx; line-height: 1; white-space: nowrap; color: #ffd84a;
  -webkit-text-stroke: 3px #2a0a16; paint-order: stroke; text-shadow: 0 5px 0 #c2185b, 0 10px 18px rgba(0,0,0,.6); }
h2 { margin-top: 14px; font-size: 26px; font-weight: 700; letter-spacing: .2px; white-space: nowrap; }
p { margin-top: 10px; font-size: 19px; color: #e8dcc6; line-height: 1.35; }
.tag { margin-top: 16px; display: inline-block; padding: 6px 14px; border-radius: 999px; background: #e0303c; color: #fff;
  font-size: 16px; font-weight: 700; letter-spacing: .4px; }
.note { position: absolute; left: 14px; bottom: 16px; font-size: 13px; color: rgba(255,255,255,.75);
  font-family: 'DejaVu Sans', sans-serif; text-shadow: 0 1px 3px #000; }
</style></head><body>
<div class="shot"></div><div class="shade"></div>
<div class="text">
  <h1>Pepperland NX</h1>
  <h2>The Beatles: Rock Band on Nintendo Switch</h2>
  <p>An unofficial homebrew port of the Xbox 360 game,<br>played with your own copy</p>
  <span class="tag">NINTENDO SWITCH HOMEBREW</span>
</div>
<div class="note">Real gameplay, captured on a Switch Lite</div>
<div class="band"></div>
</body></html>""" % dict(font=font, shot=data(SHOT, "image/jpeg"), w=w, h=h, y=shot_y, ts=title_size)


def main():
    from PIL import Image
    from playwright.sync_api import sync_playwright
    outs = [("banner.jpg", 1280, 400, 76, 80), ("social-preview.jpg", 1280, 640, 76, 92)]
    with sync_playwright() as p:
        browser = p.chromium.launch(channel="chrome", headless=True)
        for name, w, h, y, ts in outs:
            pg = browser.new_page(viewport={"width": w, "height": h})
            pg.set_content(page(w, h, y, ts))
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
