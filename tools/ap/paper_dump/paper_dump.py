# Render every letter stationery (paper) design to PNG, as the letter board draws it
# (m_board_ovl.c: lat_letter_mode + paper_disp_model[i], then lat_letter_sen_mode + paper_disp_sen_model[i]).
# usage: paper_dump.py [scale]   -> out/NN_name.png (NN = paper_type 0-63) + out/all.png contact sheet
# Reads the user's ROM (build/windows32/bin/rom/*.ciso) read-only; offsets come from pc/src/pc_assets.c.
import struct, sys, re, os, glob, zlib
HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
OUT = os.path.normpath(os.path.join(HERE, "../../../ignore/out/tools/paper_dump/out"))
SCALE = int(sys.argv[1]) if len(sys.argv) > 1 else 2

# --- ROM access (same as pc/tools/ap/dump_msg.py) ---
ROM = glob.glob(REPO + "/build/windows32/bin/rom/*.ciso")[0]
f = open(ROM, "rb"); hdr = f.read(0x8000)
assert hdr[:4] == b"CISO"
bs = struct.unpack("<I", hdr[4:8])[0]
phys = {}; n = 0
for i, b in enumerate(hdr[8:0x8000]):
    if b: phys[i] = n; n += 1
def read(off, size):
    out = bytearray()
    while size:
        blk, o = divmod(off, bs); take = min(size, bs - o)
        if blk in phys: f.seek(0x8000 + phys[blk] * bs + o); out += f.read(take)
        else: out += bytes(take)
        off += take; size -= take
    return bytes(out)
def gc_file(want):
    fo, fs = struct.unpack(">II", read(0x424, 8)); fst = read(fo, fs)
    cnt = struct.unpack(">I", fst[8:12])[0]; strs = fst[cnt*12:]
    for i in range(1, cnt):
        w, a, b = struct.unpack(">III", fst[i*12:i*12+12])
        if not (w >> 24) and strs[w & 0xFFFFFF:].split(b"\0")[0].decode() == want: return read(a, b)
    raise KeyError(want)
def yaz0(src):
    if src[:4] != b"Yaz0": return src
    dsz = struct.unpack(">I", src[4:8])[0]; out = bytearray(); p = 16
    while len(out) < dsz:
        code = src[p]; p += 1
        for bit in range(8):
            if len(out) >= dsz: break
            if code & (0x80 >> bit): out.append(src[p]); p += 1
            else:
                b1, b2 = src[p], src[p+1]; p += 2
                d = ((b1 & 0xF) << 8 | b2) + 1; ln = b1 >> 4
                if ln == 0: ln = src[p] + 0x12; p += 1
                else: ln += 2
                s = len(out) - d
                for k in range(ln): out.append(out[s + k])
    return bytes(out)

REL = yaz0(gc_file("foresta.rel.szs"))
ASSETS = {}  # symbol -> bytes (big-endian, straight from foresta.rel)
for m in re.finditer(r'\{"[^"]*", (\w+), (0x[0-9A-Fa-f]+), (0x[0-9A-Fa-f]+), 0, \d\}',
                     open(REPO + "/pc/src/pc_assets.c").read()):
    sym, size, off = m.group(1), int(m.group(2), 16), int(m.group(3), 16)
    ASSETS[sym] = REL[off:off + size]

