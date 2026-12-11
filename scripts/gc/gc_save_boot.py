# Boots a GC disc with a given GCI save in Dolphin's Card A folder, presses Start / A through the title and
# continue flow, dumps frames and writes a contact sheet. Question it answers: does this save load on the GC build?
# Usage: ignore/out/gc_venv/bin/python gc_save_boot.py [--gci FILE] [--disc DOL/ISO] [--seconds N] [--tag NAME]
# Output: ignore/out/gc/shots/<tag>_NNNN.png + <tag>_sheet.png (frame numbers of the dump, 60 per second).
import argparse
import glob
import os
import shutil
import time

from dolphin_run import OUT, dolphin
from gc_pad import USER, Pad, pad_setup

HERE = os.path.dirname(os.path.abspath(__file__))
FIXTURE = os.path.abspath(HERE + "/../../tests/render/fixture_save/card_a/DobutsunomoriP_MURA.gci")
DISC = OUT + "/disc_build/sys/main.dol"


def install_gci(gci):
    card = USER + "/GC/USA/Card A"
    shutil.rmtree(card, ignore_errors=True)
    os.makedirs(card)
    head = open(gci, "rb").read(6).decode()  # game id + maker code, e.g. GAFE01
    shutil.copy(gci, "%s/%s-%s-%s" % (card, head[4:6], head[:4], "DobutsunomoriP_MURA.gci"))


def sheet(tag, every):
    import av
    from PIL import Image
    dumps = sorted(glob.glob(USER + "/Dump/Frames/*.avi"))
    if not dumps:
        print("no frame dump")
        return
    shots = []
    for path in dumps:  # one file per resolution change; frames numbered across all of them
        for frame in av.open(path).decode(video=0):
            shots.append(frame.to_image())
    picks = list(range(0, len(shots), every))
    os.makedirs(OUT + "/shots", exist_ok=True)
    for old in glob.glob("%s/shots/%s_[0-9]*.png" % (OUT, tag)):  # a longer earlier run's pictures
        os.remove(old)
    for i in picks:
        shots[i].save("%s/shots/%s_%04d.png" % (OUT, tag, i))
    w, h = 320, 240
    cols = 4
    rows = (len(picks) + cols - 1) // cols
    out = Image.new("RGB", (w * cols, h * rows))
    for n, i in enumerate(picks):
        out.paste(shots[i].resize((w, h)), ((n % cols) * w, (n // cols) * h))
    out.save("%s/shots/%s_sheet.png" % (OUT, tag))
    print("%d frames, sheet %s/shots/%s_sheet.png" % (len(shots), OUT, tag))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--gci", default=FIXTURE)
    ap.add_argument("--disc", default=DISC)
    ap.add_argument("--seconds", type=int, default=60)
    ap.add_argument("--tag", default="save_boot")
    ap.add_argument("--every", type=int, default=300, help="sheet: one picture per N dumped frames")
    a = ap.parse_args()
    install_gci(a.gci)
    shutil.rmtree(USER + "/Dump/Frames", ignore_errors=True)
    pad_setup()
    extra = ("-v", "Vulkan", "-C", "Dolphin.Movie.DumpFrames=True")
    with dolphin(a.disc, extra=extra):
        p = Pad()
        time.sleep(16)  # boot to the title
        t0 = time.time()
        while time.time() - t0 < a.seconds:
            p.tap("START", after=1.0)
            for _ in range(3):
                p.tap("A", after=1.0)
    sheet(a.tag, a.every)


if __name__ == "__main__":
    main()
