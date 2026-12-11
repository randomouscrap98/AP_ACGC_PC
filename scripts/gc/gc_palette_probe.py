#!/usr/bin/env python3
# GC probe (pi, brief 2026-11-28_gc_palette_probe): do in-RAM field palette writes show on screen, or does
# emu64::dl_G_LOADTLUT's "same TLUT address" skip keep the old palette?  No source change: the palettes are written
# through DME while the fixture town plays, frames are dumped to AVI (Vulkan) and compared afterwards.
#   earth       write all 16 entries of earth/cliff/bush/rail/beach_pal_dummy = magenta (slot 15, addresses rotate)
#   area        write all 11 mFM_pal_area palettes (tree/grass/flower, TLUT slots 0..10) = cyan
#   area_force  same, then zero emu64_class.tlut_addresses (make every slot reload) -> does it show then?
#   area_menu   same, then open/close the pause menu (a draw that uses other TLUTs) -> does it show then?
#   tlut        no writes: sample emu64_class.tlut_addresses every 2 ms for 3 s (is the table cleared per frame?)
#   distinct    every palette its own colour (which palette paints what?)
# Run under xvfb-run, one variant per process (the AP client thread lives for the process):
#   timeout 400 xvfb-run -a ignore/out/gc_venv2/bin/python scripts/gc/gc_palette_probe.py earth
# Output: ignore/out/pi_palette/<variant>/ (run.log, frames/*.avi, dolphin.log)
import argparse
import glob
import json
import os
import shutil
import struct
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(HERE + "/../..")
GC = REPO + "/scripts/gc"
sys.path.insert(0, GC)
OUTDIR = REPO + "/ignore/out/pi_palette"

import gc_ap_e2e  # noqa: E402
import gc_heap_watch as hw  # noqa: E402
from dolphin_run import OUT, dolphin  # noqa: E402
from gc_boot_check import find, load_syms, module_sections, static_sym  # noqa: E402
from gc_pad import USER, Pad, pad_setup  # noqa: E402
from gc_save_boot import install_gci  # noqa: E402

DISC = hw.CONF["build"][0]
SYMS = load_syms(hw.CONF["build"][1])

# RGB5A3, opaque (bit 15 set): 0xFC1F = R31 G0 B31 (magenta), 0x83FF = R0 G31 B31 (cyan)
MAGENTA = b"\xfc\x1f" * 16
CYAN = b"\x83\xff" * 16

# ground/cliff/bush/rail/beach RAM TLUTs (src/game/m_bg_tex.c): slot 15, different address for each -> alternating
BG_PALS = ["earth_pal_dummy", "cliff_pal_dummy", "bush_pal_dummy", "rail_pal_dummy", "beach_pal_dummy2"]
AREA_PALS = 11  # mFM_pal_area[11][16] (m_field_make.c:77)

# RGB5A3 opaque colours for the "distinct" run (name -> 16 entries)
def _pal(v):
    return v.to_bytes(2, "big") * 16


RED, GREEN, BLUE, YELLOW, MAGENTA2, CYAN2, ORANGE, WHITE, PURPLE = (
    _pal(0xFC00), _pal(0x83E0), _pal(0x801F), _pal(0xFFE0), _pal(0xFC1F), _pal(0x83FF), _pal(0xFDE0),
    _pal(0xFFFF), _pal(0xC01F))


