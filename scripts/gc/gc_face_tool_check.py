# Gyroid Face trap vs held tool on a pause-menu reload (user report, rc4 Dolphin: tools vanish on Date & Time).
# Boots the user's save, puts a net in the hand, sends a Gyroid Face Trap (server console), runs pause Save
# (same reload as Date & Time), reloads the town and reads Private equipment + decoy flag.
# Usage: xvfb-run -a ignore/out/gc_venv2/bin/python scripts/gc/gc_face_tool_check.py [--no-trap]
import glob
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gc_ap_e2e  # noqa: E402
import gc_heap_watch as hw  # noqa: E402
from dolphin_run import dolphin  # noqa: E402
from gc_boot_check import module_sections, u32  # noqa: E402
from gc_offsets import gc_values  # noqa: E402
from gc_pad import Pad, pad_setup  # noqa: E402
from gc_save_boot import install_gci  # noqa: E402

ITM_NET = 0x2200
SAVE_STEPS = "Z+START,w:1,D_DOWN*4,A,w:8"  # gc_reload_debug's pause Save


def main():
    trap = "--no-trap" not in sys.argv
    np_off, dec_off, eq_off = gc_values(["offsetof(common_data_t, now_private)",
                                         "offsetof(common_data_t, player_decoy_flag)",
                                         "offsetof(Private_c, equipment)"], ["m_common_data.h", "m_private.h"])
    install_gci(hw.USER_SAVE)
    pad_setup()
    server = gc_ap_e2e.start_server()
    seed = os.path.basename(sorted(glob.glob(gc_ap_e2e.E2E + "/seed/AP_*.zip"))[-1])[3:-4]
    gc_ap_e2e.write_ap_gci(seed, 0, 1)
    result = None
    try:
        with dolphin(hw.CONF["build"][0]) as d:
            p = Pad()
            time.sleep(16)
            hw.ap_client_thread()
            w = hw.Watcher(d, "build")
            w.start()
            base = lambda: module_sections(d)[6] + w.common_off  # noqa: E731

            def state(tag):
                priv = u32(d, base() + np_off)
                eq = int.from_bytes(d.read_bytes(priv + eq_off, 2), "big") if priv >= 0x80000000 else -1
                dec = d.read_bytes(base() + dec_off, 1)[0]
                print("%s: equipment %04X decoy %d" % (tag, eq & 0xFFFF, dec), flush=True)
                return priv, eq, dec

            if hw.load_town(p, w):
                priv, _, _ = state("town")
                d.write_bytes(priv + eq_off, ITM_NET.to_bytes(2, "big"))
                if trap:
                    server.stdin.write(b"/send GcSlot Gyroid Face Trap\n")
                    server.stdin.flush()
                time.sleep(8)
                state("before save")
                fg = list(w.names.values()).index("FG")
                hw.run_steps(p, w, SAVE_STEPS)
                end = time.time() + 60
                while time.time() < end and w.scene == fg:
                    time.sleep(0.5)
                print("left town:", w.scene != fg, flush=True)
                end = time.time() + 120
                while time.time() < end and w.scene != fg:
                    p.tap("A", after=1.0)
                for _ in range(4):
                    p.tap("B", after=0.7)
                time.sleep(3)
                _, eq, _ = state("after reload")
                result = eq == ITM_NET
            w.stop()
    finally:
        server.stdin.close()
        server.terminate()
        server.wait(10)
    print("RESULT:", {True: "tool kept", False: "TOOL LOST", None: "no run"}[result])


if __name__ == "__main__":
    main()
