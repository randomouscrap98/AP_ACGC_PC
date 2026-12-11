#!/usr/bin/env python3
# Second half of test_gc_mailbox (run.sh): the apworld's GameCube client against what the C side wrote to
# ignore/out/tests/out. Runs in the Archipelago venv with cwd = ignore/Archipelago.
#  - gc_client.py: H_* header constants = gc_ap_mailbox's field offsets (slot_data is JSON text now, no struct).
import os
import sys

OUT = sys.argv[1]
HERE = os.path.dirname(os.path.abspath(__file__))
TESTS = os.path.dirname(HERE)
sys.path.insert(0, os.getcwd())  # Archipelago clone
import ModuleUpdate  # noqa: F401,E402  (AP's import order)
from worlds.animal_crossing import gc_client  # noqa: E402
import logging  # noqa: E402
logging.getLogger("Client").setLevel(logging.ERROR)  # the bad_values case warns a lot, as it should

fails = 0


def fail(msg):
    global fails
    fails += 1
    print("  FAIL " + msg)


def check_mailbox():
    path = os.path.join(OUT, "gc_mailbox.txt")
    if not os.path.exists(path):
        fail("no gc_mailbox.txt (test_gc_mailbox didn't run)")
        return
    c = {}
    for line in open(path):
        name, value = line.split()
        c[name] = int(value)
    g = gc_client
    words = {"version": g.H_VERSION, "size": g.H_SIZE, "items_off": g.H_ITEMS_OFF, "items_max": g.H_ITEMS_MAX,
             "checked_off": g.H_CHECKED_OFF, "checked_max": g.H_CHECKED_MAX, "send_off": g.H_SEND_OFF,
             "send_max": g.H_SEND_MAX, "slotdata_off": g.H_SLOTDATA_OFF, "slotdata_size": g.H_SLOTDATA_SIZE,
             "slotdata_len": g.H_SLOTDATA_LEN, "toasts_off": g.H_TOASTS_OFF, "toast_max": g.H_TOAST_MAX,
             "toast_len": g.H_TOAST_LEN, "names_off": g.H_NAMES_OFF, "name_max": g.H_NAME_MAX,
             "name_len": g.H_NAME_LEN, "game_tick": g.H_GAME_TICK, "send_head": g.H_SEND_HEAD, "goal": g.H_GOAL,
             "toast_tail": g.H_TOAST_TAIL, "client_tick": g.H_CLIENT_TICK, "client_state": g.H_CLIENT_STATE,
             "send_tail": g.H_SEND_TAIL, "item_count": g.H_ITEM_COUNT, "checked_count": g.H_CHECKED_COUNT,
             "slotdata_ready": g.H_SLOTDATA_READY, "toast_head": g.H_TOAST_HEAD, "team": g.H_TEAM,
             "slot": g.H_SLOT, "gset_off": g.H_GSET_OFF, "gset_max": g.H_GSET_MAX,
             "gset_game_gen": g.H_GSET_GAME_GEN, "gset_client_gen": g.H_GSET_CLIENT_GEN,
             "hint_off": g.H_HINT_OFF, "hint_name_len": g.H_HINT_NAME_LEN, "hint_req": g.H_HINT_REQ,
             "hint_req_done": g.H_HINT_REQ_DONE, "hint_eligible": g.H_HINT_ELIGIBLE,
             "diag_off": g.H_DIAG_OFF, "diag_size": g.H_DIAG_SIZE, "log_off": g.H_LOG_OFF, "log_max": g.H_LOG_MAX,
             "log_len": g.H_LOG_LEN,
             # DeathLink (mailbox v7)
             "death_off": g.H_DEATH_OFF, "death_max": g.H_DEATH_MAX, "death_name_len": g.H_DEATH_NAME_LEN,
             "death_cause_len": g.H_DEATH_CAUSE_LEN, "death_head": g.H_DEATH_HEAD, "death_tail": g.H_DEATH_TAIL,
             "death_req": g.H_DEATH_REQ, "death_req_off": g.H_DEATH_REQ_OFF, "death_req_len": g.H_DEATH_REQ_LEN}
    for name, index in words.items():
        if c[name] != index * 4:
            fail(f"mailbox.{name}: C offset {c[name]}, gc_client {index * 4}")
    for name, off in {"seed": g.H_SEED, "status": g.H_STATUS, "host": g.H_HOST, "slotname": g.H_SLOTNAME}.items():
        if c[name] != off:
            fail(f"mailbox.{name}: C offset {c[name]}, gc_client {off}")
    if c["item_size"] != g.ITEM_SIZE:
        fail("gc_ap_item size")
    if c["death_size"] != g.DEATH_SIZE:
        fail(f"gc_ap_death size: C {c['death_size']}, gc_client DEATH_SIZE {g.DEATH_SIZE}")
    if c["gset_num"] != len(g.GSET_NAMES):
        fail(f"global settings: C {c['gset_num']}, gc_client GSET_NAMES {len(g.GSET_NAMES)}")
    # gc_ap_diag: gc_diag.FIELDS are the u32 words before log[], in order
    from worlds.animal_crossing import gc_diag as gd
    if c["diag_fixed"] != gd.SIZE:
        fail(f"gc_ap_diag fixed part: C {c['diag_fixed']} bytes, gc_diag {gd.SIZE}")
    for cname, field in {"diag_log_head": "log_head", "diag_hang": "hang_pc", "diag_crash_seq": "crash_seq",
                         "diag_crash": "crash_pc", "diag_play_tick": "play_tick", "diag_test": "test"}.items():
        if c[cname] != gd.FIELDS.index(field) * 4:
            fail(f"gc_ap_diag.{field}: C offset {c[cname]}, gc_diag {gd.FIELDS.index(field) * 4}")
    if c["log_line"] != 80:
        fail(f"gc_ap_diag_line: {c['log_line']} bytes")
    if g.HEADER_WORDS * 4 != c["seed"]:
        fail(f"HEADER_WORDS {g.HEADER_WORDS}: seed at {c['seed']}")
    print(f"  mailbox: {len(words) + 4} header fields checked, {c['gset_num']} global settings, "
          f"diag {len(gd.FIELDS)} fields")


check_mailbox()
sys.exit(1 if fails else 0)
