# Acre-transition soak (GC freeze investigation, 2026-11-26): load a fixture town, walk back and forth across an acre
# border N times, logging game THA / zelda_arena / malloc_arena free bytes, player position, acre and the game frame
# counter. Detects a hang (frame counter frozen while the process lives), then runs the port's Save (save + reload).
#
# Modes:
#   (default)          probe for an open border by teleporting to acre centers, then walk it
#   --teleport N       cross by writing the player position N units across a border
#   --seed-dir DIR     DIR/seed/AP_*.zip becomes the server seed (instead of ignore/out/gc/e2e/seed)
#   --fixture          teleport to the open border, plant a dense RAM-only fg fixture in the two acres (Treesanity
#                      fruit trees, bee trees, item trees, money rocks, AP shells, an AP Hint item), force
#                      g_fdinfo->update_fg, then walk r/l across that border. Needs the Treesanity/Shellsanity seed.
#   --hold S           wait S seconds after planting (with --fixture; for screenshots)
#   --shots            Dolphin DumpFramesAsImages + keep the newest 40 frames (paths printed at the end)
#   --gsettings FILE   gc_client settings json (hidden hints / easier critters on)
#   --trips N          round trips
# Also prints the graph thread's stack high-water mark (graphStack is .bss, so zero until the stack reaches it; the
# game runs on this 8 KB thread stack). Run under xvfb-run with timeout (Arch Dolphin is the Qt binary).
# Output: redirect to ignore/out/gc/acre_*.log. Written by pi 2026-11-26 (ignore/pi-gc/bin), moved here.
import argparse
import glob
import os
import shutil
import struct
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gc_ap_e2e  # noqa: E402
from dolphin_run import dolphin  # noqa: E402
from gc_boot_check import find, module_sections, u32  # noqa: E402
from gc_heap_watch import CONF, USER_SAVE, Watcher, ap_client_thread, arena_free, load_town, run_steps  # noqa: E402
from gc_pad import Pad, USER, pad_setup  # noqa: E402
from gc_save_boot import install_gci  # noqa: E402
from gc_newtown_save import logger_setup  # noqa: E402  (panic alerts + OSReport into dolphin.log)

STICK = {"u": (0.5, 1.0), "d": (0.5, 0.0), "l": (0.0, 0.5), "r": (1.0, 0.5),
         "ul": (0.0, 1.0), "ur": (1.0, 1.0), "dl": (0.0, 0.0), "dr": (1.0, 0.0)}

# save / field offsets (gc_offsets.gc_values: m_common_data.h 0x137A8, m_field_make.h update_fg 143/born_item 144,
# eEC work offsets as gc_gameplay_probe.py, ac_effectbg.h effect 0x178/size 0x3E0/type 0x3C4/status 0x3D0)
FG_OFF, FG_BX, FG_BZ = 0x137A8, 5, 6
FD_UPDATE_FG = 143
ACTOR_INFO = 0x1DA8           # GAME_PLAY.actor_info
ACTOR_PART_EFFECT = 6
ACTOR_NEXT = 0x158
EFBG_EFFECT, EFBG_SIZE, EFBG_TYPE, EFBG_STATUS = 0x178, 0x3E0, 0x3C4, 0x3D0
EFBG_SHAKE_SMALL = 3
INSECT_TYPE_OFF = 0x1D0  # aINS_INSECT_ACTOR.type (gc_offsets: ac_insect_h.h)
HIDDEN_INSECTS = {33: "mole cricket", 35: "bagworm", 36: "pill bug", 37: "spider"}
EWORK_ACTIVE, EWORK_EFFECTS, EWORK_FLAGS, ESIZE, ENAME = 0x1D0, 0x1D4, 0x25C4, 0x5C, 0x2
EFF_DIG_MUD, EFF_KIRA = 84, 124

# m_name_table.h / pc_ap_*.h ids (gc_offsets.gc_values)
FRUIT_TREES = [0x080C, 0x082C, 0x0824, 0x081C, 0x0814]  # apple, cherry, pear, peach, orange
BEE_TREES = [0x005E, 0x007A, 0x0081]                    # TREE/CEDAR/GOLD_TREE_BEES
ITEM_TREES = [0x005F, 0x0061, 0x0867]                   # TREE_FTR, TREE_PRESENT, GOLD_TREE_SHOVEL
ROCKS = [0x006A, 0x006B, 0x006C, 0x006D, 0x006E]        # MONEY_ROCK_A..E
SHELL_START = 0x2531                                    # PC_AP_BEACH_ITEM_START
HINT_ITEM = 0x2542                                      # PC_AP_HINT_ITEM


