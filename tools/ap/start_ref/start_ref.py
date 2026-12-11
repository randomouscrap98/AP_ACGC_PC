# One PNG reference of the starting look options (faces, shirts) for yaml writers and players.
# usage: uv run --with pillow python3 start_ref.py   -> pc/res/start_reference.png
# Reads the user's ROM read-only (gc_disc.py). Pieces:
# - Faces: the memory card passport icons boy1-8.bti / girl1-8.bti (forest_2nd.arc), top 32x32 frame
#   (eyes open; the bottom one is the blink), picked by gender and face like m_card.c.
# - Shirts: tex_boy.bin + pallet_boy.bin (forest_1st.arc, both genders), shirt i = item 0x2400 + i, 32x32
#   CI4 + 16 colours each; the 16 starting shirts are 0-15 (boys' random pool 0-7, girls' 8-15,
#   m_private.c). Names from itemName_cloth (16 bytes each).
# - Background: the airmail letter (lat_letter01) rebuilt at the sheet's size: same corner/stripe quads
#   with the same texel density, right/bottom pieces moved out (stripes repeat further); the inside is
#   plain paper (no stamp quad, no writing lines).
import os
import struct
import sys

from PIL import Image

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
import gc_disc  # noqa: E402

OUT = os.path.join(gc_disc.REPO, "pc", "res", "start_reference.png")
S = 4  # game pixels -> output pixels for the letter, portraits and shirts

SHIRT_KEYS = ["flame_shirt", "paw_shirt", "wavy_pink_shirt", "future_shirt", "bold_check_shirt",
              "mint_gingham", "bad_plaid_shirt", "speedway_shirt", "folk_shirt", "daisy_shirt",
              "wavy_tan_shirt", "optical_shirt", "rugby_shirt", "sherbet_gingham", "yellow_tartan",
              "gelato_shirt"]

INK = (60, 50, 75, 255)
KEY_INK = (125, 120, 145, 255)
RED = (200, 45, 45, 255)
BLUE = (40, 70, 175, 255)


def to_image(rows):
    im = Image.new("RGBA", (len(rows[0]), len(rows)))
    im.putdata([c for r in rows for c in r])
    return im


