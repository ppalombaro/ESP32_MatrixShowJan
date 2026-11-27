"""
build_ffat.py - build theme-selected FFAT images and optionally upload them over WiFi.

  python tools/FFAT/build_ffat.py --list
  python tools/FFAT/build_ffat.py --bundle halloween-thanksgiving
  python tools/FFAT/build_ffat.py --themes christmas,newyear --upload 192.168.0.23
  python tools/FFAT/build_ffat.py --build-all
  python tools/FFAT/build_ffat.py --bundle christmas-newyear --upload 192.168.0.23   (uses staged image if current)

Images are staged in builds/<name>.bin (+ .manifest.txt). The device holds one image at a time;
uploading replaces it. NVS (schedule, enable/disable, brightness) is not touched by an upload.
"""
import argparse
import json
import os
import re
import sys
import urllib.request
import uuid

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
DATA_IN = os.path.join(ROOT, "data_in")
BUILDS = os.path.join(ROOT, "builds")
BUNDLES = os.path.join(HERE, "bundles.json")
FFAT_SIZE = 917504
DEFAULT_IP = "192.168.0.23"
THEME_DIRS = ("scenes", "animations", "countdown", "scroll")  # theme = 2nd path segment

sys.path.insert(0, HERE)
import build_simple_storage as bss  # noqa: E402


def load_entries():
    """All data_in JSON as (rel_path, minified bytes), same minification as minify_json.py."""
    entries = []
    for root, _, files in os.walk(DATA_IN):
        for f in sorted(files):
            if not f.endswith(".json"):
                continue
            full = os.path.join(root, f)
            rel = os.path.relpath(full, DATA_IN).replace("\\", "/")
            with open(full, "r", encoding="utf-8-sig") as fh:
                data = json.load(fh)
            entries.append((rel, json.dumps(data, separators=(",", ":")).encode("utf-8")))
    entries.sort(key=lambda e: e[0])
    return entries


def theme_of(path):
    parts = path.split("/")
    if len(parts) >= 3 and parts[0] in THEME_DIRS:
        return parts[1]
    return None  # schedule.json etc: always included


def all_themes(entries):
    return sorted({t for t in (theme_of(p) for p, _ in entries) if t and t != "test"})


def select(entries, themes):
    sel = set(themes)
    return [(p, c) for p, c in entries if theme_of(p) is None or theme_of(p) == "test" or theme_of(p) in sel]


def packed_size(entries):
    """Bytes the image needs, using the same layout rule as build_simple_storage."""
    off = 4
    for path, content in entries:
        off += 2 + len(path.encode("utf-8")) + 4 + len(content)
        off += (512 - (off % 512)) % 512
    return off


def load_bundles():
    with open(BUNDLES, "r", encoding="utf-8") as fh:
        return json.load(fh)


def resolve(args, entries, bundles):
    """-> (name, themes) from --bundle/--themes."""
    themes, names = [], []
    if args.bundle:
        if args.bundle not in bundles:
            sys.exit(f"ERROR: unknown bundle '{args.bundle}'. Bundles: {', '.join(bundles)}")
        themes += bundles[args.bundle]
        names.append(args.bundle)
    if args.themes:
        extra = [t.strip() for t in args.themes.split(",") if t.strip()]
        themes += extra
        names.append("+".join(extra))
    known = all_themes(entries)
    bad = [t for t in themes if t not in known]
    if bad:
        sys.exit(f"ERROR: unknown theme(s) {', '.join(bad)}. Themes: {', '.join(known)}")
    seen = []
    for t in themes:
        if t not in seen:
            seen.append(t)
    return "_".join(names), seen


def build(name, themes, entries):
    sel = select(entries, themes)
    size = packed_size(sel)
    over = size - FFAT_SIZE
    print(f"[{name}] {len(sel)} files, {size:,} B of {FFAT_SIZE:,} B ({size * 100 / FFAT_SIZE:.1f}%)")
    if over > 0:
        print(f"ERROR: [{name}] over budget by {over:,} B. Largest files:")
        for p, c in sorted(sel, key=lambda e: -len(e[1]))[:5]:
            print(f"    {len(c):>7,} B  {p}")
        return None
    os.makedirs(BUILDS, exist_ok=True)
    img = os.path.join(BUILDS, f"{name}.bin")
    bss.write_manifest(sel, os.path.join(BUILDS, f"{name}.manifest.txt"))
    if not bss.build_simple_storage(sel, img, FFAT_SIZE):
        return None
    return img


