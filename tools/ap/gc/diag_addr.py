#!/usr/bin/env python3
# Names for the addresses in a GameCube diagnostics log (logs/AnimalCrossingGCDiag_*.txt, apworld gc_diag.py):
# FROZEN / CRASH / "still frozen" lines (pc, lr, trace) and "game state" lines. Needs the exact build the player ran
# (its static.elf + foresta.plf): the DOL is at fixed addresses, the REL moves, so its addresses go through the
# log's "addresses:" line (where gc_ap_diag_frame / gc_ap_diag_trap / gc_ap_mbox_mem were in that run).
# usage: diag_addr.py LOG [--tree GC_TREE]   (prints the log's interesting lines with names after each address)
import argparse
import bisect
import os
IGN_OUT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../../ignore/out"))  # build caches live in ignore/out
import re
import subprocess

ap = argparse.ArgumentParser()
ap.add_argument("log")
ap.add_argument("--tree", default=os.environ.get("GC_TREE", os.path.expanduser(IGN_OUT + "/ac_gc_build")))
a = ap.parse_args()
NM = a.tree + "/build/binutils/powerpc-eabi-nm"
BUILD = a.tree + "/build/GAFE01_00"


def nm(path):
    # -> {section letter group: sorted [(addr, name)]}, T/t text, D/d/R/r data, B/b bss
    groups = {"text": [], "data": [], "bss": []}
    kind = {"T": "text", "t": "text", "D": "data", "d": "data", "R": "data", "r": "data", "B": "bss", "b": "bss"}
    out = subprocess.run([NM, "-n", path], capture_output=True, text=True).stdout
    for line in out.splitlines():
        p = line.split()
        if len(p) == 3 and p[1] in kind:
            groups[kind[p[1]]].append((int(p[0], 16), p[2]))
    for v in groups.values():
        v.sort()
    return groups


def name_in(table, addr):
    i = bisect.bisect_right(table, (addr, "￿")) - 1
    if i < 0:
        return None
    base, name = table[i]
    return "%s+0x%x" % (name, addr - base)


static = nm(BUILD + "/static.elf")
rel = nm(BUILD + "/foresta/foresta.plf")
rel_sym = {n: (g, off) for g, v in rel.items() for off, n in v}

# REL section base per run: anchor address - the anchor's section offset
bases = None
static_text = [x for x in static["text"]]
static_lo, static_hi = static_text[0][0], static_text[-1][0] + 0x10000


def name(addr):
    if static_lo <= addr < static_hi:
        return name_in(static["text"], addr)
    if bases:
        for group in ("text", "data", "bss"):
            off = addr - bases[group]
            if 0 <= off < 0x400000:
                n = name_in(rel[group], off)
                if n:
                    return n + " (rel)"
    return None


for line in open(a.log, encoding="utf-8"):
    m = re.search(r"addresses: text ([0-9a-f]{8}) data ([0-9a-f]{8}) bss ([0-9a-f]{8})", line)
    if m:
        anchors = dict(zip(("text", "data", "bss"), (int(x, 16) for x in m.groups())))
        names = {"text": "gc_ap_diag_frame", "data": "gc_ap_diag_trap", "bss": "gc_ap_mbox_mem"}
        bases = {g: anchors[g] - rel_sym[names[g]][1] for g in names}
        print(line.rstrip())
        continue
    if not any(k in line for k in ("FROZEN:", "CRASH:", "still frozen", "game state", "game found")):
        continue
    print(line.rstrip())
    for addr in re.findall(r"\b([0-9a-f]{8})\b", line):
        n = name(int(addr, 16))
        if n:
            print("    %s %s" % (addr, n))