class Writer(threading.Thread):
    # re-write the same bytes every period (a trap-style per-tick write)
    def __init__(self, d, writes, period=0.1):
        super().__init__(daemon=True)
        self.d, self.writes, self.period = d, writes, period
        self.done = threading.Event()
        self.n = 0

    def run(self):
        while not self.done.is_set():
            for addr, data in self.writes:
                self.d.write_bytes(addr, data)
            self.n += 1
            time.sleep(self.period)

    def stop(self):
        self.done.set()
        self.join(5)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("variant", choices=["earth", "area", "area_force", "area_menu", "tlut", "distinct"])
    ap.add_argument("--settle", type=float, default=3.0, help="seconds before the writes start")
    ap.add_argument("--action", type=float, default=6.0, help="seconds of repeated writes")
    ap.add_argument("--restore", type=float, default=2.5, help="seconds of frames after restoring the palette")
    a = ap.parse_args()

    out = os.path.join(OUTDIR, a.variant)
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(out)
    log = open(os.path.join(out, "run.log"), "w")

    def p(*args):
        line = " ".join(str(x) for x in args)
        print(line, flush=True)
        log.write(line + "\n")
        log.flush()

    install_gci(hw.USER_SAVE)
    pad_setup()
    shutil.rmtree(USER + "/Dump/Frames", ignore_errors=True)
    os.makedirs(gc_ap_e2e.E2E, exist_ok=True)
    server = gc_ap_e2e.start_server()
    seed = os.path.basename(sorted(glob.glob(gc_ap_e2e.E2E + "/seed/AP_*.zip"))[-1])[3:-4]
    gc_ap_e2e.write_ap_gci(seed, 0, 1)
    t0 = time.time()
    marks = {}
    w = None

    def collect():
        # keep this run's frame dump and Dolphin log with the run
        frames = out + "/frames"
        os.makedirs(frames, exist_ok=True)
        for f in glob.glob(USER + "/Dump/Frames/*.avi"):
            shutil.move(f, frames)
        if os.path.exists(OUT + "/dolphin.log"):
            shutil.copy(OUT + "/dolphin.log", out + "/dolphin.log")
        json.dump(marks, open(out + "/marks.json", "w"), indent=1)
        p("frames in %s: %s" % (frames, ", ".join(os.path.basename(f) for f in sorted(glob.glob(frames + "/*.avi")))))

    try:
        with dolphin(DISC, extra=("-v", "Vulkan", "-C", "Dolphin.Movie.DumpFrames=True")) as d:
            p("dolphin hooked at %.1f s" % (time.time() - t0))
            pad = Pad()
            time.sleep(16)
            hw.ap_client_thread()
            w = hw.Watcher(d, "build")
            w.start()
            if not hw.load_town(pad, w):
                p("town NOT loaded")
                return 1
            marks["town"] = time.time() - t0
            p("town loaded at %.1f s, scene %s" % (marks["town"], w.names.get(w.scene, w.scene)))
            # a few steps into the grass so ground, bushes and trees are on screen
            hw.run_steps(pad, w, "w:1,d:1.0,w:0.5,l:1.0,w:2")
            bss = module_sections(d)[6]
            earth_addrs = [(bss + find(SYMS, 6, n), n) for n in BG_PALS]
            area_addr = bss + find(SYMS, 6, "mFM_pal_area")
            emu = static_sym("emu64_class")
            tlut_addr = emu + 0x1B0  # emu64.hpp: /* 0x01B0 */ void* tlut_addresses[NUM_TLUTS]
            p("bss %08x  mFM_pal_area %08x  emu64_class %08x (+0x1B0 tlut_addresses %08x)" % (bss, area_addr, emu, tlut_addr))

            def read_pals(tag):
                got = {n: d.read_bytes(addr, 32) for addr, n in earth_addrs}
                area = d.read_bytes(area_addr, AREA_PALS * 32)
                tlut = struct.unpack(">16I", d.read_bytes(tlut_addr, 64))
                p("%s m_bg_tex: %s" % (tag, " ".join("%s=%s" % (n, v.hex()) for n, v in got.items())))
                p("%s mFM_pal_area[0..2]: [0]=%s [1]=%s [2]=%s" % (tag, area[0:32].hex(), area[32:64].hex(), area[64:96].hex()))
                p("%s mFM_pal_area[6..10] tree/grass: %s" % (tag, " ".join(area[i * 32:(i + 1) * 32].hex() for i in (6, 7, 8, 9, 10))))
                p("%s tlut_addresses: %s" % (tag, " ".join("%08x" % x for x in tlut)))
                return got, area, tlut

            before, area_before, tlut_before = read_pals("before")

            if a.variant == "tlut":
                # emu64_init() bzero()s the emu64 state (tlut_addresses included) at the start of every frame
                # (graph.c:198 graph_task_set00). Sample the table to see that: count nonzero entries per sample.
                time.sleep(a.settle)
                marks["action"] = time.time() - t0
                text, nonzero, zero, first = [], 0, 0, None
                for _ in range(1500):
                    vals = struct.unpack(">16I", d.read_bytes(tlut_addr, 64))
                    k = sum(1 for v in vals if v)
                    text.append("%x" % k)
                    nonzero += 1 if k else 0
                    zero += 0 if k else 1
                    if k and first is None:
                        first = (" ".join("%08x" % v for v in vals))
                    time.sleep(0.002)
                s = "".join(text)
                p("tlut samples=%d all-zero=%d (%.0f%%) nonzero=%d" % (len(s), zero, 100.0 * zero / len(s), nonzero))
                p("first 300 samples (count of nonzero entries, hex): %s" % s[:300])
                p("first populated sample: %s" % first)
                # run lengths of consecutive samples with the same count
                runs, start = [], 0
                for i in range(1, len(s) + 1):
                    if i == len(s) or s[i] != s[start]:
                        runs.append("%s x%d" % (s[start], i - start))
                        start = i
                p("runs: %s" % " ".join(runs[:80]))
                marks["tlut"] = time.time() - t0
                if w:
                    w.stop()
                p("run end at %.1f s" % (time.time() - t0))
                collect()
                return 0

            time.sleep(a.settle)
            if a.variant == "earth":
                writes = [(addr, MAGENTA) for addr, _ in earth_addrs]
            elif a.variant == "distinct":
                # one colour per palette so the picture says which palette paints what
                writes = [(addr, col) for (addr, _), col in zip(earth_addrs, [RED, GREEN, BLUE, YELLOW, MAGENTA2])]
                writes += [(area_addr + i * 32, col) for i, col in
                           zip((3, 4, 5, 6, 7, 8, 9, 10), [RED, GREEN, BLUE, YELLOW, MAGENTA2, CYAN2, ORANGE, WHITE])]
                p("distinct: %s" % " ".join("%s=%s" % (n, c) for n, c in zip(
                    BG_PALS + ["area flower0", "area flower1", "area flower2", "area grass", "area tree",
                               "area cedar", "area palm", "area gold"],
                    ["red", "green", "blue", "yellow", "magenta", "red", "green", "blue", "yellow",
                     "magenta", "cyan", "orange", "white"])))
            else:
                writes = [(area_addr, CYAN * AREA_PALS)]
            wr = Writer(d, writes)
            marks["action"] = time.time() - t0
            p("action start (%.1f s): %s" % (marks["action"], a.variant))
            wr.start()

            if a.variant == "area_force":
                time.sleep(2.0)
                p("tlut_addresses before clear: %s" % " ".join("%08x" % x for x in
                                                              struct.unpack(">16I", d.read_bytes(tlut_addr, 64))))
                d.write_bytes(tlut_addr, b"\0" * 64)
                marks["force"] = time.time() - t0
                p("tlut_addresses cleared at %.1f s (now %s)" % (
                    marks["force"], " ".join("%08x" % x for x in struct.unpack(">16I", d.read_bytes(tlut_addr, 64)))))
            elif a.variant == "area_menu":
                time.sleep(2.0)
                marks["menu_open"] = time.time() - t0
                p("pause menu open at %.1f s" % marks["menu_open"])
                pad.tap("START", after=1.5)
                time.sleep(1.5)
                pad.tap("B", after=1.0)
                marks["menu_close"] = time.time() - t0
                p("pause menu closed at %.1f s" % marks["menu_close"])
                time.sleep(1.0)

            time.sleep(max(0.0, a.action - (time.time() - t0 - marks["action"])))
            wr.stop()
            marks["action_end"] = time.time() - t0
            p("action stop at %.1f s, %d write passes" % (marks["action_end"], wr.n))
            read_pals("during")
            time.sleep(2.0)
            for addr, name in earth_addrs:
                d.write_bytes(addr, before[name])
            d.write_bytes(area_addr, area_before)
            marks["restore"] = time.time() - t0
            p("palettes restored at %.1f s" % marks["restore"])
            time.sleep(a.restore)
            read_pals("restored")
            if w:
                w.stop()
            p("run end at %.1f s" % (time.time() - t0))
    finally:
        server.stdin.close()
        server.terminate()
        server.wait(10)
    collect()
    return 0


if __name__ == "__main__":
    sys.exit(main())
