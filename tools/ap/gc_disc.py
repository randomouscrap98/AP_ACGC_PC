# Read files from the user's AC disc image (build/windows32/bin/rom/*.ciso), read only.
# Same reader as pc/tools/ap/dump_msg.py and paper_dump.py (those keep their own copies).
# Also: foresta.rel assets (offsets from pc/src/pc_assets.c), GX texture decode (as paper_dump.py), BTI images
# and the game font.
import glob
import os
import re
import struct

REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../.."))
ROM = glob.glob(REPO + "/build/windows32/bin/rom/*.ciso")[0]

_f = open(ROM, "rb")
_hdr = _f.read(0x8000)
assert _hdr[:4] == b"CISO"
_bs = struct.unpack("<I", _hdr[4:8])[0]
_phys = {}
for _i, _b in enumerate(_hdr[8:0x8000]):
    if _b:
        _phys[_i] = len(_phys)


def read(off, size):
    out = bytearray()
    while size:
        blk, o = divmod(off, _bs)
        take = min(size, _bs - o)
        if blk in _phys:
            _f.seek(0x8000 + _phys[blk] * _bs + o)
            out += _f.read(take)
        else:
            out += bytes(take)
        off += take
        size -= take
    return bytes(out)


def gc_file(want):
    # A file of the disc's file system, by name
    fo, fs = struct.unpack(">II", read(0x424, 8))
    fst = read(fo, fs)
    cnt = struct.unpack(">I", fst[8:12])[0]
    strs = fst[cnt * 12:]
    for i in range(1, cnt):
        w, a, b = struct.unpack(">III", fst[i * 12:i * 12 + 12])
        if not (w >> 24) and strs[w & 0xFFFFFF:].split(b"\0")[0].decode() == want:
            return read(a, b)
    raise KeyError(want)


def yaz0(src):
    if src[:4] != b"Yaz0":
        return src
    dsz = struct.unpack(">I", src[4:8])[0]
    out = bytearray()
    p = 16
    while len(out) < dsz:
        code = src[p]
        p += 1
        for bit in range(8):
            if len(out) >= dsz:
                break
            if code & (0x80 >> bit):
                out.append(src[p])
                p += 1
            else:
                b1, b2 = src[p], src[p + 1]
                p += 2
                d = ((b1 & 0xF) << 8 | b2) + 1
                ln = b1 >> 4
                if ln == 0:
                    ln = src[p] + 0x12
                    p += 1
                else:
                    ln += 2
                s = len(out) - d
                for k in range(ln):
                    out.append(out[s + k])
    return bytes(out)


def rarc_files(arc):
    # name -> decompressed bytes of every file in a RARC archive (dirs skipped)
    arc = yaz0(arc)
    assert arc[:4] == b"RARC", arc[:4]
    data_off = struct.unpack(">I", arc[0xC:0x10])[0] + 0x20
    info = 0x20
    foff = struct.unpack(">I", arc[info + 12:info + 16])[0]
    stroff = struct.unpack(">I", arc[info + 0x14:info + 0x18])[0]
    fe = info + foff
    st = info + stroff
    out = {}
    for i in range(struct.unpack(">I", arc[info + 8:info + 12])[0]):
        e = fe + i * 20
        _, _, attr_noff, doff, dsz = struct.unpack(">HHIII", arc[e:e + 16])
        attr = attr_noff >> 24
        name = arc[st + (attr_noff & 0xFFFFFF):].split(b"\0")[0].decode()
        if attr & 2:
            continue
        out[name] = yaz0(arc[data_off + doff:data_off + doff + dsz])
    return out


# --- foresta.rel assets, textures, font ---
_assets = None


def asset(sym):
    # foresta.rel asset by symbol (big-endian bytes)
    global _assets
    if _assets is None:
        rel = yaz0(gc_file("foresta.rel.szs"))
        _assets = {}
        for m in re.finditer(r'\{"[^"]*", (\w+), (0x[0-9A-Fa-f]+), (0x[0-9A-Fa-f]+), 0, \d\}',
                             open(REPO + "/pc/src/pc_assets.c").read()):
            sym_, size, off = m.group(1), int(m.group(2), 16), int(m.group(3), 16)
            _assets[sym_] = rel[off:off + size]
    return _assets[sym]


