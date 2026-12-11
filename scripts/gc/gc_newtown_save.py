# GC: pause menu Save in a brand-new town (empty card except the AP file), the case that crashed on 2026-11-20
# (research/gamecube_port.md "New-town Save crash"). Prints the card manager (l_memMgr) before the Save: stale work
# areas there = the bug. Then presses Save and reports the outcome:
# - osShutdownStart patched to `b .` first, so the crash handler's instant restart (boot.c fault_callback_vimode,
#   its B+X+Start check is always true) hangs instead and the crashed thread's saved context can be read;
# - Dolphin's log (Logger.ini + a symbol map for HLE OSReport, written here) has the "Invalid write" alerts.
# PASS = no alert in the log and the town file is on the card after the save + reload.
# Run with ignore/out/gc_venv/bin/python (seed + server as gc_ap_e2e.py).
import glob
import os
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gc_ap_e2e  # noqa: E402
import gc_gdb  # noqa: E402
from dolphin_run import OUT, dolphin  # noqa: E402
from gc_boot_check import find, module_sections, u32  # noqa: E402
from gc_heap_watch import CONF, USER_SAVE, Watcher, ap_client_thread, run_steps  # noqa: E402
from gc_pad import USER, Pad, pad_setup  # noqa: E402
from gc_save_boot import install_gci  # noqa: E402

from gc_boot_check import static_sym  # noqa: E402


def logger_setup():
    # Logger.ini: OSReport + MASTER (panic alerts) to the console (dolphin.log); a map so Dolphin HLEs OSReport
    # (the game turns OSReport off after boot)
    open(USER + "/Config/Logger.ini", "w").write(
        "[Options]\nVerbosity = 4\nWriteToFile = False\nWriteToConsole = True\nWriteToWindow = False\n"
        "[Logs]\nMASTER = True\nOSREPORT = True\nOSREPORT_HLE = True\n")
    os.makedirs(USER + "/Maps", exist_ok=True)
    nm = subprocess.run([gc_gdb.NM, "-n", "-S", gc_gdb.STATIC_ELF], capture_output=True, text=True).stdout
    lines = [".text section layout", "  Starting        Virtual", "  address  Size   address", "  -----------------------"]
    for p in (l.split() for l in nm.splitlines()):
        if len(p) == 4 and p[2] in "Tt":
            a = int(p[0], 16)
            lines.append("  %08x %06x %08x  4 %s \tstatic.o" % (max(a - 0x80003100, 0), int(p[1], 16), a, p[3]))
    open(USER + "/Maps/GAFE01.map", "w").write("\n".join(lines) + "\n")


def memmgr(d, mgr):
    # save_home_info.proc, _0188 (calls), workArea, cards[0/1].workArea, init_game_start_info.proc
    return "proc %d calls %d work %08x card0 %08x card1 %08x init_game proc %d" % (
        u32(d, mgr + 0x14), u32(d, mgr + 0x188), u32(d, mgr + 0xC), u32(d, mgr + 0x54 + 0x7C),
        u32(d, mgr + 0x54 + 0x94 + 0x7C), u32(d, mgr + 0x34))


def main():
    install_gci(USER_SAVE)
    os.remove(glob.glob(USER + "/GC/USA/Card A/*MURA.gci")[0])  # no town: Start makes a new one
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
            fg = list(w.names.values()).index("FG")
            end = time.time() + 240
            while time.time() < end and w.scene != fg:
                p.tap("START", after=1.0)
                for _ in range(3):
                    if w.scene == fg:
                        break
                    p.tap("A", after=1.0)
            time.sleep(10)
            for _ in range(6):
                p.tap("B", after=0.7)
            print("in town" if w.scene == fg else "NOT in town", flush=True)
            run_steps(p, w, "Z+START,w:1,D_DOWN*4,w:1")  # pause (Z held + Start), cursor on Save
            w.done.set()
            w.stop()
            mgr = module_sections(d)[6] + find(w.syms, 6, "l_memMgr")
            print("before Save: card manager", memmgr(d, mgr), "(nonzero work areas = stale)", flush=True)
            d.write_bytes(static_sym("osShutdownStart"), bytes.fromhex("48000000"))  # static.elf (moves with DOL changes)
            p.tap("A", after=0.1)
            names = w.names
            scene_off = w.common_off + 0x14  # Save scene_no (gc_heap_watch)
            last, t_a, end = None, time.time(), time.time() + 60
            while time.time() < end:  # save steps, then the reload through player select back to the town
                try:
                    st = (names.get(u32(d, module_sections(d)[6] + scene_off), "?"), u32(d, mgr + 0x14))
                except Exception:
                    print("memory not readable (game restarted?)", flush=True)
                    break
                if st != last:
                    print("  %5.1f s  scene %s save step %d" % ((time.time() - t_a,) + st), flush=True)
                    last = st
                time.sleep(0.05)
            for t, state, bt in gc_gdb.threads(d, 16):
                if bt and bt[0][0] < 0x80003100:  # a thread that jumped to garbage
                    print("crashed thread %08x: %s" % (t, " <- ".join(n for _, n in bt)), flush=True)
    finally:
        server.stdin.close()
        server.terminate()
        server.wait(10)
    alerts = [l for l in open(OUT + "/dolphin.log", errors="replace") if "E[MASTER]" in l]
    town = glob.glob(USER + "/GC/USA/Card A/*MURA.gci")
    for l in alerts[:4]:
        print(l.strip()[:140])
    ok = not alerts and bool(town)
    print("RESULT:", "PASS" if ok else "FAIL", "(%d alerts, town file %s)" % (len(alerts), "saved" if town else "missing"))
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
