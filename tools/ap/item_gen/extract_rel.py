import struct, sys
import os
REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
ROM = os.path.join(REPO, "build/windows32/bin/rom/Animal Crossing (USA, Canada).ciso")
f = open(ROM, "rb"); hdr = f.read(0x8000)
assert hdr[:4] == b"CISO"
bs = struct.unpack("<I", hdr[4:8])[0]
bmap = hdr[8:0x8000]
phys = {}; n = 0
for i, b in enumerate(bmap):
    if b: phys[i] = n; n += 1
def read(off, size):
    out = bytearray()
    while size:
        blk, o = divmod(off, bs); take = min(size, bs - o)
        if blk in phys:
            f.seek(0x8000 + phys[blk] * bs + o); out += f.read(take)
        else: out += bytes(take)
        off += take; size -= take
    return bytes(out)
fst_off, fst_sz = struct.unpack(">II", read(0x424, 8))
fst = read(fst_off, fst_sz)
cnt = struct.unpack(">I", fst[8:12])[0]
strs = fst[cnt*12:]
for i in range(1, cnt):
    w, a, b = struct.unpack(">III", fst[i*12:i*12+12])
    name = strs[w & 0xFFFFFF:].split(b"\0")[0].decode()
    if name == "foresta.rel.szs" and not (w >> 24): data = read(a, b); break
assert data[:4] == b"Yaz0"
dsz = struct.unpack(">I", data[4:8])[0]
src = data; out = bytearray(); p = 16
while len(out) < dsz:
    code = src[p]; p += 1
    for bit in range(8):
        if len(out) >= dsz: break
        if code & (0x80 >> bit):
            out.append(src[p]); p += 1
        else:
            b1, b2 = src[p], src[p+1]; p += 2
            dist = ((b1 & 0xF) << 8 | b2) + 1
            ln = b1 >> 4
            if ln == 0: ln = src[p] + 0x12; p += 1
            else: ln += 2
            s = len(out) - dist
            for k in range(ln): out.append(out[s + k])
open("foresta.rel", "wb").write(out)
print(len(out))