def text(img, s, x, y, scale, color, center=False):
    rows = gc_disc.text_rows(s)
    t = Image.new("RGBA", (len(rows[0]), 16))
    t.putdata([color[:3] + (a * color[3] // 255,) for r in rows for a in r])
    t = t.resize((t.width * scale, 16 * scale), Image.NEAREST)
    if center:
        x -= t.width // 2
    img.alpha_composite(t, (int(x), int(y)))


# --- Airmail letter ---
def wrap(v, n, mode):
    if mode == "CLAMP":
        return min(max(v, 0), n - 1)
    if mode == "MIRROR":
        v %= 2 * n
        return v if v < n else 2 * n - 1 - v
    return v % n


def letter(w_units, h_units):
    pal = gc_disc.tlut(gc_disc.asset("lat_letter01_pal"), 16)
    tex = {
        "corner": (16, 16, gc_disc.decode("CI", 4, 16, 16, gc_disc.asset("lat_letter01_04_tex"), pal), "MIRROR", "MIRROR"),
        "side": (16, 32, gc_disc.decode("CI", 4, 16, 32, gc_disc.asset("lat_letter01_02_tex"), pal), "CLAMP", "REPEAT"),
        "topbot": (32, 16, gc_disc.decode("CI", 4, 32, 16, gc_disc.asset("lat_letter01_01_tex"), pal), "REPEAT", "CLAMP"),
    }
    paper = gc_disc.decode("CI", 4, 64, 32, gc_disc.asset("lat_letter01_03_tex"), pal)[0][0]  # plain edge texel
    v = gc_disc.asset("lat_letter01_v")
    verts = [struct.unpack(">hhhHhhBBBB", v[i:i + 16]) for i in range(0, len(v), 16)]
    quads = [(12, "corner"), (16, "corner"), (20, "corner"), (24, "corner"),
             (28, "side"), (32, "side"), (36, "topbot"), (40, "topbot")]

    # Original letter: x -124..124, y -86..100 (y up). New one: 0..w_units, 0..h_units (y down)
    def move(x, y):
        nx = x + 124 if x <= -109 else (w_units - (124 - x) if x >= 109 else None)
        ny = 100 - y if y >= 85 else (h_units - (y + 86) if y <= -71 else None)
        return nx, ny

    img = Image.new("RGBA", (w_units * S, h_units * S), (0, 0, 0, 0))
    inner = Image.new("RGBA", ((w_units - 30) * S, (h_units - 30) * S), paper)
    img.alpha_composite(inner, (15 * S, 15 * S))
    px = img.load()
    for first, kind in quads:
        tw, th, rows, ms, mt = tex[kind]
        q = verts[first:first + 4]
        xs = sorted({a[0] for a in q})
        ys = sorted({a[1] for a in q})
        x0, x1, y0, y1 = xs[0], xs[-1], ys[0], ys[-1]
        # UV is affine on the rectangle: per unit along x and y, from its corners
        uv = {(a[0], a[1]): (a[4] / 32, a[5] / 32) for a in q}
        s00, t00 = uv[(x0, y1)]  # top-left (y up)
        s10, t10 = uv[(x1, y1)]
        s01, t01 = uv[(x0, y0)]
        ds_dx, dt_dx = (s10 - s00) / (x1 - x0), (t10 - t00) / (x1 - x0)
        ds_dy, dt_dy = (s01 - s00) / (y1 - y0), (t01 - t00) / (y1 - y0)  # per unit going down
        nx0, ny0 = move(x0, y1)
        nx1, ny1 = move(x1, y0)
        # Stripes: the stretched end follows the other band
        if nx0 is None:
            nx0 = 15
        if nx1 is None:
            nx1 = w_units - 15
        if ny0 is None:
            ny0 = 15
        if ny1 is None:
            ny1 = h_units - 15
        for py in range(ny0 * S, ny1 * S):
            gy = (py + 0.5) / S - ny0
            for pxx in range(nx0 * S, nx1 * S):
                gx = (pxx + 0.5) / S - nx0
                s = int((s00 + ds_dx * gx + ds_dy * gy) // 1)
                t = int((t00 + dt_dx * gx + dt_dy * gy) // 1)
                c = rows[wrap(t, th, mt)][wrap(s, tw, ms)]
                if c[3] == 0:
                    continue
                if c[3] == 255:
                    px[pxx, py] = c
                else:
                    b = px[pxx, py]
                    a = c[3] / 255
                    px[pxx, py] = tuple(int(c[k] * a + b[k] * (1 - a)) for k in range(3)) + (max(b[3], c[3]),)
    return img


def main():
    a1 = gc_disc.rarc_files(gc_disc.gc_file("forest_1st.arc"))
    a2 = gc_disc.rarc_files(gc_disc.gc_file("forest_2nd.arc"))
    names = gc_disc.asset("itemName_cloth")

    cell = 228                      # column width (px): the widest key (bold_check_shirt) at 2x + a gap
    pad_x = 15 * S + 36             # border band + margin
    width = pad_x * 2 + 8 * cell
    w_units = -(-width // S)
    width = w_units * S

    # Layout top to bottom; collect draws, then size the letter to fit
    draws = []
    y = 15 * S + 28
    draws.append(("text", "Starting looks", width // 2, y, 4, INK, True))
    y += 16 * 4 + 6
    draws.append(("text", "Archipelago yaml options: name in game, key below", width // 2, y, 2, KEY_INK, True))
    y += 32 + 30

    def heading(label, color):
        nonlocal y
        draws.append(("text", label, pad_x, y, 3, color, False))
        y += 48 + 14

    # Faces: one row per gender
    heading("Faces", RED)
    for g, gname in enumerate(["boy", "girl"]):
        draws.append(("text", gname.capitalize(), pad_x, y, 2, BLUE, False))
        y += 32 + 6
        for f in range(8):
            w, h, rows = gc_disc.bti(a2["%s%d.bti" % (gname, f + 1)])
            face = to_image(rows[:32]).resize((32 * S, 32 * S), Image.NEAREST)
            cx = pad_x + f * cell + cell // 2
            draws.append(("img", face, cx - face.width // 2, y))
            draws.append(("text", "Face %d" % (f + 1), cx, y + face.height + 4, 2, INK, True))
            draws.append(("text", "face_%d" % (f + 1), cx, y + face.height + 4 + 32, 2, KEY_INK, True))
        y += 32 * S + 4 + 32 + 32 + 26

    # Shirts: the two vanilla random pools; any shirt works for either gender
    y += 10
    heading("Shirts", RED)
    for g, label in enumerate(["Boys' random pool", "Girls' random pool"]):
        draws.append(("text", label, pad_x, y, 2, BLUE, False))
        y += 32 + 6
        for k in range(8):
            i = g * 8 + k
            pal = gc_disc.tlut(a1["pallet_boy.bin"][i * 0x20:i * 0x20 + 0x20], 16)
            rows = gc_disc.decode("CI", 4, 32, 32, a1["tex_boy.bin"][i * 0x200:i * 0x200 + 0x200], pal)
            shirt = to_image(rows).resize((32 * S, 32 * S), Image.NEAREST)
            cx = pad_x + k * cell + cell // 2
            draws.append(("img", shirt, cx - shirt.width // 2, y))
            # Name on two lines: everything but the last word, then the last word
            name = bytes(names[i * 16:i * 16 + 16]).decode("latin1").strip()
            words = name.split(" ")
            lines = [" ".join(words[:-1]), words[-1]] if len(words) > 1 else [name]
            ty = y + shirt.height + 4
            for line in lines:
                draws.append(("text", line, cx, ty, 2, INK, True))
                ty += 32
            draws.append(("text", SHIRT_KEYS[i], cx, y + shirt.height + 4 + 64, 2, KEY_INK, True))
        y += 32 * S + 4 + 64 + 32 + 26

    h_units = -(-(y + 15 * S + 24) // S)
    img = letter(w_units, h_units)
    for d in draws:
        if d[0] == "img":
            img.alpha_composite(d[1], (int(d[2]), int(d[3])))
        else:
            _, s, x, yy, scale, color, center = d
            text(img, s, x, yy, scale, color, center)
    img.save(OUT)
    print("wrote", OUT, img.size)


if __name__ == "__main__":
    main()
