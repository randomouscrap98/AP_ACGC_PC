# Boot a GC build in the sandbox Dolphin and follow which game state runs (0.7.0 phase 1 "boots to the title").
# Polls game_class_p->exec in foresta.rel's bss and names the function it points to. Prints each change.
# Usage (venv from dolphin_setup.sh):
#   ignore/out/gc_venv/bin/python gc_boot_check.py DISC [--syms plf|symbols.txt] [--seconds N]
#   DISC: an ISO/CISO, or an extracted disc's sys/main.dol (Dolphin boots the folder as a disc).
#   --syms: our build's foresta.plf (default) or the vanilla config/GAFE01_00/foresta/symbols.txt.
# Exit 0 when the title (play scene, exec = play_main) was reached.
import argparse
import os
import re
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from dolphin_run import dolphin  # noqa: E402

REPO = os.path.abspath(HERE + "/../..")
GC_TREE = os.environ.get("GC_TREE", REPO + "/ignore/out/ac_gc_build")  # Claude's GC build (scripts/gc/gc_build.sh)
NM = GC_TREE + "/build/binutils/powerpc-eabi-nm"
SECTS = {".text": 1, ".ctors": 2, ".dtors": 3, ".rodata": 4, ".data": 5, ".bss": 6}


def load_syms(path):
    # -> {section index: [(offset, name)]} for foresta.rel symbols (section-relative)
    out = {}
    if path.endswith(".txt"):
        for line in open(path):
            m = re.match(r"(\S+) = (\.\w+):0x([0-9A-Fa-f]+);", line)
            if m and m.group(2) in SECTS:
                out.setdefault(SECTS[m.group(2)], []).append((int(m.group(3), 16), m.group(1)))
    else:
        txt = subprocess.run([NM, "-n", path], capture_output=True, text=True).stdout
        kind = {"T": 1, "t": 1, "D": 5, "d": 5, "B": 6, "b": 6, "R": 4, "r": 4}
        for line in txt.splitlines():
            p = line.split()
            if len(p) == 3 and p[1] in kind:
                out.setdefault(kind[p[1]], []).append((int(p[0], 16), p[2]))
    for v in out.values():
        v.sort()
    return out


def static_sym(name):
    # absolute address of a static.dol symbol in our build ($GC_TREE static.elf); they move with DOL changes
    txt = subprocess.run([NM, GC_TREE + "/build/GAFE01_00/static.elf"], capture_output=True, text=True).stdout
    for line in txt.splitlines():
        p = line.split()
        if len(p) == 3 and p[2] == name:
            return int(p[0], 16)
    raise KeyError(name)


def find(syms, sect, name):
    for off, n in syms[sect]:
        if n == name:
            return off
    raise KeyError(name)


def nearest(syms, sect, off):
    best = None
    for o, n in syms[sect]:
        if o > off:
            break
        best = (o, n)
    return "%s+0x%x" % (best[1], off - best[0]) if best else hex(off)


def u32(d, addr):
    return int.from_bytes(d.read_bytes(addr, 4), "big")


def module_sections(d):
    # first loaded REL (foresta.rel): section table after OSLink (offset field = absolute address)
    mod = u32(d, 0x800030C8)
    if not (0x80000000 <= mod < 0x81800000):
        return None
    num, info = u32(d, mod + 0xC), u32(d, mod + 0x10)
    return [u32(d, info + i * 8) & ~1 for i in range(num)]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("disc")
    ap.add_argument("--syms", default=GC_TREE + "/build/GAFE01_00/foresta/foresta.plf")
    ap.add_argument("--seconds", type=int, default=60)
    a = ap.parse_args()
    syms = load_syms(a.syms)
    gcp = find(syms, 6, "game_class_p")
    ok = False
    last = None
    with dolphin(a.disc, timeout=30) as d:
        print("game id", d.read_bytes(0x80000000, 6))
        end = time.time() + a.seconds
        while time.time() < end:
            sects = module_sections(d)
            state = "no REL yet"
            if sects and sects[6]:
                game = u32(d, sects[6] + gcp)
                if game:
                    ex = u32(d, game + 4)
                    state = "exec " + (nearest(syms, 1, ex - sects[1]) if ex >= sects[1] else hex(ex))
                    if state.startswith("exec play_main+0x0"):
                        ok = True
                else:
                    state = "game_class_p NULL"
            if state != last:
                print("%5.1fs %s" % (a.seconds - (end - time.time()), state), flush=True)
                last = state
            time.sleep(1)
    print("TITLE REACHED" if ok else "title NOT reached")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