def game(w):
    return u32(w.d, module_sections(w.d)[6] + w.gcp_off)


def mem(w):
    bss = module_sections(w.d)[6]
    g = game(w)
    fc = u32(w.d, g + 0xA0) if g else 0
    pfc = u32(w.d, g + 0x2090) if g else 0
    size, buf, head, tail = (u32(w.d, g + 0x78 + 4 * i) for i in range(4)) if g else (0, 0, 0, 0)
    zfree, zbig = arena_free(w.d, bss + w.zelda_off)
    mfree, _ = arena_free(w.d, w.malloc)
    return fc, pfc, tail - head, size, zfree, zbig, buf, head, tail, mfree


GRAPH_STACK_SIZE = 0x2000  # include/sys_stacks.h


def stack_used(w):
    # Bytes of graphStack ever written: the thread start fills it with 0xFD, so the lowest non-0xFD byte above
    # OSCreateThread's 0xDEADBABE end marker at the bottom (the stack grows down). "!" = the marker is gone.
    addr = sym_addr(w, "graphStack", (6,))
    if not addr:
        return "?"
    data = w.d.read_bytes(addr, GRAPH_STACK_SIZE)
    mark = "" if data[:4] == bytes.fromhex("DEADBABE") else "!"
    for i in range(4, GRAPH_STACK_SIZE):
        if data[i] != 0xFD:
            return "%d%s" % (GRAPH_STACK_SIZE - i, mark)
    return "0" + mark


SAVE_WEATHER = 0x20F19       # Save_Get(weather) (m_common_data.h; the save is at the start of common_data)
COMMON_WEATHER = 0x2666C     # Common weather, weather_intensity (s16 each)
COMMON_RTC_TIME = 0x26120    # Common time.rtc_time (OSRTCTime)


def print_weather(w):
    base = module_sections(w.d)[6] + w.common_off
    wb = u32(w.d, base + COMMON_WEATHER)
    t = w.d.read_bytes(base + COMMON_RTC_TIME, 8)
    print("weather %d intensity %d (save byte %02x), game date %04d-%02d-%02d %02d:%02d" % (
        wb >> 16, wb & 0xFFFF, w.d.read_bytes(base + SAVE_WEATHER, 1)[0], struct.unpack(">H", t[6:8])[0], t[5], t[3],
        t[2], t[1]), flush=True)


def player_actor(w):
    g = game(w)
    return u32(w.d, g + 0x1DC8) if g else 0


