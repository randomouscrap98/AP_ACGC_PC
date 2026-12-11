#!/usr/bin/env python3
# gc_diag.DiagLog without a game: diag structs packed by hand (gc_diag.FIELDS), a fake clock, the log lines caught
# in a list. Event ring lines (incl. lost lines and a game restart), FROZEN with the watchdog record / silent
# watchdog, CRASH, STUCK? for the input hold and for a held stick. Runs in the Archipelago venv (run.sh).
import logging
import os
import struct
import sys

sys.path.insert(0, os.getcwd())  # Archipelago clone
import ModuleUpdate  # noqa: F401,E402  (AP's import order)
from worlds.animal_crossing import gc_diag as gd  # noqa: E402

fails = 0
LOG_MAX, LOG_LEN = 64, 80


def check(cond, what):
    global fails
    print(("  ok   " if cond else "  FAIL ") + what)
    if not cond:
        fails += 1


class Catch(logging.Handler):
    def __init__(self):
        super().__init__()
        self.lines = []

    def emit(self, record):
        self.lines.append(record.getMessage())


def diag(**kw):
    d = {f: 0 for f in gd.FIELDS}
    d.update(pads=1, action=1, block=(2 << 8) | 3)
    d.update(kw)
    return struct.pack(gd.FMT, *(d[f] for f in gd.FIELDS))


def ring(lines):
    # lines: {index: (tick, text)}
    data = bytearray(LOG_MAX * LOG_LEN)
    for i, (tick, text) in lines.items():
        off = (i % LOG_MAX) * LOG_LEN
        data[off:off + 4] = struct.pack(">I", tick)
        t = text.encode()[:LOG_LEN - 5]
        data[off + 4:off + 4 + len(t)] = t
    return bytes(data)


def new_log():
    log = logging.getLogger("diag_test_%d" % id(object()))
    log.propagate = False
    c = Catch()
    log.addHandler(c)
    log.setLevel(logging.INFO)
    return gd.DiagLog(log), c


def has(c, text):
    return any(text in line for line in c.lines)


# Event lines: first round reads no ring (wants_ring after it), later rounds the lines past log_seen
dl, c = new_log()
head = dl.update(100, diag(log_head=3), None, LOG_MAX, LOG_LEN, now=0.0)
check(head == 3 and has(c, "game found (game_tick 100)"), "first round: game found, head 3")
check(dl.wants_ring(head), "ring wanted after new lines")
dl.update(130, diag(log_head=5), ring({i: (90 + i, "line %d" % i) for i in range(5)}), LOG_MAX, LOG_LEN, now=0.5)
check(has(c, "[90] line 0") and has(c, "[94] line 4"), "all five lines written")
check(not dl.wants_ring(5), "no ring read when nothing new")
c.lines.clear()
dl.update(160, diag(log_head=100), ring({i: (i, "x%d" % i) for i in range(36, 100)}), LOG_MAX, LOG_LEN, now=1.0)
check(has(c, "31 event lines lost"), "95 new lines, 64 kept: 31 lost")
check(has(c, "[99] x99") and not has(c, "[35] x35"), "the newest 64 written")

# Game restart: game_tick goes back, the ring starts over
c.lines.clear()
dl.update(5, diag(log_head=2), ring({0: (1, "boot a"), 1: (2, "boot b")}), LOG_MAX, LOG_LEN, now=2.0)
check(has(c, "game found (game_tick 5)") and has(c, "[1] boot a") and has(c, "[2] boot b"), "restart: new ring read")

# FROZEN with a watchdog record, then moving again
dl, c = new_log()
dl.update(10, diag(wd_ticks=1), None, LOG_MAX, LOG_LEN, now=0.0)
dl.update(10, diag(wd_ticks=2, stall=1), None, LOG_MAX, LOG_LEN, now=1.5)
check(not has(c, "FROZEN"), "1.5 s standing still: not yet")
dl.update(10, diag(wd_ticks=4, stall=3, hang_seq=2, hang_pc=0x80123456, hang_trace0=0x80200000), None, LOG_MAX,
          LOG_LEN, now=3.5)
check(has(c, "FROZEN") and has(c, "pc 80123456") and has(c, "trace 80200000"), "FROZEN with where the game is")
check(has(c, "the last 3 states before FROZEN"), "history dumped")
dl.update(10, diag(wd_ticks=5, stall=4, hang_seq=3, hang_pc=0x80999999), None, LOG_MAX, LOG_LEN, now=4.5)
check(has(c, "still frozen, now at pc 80999999"), "a new place while frozen")
dl.update(11, diag(wd_ticks=6), None, LOG_MAX, LOG_LEN, now=5.0)
check(has(c, "game moving again after 5.0 s"), "moving again")

# FROZEN with the watchdog silent (interrupts off)
dl, c = new_log()
dl.update(10, diag(wd_ticks=7), None, LOG_MAX, LOG_LEN, now=0.0)
dl.update(10, diag(wd_ticks=7), None, LOG_MAX, LOG_LEN, now=4.0)
check(has(c, "watchdog silent too"), "silent watchdog said")

# CRASH
dl, c = new_log()
dl.update(10, diag(), None, LOG_MAX, LOG_LEN, now=0.0)
dl.update(11, diag(crash_seq=1, crash_error=6, crash_pc=0x80456789, crash_thread=0x80001234), None, LOG_MAX,
          LOG_LEN, now=0.5)
check(has(c, "CRASH: program") and has(c, "pc 80456789") and has(c, "thread 80001234"), "crash record written")
dl.update(12, diag(crash_seq=1), None, LOG_MAX, LOG_LEN, now=1.0)
check(sum(line.startswith("CRASH:") for line in c.lines) == 1, "once per crash")

# Buttons hidden since the pause menu (hold = their bits): a note
dl, c = new_log()
pad_r = (0x0010 << 16)  # R held, stick centred
for i in range(12):
    dl.update(10 + i, diag(hold=1, pad0=pad_r, play_tick=i), None, LOG_MAX, LOG_LEN, now=i * 0.5)
check(has(c, "buttons 0001 hidden from the game for 5 s") and has(c, "0010(0,0)") and not has(c, "STUCK?"),
      "hidden-buttons note with the pads, no STUCK?")
dl.update(30, diag(hold=0, play_tick=20), None, LOG_MAX, LOG_LEN, now=7.0)
check(has(c, "hidden buttons let go"), "let go said")

# STUCK?: stick held, player doesn't move; not while talking
dl, c = new_log()
pushed = 100 << 8  # stick x 100
for i in range(12):
    dl.update(10 + i, diag(pad0=pushed, play_tick=i, pos_x=50, pos_z=60, action=7), None, LOG_MAX, LOG_LEN,
              now=i * 0.5)
check(has(c, "STUCK? stick held 5 s") and has(c, "action 7"), "stick STUCK?")
dl, c = new_log()
for i in range(12):
    dl.update(10 + i, diag(pad0=pushed, play_tick=i, pos_x=50, demo=1), None, LOG_MAX, LOG_LEN, now=i * 0.5)
check(not has(c, "STUCK?"), "no STUCK? in a demo (talk)")
dl, c = new_log()
for i in range(12):
    dl.update(10 + i, diag(pad0=pushed, play_tick=i, pos_x=50 + i), None, LOG_MAX, LOG_LEN, now=i * 0.5)
check(not has(c, "STUCK?"), "no STUCK? while moving")

sys.exit(1 if fails else 0)