# --- GX textures -> rows of (r, g, b, a) ---
def rgb5a3(v):
    if v & 0x8000:
        return ((v >> 10 & 31) * 255 // 31, (v >> 5 & 31) * 255 // 31, (v & 31) * 255 // 31, 255)
    return ((v >> 8 & 15) * 17, (v >> 4 & 15) * 17, (v & 15) * 17, (v >> 12 & 7) * 255 // 7)


def tlut(data, count):
    return [struct.unpack(">H", data[i * 2:i * 2 + 2])[0] for i in range(count)]


def decode(fmt, bits, w, h, data, pal=None):
    # fmt "CI" (pal = list of RGB5A3 values), "I", "IA" or "RGBA" (RGB5A3); bits 4, 8 or 16
    px = [[(0, 0, 0, 0)] * w for _ in range(h)]
    bw, bh = {4: (8, 8), 8: (8, 4), 16: (4, 4)}[bits]
    p = 0
    for by in range(0, h, bh):
        for bx in range(0, w, bw):
            for y in range(bh):
                for x in range(bw):
                    if bits == 4:
                        v = data[p >> 1] >> (0 if p & 1 else 4) & 15
                        p += 1
                    elif bits == 8:
                        v = data[p]
                        p += 1
                    else:
                        v = data[p] << 8 | data[p + 1]
                        p += 2
                    if by + y >= h or bx + x >= w:
                        continue
                    if fmt == "CI":
                        c = rgb5a3(pal[v]) if v < len(pal) else (255, 0, 255, 255)
                    elif fmt == "I":
                        i = v * 17 if bits == 4 else v
                        c = (i, i, i, i)
                    elif fmt == "IA" and bits == 8:
                        i = (v & 15) * 17
                        c = (i, i, i, (v >> 4) * 17)
                    elif fmt == "IA":
                        c = (v & 255, v & 255, v & 255, v >> 8)
                    elif fmt == "RGBA":
                        c = rgb5a3(v)
                    else:
                        raise ValueError(fmt)
                    px[by + y][bx + x] = c
    return px


def bti(data):
    # BTI with a CI8 or CI4 image and an RGB5A3 palette -> (w, h, rows)
    fmt, _, w, h = struct.unpack(">BBHH", data[0:6])
    n_pal = struct.unpack(">H", data[0x0A:0x0C])[0]
    pal_off = struct.unpack(">I", data[0x0C:0x10])[0]
    img_off = struct.unpack(">I", data[0x1C:0x20])[0]
    bits = {0x08: 4, 0x09: 8}[fmt]
    return w, h, decode("CI", bits, w, h, data[img_off:], tlut(data[pal_off:], n_pal))


# --- Game font (FONT_nes_tex_font1: I4 atlas, 16 x 16 cells of 12 x 16) ---
_font = None


def _font_data():
    global _font
    if _font is None:
        atlas = decode("I", 4, 192, 256, asset("FONT_nes_tex_font1"))
        text = open(REPO + "/src/game/m_font_offset.c_inc").read()
        body = re.search(r"offset_data\[256\] = \{(.*?)\};", text, re.S).group(1)
        offsets = [int(x) for x in re.findall(r"\d+", body)]
        assert len(offsets) == 256
        _font = (atlas, offsets)
    return _font


def font_char(c):
    # Game font code for an ASCII character (letters, digits and most punctuation are in place)
    return {"'": 0x27}.get(c, ord(c))


def text_width(s):
    _, offsets = _font_data()
    return sum(12 - offsets[font_char(c)] for c in s)


def text_rows(s):
    # Text as rows of alpha (0-255), 16 high, width text_width(s): each glyph is the left
    # 12 - offset columns of its cell (as pc_text_draw)
    atlas, offsets = _font_data()
    w = text_width(s)
    rows = [[0] * w for _ in range(16)]
    x = 0
    for ch in s:
        c = font_char(ch)
        cw = 12 - offsets[c]
        cx, cy = (c & 15) * 12, (c >> 4) * 16
        for y in range(16):
            for i in range(cw):
                rows[y][x + i] = atlas[cy + y][cx + i][3]
        x += cw
    return rows