def pos_acre(w):
    p = w.pos()
    if p is None:
        return None, None
    return p, (int(p[0] // 640), int(p[2] // 640))


def sym_addr(w, name, secs=(5, 6)):
    for sec in secs:
        try:
            return module_sections(w.d)[sec] + find(w.syms, sec, name)
        except KeyError:
            continue
    return 0


# ---------------------------------------------------------------- RAM fixture + effect probes

def fg_addr(w, bx, bz, ux, uz):
    b = (bz - 1) * FG_BX + (bx - 1)  # save fg[FG_BLOCK_Z_NUM][FG_BLOCK_X_NUM]
    return module_sections(w.d)[6] + w.common_off + FG_OFF + b * 0x200 + (uz * 16 + ux) * 2


def plant_fixture(w):
    # Dense but walkable: rows 5..7 of acre (bx 1..2, bz 3) stay clear (the player walks along row 6 there).
    n = 0
    kinds = {}
    for bx in (1, 2):
        for uz in (2, 3, 4, 8, 9, 10):
            for ux in range(0, 16, 2):
                k = (ux * 3 + uz * 5 + bx * 7) % 10
                if k < 5:
                    item, kind = FRUIT_TREES[k], "fruit"
                elif k < 7:
                    item, kind = BEE_TREES[k - 5], "bee"
                elif k == 7:
                    item, kind = ITEM_TREES[(ux + uz) % 3], "item"
                elif k == 8:
                    item, kind = ROCKS[(ux + uz) % 5], "rock"
                else:
                    item, kind = SHELL_START + (ux % 12), "shell"
                w.d.write_bytes(fg_addr(w, bx, 3, ux, uz), struct.pack(">H", item))
                kinds[kind] = kinds.get(kind, 0) + 1
                n += 1
    # a few ground items on the walking row so they are visible immediately (the player does not press B)
    for i, (bx, ux) in enumerate(((1, 12), (1, 13), (1, 14), (2, 0), (2, 1))):
        item = HINT_ITEM if i == 0 else SHELL_START + i
        w.d.write_bytes(fg_addr(w, bx, 3, ux, 6), struct.pack(">H", item))
        kinds["ground"] = kinds.get("ground", 0) + 1
        n += 1
    return n, kinds


def set_fg_dirty(w):
    addr = sym_addr(w, "g_fdinfo", (6, 5))
    p = u32(w.d, addr) if addr else 0
    if p:
        w.d.write_bytes(p + FD_UPDATE_FG, b"\x01")  # mFI_FGisUpDate -> flags |= 1: rebuild every draw table
    return p


def effect_counts(w, work):
    n = max(0, min(u32(w.d, work + EWORK_ACTIVE), 100))
    if n == 0:
        return 0, 0
    raw = w.d.read_bytes(work + EWORK_EFFECTS, n * ESIZE)
    flags = w.d.read_bytes(work + EWORK_FLAGS, 100)
    kira = dig = 0
    for i in range(n):
        if flags[i]:
            name = int.from_bytes(raw[i * ESIZE + ENAME:i * ESIZE + ENAME + 2], "big")
            if name == EFF_KIRA:
                kira += 1
            elif name == EFF_DIG_MUD:
                dig += 1
    return kira, dig


def shake_counts(w):
    # Active EffectBG SHAKE_SMALL entries: the hidden-bug tree wiggle (aIMN_pc_hint), not a player action
    prof = sym_addr(w, "Effectbg_Profile", (5, 4))
    g = game(w)
    if not prof or not g:
        return 0
    pid = int.from_bytes(w.d.read_bytes(prof, 2), "big")
    head = u32(w.d, g + ACTOR_INFO + 4 + ACTOR_PART_EFFECT * 8 + 4)
    n = seen = 0
    while head and 0x80000000 <= head < 0x81800000 and seen < 400:
        if int.from_bytes(w.d.read_bytes(head, 2), "big") == pid:
            for i in range(3):
                base = head + EFBG_EFFECT + i * EFBG_SIZE
                typ = int.from_bytes(w.d.read_bytes(base + EFBG_TYPE, 2), "big")
                status = w.d.read_bytes(base + EFBG_STATUS, 1)[0]
                if (status & 1) and typ == EFBG_SHAKE_SMALL:
                    n += 1
        head = u32(w.d, head + ACTOR_NEXT)
        seen += 1
    return n


def insect_pool(w):
    # aINS_ctrlActor->insect_actor[i]: (controller addr, [(exist_flag, type), ...])
    addr = sym_addr(w, "aINS_ctrlActor", (6, 5))
    ctrl = u32(w.d, addr) if addr else 0
    if not 0x80000000 <= ctrl < 0x81800000:
        return ctrl, []
    base = ctrl + 372
    return ctrl, [(int.from_bytes(w.d.read_bytes(base + i * 648 + 460, 4), "big"),
                   int.from_bytes(w.d.read_bytes(base + i * 648 + 464, 4), "big")) for i in range(9)]


def hidden_bug_positions(w):
    ctrl, pool = insect_pool(w)
    out = []
    if not ctrl:
        return out
    base = ctrl + 372
    for i, (exist, typ) in enumerate(pool):
        if exist and typ in HIDDEN_INSECTS:
            p = base + i * 648
            x, y, z = struct.unpack(">3f", w.d.read_bytes(p + 0x28, 12))
            out.append((typ, x, y, z))
    return out


def linger_on_bugs(w):
    bugs = hidden_bug_positions(w)
    if not bugs:
        return
    print("  linger: hidden bugs %s" % [(t, HIDDEN_INSECTS[t], round(x), round(z)) for t, x, y, z in bugs],
          flush=True)
    for t, x, y, z in bugs:
        w.d.write_bytes(player_actor(w) + 0x28, struct.pack(">3f", x + 80.0, y + 40.0, z))
        time.sleep(0.8)
        kira, dig, shake = scan(w, 8.0)
        print("    near %s: kira %d dig %d shake %d" % (HIDDEN_INSECTS[t], kira, dig, shake), flush=True)
    w.d.write_bytes(player_actor(w) + 0x28, struct.pack(">3f", 1200.0, 160.0, 2182.0))
    time.sleep(1.2)


def insect_counts(w):
    out = {}
    for exist, typ in insect_pool(w)[1]:
        if exist and typ in HIDDEN_INSECTS:
            out[typ] = out.get(typ, 0) + 1
    return out


def scan(w, secs=0.6):
    work = sym_addr(w, "eEC_ctrl_work")
    kira = dig = shake = 0
    t0 = time.time()
    while time.time() - t0 < secs:
        if work:
            k, d = effect_counts(w, work)
            kira, dig = max(kira, k), max(dig, d)
        shake = max(shake, shake_counts(w))
        time.sleep(0.05)
    return kira, dig, shake


class FrameKeeper(threading.Thread):
    # DumpFramesAsImages writes one PNG per frame; keep only the newest few
    def __init__(self, keep=40):
        super().__init__(daemon=True)
        self.keep, self.done = keep, threading.Event()

    def run(self):
        d = USER + "/Dump/Frames"
        while not self.done.is_set():
            files = sorted(glob.glob(d + "/*"))
            for f in files[:-self.keep]:
                try:
                    os.remove(f)
                except OSError:
                    pass
            time.sleep(0.5)

    def stop(self):
        self.done.set()
        self.join(5)


# ---------------------------------------------------------------- walking / hang monitor

class Mon(threading.Thread):
    def __init__(self, w, period=0.25):
        super().__init__(daemon=True)
        self.w, self.period = w, period
        self.done = threading.Event()
        self.last_fc = None
        self.stall_since = None
        self.acre = None
        self.last_print = 0.0
        self.hung = False

    def run(self):
        while not self.done.is_set():
            try:
                fc, pfc, tha, tsize, zfree, zbig, buf, head, tail, mfree = mem(self.w)
                p, acre = pos_acre(self.w)
                now = time.time() - self.w.t0
                if fc != self.last_fc:
                    if self.last_fc is not None and fc < self.last_fc:
                        print("RESET? frame counter %d -> %d (a crash restarts the game)" % (self.last_fc, fc),
                              flush=True)
                    self.last_fc, self.stall_since = fc, None
                elif self.stall_since is None:
                    self.stall_since = time.time()
                stall = time.time() - self.stall_since if self.stall_since else 0.0
                if acre != self.acre or stall > 4.0 or now - self.last_print >= 5.0:
                    print("%7.1f s fc %-8d pfc %-7d tha %8d/%-8d zelda %8d (big %7d) malloc %8d stack %s acre %s pos %s%s"
                          % (now, fc, pfc, tha, tsize, zfree, zbig, mfree, stack_used(self.w), acre,
                             "(%.0f,%.0f,%.0f)" % p if p else None,
                             "  STALL %.1fs" % stall if stall > 1 else ""), flush=True)
                    self.last_print = now
                if acre != self.acre:
                    self.acre = acre
                if stall > 8.0:
                    self.hung = True
            except Exception as e:
                print("mon:", e, flush=True)
            time.sleep(self.period)


def walk(p, d, secs):
    x, y = STICK[d]
    p.stick(x, y, secs)


def cross(p, w, d, max_s=14.0, step=0.8):
    p0, acre0 = pos_acre(w)
    t0 = time.time()
    still = 0
    while time.time() - t0 < max_s:
        walk(p, d, step)
        pos, acre = pos_acre(w)
        if acre != acre0:
            return True, time.time() - t0, acre
        if p0 and pos and abs(pos[0] - p0[0]) + abs(pos[2] - p0[2]) < 12:
            still += 1
            if still >= 2:
                break
        else:
            still = 0
        p0 = pos
    return False, time.time() - t0, pos_acre(w)[1]


def bug_hunt(p, w):
    # Teleport through acre centers, so aSetMgr rebuilds each acre's live set and can pick a hidden bug; stand at the
    # center (within 400 of most units) and scan the insect pool + the hint effects.
    found = {}
    for bz in range(1, 6):
        for bx in range(1, 6):
            cx, cz = bx * 640 + 320, bz * 640 + 320
            w.d.write_bytes(player_actor(w) + 0x28, struct.pack(">3f", float(cx), 160.0, float(cz)))
            time.sleep(1.0)
            pos, acre = pos_acre(w)
            if not pos:
                continue
            kira, dig, shake = scan(w, 1.5)
            bugs = insect_counts(w)
            ctrl, pool = insect_pool(w)
            print("  bug hunt acre %s pos (%d,%d) ctrl %08x pool %s hidden %s kira %d dig %d shake %d"
                  % (acre, pos[0], pos[2], ctrl, [(e, t) for e, t in pool if e], bugs, kira, dig, shake), flush=True)
            for t in bugs:
                found[t] = found.get(t, 0) + bugs[t]
            if bugs:
                kira, dig, shake = scan(w, 6.0)  # hints are periodic; a longer stay should catch one
                print("    long scan: kira %d dig %d shake %d" % (kira, dig, shake), flush=True)
    print("bug hunt found %s" % found, flush=True)
    return found


def pick_pair(p, w):
    for dname in ("r", "l", "u", "d"):
        back = {"r": "l", "l": "r", "u": "d", "d": "u"}[dname]
        crossed, secs, acre = cross(p, w, dname)
        print("  try %s crossed=%s %.1fs acre %s" % (dname, crossed, secs, acre), flush=True)
        if not crossed:
            continue
        crossed2, secs2, acre2 = cross(p, w, back)
        print("  try %s back crossed=%s %.1fs acre %s" % (back, crossed2, secs2, acre2), flush=True)
        if crossed2:
            return dname, back
    return None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--gci", default=USER_SAVE)
    ap.add_argument("--trips", type=int, default=10)
    ap.add_argument("--teleport", type=int, default=0)
    ap.add_argument("--probe", action="store_true")
    ap.add_argument("--seed-dir")
    ap.add_argument("--fixture", action="store_true")
    ap.add_argument("--hold", type=float, default=0.0)
    ap.add_argument("--shots", action="store_true")
    ap.add_argument("--gsettings")
    ap.add_argument("--weather", help="T:I: write weather type:intensity into the save, then pause Save + reload "
                    "(the date stays, so the load takes it): rc3's stuck weather, e.g. 2:3 = blizzard on a summer date")
    ap.add_argument("--rtc", type=int, help="Dolphin's clock (unix seconds, local time): e.g. a 13th = light rain")
    ap.add_argument("--no-save", action="store_true")
    ap.add_argument("--bughunt", action="store_true", help="teleport through acre centers to make the set manager spawn hidden bugs, scanning for them")
    ap.add_argument("--linger", action="store_true", help="when hidden bugs spawn, stand next to them and scan their hints for 8 s (once)")
    a = ap.parse_args()
    if a.seed_dir:
        gc_ap_e2e.E2E = a.seed_dir
    if a.gsettings:
        from worlds.animal_crossing import gc_client
        gc_client.gsettings_path = lambda: a.gsettings
    install_gci(a.gci)
    shutil.rmtree(USER + "/Dump/Frames", ignore_errors=True)
    pad_setup()
    logger_setup()
    os.makedirs(gc_ap_e2e.E2E, exist_ok=True)
    server = gc_ap_e2e.start_server()
    seed = os.path.basename(sorted(glob.glob(gc_ap_e2e.E2E + "/seed/AP_*.zip"))[-1])[3:-4]
    gc_ap_e2e.write_ap_gci(seed, 0, 1)
    keeper = FrameKeeper() if a.shots else None
    if keeper:
        keeper.start()
    mon = None
    try:
        extra = ("-v", "Vulkan", "-C", "Dolphin.Movie.DumpFrames=True",
                     "-C", "Dolphin.Movie.DumpFramesAsImages=True") if a.shots else ()
        if a.rtc:
            extra += ("-C", "Dolphin.Core.EnableCustomRTC=True", "-C", "Dolphin.Core.CustomRTCValue=%d" % a.rtc)
        with dolphin(CONF["build"][0], timeout=60, extra=extra) as d:
            p = Pad()
            time.sleep(16)
            ap_client_thread()
            w = Watcher(d, "build")
            w.start()
            if not load_town(p, w):
                print("FAIL: town not loaded", flush=True)
                return 2
            mon = Mon(w)
            mon.start()
            p0, acre0 = pos_acre(w)
            print("start acre %s pos %s" % (acre0, p0), flush=True)
            print_weather(w)
            if a.weather:
                typ, inten = (int(x) for x in a.weather.split(":"))
                # Save weather byte: intensity | type << 4 (mEnv_DecideWeather_NormalGameStart)
                w.d.write_bytes(module_sections(w.d)[6] + w.common_off + SAVE_WEATHER, bytes([inten | typ << 4]))
                fc0 = mem(w)[0]
                run_steps(p, w, "Z+START,w:1,D_DOWN*4,A,w:8,exec")
                time.sleep(10)
                print("after the weather Save/reload (fc %d -> %d; a reload restarts the play frames):"
                      % (fc0, mem(w)[0]), flush=True)
                print_weather(w)
            g = game(w)
            print("GAME %08x words 0x64..0xA4: %s" % (g, " ".join("%08x" % u32(w.d, g + o) for o in range(0x64, 0xA8, 4))), flush=True)
            chosen = back = None
            if a.bughunt:
                print("bug hunt start, pos %s" % (p0,), flush=True)
                bug_hunt(p, w)
                # back to the fixture spot if we have one
                if a.fixture:
                    w.d.write_bytes(player_actor(w) + 0x28, struct.pack(">3f", 1200.0, 160.0, 2182.0))
                    time.sleep(1.2)
            if a.fixture:
                y = p0[1] if p0 else 160.0
                w.d.write_bytes(player_actor(w) + 0x28, struct.pack(">3f", 1200.0, y, 2182.0))
                time.sleep(1.5)
                print("fixture spot pos %s acre %s" % pos_acre(w), flush=True)
                n, kinds = plant_fixture(w)
                fd = set_fg_dirty(w)
                print("planted %d fg items %s; g_fdinfo %08x update_fg set" % (n, kinds, fd), flush=True)
                time.sleep(1.5)
                kira, dig, shake = scan(w, 3.0)
                print("after plant: KIRA sparkles %d  DIG_MUD clods %d  SHAKE_SMALL %d" % (kira, dig, shake), flush=True)
                if a.hold:
                    time.sleep(a.hold)
                chosen, back = "r", "l"
                print("using %s out / %s back (fixture border)" % (chosen, back), flush=True)
            elif a.probe:
                centers = [(1600, 1600), (1600, 2200), (2200, 1600), (2200, 2200), (2800, 1600),
                           (1200, 2200), (1600, 900), (900, 900), (2600, 2600), (2600, 1200)]
                found = None
                for (cx, cz) in centers:
                    w.d.write_bytes(player_actor(w) + 0x28, struct.pack(">3f", cx, 160.0, cz))
                    time.sleep(1.2)
                    pos, acre = pos_acre(w)
                    print("center %d,%d -> pos %s acre %s" % (cx, cz, pos, acre), flush=True)
                    if not pos or abs(pos[0] - cx) > 200 or abs(pos[2] - cz) > 200:
                        continue
                    for dname in ("r", "l", "u", "d", "ur", "dr", "ul", "dl"):
                        pa, aa = pos_acre(w)
                        walk(p, dname, 1.2)
                        pb, ab = pos_acre(w)
                        moved = ((pb[0] - pa[0]) ** 2 + (pb[2] - pa[2]) ** 2) ** 0.5 if pb else 0
                        print("  %s moved %.0f -> acre %s" % (dname, moved, ab), flush=True)
                        if ab != aa:
                            found = (dname, {"r": "l", "l": "r", "u": "d", "d": "u",
                                             "ur": "dl", "dl": "ur", "dr": "ul", "ul": "dr"}[dname])
                            print("  CROSSED with %s at %s" % (dname, aa), flush=True)
                            break
                    if found:
                        break
                if not found:
                    print("FAIL: no probing route crossed", flush=True)
                    return 4
                chosen, back = found
                print("using %s out / %s back" % (chosen, back), flush=True)
                for i in range(a.trips):  # on the far side now: cross back first
                    crossed, secs, acre = cross(p, w, back)
                    print("  trip %d back %s %.1fs acre %s zelda %d" % (i, crossed, secs, acre, mem(w)[4]), flush=True)
                    if mon.hung:
                        break
                    crossed, secs, acre = cross(p, w, chosen)
                    print("  trip %d out %s %.1fs acre %s zelda %d" % (i, crossed, secs, acre, mem(w)[4]), flush=True)
                    if mon.hung:
                        break
            elif a.teleport:
                print("teleport mode, %d units" % a.teleport, flush=True)
                for i in range(a.trips):
                    pos = w.pos()
                    if pos is None:
                        print("FAIL: no position", flush=True)
                        break
                    x, yy, z = pos
                    w.d.write_bytes(player_actor(w) + 0x28, struct.pack(">3f", x + a.teleport, yy, z))
                    time.sleep(1.5)
                    pos2, acre2 = pos_acre(w)
                    print("  hop %d out pos %s acre %s zelda %d" % (i, pos2, acre2, mem(w)[4]), flush=True)
                    if mon.hung:
                        break
                    w.d.write_bytes(player_actor(w) + 0x28, struct.pack(">3f", x, yy, z))
                    time.sleep(1.5)
                    pos3, acre3 = pos_acre(w)
                    print("  hop %d back pos %s acre %s zelda %d" % (i, pos3, acre3, mem(w)[4]), flush=True)
                    if mon.hung:
                        break
            else:
                pair = pick_pair(p, w)
                if pair is None:
                    print("FAIL: no crossing direction", flush=True)
                    return 3
                chosen, back = pair
                print("using %s out / %s back" % (chosen, back), flush=True)
            lingered = set()
            if chosen and not a.probe:
                for i in range(a.trips):
                    crossed, secs, acre = cross(p, w, chosen)
                    kira, dig, shake = scan(w, 0.8)
                    print("  trip %d out %s %.1fs acre %s zelda %d kira %d dig %d shake %d bugs %s pool %s"
                          % (i, crossed, secs, acre, mem(w)[4], kira, dig, shake, insect_counts(w),
                             [(e, t) for e, t in insect_pool(w)[1] if e]), flush=True)
                    if not crossed:
                        print("FAIL: no acre change going %s" % chosen, flush=True)
                        break
                    if mon.hung:
                        break
                    if a.linger:
                        types = set(insect_counts(w))
                        if types - lingered:
                            linger_on_bugs(w)
                            lingered |= types
                    crossed, secs, acre = cross(p, w, back)
                    kira, dig, shake = scan(w, 0.8)
                    print("  trip %d back %s %.1fs acre %s zelda %d kira %d dig %d shake %d bugs %s pool %s"
                          % (i, crossed, secs, acre, mem(w)[4], kira, dig, shake, insect_counts(w),
                             [(e, t) for e, t in insect_pool(w)[1] if e]), flush=True)
                    if mon.hung:
                        break
            mon.done.set()
            mon.join(3)
            print("crossings done, hung=%s" % mon.hung, flush=True)
            print_weather(w)
            before = mem(w)
            print("before Save: tha %d/%d zelda %d malloc %d fc %d" % (before[2], before[3], before[4], before[9], before[0]), flush=True)
            if not mon.hung and not a.no_save:
                run_steps(p, w, "Z+START,w:1,D_DOWN*4,A,w:8,exec")
                time.sleep(8)
                after = mem(w)
                print("after Save/reload: tha %d -> %d  zelda %d -> %d  malloc %d -> %d  fc %d -> %d"
                      % (before[2], after[2], before[4], after[4], before[9], after[9], before[0], after[0]), flush=True)
            w.no_resetti = False
            w.stop()
    finally:
        if keeper:
            keeper.stop()
        server.stdin.close()
        server.terminate()
        server.wait(10)
    if a.shots:
        files = sorted(glob.glob(USER + "/Dump/Frames/*"))
        print("kept frames: %d, last: %s" % (len(files), files[-1] if files else None), flush=True)
    return 2 if mon and mon.hung else 0


if __name__ == "__main__":
    sys.exit(main())
