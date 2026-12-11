# GC stage 7b: the pause menu Save / Date & Time reload hang. Loads the user's town (gc_heap_watch), runs --steps
# (default: pause Save), then stops the CPU through Dolphin's GDB stub every few seconds and prints the game state's
# exec + a symbolized backtrace. Run with ignore/out/gc_venv/bin/python.
import argparse
import glob
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gc_ap_e2e  # noqa: E402
from dolphin_run import dolphin  # noqa: E402
from gc_gdb import GDB_EXTRA, Gdb, threads  # noqa: E402
from gc_heap_watch import CONF, USER_SAVE, Watcher, ap_client_thread, load_town, run_steps  # noqa: E402
from gc_pad import Pad, pad_setup  # noqa: E402
from gc_save_boot import install_gci, sheet  # noqa: E402


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--gci", default=USER_SAVE)
    ap.add_argument("--steps", default="Z+START,w:1,D_DOWN*4,A,w:8,exec")
    ap.add_argument("--samples", type=int, default=4)
    ap.add_argument("--gap", type=float, default=3.0)
    ap.add_argument("--brk", help="hex address: breakpoint set before the steps, backtrace when hit")
    ap.add_argument("--every", type=int, default=300, help="sheet: one picture per N dumped frames")
    ap.add_argument("--shots", action="store_true", help="Vulkan frame dump + contact sheet (gc_save_boot.sheet)")
    a = ap.parse_args()
    install_gci(a.gci)
    import shutil
    from gc_pad import USER
    shutil.rmtree(USER + "/Dump/Frames", ignore_errors=True)
    pad_setup()
    os.makedirs(gc_ap_e2e.E2E, exist_ok=True)
    server = gc_ap_e2e.start_server()
    seed = os.path.basename(sorted(glob.glob(gc_ap_e2e.E2E + "/seed/AP_*.zip"))[-1])[3:-4]
    gc_ap_e2e.write_ap_gci(seed, 0, 1)
    try:
        extra = GDB_EXTRA + (("-v", "Vulkan", "-C", "Dolphin.Movie.DumpFrames=True") if a.shots else ())
        with dolphin(CONF["build"][0], extra=extra, timeout=60) as d:
            g = Gdb()
            g.cont()
            p = Pad()
            time.sleep(16)
            ap_client_thread()
            w = Watcher(d, "build")
            w.start()
            if load_town(p, w):
                if a.brk:
                    g.stop()
                    print("break", g.set_break(int(a.brk, 16)), flush=True)
                    g.cont()
                run_steps(p, w, a.steps)
            if a.brk:
                w.done.set()
                hit = g.wait_stop(5)
                print("break hit:", hit, flush=True)
                if hit:
                    for addr, name in g.backtrace(d, 24):
                        print("  %08x %s" % (addr, name), flush=True)
                    g.cmd("z0,%x,4" % int(a.brk, 16))
                    g.cont()
            w.no_resetti = False
            for i in range(a.samples):
                time.sleep(a.gap)
                w.done.set()  # no DME reads while stopped
                run_steps(p, w, "exec")
                print("sample %d: %s" % (i, g.stop()), flush=True)
                for addr, name in g.backtrace(d):
                    print("  %08x %s" % (addr, name), flush=True)
                g.cont()
            for t, state, bt in threads(d):  # 1 ready, 2 running, 4 waiting, 8 moribund
                print("thread %08x state %d" % (t, state), flush=True)
                for addr, name in bt:
                    print("  %08x %s" % (addr, name), flush=True)
            w.stop()
    finally:
        server.stdin.close()
        server.terminate()
        server.wait(10)
    if a.shots:
        sheet("reload", a.every)


if __name__ == "__main__":
    main()