# --- GX texture decode -> list of (r,g,b,a) rows ---
def c5a3(v):
    if v & 0x8000: return ((v >> 10 & 31) * 255 // 31, (v >> 5 & 31) * 255 // 31, (v & 31) * 255 // 31, 255)
    return ((v >> 8 & 15) * 17, (v >> 4 & 15) * 17, (v & 15) * 17, (v >> 12 & 7) * 255 // 7)
def decode(fmt, siz, w, h, data, tlut):
    px = [[(0, 0, 0, 0)] * w for _ in range(h)]
    bw, bh, bpp = {4: (8, 8, 4), 8: (8, 4, 8), 16: (4, 4, 16)}[siz]
    p = 0
    for by in range(0, h, bh):
        for bx in range(0, w, bw):
            for y in range(bh):
                for x in range(bw):
                    if bpp == 4: v = data[p >> 1] >> (0 if p & 1 else 4) & 15; p += 1
                    elif bpp == 8: v = data[p]; p += 1
                    else: v = data[p] << 8 | data[p + 1]; p += 2
                    if by + y >= h or bx + x >= w: continue
                    if fmt == "CI": c = c5a3(tlut[v]) if v < len(tlut) else (255, 0, 255, 255)
                    elif fmt == "I": i = v * 17 if bpp == 4 else v; c = (i, i, i, i)
                    elif fmt == "IA" and bpp == 8: i = (v & 15) * 17; c = (i, i, i, (v >> 4) * 17)
                    elif fmt == "IA": c = (v & 255, v & 255, v & 255, v >> 8)
                    elif fmt == "RGBA": c = c5a3(v)
                    else: raise ValueError(fmt)
                    px[by + y][bx + x] = c
    return px

# --- display list parsing (from the decomp .c sources) ---
SRC = {}
for path in glob.glob(REPO + "/src/data/model/lat_letter*.c"):
    text = open(path).read()
    for m in re.finditer(r"Gfx (\w+)\[\] = \{(.*?)\n\};", text, re.S):
        SRC[m.group(1)] = re.findall(r"(gs\w+)\((.*?)\),?\s*$", m.group(2), re.M)

def wrap(v, n, mode):
    v = int(v // 1)
    if mode == "GX_CLAMP": return min(max(v, 0), n - 1)
    if mode == "GX_MIRROR":
        v %= 2 * n
        return v if v < n else 2 * n - 1 - v
    return v % n

class State:
    def __init__(s):
        s.tlut = []; s.tex = None; s.wrap = ("GX_REPEAT", "GX_REPEAT")
        s.prim = (255, 255, 255, 255); s.verts = [None] * 64
        s.comb = ["TEXEL0", "0", "SHADE", "0", "0", "0", "0", "TEXEL0"]

def combine(st, t, shade):
    src = {"TEXEL0": t, "SHADE": shade, "PRIMITIVE": st.prim, "0": (0, 0, 0, 0), "1": (255, 255, 255, 255)}
    a, b, c, d, A, B, C, D = (src.get(x, (0, 0, 0, 0)) for x in st.comb)
    col = tuple(max(0, min(255, (a[k] - b[k]) * c[k] // 255 + d[k])) for k in range(3))
    al = max(0, min(255, (A[3] - B[3]) * C[3] // 255 + D[3]))
    return col + (al,)

def raster(img, st, i0, i1, i2):
    v = [st.verts[i] for i in (i0, i1, i2)]
    (x0, y0), (x1, y1), (x2, y2) = [(p[0], p[1]) for p in v]
    area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0)
    if area == 0 or st.tex is None: return
    w, h, px = st.tex
    for y in range(int(min(y0, y1, y2)), int(max(y0, y1, y2)) + 1):
        for x in range(int(min(x0, x1, x2)), int(max(x0, x1, x2)) + 1):
            cx, cy = x + 0.5, y + 0.5
            l1 = ((x2 - x1) * (cy - y1) - (y2 - y1) * (cx - x1)) / area
            l2 = ((x0 - x2) * (cy - y2) - (y0 - y2) * (cx - x2)) / area
            l3 = 1 - l1 - l2
            if min(l1, l2, l3) < -1e-6: continue
            u = l1 * v[0][2] + l2 * v[1][2] + l3 * v[2][2]
            t = l1 * v[0][3] + l2 * v[1][3] + l3 * v[2][3]
            shade = tuple(int(l1 * v[0][4][k] + l2 * v[1][4][k] + l3 * v[2][4][k]) for k in range(4))
            c = combine(st, px[wrap(t, h, st.wrap[1])][wrap(u, w, st.wrap[0])], shade)
            img.blend(x, y, c)

def run(name, st, img):
    for cmd, args in SRC[name]:
        a = [x.strip() for x in args.split(",")]
        if cmd == "gsSPDisplayList": run(a[0], st, img)
        elif cmd == "gsDPSetCombineLERP": st.comb = a[:4] + a[4:8]
        elif cmd == "gsDPSetPrimColor": st.prim = tuple(int(x) for x in a[2:6])
        elif cmd == "gsDPLoadTLUT_Dolphin":
            d = ASSETS[a[3]]; st.tlut = [d[i] << 8 | d[i + 1] for i in range(0, len(d), 2)]
        elif cmd == "gsDPSetTextureImage_Dolphin":
            fmt = a[0].replace("G_IM_FMT_", ""); siz = int(re.sub(r"\D", "", a[1]))
            w, h = int(a[2]), int(a[3])
            st.tex = (w, h, decode(fmt, siz, w, h, ASSETS[a[4]], st.tlut))
        elif cmd == "gsDPSetTile_Dolphin": st.wrap = (a[3], a[4])
        elif cmd == "gsSPVertex":
            m = re.match(r"&?(\w+)(?:\[(\d+)\])?", a[0]); sym, first = m.group(1), int(m.group(2) or 0)
            d = ASSETS[sym]
            for k in range(int(a[1])):
                x, y, z, _, s, t, r, g, b, al = struct.unpack(">hhhHhhBBBB", d[(first + k) * 16:(first + k + 1) * 16])
                st.verts[int(a[2]) + k] = img.to_px(x, y) + (s / 32, t / 32, (r, g, b, al))
        elif cmd == "gsSP2Triangles":
            raster(img, st, int(a[0]), int(a[1]), int(a[2])); raster(img, st, int(a[4]), int(a[5]), int(a[6]))
        elif cmd == "gsSP1Triangle": raster(img, st, int(a[0]), int(a[1]), int(a[2]))
        elif cmd in ("gsSPNTrianglesInit_5b", "gsSPNTriangles_5b"):
            idx = [int(x) for x in a[1:] if x] if cmd.startswith("gsSPNTrianglesInit") else [int(x) for x in a]
            for k in range(0, len(idx) - 2, 3): raster(img, st, *idx[k:k + 3])  # 0,0,0 padding is degenerate

def verts_of(name, out):
    for cmd, args in SRC.get(name, []):
        a = [x.strip() for x in args.split(",")]
        if cmd == "gsSPDisplayList": verts_of(a[0], out)
        elif cmd == "gsSPVertex":
            m = re.match(r"&?(\w+)(?:\[(\d+)\])?", a[0]); first = int(m.group(2) or 0)
            d = ASSETS[m.group(1)]
            for k in range(int(a[1])): out.append(struct.unpack(">hh", d[(first + k) * 16:(first + k) * 16 + 4]))

class Image:
    def __init__(s, x0, y1, w, h):
        s.x0, s.y1, s.w, s.h = x0, y1, w, h
        s.px = [[(232, 232, 232)] * w for _ in range(h)]  # light grey = not covered by the paper
    def to_px(s, x, y): return ((x - s.x0) * SCALE, (s.y1 - y) * SCALE)  # model y points up
    def blend(s, x, y, c):
        if 0 <= x < s.w and 0 <= y < s.h:
            o = s.px[y][x]; a = c[3]
            s.px[y][x] = tuple((c[k] * a + o[k] * (255 - a)) // 255 for k in range(3))

def png(path, rows):
    h, w = len(rows), len(rows[0])
    raw = b"".join(b"\0" + bytes(v for p in r for v in p) for r in rows)
    chunk = lambda t, d: struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
    open(path, "wb").write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
                           + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))

# paper index -> models, as the board draws them
board = open(REPO + "/src/game/m_board_ovl.c").read()
def table(name):
    body = re.search(r"static Gfx\* " + name + r"\[PAPER_NUM\] = \{(.*?)\};", board, re.S).group(1)
    return [x.strip() for x in body.split(",") if x.strip()]
models, sens = table("paper_disp_model"), table("paper_disp_sen_model")
names = {int(v, 16) - 0x2000: k for k, v in re.findall(r'"([^"]+)": (0x20[0-3][0-9a-fA-F]),',
                                                         open(REPO + "/apworld/animal_crossing/game_items.py").read())}
os.makedirs(OUT, exist_ok=True)
pics = []
for i in range(64):
    vs = []; verts_of(models[i], vs)
    x0, x1 = min(v[0] for v in vs), max(v[0] for v in vs)
    y0, y1 = min(v[1] for v in vs), max(v[1] for v in vs)
    img = Image(x0, y1, (x1 - x0) * SCALE, (y1 - y0) * SCALE)
    st = State(); run("lat_letter_mode", st, img); run(models[i], st, img)
    if sens[i] != "NULL": run("lat_letter_sen_mode", st, img); run(sens[i], st, img)
    label = re.sub(r"\W+", "_", names.get(i, "unknown")).strip("_")
    png(os.path.join(OUT, "%02d_%s.png" % (i, label)), img.px)
    pics.append(img.px)
    print(i, models[i], sens[i], names.get(i))

# contact sheet, 8 per row, in paper_type order
cw, ch = max(len(p[0]) for p in pics), max(len(p) for p in pics)
sheet = [[(40, 40, 40)] * (8 * (cw + 4)) for _ in range(8 * (ch + 4))]
for i, p in enumerate(pics):
    ox, oy = (i % 8) * (cw + 4) + 2, (i // 8) * (ch + 4) + 2
    for y, r in enumerate(p): sheet[oy + y][ox:ox + len(r)] = r
png(os.path.join(OUT, "all.png"), sheet)
