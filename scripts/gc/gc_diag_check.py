# GC diagnostics end to end (mailbox v6 "diag", gc/gc_ap_diag.c + apworld gc_diag.py): boots the fixture save
# with the real client, then
#   1. walks across acres (event lines: acre, player action),
#   2. opens the pause menu (Z+Start), holds the C-stick right and closes it: since the per-button hold
#      (2026-11-27) only the C buttons are hidden and the player should walk (before: locked out for good),
#   3. self-test hang (diag.test = 2) for 6 s -> FROZEN with the watchdog's record, then moving again,
#   4. self-test crash (diag.test = 1) -> CRASH record (the game restarts after 3 s).
# Then checks the client's diagnostics log (newest Archipelago/logs/AnimalCrossingGCDiag_*.txt) for each.
# Build first (gc_build.sh + gc_disc_build.sh). Run under xvfb-run with timeout, from the repo root:
#   timeout 600 xvfb-run -a ignore/out/gc_venv2/bin/python scripts/gc/gc_diag_check.py > ignore/out/gc/diag_check.log
import glob
import os
import struct
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gc_ap_e2e  # noqa: E402
from dolphin_run import dolphin  # noqa: E402
from gc_heap_watch import CONF, USER_SAVE, Watcher, ap_client_thread, load_town, run_steps  # noqa: E402
from gc_pad import Pad, pad_setup  # noqa: E402
from gc_save_boot import install_gci  # noqa: E402
from gc_newtown_save import logger_setup  # noqa: E402

LOGS = os.path.abspath(HERE + "/../../ignore/Archipelago/logs")


def mailbox():
    from worlds.animal_crossing import gc_client as g
    ram = g.DolphinRAM()
    ram.hook()
    m = g.Mailbox.find(ram)
    return g, m


def set_test(value):
    g, m = mailbox()
    from worlds.animal_crossing import gc_diag
    m.write(m.addr + m.h[g.H_DIAG_OFF] + gc_diag.FIELDS.index("test") * 4, struct.pack(">I", value))


def diag_log_text(since):
    files = [f for f in glob.glob(LOGS + "/AnimalCrossingGCDiag_*.txt") if os.path.getmtime(f) >= since]
    if not files:
        return "", ""
    path = max(files, key=os.path.getmtime)
    return path, open(path, encoding="utf-8").read()


def main():
    start = time.time()
    install_gci(USER_SAVE)
    pad_setup()
    logger_setup()
    server = gc_ap_e2e.start_server()
    seed = os.path.basename(sorted(glob.glob(gc_ap_e2e.E2E + "/seed/AP_*.zip"))[-1])[3:-4]
    gc_ap_e2e.write_ap_gci(seed, 0, 1)
    try:
        with dolphin(CONF["build"][0], timeout=60) as d:
            p = Pad()
            time.sleep(16)
            ap_client_thread()
            w = Watcher(d, "build")
            w.start()
            if not load_town(p, w):
                print("FAIL: town not loaded", flush=True)
                return 2
            print("== 1. walk", flush=True)
            run_steps(p, w, "r:3,l:3,u:2,d:2")
            print("== 2. pause menu, C-stick held while closing", flush=True)
            run_steps(p, w, "Z+START,w:1.5")
            p.send("SET C 1.0 0.5")
            time.sleep(0.5)
            run_steps(p, w, "START,w:1")
            before = w.pos()
            run_steps(p, w, "r:7")
            after = w.pos()
            print("walk with the C-stick held: %s -> %s" % (before, after), flush=True)
            p.send("SET C 0.5 0.5")
            time.sleep(1.0)
            run_steps(p, w, "l:2")
            print("walk after letting go: %s" % (w.pos(),), flush=True)
            print("== 3. self-test hang", flush=True)
            set_test(2)
            time.sleep(6)
            set_test(0)
            time.sleep(3)
            print("== 4. self-test crash", flush=True)
            set_test(1)
            time.sleep(10)
    finally:
        server.terminate()
    path, text = diag_log_text(start)
    print("diag log: %s (%d lines)" % (path, text.count("\n")), flush=True)
    checks = [
        ("diagnostics on", "game logs its start"),
        ("acre ", "acre lines"),
        ("player action", "player action lines"),
        ("pause menu open", "pause open line"),
        ("hidden since the pause menu", "hidden-buttons lines with the pads"),
        ("hidden from the game for", "client note for the hidden C buttons"),
        ("self-test: hang", "hang self-test line"),
        ("FROZEN", "client FROZEN"),
        ("the game is at pc", "watchdog record in FROZEN"),
        ("game moving again", "moving again"),
        ("CRASH: program", "crash record"),
    ]
    fails = 0
    for needle, what in checks:
        ok = needle in text
        fails += not ok
        print(("  ok   " if ok else "  FAIL ") + what, flush=True)
    for line in text.splitlines():
        if any(k in line for k in ("FROZEN", "CRASH", "STUCK", "cost", "the game is at")):
            print("  > " + line[:300], flush=True)
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