def read_password(cli_pw):
    if cli_pw:
        return cli_pw
    for rel in ("src/Secrets.h", "src/Config.h"):
        try:
            with open(os.path.join(ROOT, rel), "r", encoding="utf-8") as fh:
                m = re.search(r'#define\s+OTA_PASSWORD\s+"([^"]*)"', fh.read())
            if m:
                return m.group(1)
        except OSError:
            pass
    sys.exit("ERROR: no OTA password found; pass --pw")


def upload(ip, image, pw):
    """POST to /update-data. The pw field must come before the file (checked at upload start)."""
    with open(image, "rb") as fh:
        blob = fh.read()
    boundary = uuid.uuid4().hex
    body = (
        f'--{boundary}\r\nContent-Disposition: form-data; name="pw"\r\n\r\n{pw}\r\n'
        f'--{boundary}\r\nContent-Disposition: form-data; name="update"; filename="ffat.bin"\r\n'
        f'Content-Type: application/octet-stream\r\n\r\n'
    ).encode() + blob + f"\r\n--{boundary}--\r\n".encode()
    req = urllib.request.Request(
        f"http://{ip}/update-data", data=body, method="POST",
        headers={"Content-Type": f"multipart/form-data; boundary={boundary}"})
    print(f"Uploading {os.path.basename(image)} ({len(blob):,} B) to {ip} ...")
    try:
        with urllib.request.urlopen(req, timeout=120) as resp:
            print(f"Device replied {resp.status}: {resp.read(300).decode(errors='replace').strip()}")
    except urllib.error.HTTPError as e:
        sys.exit(f"ERROR: device rejected upload: HTTP {e.code} {e.reason}"
                 + (" (wrong password?)" if e.code == 403 else ""))
    except OSError as e:
        sys.exit(f"ERROR: upload failed: {e}")
    print("Device is rebooting; check http://%s/status in ~15 s." % ip)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--list", action="store_true", help="show theme and bundle sizes")
    ap.add_argument("--bundle", help="named theme set from bundles.json")
    ap.add_argument("--themes", help="comma-separated themes (added to --bundle)")
    ap.add_argument("--build-all", action="store_true", help="stage every bundle")
    ap.add_argument("--upload", nargs="?", const=DEFAULT_IP, metavar="IP", help=f"upload over WiFi (default {DEFAULT_IP})")
    ap.add_argument("--image", help="upload this staged .bin instead of building")
    ap.add_argument("--pw", help="OTA password (default: OTA_PASSWORD from src/)")
    ap.add_argument("--out", help="also copy the built image to this path (used by json_datain_2_FFAT.bat)")
    args = ap.parse_args()

    entries = load_entries()
    bundles = load_bundles()

    if args.list:
        print("Themes (themed content only; schedule.json/test add a little to every image):")
        for t in all_themes(entries):
            sub = [(p, c) for p, c in entries if theme_of(p) == t]
            print(f"  {t:<14} {len(sub):>4} files  {packed_size(sub) - 4:>9,} B")
        print(f"Everything: {packed_size(entries):,} B of {FFAT_SIZE:,} B")
        print("Bundles:")
        for n, th in bundles.items():
            sz = packed_size(select(entries, th))
            print(f"  {n:<34} {sz:>9,} B  {'fits' if sz <= FFAT_SIZE else 'OVER by %s B' % format(sz - FFAT_SIZE, ',')}  ({', '.join(th)})")
        return

    if args.build_all:
        results = {n: build(n, th, entries) for n, th in bundles.items()}
        sys.exit(0 if all(results.values()) else 1)

    if args.image:
        image = args.image
    else:
        if not (args.bundle or args.themes):
            sys.exit("ERROR: choose --bundle NAME or --themes a,b (or --list). All themes at once no longer fit.")
        name, themes = resolve(args, entries, bundles)
        staged = os.path.join(BUILDS, f"{name}.bin")
        newest = max(os.path.getmtime(os.path.join(r, f)) for r, _, fs in os.walk(DATA_IN) for f in fs)
        if args.upload and os.path.exists(staged) and os.path.getmtime(staged) > newest:
            print(f"Using staged image {staged}")
            image = staged
        else:
            image = build(name, themes, entries)
            if not image:
                sys.exit(1)

    if args.out:
        import shutil
        shutil.copyfile(image, args.out)
        print(f"Copied {image} -> {args.out}")

    if args.upload:
        upload(args.upload, image, read_password(args.pw))


if __name__ == "__main__":
    main()
