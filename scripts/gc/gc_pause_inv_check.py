# Pause Save / Date & Time over the game's open Start menu (GC: Z while the inventory is open), 2026-12-04.
# Boots the user's save into town, opens the Start menu, then per mode:
#   save      Z, pause Save: the Start menu closes by itself and the reload leaves town (PASS = scene left FG)
#   held      same, with a pocket item grabbed first (A, A): put back, closed, reload; back in town the
#             pockets hold the same items (PASS)
#   time      Z, Date & Time (page seen open), Change without a change: no request, Start menu stays open
#   hour      Z, Date & Time, hour + 1, Change: Start menu closes, hour set live, still in town
#   exchange  full pockets (DME) + a net picked up by B = the exchange inventory (mSM_IV_OPEN_EXCHANGE): Z,
#             Save is greyed (gate 0), selecting it queues nothing and the exchange menu stays open
# Usage: xvfb-run -a ignore/out/gc_venv2/bin/python scripts/gc/gc_pause_inv_check.py save|held|time|hour|exchange
import glob
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gc_ap_e2e  # noqa: E402
import gc_ap_e2e_beach as beach  # noqa: E402
import gc_heap_watch as hw  # noqa: E402
from dolphin_run import dolphin  # noqa: E402
from gc_boot_check import find, module_sections, u32  # noqa: E402
from gc_offsets import gc_values  # noqa: E402
from gc_pad import Pad, pad_setup  # noqa: E402
import gc_save_boot  # noqa: E402
from gc_save_boot import install_gci  # noqa: E402

STEPS = {  # after the Start menu is open; main list: Resume, AP, Date & Time, Storage, Save
    "save": "Z,w:1,D_DOWN*4,A",
    "held": "Z,w:1,D_DOWN*4,A",
    "exchange": "Z,w:1,D_DOWN*4,A",
    "time": "Z,w:1,D_DOWN*2,A,w:1,A,w:1,A",  # enter, cursor to Change, Change with nothing changed
    "hour": "Z,w:1,D_DOWN*2,A,w:1,D_DOWN*3,D_RIGHT,A,w:1,A",  # enter, Hour row, +1, cursor to Change, Change
}
PAGE_TIME = 3  # pc_pause_menu.c Page
ITM_NET = 0x2200
POCKETS = 15  # mPr_POCKETS_SLOT_COUNT


