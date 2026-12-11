# Review helpers for map_run.py shots (run in game_out_map/, uv run -q --with pillow python ../../../../../tests/ui_shot/map_sheet.py ...):
#   sheet <prefix>          bubble crops of all 30 acres -> <prefix>_bubbles.png
#   outline <prefix>...     groups acres by identical bubble top outline (strong blue mask): 1 group = no shift
import glob
import sys

from PIL import Image


def sheet(pre):
    files = sorted(glob.glob(pre + "_acre_[A-F]?.png"))
    W, H = Image.open(files[0]).size
    box = (int(W * 0.12), int(H * 0.28), int(W * 0.47), int(H * 0.80))
    cw, ch = box[2] - box[0], box[3] - box[1]
    cols = 6
    rows = (len(files) + cols - 1) // cols
    out = Image.new("RGB", (cw * cols, ch * rows))
    for i, f in enumerate(files):
        out.paste(Image.open(f).crop(box), ((i % cols) * cw, (i // cols) * ch))
    out.thumbnail((1800, 1800))
    out.save(pre + "_bubbles.png")
    print(pre + "_bubbles.png", len(files))


def outline(pre):
    files = sorted(glob.glob(pre + "_acre_[A-F]?.png"))
    W, H = Image.open(files[0]).size
    box = (int(W * 0.12), int(H * 0.28), int(W * 0.47), int(H * 0.50))
    groups = {}
    for f in files:
        im = Image.open(f).convert("RGB").crop(box)
        mask = bytes(1 if (b > 180 and r < 110 and g < 130) else 0 for (r, g, b) in im.getdata())
        groups.setdefault(mask, []).append(f.split("_acre_")[1][:2])
    print(pre, len(groups), "distinct top outlines:", list(groups.values()))


if __name__ == "__main__":
    for p in sys.argv[2:]:
        (sheet if sys.argv[1] == "sheet" else outline)(p)
