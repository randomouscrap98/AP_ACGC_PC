#!/usr/bin/env python3
# GC build: do the Settings > Gameplay options act? (verification, not a feature)
#
# Boots the GC build in the sandbox Dolphin (2603a) with the PC render fixture save, the AP server of
# ignore/out/gc/e2e/seed and the apworld's gc_client.py (so the mailbox gset carries our values), and measures:
#
#   1 plumbing   the 9 Gameplay gset values, as g_pc_settings in the game's RAM (client JSON -> mailbox -> game)
#   2 cockroach  no_cockroaches: homes[].goki.num + island cottage goki.num after a town re-init with an old
#                "last entered" date (the hook zeroes the numbers, the decider ignores the setting)
#   3 hints      hidden_item_hints: live eEC_EFFECT_MAKE_HEM_KIRA effect actors while standing at the town's
#                money rock / item tree (the hint spawns them, vanilla spawns none there)
#   4 text       instant_text: mMsg_Window.cancel_flag / cancelable_flag / end_text_cursor_idx around one A press
#
# Usage (from this dir): ../out/gc_venv/bin/python gc_gameplay_probe.py on|off [--text] [--tests 1,2,3,4]
# Output: this dir's run_<mode>.log (tee it yourself), dolphin.log, server.log; every write stays here.
import argparse
import contextlib
import glob
import json
import os
import shutil
import struct
import subprocess
import sys
import threading
import time

SRC = os.path.dirname(os.path.abspath(__file__))  # scripts/gc/gameplay
REPO = os.path.abspath(SRC + "/../../..")
IGN = REPO + "/ignore"
HERE = IGN + "/out/gc/gameplay"  # all output (dolphin_user, logs, json, shots)
os.makedirs(HERE, exist_ok=True)
GC = REPO + "/scripts/gc"
sys.path.insert(0, GC)
sys.path.insert(0, REPO + "/ignore/Archipelago")
os.environ["SKIP_REQUIREMENTS_UPDATE"] = "1"

import dolphin_run  # noqa: E402  (sets the DME env vars and imports dolphin_memory_engine as .dme)
import gc_ap_e2e  # noqa: E402
import gc_heap_watch as hw  # noqa: E402
import gc_pad  # noqa: E402
from gc_boot_check import GC_TREE, find, load_syms, module_sections  # noqa: E402

USER = HERE + "/dolphin_user"
CARD = USER + "/GC/USA/Card A"
DISC = IGN + "/out/gc/disc_build/sys/main.dol"
FIXTURE = REPO + "/tests/render/fixture_save/card_a/DobutsunomoriP_MURA.gci"
SYMS = GC_TREE + "/build/GAFE01_00/foresta/foresta.plf"
PORT = 38285
gc_ap_e2e.PORT = PORT

GSET9 = ["no_cockroaches", "no_fishing_trash", "easier_critter_catch", "hidden_bug_hints", "hidden_item_hints",
         "short_shop_talk", "instant_text", "bite_sound", "less_mail"]

# Offsets as MWCC 3.0a5 sees them (gc_offsets.gc_values with pc_settings.h / m_common_data.h / m_home.h / m_msg.h /
# ef_effect_control.h). Re-derive with:
#   cd scripts/gc && ../../ignore/out/gc_venv/bin/python -c "import gc_offsets as g; print(g.gc_values([...], [...]))"
PSET = {"instant_text": 0x40, "no_cockroaches": 0x44, "no_fishing_trash": 0x48, "easier_critter_catch": 0x4C,
        "hidden_bug_hints": 0x50, "hidden_item_hints": 0x54, "short_shop_talk": 0x58, "less_mail": 0x5C,
        "bite_sound": 0x60}
