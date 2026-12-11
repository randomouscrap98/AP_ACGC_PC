# Free memory of the current game's THA (play scene arena) and the two OSArena heaps (zelda_arena in foresta.rel,
# malloc_arena in static.dol) at the title and in a new town after the vanilla intro (pad script as in
# research/gamecube_port.md). Walks the arenas' block lists (libc64/__osMalloc.h: OSMemBlock = magic s16,
# free s16, size s32, next, prev; 0x30 header).
# Usage: gc_heap_check.py build|vanilla [--seconds N]   (venv from dolphin_setup.sh)
import argparse
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from dolphin_run import dolphin  # noqa: E402
from gc_boot_check import GC_TREE, REPO, find, load_syms, module_sections, static_sym, u32  # noqa: E402
from gc_pad import Pad, pad_setup  # noqa: E402

CONF = {
    "build": (REPO + "/ignore/out/gc/disc_build/sys/main.dol", GC_TREE + "/build/GAFE01_00/foresta/foresta.plf",
              None),  # malloc_arena: looked up in static.elf
    "vanilla": (REPO + "/ignore/out/gc/disc_vanilla/sys/main.dol",
                REPO + "/config/GAFE01_00/foresta/symbols.txt", 0x80206F30),
}


def walk(d, arena):
    blk = u32(d, arena)
    free = used = big = n = 0
    while blk and n < 100000:
        hdr = d.read_bytes(blk, 0x10)
        size = int.from_bytes(hdr[4:8], "big")
        if int.from_bytes(hdr[2:4], "big"):
            free += size
            big = max(big, size)
        else:
            used += size
        blk = int.from_bytes(hdr[8:12], "big")
        n += 1
    return "free %8d (largest %8d)  used %8d  blocks %d" % (free, big, used, n)


def report(d, tag, zelda_off, gcp_off):
    s = module_sections(d)
    game = u32(d, s[6] + gcp_off)
    if game:  # GAME.tha (+0x78): size, buf_p, head_p, tail_p; free = tail - head
        size, _, head, tail = (u32(d, game + 0x78 + 4 * i) for i in range(4))
        print("%-6s game THA     free %8d of %d" % (tag, tail - head, size))
    print("%-6s zelda_arena  %s" % (tag, walk(d, s[6] + zelda_off)))
    print("%-6s malloc_arena %s" % (tag, walk(d, CONF_MALLOC)), flush=True)


def main():
    global CONF_MALLOC
    ap = argparse.ArgumentParser()
    ap.add_argument("which", choices=CONF)
    ap.add_argument("--seconds", type=int, default=240)
    a = ap.parse_args()
    disc, symf, CONF_MALLOC = CONF[a.which]
    if CONF_MALLOC is None:
        CONF_MALLOC = static_sym("malloc_arena")
    syms = load_syms(symf)
    zelda = find(syms, 6, "zelda_arena")
    gcp = find(syms, 6, "game_class_p")
    pad_setup()
    with dolphin(disc) as d:
        p = Pad()
        time.sleep(16)
        report(d, "title", zelda, gcp)
        for _ in range(4):
            p.tap("START", after=1.0)
        t0, i = time.time(), 0
        while time.time() - t0 < a.seconds:
            p.tap("A", after=0.5)
            i += 1
            if i % 12 == 0:
                p.tap("START", after=0.5)
        report(d, "town", zelda, gcp)


if __name__ == "__main__":
    main()
