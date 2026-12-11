#!/usr/bin/env python3
# Frame analysis for scripts/gc/gc_palette_probe.py: decode the AVI dump of each variant, print colour traces
# (mean RGB of the whole frame and of the ground band), find the big frame-to-frame changes, save a contact sheet
# (1 picture per --sheet-every frames) and, with --save, chosen frames at full size.
#   ignore/out/gc_venv2/bin/python scripts/gc/gc_palette_analyze.py [variant ...] [--sheet-every N] [--save a,b,c]
import argparse
import glob
import json
import os
import sys

import av
from PIL import Image, ImageChops, ImageStat

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.abspath(HERE + "/../../ignore/out/pi_palette")


def band_means(im):
    w, h = im.size
    full = ImageStat.Stat(im).mean
    ground = ImageStat.Stat(im.crop((0, int(h * 0.55), w, h))).mean
    top = ImageStat.Stat(im.crop((0, 0, w, int(h * 0.45)))).mean
    return full, ground, top


def frames(d):
    for path in sorted(glob.glob(d + "/frames/*.avi")):
        for fr in av.open(path).decode(video=0):
            yield fr.to_image().convert("RGB")


def analyze(variant, sheet_every, save):
    d = os.path.join(OUT, variant)
    marks = json.load(open(d + "/marks.json"))
    small_dir = d + "/small"
    for f in glob.glob(small_dir + "/*.png"):
        os.remove(f)
    os.makedirs(small_dir, exist_ok=True)
    prev = None
    fulls, grounds, tops, diffs, pics = [], [], [], [], []
    n = 0
    for im in frames(d):
        f, g, t = band_means(im)
        fulls.append(f)
        grounds.append(g)
        tops.append(t)
        diffs.append(ImageStat.Stat(ImageChops.difference(prev, im)).mean[0] if prev is not None else 0.0)
        prev = im
        if n % sheet_every == 0:
            im.resize((240, 180)).save("%s/%05d.png" % (small_dir, n))
            pics.append(n)
        n += 1
    prev = None
    print("== %s: %d frames (%.1f s at 60 fps)" % (variant, n, n / 60.0))
    print("marks (s since dolphin launch):", json.dumps(marks))
    big = sorted(range(n), key=lambda i: -diffs[i])[:12]
    print("largest frame-to-frame changes (frame, mean|delta|, ground mean R,G,B, full R,G,B):")
    for i in sorted(big):
        print("  %5d  %6.2f  ground %3.0f %3.0f %3.0f   full %3.0f %3.0f %3.0f" % (
            i, diffs[i], *grounds[i], *fulls[i]))
    print("trace (frame, full R,G,B, ground R,G,B, top R,G,B):")
    for i in range(0, n, 30):
        print("  %5d  %3.0f %3.0f %3.0f   %3.0f %3.0f %3.0f   %3.0f %3.0f %3.0f" % (
            i, *fulls[i], *grounds[i], *tops[i]))
    cols, tw, th = 5, 240, 180
    rows = (len(pics) + cols - 1) // cols
    sheet = Image.new("RGB", (tw * cols, th * rows))
    for k, i in enumerate(pics):
        sheet.paste(Image.open("%s/%05d.png" % (small_dir, i)), ((k % cols) * tw, (k // cols) * th))
    sheet.save(d + "/sheet.png")
    print("sheet %s/sheet.png: %d pictures, 1 per %d frames (%s ...)" % (
        d, len(pics), sheet_every, ", ".join(str(p) for p in pics[:4])))
    saved = []
    if save:
        want = set(save)
        for i, im in enumerate(frames(d)):
            if i in want:
                path = "%s/frame_%04d.png" % (d, i)
                im.save(path)
                print("saved", path)
                saved.append(i)
            if i > max(want):
                break
    return n


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("variants", nargs="*")
    ap.add_argument("--sheet-every", type=int, default=60)
    ap.add_argument("--save", default="", help="frame numbers to save at full size")
    a = ap.parse_args()
    save = [int(x) for x in a.save.split(",") if x.strip()]
    variants = a.variants or [v for v in ("earth", "area", "distinct", "area_force", "area_menu")
                              if os.path.isdir(os.path.join(OUT, v))]
    for v in variants:
        if os.path.isdir(os.path.join(OUT, v)):
            analyze(v, a.sheet_every, save)


if __name__ == "__main__":
    sys.exit(main())
