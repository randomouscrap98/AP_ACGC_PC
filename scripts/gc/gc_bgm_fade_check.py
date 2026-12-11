# BGM fade-out at scene changes on GC (2026-11-21, the "music plays through the fade" bug).
# m_play.c waits after a fade-out until sAdo_BgmFadeoutCheck() says the music is gone, or until its 120-frame
# fallback S_back_title_timer (f32, foresta bss) runs out. This run loads the save's town like gc_heap_watch.py
# (title Start -> continue talk -> FG) and records where the timer stopped at each wait: 0 = the fallback fired
# (music never faded), > 0 = the fade finished in time. Also counts command queue wraps (AG.thread_cmd_write_pos,
# u8 at AG + 0x8A30 on GC).
# Usage: ignore/out/gc_venv/bin/python gc_bgm_fade_check.py [--gci FILE] [--vanilla]
#   disc: gc_disc_build.sh ($GC_TREE); --vanilla: the vanilla disc (u16 timer, config symbols, no AP client).
# Results 2026-11-21 (Dolphin 2603a, no audio backend): title wait ends at 56 on vanilla, old and fixed build.
# PASS = at least one wait seen and none ended at 0.
import argparse
import glob
import os
import struct
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gc_heap_watch as hw  # noqa: E402
from gc_boot_check import find, load_syms, module_sections, static_sym  # noqa: E402

class FadeWatch(threading.Thread):
    def __init__(self, d, w, vanilla):
        super().__init__(daemon=True)
        self.d, self.w, self.vanilla = d, w, vanilla
        syms = load_syms(hw.CONF["vanilla" if vanilla else "build"][1])
        self.timer_off = find(syms, 6, "S_back_title_timer")
        self.wpos = (0x8020E808 if vanilla else static_sym("AG")) + 0x8A30  # vanilla: config/GAFE01_00/symbols.txt
        self.waits = []  # (scene when it started, final timer value)
        self.wraps = 0
        self.done = threading.Event()

    def run(self):
        last_t, last_pos, start_scene, still = None, None, None, 0
        while not self.done.is_set():
            try:
                bss = module_sections(self.d)[6]
                if self.vanilla:
                    t = float(struct.unpack(">H", self.d.read_bytes(bss + self.timer_off, 2))[0])
                else:
                    t = struct.unpack(">f", self.d.read_bytes(bss + self.timer_off, 4))[0]
                pos = self.d.read_bytes(self.wpos, 1)[0]
            except Exception:
                time.sleep(0.01)
                continue
            if last_pos is not None and pos < last_pos:
                self.wraps += 1
            last_pos = pos
            if last_t is not None and t != last_t:
                if t >= 119.0:
                    start_scene, still = self.w.names.get(self.w.scene, self.w.scene), 0
                    print("wait starts in %s" % start_scene, flush=True)
                else:
                    still = 0
            elif start_scene is not None:
                still += 1
                if still > 30 or t <= 0.0:  # unchanged ~0.3 s: the wait is over
                    self.waits.append((start_scene, t))
                    print("wait in %s ended, timer %.0f (%s)" % (
                        start_scene, t, "FALLBACK, music never faded" if t <= 0 else "faded in time"), flush=True)
                    start_scene = None
            last_t = t
            time.sleep(0.01)

    def stop(self):
        self.done.set()
        self.join(5)


def main():
    import gc_ap_e2e
    from dolphin_run import dolphin
    from gc_pad import Pad, pad_setup
    from gc_save_boot import install_gci
    ap = argparse.ArgumentParser()
    ap.add_argument("--gci", default=hw.USER_SAVE)
    ap.add_argument("--vanilla", action="store_true")
    a = ap.parse_args()
    which = "vanilla" if a.vanilla else "build"
    install_gci(a.gci)
    pad_setup()
    server = None
    if not a.vanilla:
        os.makedirs(gc_ap_e2e.E2E, exist_ok=True)
        server = gc_ap_e2e.start_server()
        seed = os.path.basename(sorted(glob.glob(gc_ap_e2e.E2E + "/seed/AP_*.zip"))[-1])[3:-4]
        gc_ap_e2e.write_ap_gci(seed, 0, 1)
    try:
        with dolphin(hw.CONF[which][0]) as d:
            p = Pad()
            time.sleep(16)
            if server:
                hw.ap_client_thread()  # wraps the DME calls in one lock; start the watchers after it
            w = hw.Watcher(d, which)
            w.start()
            f = FadeWatch(d, w, a.vanilla)
            f.start()
            hw.load_town(p, w)
            time.sleep(5)
            f.stop()
            w.stop()
    finally:
        if server:
            server.stdin.close()
            server.terminate()
            server.wait(10)
    print("queue wraps: %d" % f.wraps)
    bad = [s for s, t in f.waits if t <= 0]
    ok = f.waits and not bad
    print("PASS" if ok else "FAIL (%d waits, %d fallbacks)" % (len(f.waits), len(bad)))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