HOMES, HS_SIZE, HS_GOKI, GOKI_NUM = 0x9CE8, 0x26B0, 0x2678, 0x8
COTTAGE_GOKI_NUM = 0x22540 + 0x418 + 0x8B0 + 0x8  # Save.island.cottage.goki.num
FG = 0x137A8
MSG_END_CURSOR, MSG_MAIN_INDEX, MSG_CANCEL, MSG_CANCELABLE = 0x424, 0x438, 0x440, 0x444
EWORK_ACTIVE, EWORK_EFFECTS, ESIZE, ENAME, EWORK_FLAGS = 0x1D0, 0x1D4, 0x5C, 0x2, 0x25C4
KIRA = 124  # eEC_EFFECT_MAKE_HEM_KIRA
MONEY_ROCK_A, MONEY_ROCK_E = 0x6A, 0x6E
ITEM_TREES = (0x5F, 0x61, 0x79, 0x80, 0x867)  # TREE_FTR, TREE_PRESENT, CEDAR_TREE_FTR, GOLD_TREE_FTR, GOLD_TREE_SHOVEL
BEE_TREES = (0x5E, 0x77, 0x7E)  # TREE_BEES, CEDAR_TREE_BEES, GOLD_TREE_BEES
MAILBOX, MAIL_SIZE, MAIL_NUM = 0x1A30, 0x12A, 10  # mHm_hs_c.mailbox
MAIL_FONT, MAIL_TYPE, MAIL_PAPER = 0x2E, 0x30, 0x31  # within Mail_c (content.font / mail_type / paper_type)
MML_TYPE_HRA = 6
HRA_MARK_TIME = 0x1C  # mHm_hs_c.hra_mark_time


# ---------------------------------------------------------------- sandbox plumbing

@contextlib.contextmanager
def dolphin_stage(extra=(), timeout=30):
    os.makedirs(USER, exist_ok=True)
    log = open(HERE + "/dolphin.log", "w")
    cmd = ["dolphin-emu-nogui", "-u", USER, "-p", "headless", "-v", "Null",
           "-C", "Dolphin.DSP.Backend=No Audio Output", *extra, "-e", DISC]
    p = subprocess.Popen(cmd, stdout=log, stderr=subprocess.STDOUT)
    dme = dolphin_run.dme
    try:
        end = time.time() + timeout
        while time.time() < end:
            if p.poll() is not None:
                raise RuntimeError("dolphin exited %d, see %s/dolphin.log" % (p.returncode, HERE))
            dme.hook()
            if dme.is_hooked():
                break
            time.sleep(0.5)
        else:
            raise RuntimeError("DME never hooked")
        yield dme
    finally:
        dme.un_hook()
        p.terminate()
        try:
            p.wait(5)
        except subprocess.TimeoutExpired:
            p.kill()


def install_card(seed):
    # fixture town + an AP card file (as gc_ap_e2e.write_ap_gci, into this dir's Dolphin user)
    shutil.rmtree(CARD, ignore_errors=True)
    os.makedirs(CARD)
    head = open(FIXTURE, "rb").read(6).decode()
    shutil.copy(FIXTURE, "%s/%s-%s-DobutsunomoriP_MURA.gci" % (CARD, head[4:6], head[:4]))
    head = bytearray(open(FIXTURE, "rb").read(64))
    head[8:40] = b"DobutsunomoriP_AP".ljust(32, b"\0")
    head[0x2C:0x34] = b"\xff\xff\xff\xff\0\0\0\0"
    head[0x38:0x3A] = struct.pack(">H", 1)
    head[0x3C:0x40] = struct.pack(">I", 0)
    data = (b"Animal Crossing AP".ljust(32, b"\0") + b"Archipelago state".ljust(32, b"\0") +
            struct.pack(">4I", 0x41434150, 1, 0, 0) + seed.encode().ljust(64, b"\0") + struct.pack(">2i", 0, 1))
    open("%s/01-GAFE-DobutsunomoriP_AP.gci" % CARD, "wb").write(bytes(head) + data.ljust(0x2000, b"\0"))


def start_server():
    seed = sorted(glob.glob(IGN + "/out/gc/e2e/seed/AP_*.zip"))[-1]
    env = dict(os.environ, PYTHONWARNINGS="ignore")
    env.pop("LD_PRELOAD", None)
    log = open(HERE + "/server.log", "w")
    return subprocess.Popen([IGN + "/out/claude_venv/sandbox/bin/python", "MultiServer.py", "--port", str(PORT),
                             "--disable_save", seed], cwd=IGN + "/Archipelago", stdin=subprocess.PIPE,
                            stdout=log, stderr=subprocess.STDOUT, env=env)


def write_gsettings(mode):
    # every one of the 9 at the same value, so a single run covers the whole batch
    path = "%s/gsettings_%s.json" % (HERE, mode)
    with open(path, "w") as f:
        json.dump({k: 1 if mode == "on" else 0 for k in GSET9}, f)
    from worlds.animal_crossing import gc_client
    gc_client.gsettings_path = lambda: path
    return path


# ---------------------------------------------------------------- RAM reads

def sym_addr(d, syms, name):
    for sec in (5, 6):
        try:
            off = find(syms, sec, name)
        except KeyError:
            continue
        return module_sections(d)[sec] + off
    raise KeyError(name)


