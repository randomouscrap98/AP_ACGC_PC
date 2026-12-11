#!/usr/bin/env python3
# Turn the newest Dolphin frame dumps of this dir's user folder into PNGs (F12-free "screenshots"):
# every --every-th frame of the last --tail frames of the last --files AVIs.
# Usage (from this dir): ../out/gc_venv/bin/python frames.py --tag on --tail 60 --every 6
import argparse
import glob
import os
import sys

import av
from PIL import Image

HERE = os.path.abspath(os.path.dirname(os.path.abspath(__file__)) + "/../../../ignore/out/gc/gameplay")
DUMP = HERE + "/dolphin_user/Dump/Frames"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--tag", required=True)
    ap.add_argument("--tail", type=int, default=60, help="frames to take from the end of the last dump")
    ap.add_argument("--every", type=int, default=1)
    ap.add_argument("--files", type=int, default=2)
    a = ap.parse_args()
    paths = sorted(glob.glob(DUMP + "/*.avi"))[-a.files:]
    if not paths:
        sys.exit("no frame dump in " + DUMP)
    frames = []
    for path in paths:
        for frame in av.open(path).decode(video=0):
            frames.append(frame.to_image())
    print("%d frames in %s" % (len(frames), ", ".join(os.path.basename(p) for p in paths)))
    picked = frames[-a.tail::a.every] if a.tail else frames[::a.every]
    out = HERE + "/shots"
    os.makedirs(out, exist_ok=True)
    for old in glob.glob("%s/%s_[0-9]*.png" % (out, a.tag)):
        os.remove(old)
    for i, img in enumerate(picked):
        img.save("%s/%s_%03d.png" % (out, a.tag, i))
    print("%d PNGs in %s/%s_*.png (%dx%d)" % (len(picked), out, a.tag, picked[0].width, picked[0].height))


if __name__ == "__main__":
    main()
