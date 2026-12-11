#!/usr/bin/env python3
# Walks the actor lists and the structure slot pool in a Dolphin savestate (GC build), to find list cycles.
# Needs: lz4 (uv venv + uv pip install lz4), the exact build the player ran (static.elf + foresta.plf), and the
# REL bss base from the diag log's "addresses:" line (gc_ap_mbox_mem's run address).
# usage: state_actor_walk.py STATE.sav --tree GC_TREE --mbox 81490360
# Savestate format seen with Dolphin 2606: 0x40 = one LZ4 block (uncompressed size: u32 at 0x34). MEM1 is found by
# the mailbox magic (its run address is gc_ap_mbox_mem). Offsets: research/gc_acre_freeze.md.
import argparse
import struct
import subprocess

import lz4.block

ap = argparse.ArgumentParser()
ap.add_argument("state")
ap.add_argument("--tree", required=True)
ap.add_argument("--mbox", required=True, help="gc_ap_mbox_mem run address (diag log 'addresses:' bss)")
a = ap.parse_args()

d = open(a.state, "rb").read()
s = lz4.block.decompress(d[0x40:], uncompressed_size=struct.unpack_from("<I", d, 0x34)[0])
mbox = int(a.mbox, 16)
BASE = s.find(struct.pack(">II", 0x41434150, 0x4D424F58)) - (mbox - 0x80000000)


def rd(addr, n):
    o = BASE + (addr - 0x80000000)
    return s[o:o + n]


def u32(addr): return struct.unpack(">I", rd(addr, 4))[0]
def s16(addr): return struct.unpack(">h", rd(addr, 2))[0]
def u16(addr): return struct.unpack(">H", rd(addr, 2))[0]
def f32(addr): return struct.unpack(">f", rd(addr, 4))[0]


out = subprocess.run([a.tree + "/build/binutils/powerpc-eabi-nm", a.tree + "/build/GAFE01_00/foresta/foresta.plf"],
                     capture_output=True, text=True).stdout
syms = {p[2]: int(p[0], 16) for p in (l.split() for l in out.splitlines()) if len(p) == 3}
bss = mbox - syms["gc_ap_mbox_mem"]

def actor(addr):
    return "%x id %d npc %04x blk %d,%d pos %.0f,%.0f prev %x next %x mv %x" % (
        addr, s16(addr), u16(addr + 6), rd(addr + 8, 1)[0], rd(addr + 9, 1)[0], f32(addr + 0x28), f32(addr + 0x30),
        u32(addr + 0x154), u32(addr + 0x158), u32(addr + 0x164))


play = u32(bss + syms["gamePT"])
info = play + 0x1DA8  # GAME_PLAY.actor_info
print("gamePT %x total %d" % (play, u32(info)))
for p, part in enumerate("FG ITEM UNUSED PLAYER NPC BG EFFECT CONTROL".split()):
    n, addr = u32(info + 4 + p * 8), u32(info + 8 + p * 8)
    seen, lines = {}, []
    while addr and len(lines) < 200:
        if addr in seen:
            lines.append("CYCLE back to #%d" % seen[addr])
            break
        seen[addr] = len(lines)
        lines.append("#%d %s" % (len(lines), actor(addr)))
        addr = u32(addr + 0x158)
    print("list %d %s num %d" % (p, part, n))
    for line in lines:
        print("   " + line)

slot0 = bss + syms["aSTR_actor_cl"]
pos = BASE
while True:  # structure_actor_tbl: slot0, slot1 (just above it), ... (an actor's prev/next can hold slot0 too)
    pos = s.find(struct.pack(">I", slot0), pos + 1, BASE + 0x1800000)
    tbl = pos - BASE + 0x80000000
    if pos < 0 or slot0 < u32(tbl + 4) < slot0 + 0x1000:
        break
print("structure pool (structure_actor_tbl at %x)" % tbl)
for k in range(9):
    sl = u32(tbl + 4 * k)
    print("  %d used %d %s" % (k, u32(tbl + 36 + 4 * k), actor(sl)))