def i32(d, addr):
    return struct.unpack(">i", d.read_bytes(addr, 4))[0]


def read_gsets(d, syms):
    base = sym_addr(d, syms, "g_pc_settings")
    return {k: i32(d, base + off) for k, off in PSET.items()}


def scene_index(w, name):
    return list(w.names.values()).index(name)


# ---------------------------------------------------------------- 2 cockroaches

def goki_nums(d, common):
    homes = [d.read_bytes(common + HOMES + h * HS_SIZE + HS_GOKI + GOKI_NUM, 1)[0] for h in range(4)]
    return homes, d.read_bytes(common + COTTAGE_GOKI_NUM, 1)[0]


def walk_until_scene(p, w, key, secs):
    sx, sy = hw.STICK[key]
    scene0, t0 = w.scene, time.time()
    while time.time() - t0 < secs:
        p.send("SET MAIN %.2f %.2f" % (sx, sy))
        time.sleep(0.2)
        if w.scene != scene0:
            p.send("SET MAIN 0.5 0.5")
            time.sleep(2.0)
            return True
    p.send("SET MAIN 0.5 0.5")
    return False


def enter_door(p, w, secs=6):
    # push up into the door; A as in gc_heap_watch's "door" step (some doors want it)
    sx, sy = hw.STICK["u"]
    scene0, t0 = w.scene, time.time()
    while time.time() - t0 < secs:
        p.send("SET MAIN %.2f %.2f" % (sx, sy))
        time.sleep(0.5)
        if w.scene != scene0:
            break
        p.tap("A", hold=0.1, after=0.3)
        if w.scene != scene0:
            break
    p.send("SET MAIN 0.5 0.5")
    time.sleep(2.0)
    return w.scene != scene0


def stage_old_time(d, common, old):
    # "last entered / last played" 2000-01-01 (sec min hour day weekday month, u16 year) for all four houses: the
    # decider then wants mCkRh_MAX_NUM (10) roaches in the player's own house. mCkRh_SavePlayTime moves it to
    # "now" on every save, so it has to be written again right up to the town's re-init.
    for h in range(4):
        d.write_bytes(common + HOMES + h * HS_SIZE + HS_GOKI, old)


def save_and_reload(d, p, w, common, stage=None):
    # pause menu Save (Z+START, 5th row) = save and reload the town, so mSDI_StartInitFrom (the cockroach decider,
    # the mail/HRA code and the hooks) runs again without needing a house door. `stage` runs every 50 ms until the
    # town is up (the save overwrites some of the save data, the card load restores it).
    fg = scene_index(w, "FG")
    hw.run_steps(p, w, "Z+START,w:1.5,D_DOWN*4,w:1,A")
    left, t0 = False, time.time()
    while time.time() - t0 < 150:
        if stage:
            stage()
        if w.scene != fg:
            left = True
            p.tap("A", hold=0.1, after=1.0)  # player select
        elif left:
            break
        time.sleep(0.05)
    print("  reload: left the town %s, back in %s after %.0fs"
          % (left, w.names.get(w.scene, w.scene), time.time() - t0), flush=True)
    time.sleep(2)
    return left and w.scene == fg


def test_cockroaches(d, p, w, common):
    before = goki_nums(d, common)
    print("  before: homes %s cottage %d" % before, flush=True)
    old = bytes([1, 1, 1, 1, 6, 1]) + struct.pack(">H", 2000)
    for h in range(4):  # a fresh starting point for the decider
        d.write_bytes(common + HOMES + h * HS_SIZE + HS_GOKI + GOKI_NUM, b"\0")
    # the cottage number is only ever zeroed by the hook (its decider branch needs the island date), and it is in
    # the save, so it survives the reload
    d.write_bytes(common + COTTAGE_GOKI_NUM, b"\x07")
    stage_old_time(d, common, old)
    print("  staged: homes %s cottage %d" % goki_nums(d, common), flush=True)
    if not save_and_reload(d, p, w, common, lambda: stage_old_time(d, common, old)):
        return None
    homes_after, cottage_after = goki_nums(d, common)
    print("  after the town's re-init: homes %s cottage %d" % (homes_after, cottage_after), flush=True)
    return {"homes": homes_after, "cottage": cottage_after, "staged_cottage": 7}


# ---------------------------------------------------------------- 3 hidden item hints

