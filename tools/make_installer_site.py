#!/usr/bin/env python3
"""make_installer_site.py: the installer page's site for GitHub Pages, with every version it offers.

    python3 tools/make_installer_site.py --github OWNER/REPO [--out site]      (what the workflow runs)
    python3 tools/make_installer_site.py --local 1.0.0=out/release/Pepperland-NX-1.0.0.nro.locked [--out site]

The site: index.html (installer/index.html), icons/ (switch/icons/*.jpg, the built-in icon choices),
versions.json, and one folder per version with that version's locked port (Pepperland.nro.locked) and
the text files of its SD card folder (README.txt, LICENSES.txt, tbrb.toml, PUT-YOUR-GAME-HERE.txt),
taken from the version's tag (v<version>) so each version keeps its own.

--github: the versions are the repository's releases that carry a Pepperland-NX-<version>.nro.locked asset
(tools/make_release.sh makes it), downloaded with the GitHub CLI (gh, which GitHub's runners have).
--local: a version from a file here, with this tree's text files (to try the page before a release).

versions.json lists them newest first with what installer/versions.json says of each (date, title and
main changes in English and Spanish), the repository, and the supported default.xex's SHA-256. The port
itself, unlocked, is never published: only its locked form, which opens with the player's own game.
"""
import argparse
import json
import os
import re
import shutil
import subprocess
import sys

R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(R, "tools"))
from lock_nro import MAGIC, SUPPORTED_SHA256  # noqa: E402

KEEP = 20  # versions kept on the site (each about 21 MB; GitHub Pages sites stay under 1 GB)


def version_key(v):
    return tuple(int(n) for n in re.findall(r"\d+", v))


def from_tag(tag, path):
    """a file of the repository at a tag; None if it has none"""
    try:
        return subprocess.run(["git", "-C", R, "show", "%s:%s" % (tag, path)], check=True,
                              capture_output=True).stdout
    except subprocess.CalledProcessError:
        return None


def from_tree(path):
    p = os.path.join(R, path)
    return open(p, "rb").read() if os.path.isfile(p) else None


def text_files(get):
    """the SD card folder's text files, from a tag or this tree"""
    files = {
        "README.txt": get("switch/README-switch.txt"),
        "tbrb.toml": get("switch/tbrb.toml"),
        "PUT-YOUR-GAME-HERE.txt": get("switch/PUT-YOUR-GAME-HERE.txt"),
    }
    license_text, notice = get("LICENSE"), get("NOTICE")
    if license_text or notice:
        files["LICENSES.txt"] = (notice or b"") + b"\n\n" + (license_text or b"")
    return {k: v for k, v in files.items() if v}


def github_versions(repo, work):
    """(version, locked file, text files) of each release that has a locked port"""
    out = subprocess.run(["gh", "release", "list", "--repo", repo, "--limit", "100", "--json",
                          "tagName,isDraft"], check=True, capture_output=True, text=True).stdout
    found = []
    for rel in json.loads(out):
        tag = rel["tagName"]
        if rel.get("isDraft") or not tag.startswith("v"):
            continue
        version = tag[1:]
        name = "Pepperland-NX-%s.nro.locked" % version
        d = os.path.join(work, version)
        os.makedirs(d, exist_ok=True)
        r = subprocess.run(["gh", "release", "download", tag, "--repo", repo, "--pattern", name,
                            "--dir", d, "--clobber"], capture_output=True, text=True)
        path = os.path.join(d, name)
        if r.returncode != 0 or not os.path.isfile(path):
            print("%s: no %s, left out" % (tag, name))
            continue
        found.append((version, path, text_files(lambda p, t=tag: from_tag(t, p))))
    return found


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--github", help="OWNER/REPO: the versions are its releases")
    ap.add_argument("--local", action="append", default=[], help="VERSION=locked file")
    ap.add_argument("--out", default=os.path.join(R, "out", "site"))
    ap.add_argument("--repo", default=os.environ.get("GITHUB_REPOSITORY", "SantiBros/Pepperland-NX"))
    args = ap.parse_args()
    if not args.github and not args.local:
        sys.exit(__doc__)

    shutil.rmtree(args.out, ignore_errors=True)
    os.makedirs(os.path.join(args.out, "icons"))
    shutil.copy(os.path.join(R, "installer", "index.html"), args.out)
    for f in sorted(os.listdir(os.path.join(R, "switch", "icons"))):
        if f.endswith(".jpg"):
            shutil.copy(os.path.join(R, "switch", "icons", f), os.path.join(args.out, "icons"))
    os.makedirs(os.path.join(args.out, "assets"))
    # the header picture: a real screenshot of the port on a Switch Lite
    shutil.copy(os.path.join(R, "docs", "images", "screenshots", "ed-sullivan-band.jpg"), os.path.join(args.out, "assets", "hero.jpg"))
    # the gallery's pictures: the ones the page names
    shots = os.path.join(R, "docs", "images", "screenshots", "1.2.0")
    os.makedirs(os.path.join(args.out, "assets", "shots"))
    with open(os.path.join(R, "installer", "index.html"), encoding="utf-8") as page:
        for f in sorted(set(re.findall(r'src="assets/shots/([\w-]+\.jpg)"', page.read()))):
            shutil.copy(os.path.join(shots, f), os.path.join(args.out, "assets", "shots"))
    shutil.copy(os.path.join(R, "tools", "art", "fonts", "Shrikhand-Regular.woff2"),
                os.path.join(args.out, "assets", "shrikhand.woff2"))
    open(os.path.join(args.out, ".nojekyll"), "w").close()

    versions = []
    if args.github:
        versions += github_versions(args.github, os.path.join(args.out, ".download"))
    for item in args.local:
        version, path = item.split("=", 1)
        versions.append((version, path, text_files(from_tree)))
    versions.sort(key=lambda v: version_key(v[0]), reverse=True)
    versions = versions[:KEEP]

    notes = {e["version"]: e for e in json.load(open(os.path.join(R, "installer", "versions.json"),
                                                     encoding="utf-8"))}
    listed = []
    for version, locked, texts in versions:
        if open(locked, "rb").read(8) != MAGIC:
            sys.exit("%s is not a locked Pepperland .nro" % locked)
        d = os.path.join(args.out, version)
        os.makedirs(d, exist_ok=True)
        shutil.copy(locked, os.path.join(d, "Pepperland.nro.locked"))
        for name, data in texts.items():
            open(os.path.join(d, name), "wb").write(data)
        listed.append(dict(notes.get(version, {}), version=version, path=version + "/",
                           size=os.path.getsize(locked)))
        print("%s: %s, %d bytes, %s" % (version, locked, os.path.getsize(locked), ", ".join(texts)))
    shutil.rmtree(os.path.join(args.out, ".download"), ignore_errors=True)
    with open(os.path.join(args.out, "versions.json"), "w", encoding="utf-8") as f:
        json.dump({"repo": args.repo, "xex_sha256": SUPPORTED_SHA256, "versions": listed}, f,
                  ensure_ascii=False, indent=1)
    print("%s: %d versions" % (args.out, len(listed)))


if __name__ == "__main__":
    main()