def main():
    mode = sys.argv[1] if len(sys.argv) > 1 else "save"
    names = ["offsetof(GAME_PLAY, submenu)", "offsetof(Submenu, process_status)",
             "offsetof(Submenu, current_menu_type)", "offsetof(Submenu, overlay)",
             "offsetof(Submenu_Overlay_c, menu_info) + mSM_OVL_INVENTORY * sizeof(mSM_MenuInfo_c)",
             "offsetof(mSM_MenuInfo_c, data0)", "offsetof(mSM_MenuInfo_c, proc_status)",
             "offsetof(Submenu_Overlay_c, hand_ovl)", "offsetof(mHD_Ovl_c, info.item)",
             "offsetof(pc_ap, request) + offsetof(pc_ap_request, pending)",
             "offsetof(pc_ap, request) + offsetof(pc_ap_request, close_start_menu)",
             "mSM_IV_OPEN_EXCHANGE", "offsetof(pc_ap, time_change_allowed_over_start_menu)",
             "offsetof(Private_c, inventory.pockets)", "offsetof(common_data_t, time.rtc_time.hour)"]
    vals = dict(zip(["sub", "ps", "cmt", "ovl", "inv", "data0", "proc", "hand", "hitem", "pend", "close", "exch",
                     "gate", "pockets", "hour"],
                    gc_values(names, ["m_play.h", "m_submenu.h", "m_submenu_ovl.h", "m_hand_ovl.h",
                                      "pc_ap_logic_internal.h", "m_private.h", "m_common_data.h"])))
    install_gci(hw.USER_SAVE)
    pad_setup()
    server = gc_ap_e2e.start_server()
    seed = os.path.basename(sorted(glob.glob(gc_ap_e2e.E2E + "/seed/AP_*.zip"))[-1])[3:-4]
    gc_ap_e2e.write_ap_gci(seed, 0, 1)
    result = None
    shots = os.environ.get("SHOTS")  # SHOTS=<every n frames>: frame dump + contact sheet (gc_save_boot.sheet)
    if shots:
        for old in glob.glob(gc_save_boot.USER + "/Dump/Frames/*.avi"):
            os.remove(old)
    extra = ("-v", "Vulkan", "-C", "Dolphin.Movie.DumpFrames=True") if shots else ()
    try:
        with dolphin(hw.CONF["build"][0], extra=extra) as d:
            p = Pad()
            time.sleep(16)
            hw.ap_client_thread()
            w = hw.Watcher(d, "build")
            w.start()
            gap_off = find(w.syms, 6, "g_ap")  # foresta bss

            def gap():
                return module_sections(d)[6] + gap_off

            def sub():
                play = u32(d, module_sections(d)[6] + w.gcp_off)
                return play + vals["sub"]

            def state(tag):
                s = sub()
                ovl = u32(d, s + vals["ovl"])
                data0 = proc = item = -1
                if ovl >= 0x80000000:
                    data0 = u32(d, ovl + vals["inv"] + vals["data0"])
                    proc = u32(d, ovl + vals["inv"] + vals["proc"])
                    hand = u32(d, ovl + vals["hand"])
                    if hand >= 0x80000000:
                        item = int.from_bytes(d.read_bytes(hand + vals["hitem"], 2), "big")
                st = dict(ps=u32(d, s + vals["ps"]), cmt=u32(d, s + vals["cmt"]), data0=data0, proc=proc,
                          item=item, pending=u32(d, gap() + vals["pend"]), close=u32(d, gap() + vals["close"]),
                          scene=w.names.get(w.scene, w.scene))
                print("%-14s %s" % (tag, st), flush=True)
                return st

            def bss_u32(name):
                return u32(d, module_sections(d)[6] + find(w.syms, 6, name))

            g = beach.Game(d)

            def pockets():
                priv = g.now_private()
                raw = d.read_bytes(priv + vals["pockets"], POCKETS * 2) if priv >= 0x80000000 else b""
                return sorted(int.from_bytes(raw[i:i + 2], "big") for i in range(0, len(raw), 2))

            def hour():
                return d.read_bytes(g.common_addr() + vals["hour"], 1)[0]

            def open_exchange():
                priv = g.now_private()
                for i in range(POCKETS if not os.environ.get("NO_FILL") else 0):
                    d.write_bytes(priv + vals["pockets"] + i * 2, ITM_NET.to_bytes(2, "big"))
                hw.run_steps(p, w, "d:0.8,w:1")  # away from the house front onto open ground
                pos = g.pos()
                ux, uz = int(pos[0] / 40.0), int(pos[2] / 40.0)
                placed = []
                for z in range(uz - 1, uz + 2):  # every free tile around the player: B finds one ahead
                    for x in range(ux - 1, ux + 2):
                        bx, bz, tx, tz = x // 16 - 1, z // 16 - 1, x & 0xF, z & 0xF
                        if g.fg_get(bx, bz, tx, tz) == 0:
                            g.fg_put(bx, bz, tx, tz, int(os.environ.get("GROUND_ITEM", "2200"), 16))
                            placed.append((x, z))
                print("  nets on", placed, "player unit", (ux, uz), flush=True)
                # The pickup needs the hand point (20 units ahead) within 15 units of a tile centre: nudge between
                # tries (short taps turn and step a few units)
                nudges = ["d", "l", "d", "r", "r", "d", "l", "l", "u", "r", "d", "l"]
                for attempt, nudge in enumerate(nudges):
                    p.tap("B", after=3.0)
                    p.tap("A", after=2.5)  # "Uh-oh! My pockets are full": Swap (first choice)
                    st = state("pickup %d" % attempt)
                    if st["ps"] == 3:
                        return st["data0"] == vals["exch"]
                    hw.run_steps(p, w, nudge + ":0.08,w:0.5")
                print("  ground now", [(x, z, "%04X" % g.fg_get(x // 16 - 1, z // 16 - 1, x & 0xF, z & 0xF))
                                       for x, z in placed], "pockets", ["%04X" % x for x in pockets()], flush=True)
                return False

            if hw.load_town(p, w):
                fg = list(w.names.values()).index("FG")
                time.sleep(3)
                state("town")
                if mode == "exchange":
                    opened = open_exchange()
                    print("exchange inventory open:", opened, flush=True)
                else:
                    p.tap("START", after=2.5)
                    opened = state("start menu")["ps"] == 3
                    print("Start menu open:", opened, flush=True)
                before_pockets, before_hour = pockets(), hour()
                if opened and mode == "held":  # A on the cursor's pocket item, A on the tag's first entry (Grab)
                    hw.run_steps(p, w, "A,w:1,A,w:1")
                    opened = state("held item")["item"] not in (0, -1)
                    print("item in the hand:", opened, flush=True)
                if opened:
                    gate = u32(d, gap() + vals["gate"])
                    print("gate over the Start menu: %d" % gate, flush=True)
                    page_seen = False
                    steps = STEPS[mode].split(",")
                    for i, step in enumerate(steps):
                        hw.run_steps(p, w, step)
                        if mode in ("time", "hour") and i == 3:  # after the A that enters Date & Time
                            page_seen = bss_u32("cur_page") == PAGE_TIME
                            print("Date & Time page open:", page_seen, flush=True)
                    left = False
                    end = time.time() + 20
                    while time.time() < end:
                        st = state("after")
                        if w.scene != fg:
                            left = True
                            break
                        time.sleep(1.0)
                    paused = bss_u32("g_pc_paused")
                    if mode == "save":
                        result = left
                    elif mode == "held":
                        end = time.time() + 120  # through the reload back into town (as gc_face_tool_check)
                        while time.time() < end and w.scene != fg:
                            p.tap("A", after=1.0)
                        for _ in range(4):
                            p.tap("B", after=0.7)
                        time.sleep(3)
                        after_pockets = pockets()
                        print("pockets before %s\n        after  %s" % (
                            " ".join("%04X" % x for x in before_pockets),
                            " ".join("%04X" % x for x in after_pockets)), flush=True)
                        result = left and after_pockets == before_pockets
                    elif mode == "time":  # nothing queued, the Start menu still open
                        result = (page_seen and not left and not paused and st["ps"] == 3 and st["pending"] == 0
                                  and st["close"] == 0)
                    elif mode == "hour":
                        print("hour %d -> %d" % (before_hour, hour()), flush=True)
                        result = (page_seen and not left and not paused and st["ps"] == 0 and st["pending"] == 0
                                  and hour() == (before_hour + 1) % 24)
                    else:  # exchange: Save refused (gate 0), exchange menu still open, nothing queued
                        result = (gate == 0 and not left and st["ps"] == 3 and st["data0"] == vals["exch"]
                                  and st["pending"] == 0 and st["close"] == 0)
            w.stop()
    finally:
        server.stdin.close()
        server.terminate()
        server.wait(10)
    if shots:
        gc_save_boot.sheet("pause_inv_" + mode, int(shots))
    print("RESULT %s:" % mode, {True: "PASS", False: "FAIL", None: "no run"}[result], flush=True)


if __name__ == "__main__":
    main()
