#!/usr/bin/env python3
# Test texture pack: one DDS per line of names.txt ("<flavour> <tex1_... file name>"), each a checkerboard of 8x8
# pixel cells in two colours, at 2x the game texture's size (the HD path). Flavours = every DDS layout
# pc_texture_pack.c's load_dds_file accepts:
#   rgba     legacy header, 32-bit uncompressed (RGBA byte order)
#   dxt1     legacy FourCC DXT1          dxt5     legacy FourCC DXT5
#   bc1      DX10 BC1_UNORM              bc3      DX10 BC3_UNORM
#   bc7      DX10 BC7_UNORM              r8g8b8a8 DX10 R8G8B8A8_UNORM    b8g8r8a8 DX10 B8G8R8A8_UNORM (swapped)
# Colours are exact in every format (0 / 255 per channel; BC7: 1 / 255, odd so both endpoints' shared low bit is 1
# like alpha 255's), so both renderers decode the same pixels. Each 4x4 block is one colour: the encoders only make solid blocks.
#   texpack_gen.py <names.txt> <out dir>
import os
import re
import struct
import sys

# Two colours per flavour (so a replaced texture shows which file it came from)
COLOURS = {
    "rgba": ((255, 0, 0), (255, 255, 255)),
    "dxt1": ((0, 255, 0), (0, 0, 0)),
    "dxt5": ((0, 0, 255), (255, 255, 0)),
    "bc1": ((255, 0, 255), (0, 255, 0)),
    "bc3": ((0, 255, 255), (255, 0, 0)),
    "bc7": ((255, 255, 1), (1, 1, 255)),
    "r8g8b8a8": ((255, 255, 255), (255, 0, 255)),
    "b8g8r8a8": ((255, 0, 0), (0, 0, 255)),  # stored B, G, R, A
}
DXGI = {"bc1": 71, "bc3": 77, "bc7": 98, "r8g8b8a8": 28, "b8g8r8a8": 87}
CELL = 8


def rgb565(c):
    return (c[0] >> 3) << 11 | (c[1] >> 2) << 5 | (c[2] >> 3)


def bc1_block(c):
    v = rgb565(c)
    return struct.pack("<HHI", v, v, 0)  # both endpoints the colour, every index 0


def bc3_block(c):
    return bytes((255, 255, 0, 0, 0, 0, 0, 0)) + bc1_block(c)  # alpha 255 everywhere


def bc7_block(c):
    # Mode 6: bit 6 set, then R0 R1 G0 G1 B0 B1 A0 A1 (7 bits each, value >> 1), P0 P1 (the low bit: 1, all
    # channels odd), 63 index bits (all 0 = endpoint 0)
    bits, pos = 1 << 6, 7
    for v in (c[0], c[0], c[1], c[1], c[2], c[2], 255, 255):
        bits |= (v >> 1) << pos
        pos += 7
    bits |= 1 << 63 | 1 << 64
    return bits.to_bytes(16, "little")


def colour_at(flavour, bx, by):
    a, b = COLOURS[flavour]
    return a if ((bx * 4 // CELL) + (by * 4 // CELL)) % 2 == 0 else b


def header(flavour, w, h):
    legacy_fourcc = {"dxt1": b"DXT1", "dxt5": b"DXT5"}
    compressed = flavour not in ("rgba", "r8g8b8a8", "b8g8r8a8")
    flags = 0x1 | 0x2 | 0x4 | 0x1000 | (0x80000 if compressed else 0x8)
    block = {"dxt1": 8, "bc1": 8}.get(flavour, 16)
    pitch = ((w + 3) // 4) * ((h + 3) // 4) * block if compressed else w * 4
    if flavour == "rgba":
        pf = struct.pack("<II4sIIIII", 32, 0x41, b"\0\0\0\0", 32, 0xFF, 0xFF00, 0xFF0000, 0xFF000000)
    elif flavour in legacy_fourcc:
        pf = struct.pack("<II4sIIIII", 32, 0x4, legacy_fourcc[flavour], 0, 0, 0, 0, 0)
    else:
        pf = struct.pack("<II4sIIIII", 32, 0x4, b"DX10", 0, 0, 0, 0, 0)
    hdr = b"DDS " + struct.pack("<IIIIIII", 124, flags, h, w, pitch, 0, 1) + b"\0" * 44 + pf
    hdr += struct.pack("<IIIII", 0x1000, 0, 0, 0, 0)
    assert len(hdr) == 128
    if flavour in DXGI:
        hdr += struct.pack("<IIIII", DXGI[flavour], 3, 0, 1, 0)
    return hdr


def image(flavour, w, h):
    bw, bh = (w + 3) // 4, (h + 3) // 4
    if flavour in ("dxt1", "bc1", "dxt5", "bc3", "bc7"):
        enc = {"dxt1": bc1_block, "bc1": bc1_block, "dxt5": bc3_block, "bc3": bc3_block, "bc7": bc7_block}[flavour]
        return b"".join(enc(colour_at(flavour, bx, by)) for by in range(bh) for bx in range(bw))
    rows = []
    for y in range(h):
        row = b""
        for x in range(w):
            c = colour_at(flavour, x // 4, y // 4)
            row += bytes((c[2], c[1], c[0], 255)) if flavour == "b8g8r8a8" else bytes((c[0], c[1], c[2], 255))
        rows.append(row)
    return b"".join(rows)


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__ or "texpack_gen.py <names.txt> <out dir>")
    names, out = sys.argv[1], sys.argv[2]
    os.makedirs(out, exist_ok=True)
    count = 0
    for line in open(names):
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        flavour, name = line.split()
        m = re.match(r"tex1_(\d+)x(\d+)_", name)
        w, h = int(m.group(1)) * 2, int(m.group(2)) * 2
        with open(os.path.join(out, name), "wb") as f:
            f.write(header(flavour, w, h) + image(flavour, w, h))
        count += 1
    print(f"texpack_gen.py: {count} files in {out}")


if __name__ == "__main__":
    main()