def scan_fg(d, common):
    raw = d.read_bytes(common + FG, 30 * 0x200)
    hits = []
    for b in range(30):
        bx, bz = b % 5 + 1, b // 5 + 1
        for u in range(256):
            item = int.from_bytes(raw[b * 0x200 + u * 2:b * 0x200 + u * 2 + 2], "big")
            if MONEY_ROCK_A <= item <= MONEY_ROCK_E or item in ITEM_TREES or item in BEE_TREES:
                hits.append((item, bx * 640 + (u % 16) * 40 + 20, bz * 640 + (u // 16) * 40 + 20))
    return hits


def kira_effects(d, work):
    # live effect actors of the hint's sparkle: the active flags say live, the name field is the effect id
    n = max(0, min(i32(d, work + EWORK_ACTIVE), 100))
    if n == 0:
        return 0
    raw = d.read_bytes(work + EWORK_EFFECTS, n * ESIZE)
    flags = d.read_bytes(work + EWORK_FLAGS, 100)
    return sum(1 for i in range(n)
               if flags[i] and int.from_bytes(raw[i * ESIZE + ENAME:i * ESIZE + ENAME + 2], "big") == KIRA)


def sample_kira(d, work, secs=6.0):
    polls, with_kira, most = 0, 0, 0
    t0 = time.time()
    while time.time() - t0 < secs:
        n = kira_effects(d, work)
        polls += 1
        most = max(most, n)
        if n:
            with_kira += 1
        time.sleep(0.05)
    return with_kira, polls, most


def test_item_hints(d, p, w, common):
    work = sym_addr(d, w.syms, "eEC_ctrl_work")
    hits = scan_fg(d, common)
    for item, x, z in hits:
        kind = "money rock" if MONEY_ROCK_A <= item <= MONEY_ROCK_E else (
            "bee tree" if item in BEE_TREES else "item tree")
        print("  fg %04X %-10s world (%d, %d)" % (item, kind, x, z), flush=True)
    targets = [h for h in hits if MONEY_ROCK_A <= h[0] <= MONEY_ROCK_E] + \
              [h for h in hits if h[0] in ITEM_TREES]
    if not targets:
        print("  no money rock or item tree in this town: nothing to hint at", flush=True)
        return None
    for item, x, z in targets:
        print("  walking to fg %04X at (%d, %d)" % (item, x, z), flush=True)
        hw.walk_to(p, w, x, z, secs=40)
        time.sleep(1)
        pos = w.pos()
        if pos is None:
            continue
        dist = ((pos[0] - x) ** 2 + (pos[2] - z) ** 2) ** 0.5
        print("  at (%.0f, %.0f), %.0f units from it" % (pos[0], pos[2], dist), flush=True)
        if dist > 120:
            continue
        with_kira, polls, most = sample_kira(d, work)
        print("  sparkle effect actors: %d/%d polls, max %d at once" % (with_kira, polls, most), flush=True)
        return {"item": item, "x": x, "z": z, "dist": dist, "polls_with": with_kira, "polls": polls, "max": most}
    return None


# ---------------------------------------------------------------- 4 instant text

def msg_state(d, syms):
    base = sym_addr(d, syms, "mMsg_window")
    main, end, cancel, cancelable = (i32(d, base + MSG_MAIN_INDEX), i32(d, base + MSG_END_CURSOR),
                                     i32(d, base + MSG_CANCEL), i32(d, base + MSG_CANCELABLE))
    return main, end, cancel, cancelable


def sample_msg(d, syms, secs=1.5):
    out, t0 = [], time.time()
    while time.time() - t0 < secs:
        out.append(msg_state(d, syms))
        time.sleep(0.1)
    return out


def probe_walk(d, p, w, common, steps):
    # exploration: run pad steps from the town (hw.run_steps syntax), printing scene + player position
    pos = w.pos()
    print("  player at %s, scene %s" % (pos, w.names.get(w.scene)), flush=True)
    hw.run_steps(p, w, steps)
    return None


def test_instant_text(d, p, w, syms):
    # the fixture player stands next to their own gyroid (left of the house door): its save prompt is a message
    # window. Open it, then press A once while the page is still typing: with instant_text the page fills at once
    # (cancel_flag latched -> the cursor drains the rest of the page), without it a non-cancelable page ignores A.
    p.stick(0.25, 0.5, 1.0)
    time.sleep(0.5)
    for attempt in range(6):
        p.tap("A", hold=0.1, after=0.4)
        state = msg_state(d, syms)
        t0 = time.time()
        while time.time() - t0 < 2.0 and state[0] == 0:
            time.sleep(0.05)
            state = msg_state(d, syms)
        if state[0]:
            break
        time.sleep(1.0)
    state = msg_state(d, syms)
    print("  message up: main_index %d cancelable %d cancel %d end_cursor %d"
          % (state[0], state[3], state[2], state[1]), flush=True)
    if not state[0]:
        print("  no message window came up", flush=True)
        return None
    print("  before the A press: end_cursor %d (page end / typing)" % state[1], flush=True)
    p.tap("A", hold=0.1, after=0.05)
    samples = sample_msg(d, syms, 1.5)
    print("  after one A press, 0.1 s apart: end_cursor %s" % [s[1] for s in samples], flush=True)
    print("  cancel %s, cancelable %s, main_index %s"
          % (sorted(set(s[2] for s in samples)), sorted(set(s[3] for s in samples)),
             sorted(set(s[0] for s in samples))), flush=True)
    for _ in range(8):  # back out of the talk (the next tests need the pad on the field)
        if msg_state(d, syms)[0] == 0:
            break
        p.tap("B", hold=0.1, after=0.7)
    print("  message closed: main_index %d" % msg_state(d, syms)[0], flush=True)
    return {"main": state[0], "cancelable": state[3], "cancel_before": state[2],
            "cancel_after": sorted(set(s[2] for s in samples)),
            "end_cursor": [samples[0][1], samples[-1][1]]}


# ---------------------------------------------------------------- 6 hidden bug hints (screenshots)

class FrameKeeper(threading.Thread):
    # DumpFramesAsImages writes one file per frame: keep only the newest few, so a whole run costs a few MB
    def __init__(self, keep=80):
        super().__init__(daemon=True)
        self.keep, self.done = keep, threading.Event()

    def run(self):
        while not self.done.is_set():
            files = sorted(glob.glob(USER + "/Dump/Frames/*"))
            for f in files[:-self.keep]:
                try:
                    os.remove(f)
                except OSError:
                    pass
            time.sleep(0.5)

    def stop(self):
        self.done.set()
        self.join(5)


def test_bug_hints(d, p, w, common, secs=6.0):
    # hidden_bug_hints draws a honeycomb in every bee tree (no effect actor to count, so this one is for pictures)
    hits = [h for h in scan_fg(d, common) if h[0] in BEE_TREES]
    pos = w.pos() or (0, 0, 0)
    hits.sort(key=lambda h: (h[1] - pos[0]) ** 2 + (h[2] - pos[2]) ** 2)
    for item, x, z in hits:
        print("  walking to bee tree %04X at (%d, %d)" % (item, x, z), flush=True)
        hw.walk_to(p, w, x, z, secs=45)
        time.sleep(1)
        pos = w.pos()
        if pos is None:
            continue
        dist = ((pos[0] - x) ** 2 + (pos[2] - z) ** 2) ** 0.5
        print("  at (%.0f, %.0f), %.0f units from it" % (pos[0], pos[2], dist), flush=True)
        if dist < 120:
            time.sleep(secs)
            return {"item": item, "x": x, "z": z, "dist": dist}
    return None


# ---------------------------------------------------------------- 7 less mail

def mail_state(d, common):
    # per house: (letters in the mailbox, of them HRA letters). mMl_check_not_used_mail: font == 0xFF = empty slot
    out = []
    for h in range(4):
        base = common + HOMES + h * HS_SIZE + MAILBOX
        raw = d.read_bytes(base, MAIL_NUM * MAIL_SIZE)
        used = [i for i in range(MAIL_NUM) if raw[i * MAIL_SIZE + MAIL_FONT] != 0xFF]
        hra = [i for i in used if raw[i * MAIL_SIZE + MAIL_TYPE] == MML_TYPE_HRA]
        out.append((len(used), len(hra)))
    return out


def test_less_mail(d, p, w, common, rounds=12):
    # Every town load runs mMkRm_MarkRoom: an HRA hint letter goes out when the mark date is stale and RANDOM(10)
    # is 5 or 9 (2 in 10). With less_mail, mMkRm_NoMarkLetter_Hint returns before writing it. So: make the date
    # stale, save + reload once per round, count the HRA letters that appear.
    old = bytes([1, 1, 1, 1, 6, 1]) + struct.pack(">H", 2000)
    start = mail_state(d, common)
    print("  mailboxes (letters, HRA) before: %s" % start, flush=True)
    for i in range(rounds):
        for h in range(4):
            d.write_bytes(common + HOMES + h * HS_SIZE + HRA_MARK_TIME, old)  # saved by the pause Save
        if not save_and_reload(d, p, w, common):
            return None
        now = mail_state(d, common)
        print("  after town load %2d: %s   new letters %d, new HRA letters %d"
              % (i + 1, now, sum(n[0] - b[0] for n, b in zip(now, start)),
                 sum(n[1] - b[1] for n, b in zip(now, start))), flush=True)
    end = mail_state(d, common)
    return {"start": start, "end": end, "rounds": rounds,
            "new_letters": sum(n[0] - b[0] for n, b in zip(end, start)),
            "new_hra": sum(n[1] - b[1] for n, b in zip(end, start))}


# ---------------------------------------------------------------- main

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("mode", choices=["on", "off"])
    ap.add_argument("--tests", default="1,2,3")
    ap.add_argument("--text", action="store_true", help="also probe instant text (4)")
    ap.add_argument("--shots", action="store_true", help="frame dump (Vulkan on lavapipe), for screenshots")
    ap.add_argument("--rounds", type=int, default=12, help="test 7: town loads to try for an HRA hint letter")
    ap.add_argument("--steps", default="p,u:1,d:1,l:1,r:1", help="test 5: hw.run_steps steps")
    a = ap.parse_args()
    tests = set(a.tests.split(","))
    if a.text:
        tests.add("4")
    on = a.mode == "on"

    gset_file = write_gsettings(a.mode)
    install_card(os.path.basename(sorted(glob.glob(IGN + "/out/gc/e2e/seed/AP_*.zip"))[-1])[3:-4])
    gc_pad.USER = USER
    gc_pad.pad_setup()
    shutil.rmtree(USER + "/Dump/Frames", ignore_errors=True)
    syms = load_syms(SYMS)
    keeper = FrameKeeper() if a.shots else None
    if keeper:
        keeper.start()
    server = start_server()
    extra = ("-v", "Vulkan", "-C", "Dolphin.Movie.DumpFrames=True",
             "-C", "Dolphin.Movie.DumpFramesAsImages=True") if a.shots else ()
    result = {"mode": a.mode, "gsettings": json.load(open(gset_file))}
    try:
        with dolphin_stage(extra) as d:
            p = gc_pad.Pad()
            time.sleep(16)
            hw.ap_client_thread()
            w = hw.Watcher(d, "build")
            w.start()
            ok = hw.load_town(p, w)
            print("town loaded" if ok else "town NOT loaded", flush=True)
            result["town"] = ok
            if not ok:
                raise SystemExit(1)

            print("== 1 plumbing: client JSON -> g_pc_settings", flush=True)
            want = 1 if on else 0
            end = time.time() + 30
            got = read_gsets(d, syms)
            while time.time() < end and any(got[k] != want for k in GSET9):
                time.sleep(1)
                got = read_gsets(d, syms)
            for k in GSET9:
                print("  g_pc_settings.%-20s %d (want %d) %s" % (k, got[k], want, "ok" if got[k] == want else "MISMATCH"),
                      flush=True)
            result["g_pc_settings"] = got

            bss = module_sections(d)[6]
            common = bss + find(syms, 6, "common_data")

            if "4" in tests:
                print("== 4 instant_text", flush=True)
                result["text"] = test_instant_text(d, p, w, syms)

            if "2" in tests:
                print("== 2 no_cockroaches", flush=True)
                result["cockroach"] = test_cockroaches(d, p, w, common)
            if "3" in tests:
                print("== 3 hidden_item_hints", flush=True)
                result["hints"] = test_item_hints(d, p, w, common)
            if "7" in tests:
                print("== 7 less_mail", flush=True)
                result["less_mail"] = test_less_mail(d, p, w, common, a.rounds)
            if "6" in tests:
                print("== 6 hidden_bug_hints (pictures)", flush=True)
                result["bug_hints"] = test_bug_hints(d, p, w, common)
            if "5" in tests:
                print("== 5 walk probe", flush=True)
                result["walk"] = probe_walk(d, p, w, common, a.steps)
            tag = "%s_%s" % (a.mode, a.tests.replace(",", "-"))
            with open("%s/result_%s.json" % (HERE, tag), "w") as f:
                json.dump(result, f, indent=1)
            print("result: %s/result_%s.json" % (HERE, tag), flush=True)
            w.stop()
    finally:
        if keeper:
            keeper.stop()
        server.stdin.close()
        server.terminate()
        server.wait(10)


if __name__ == "__main__":
    main()
