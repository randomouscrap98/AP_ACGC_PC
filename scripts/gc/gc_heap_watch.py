# Lowest free memory per scene while a GC run plays (research/gamecube_heap_peaks.md). A thread polls zelda_arena
# (the play scene arena, rebuilt per scene) and malloc_arena through DME every ~0.1 s, with Save scene_no
# (common_data + 0x14, the same in vanilla: the save layout must match), and keeps the minimum free per scene.
# Allocations that live shorter than a poll are missed.
#   from gc_heap_watch import Watcher, CONF
#   w = Watcher(d, "build"); w.start(); ...; w.stop(); w.table()
# CLI: gc_heap_watch.py build|vanilla [--gci FILE] [--seconds N] [--shots]: loads the save's town (Start/A), then
# watches for N seconds (frame dump + contact sheet with --shots).
import argparse
import os
import re
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from gc_boot_check import GC_TREE, REPO, find, load_syms, module_sections, nearest, static_sym, u32  # noqa: E402

CONF = {  # disc, symbols, malloc_arena (static.dol bss)
    "build": (REPO + "/ignore/out/gc/disc_build/sys/main.dol", GC_TREE + "/build/GAFE01_00/foresta/foresta.plf",
              None),  # malloc_arena: looked up in static.elf (moves with DOL changes)
    "vanilla": (REPO + "/ignore/out/gc/disc_vanilla/sys/main.dol",
                REPO + "/config/GAFE01_00/foresta/symbols.txt", 0x80206F30),
}
USER_SAVE = REPO + "/ignore/out/gc/user_save/ap_89020311689418938172_0_2_next/card_a/DobutsunomoriP_MURA.gci"


def scene_names():
    names, n = {}, 0
    for line in open(REPO + "/include/m_scene_table.h"):
        m = re.match(r"\s*(SCENE_\w+)\s*,", line)
        if m:
            names[n] = m.group(1)[6:]
            n += 1
    return names


def arena_free(d, arena):
    # (free bytes, largest free block); block list as in gc_heap_check.py (libc64/__osMalloc.h)
    blk = u32(d, arena)
    free = big = n = 0
    while blk and n < 100000:
        hdr = d.read_bytes(blk, 0x10)
        size = int.from_bytes(hdr[4:8], "big")
        if int.from_bytes(hdr[2:4], "big"):
            free += size
            big = max(big, size)
        blk = int.from_bytes(hdr[8:12], "big")
        n += 1
    return free, big


class Watcher(threading.Thread):
    def __init__(self, d, which, period=0.1):
        super().__init__(daemon=True)
        _, symf, self.malloc = CONF[which]
        if self.malloc is None:
            self.malloc = static_sym("malloc_arena")
        syms = load_syms(symf)
        self.d, self.period = d, period
        self.zelda_off = find(syms, 6, "zelda_arena")
        self.common_off = find(syms, 6, "common_data")
        self.names = scene_names()
        self.lows = {}  # scene -> [min free, largest block then, malloc min, polls, time of min]
        self.scene = None
        self.scene_t = 0.0
        self.no_resetti = True  # clears common_data.reset_flag (0x28868, vanilla too) during the continue talk
        self.psel = list(self.names.values()).index("PLAYERSELECT_2")
        self.gcp_off = find(syms, 6, "game_class_p")
        self.syms = syms
        # ac_my_house door tables (function statics, "$n" suffix differs per build): next_scene_no int[4],
        # startX / startZ s16[4], indexed by house size
        self.door_offs = [next(o for o, n in syms[5] if n.startswith(pre + "$"))
                          for pre in ("next_scene_no", "startX", "startZ")]
        self.done = threading.Event()
        self.t0 = time.time()

    def poll(self):
        bss = module_sections(self.d)[6]
        scene = u32(self.d, bss + self.common_off + 0x14)
        if self.no_resetti and scene == self.psel:
            # PC saves keep the flag (Resetti off on PC): skip his talk, it blocks the harness for minutes
            self.d.write_bytes(bss + self.common_off + 0x28868, b"\0")
        free, big = arena_free(self.d, bss + self.zelda_off)
        mfree, _ = arena_free(self.d, self.malloc)
        if free == 0:
            return  # arena not set up (scene switch)
        if scene != self.scene:
            # scene_no changes before the old scene's arena is torn down: skip the next second of polls
            self.scene, self.scene_t = scene, time.time()
        if time.time() - self.scene_t < 1.0:
            return
        # the NES (famicom_emu) is its own game state with the same scene_no: key it apart by game->exec
        sects = module_sections(self.d)
        game = u32(self.d, sects[6] + self.gcp_off)
        exe = u32(self.d, game + 4) if game else 0
        if exe and sects[1] <= exe < sects[1] + 0x400000 and "play" not in nearest(self.syms, 1, exe - sects[1]):
            scene = "%s/%s" % (self.names.get(scene, scene), nearest(self.syms, 1, exe - sects[1]).split("+")[0])
        low = self.lows.setdefault(scene, [free, big, mfree, 0, 0.0])
        if free < low[0]:
            low[0], low[1], low[4] = free, big, time.time() - self.t0
        low[2] = min(low[2], mfree)
        low[3] += 1

    def pos(self):
        # player world position (x, y, z) or None; GAME_PLAY actor_info player list head 0x1DC8, ACTOR world.position
        # 0x28 (gc_offsets.py: same in our build as in the header's vanilla comments)
        import struct
        play = u32(self.d, module_sections(self.d)[6] + self.gcp_off)
        actor = u32(self.d, play + 0x1DC8) if play else 0
        if not 0x80000000 <= actor < 0x81800000:
            return None
        return struct.unpack(">3f", self.d.read_bytes(actor + 0x28, 12))

    def run(self):
        while not self.done.is_set():
            try:
                self.poll()
            except Exception as e:  # a read mid-switch; keep going
                print("watch:", e, flush=True)
            time.sleep(self.period)

    def stop(self):
        self.done.set()
        self.join(5)

    def table(self):
        lines = ["%-26s %10s %10s %10s %6s %7s" % ("scene", "min free", "largest", "malloc", "polls", "at s")]
        for s, (free, big, mfree, n, at) in sorted(self.lows.items(), key=lambda kv: kv[1][0]):
            lines.append("%-26s %10d %10d %10d %6d %7.1f" % (self.names.get(s, s), free, big, mfree, n, at))
        return "\n".join(lines)


def load_town(p, w, secs=180):
    # title -> continue talk -> town: Start / A until the scene is FG, then B to close talk; True when in town
    fg = list(w.names.values()).index("FG")
    psel = list(w.names.values()).index("PLAYERSELECT_2")  # FG only counts after the continue talk
    end = time.time() + secs
    while time.time() < end and not (w.scene == fg and psel in w.lows):
        p.tap("START", after=1.0)
        for _ in range(3):
            if w.scene == fg:
                break
            p.tap("A", after=1.0)
    for _ in range(4):
        p.tap("B", after=0.7)
    print("town loaded" if w.scene == fg else "town NOT loaded", "after %.0f s" % (time.time() - w.t0), flush=True)
    return w.scene == fg


def _locked(lock, fn, args):
    with lock:
        return fn(*args)


def ap_client_thread():
    # Our build's title needs slot_data: gc_client.py against gc_ap_e2e.py's local seed/server (slot GcSlot), run
    # in its own event loop thread until the process ends. The card must have the AP file (write_ap_gci).
    import asyncio
    import dolphin_memory_engine as dme
    # DME isn't thread-safe and the watcher reads at the same time: one lock around every call
    lock = threading.Lock()
    for name in ("hook", "un_hook", "is_hooked", "read_bytes", "write_bytes", "read_word", "write_word"):
        if hasattr(dme, name):
            fn = getattr(dme, name)
            setattr(dme, name, lambda *args, _fn=fn: _locked(lock, _fn, args))

    async def client():
        from CommonClient import server_loop
        from worlds.animal_crossing.gc_client import ACGCContext, dolphin_sync_task
        import gc_ap_e2e
        ctx = ACGCContext("localhost:%d" % gc_ap_e2e.PORT, None)
        ctx.auth = "GcSlot"
        ctx.server_task = asyncio.create_task(server_loop(ctx))
        await dolphin_sync_task(ctx)

    t = threading.Thread(target=lambda: asyncio.run(client()), daemon=True)
    t.start()


STICK = {"u": (0.5, 1.0), "d": (0.5, 0.0), "l": (0.0, 0.5), "r": (1.0, 0.5),
         "ul": (0.0, 1.0), "ur": (1.0, 1.0), "dl": (0.0, 0.0), "dr": (1.0, 0.0)}


def town_map(w):
    # Building placeholders (DUMMY_* items 0xF000-0xF1FF, m_name_table.h) in Save fg (common_data + 0x137A8,
    # 6 x 5 acres of 16 x 16 u16): id -> world box (x0, z0, x1, z1); fg acre (x, z) is world acre (x + 1, z + 1),
    # 640 units per acre, 40 per square
    bss = module_sections(w.d)[6]
    raw = w.d.read_bytes(bss + w.common_off + 0x137A8, 6 * 5 * 0x200)
    boxes = {}
    for b in range(30):
        bx, bz = b % 5 + 1, b // 5 + 1
        for u in range(256):
            item = int.from_bytes(raw[b * 0x200 + u * 2:b * 0x200 + u * 2 + 2], "big")
            if 0xF000 <= item < 0xF200:
                x, z = bx * 640 + (u % 16) * 40, bz * 640 + (u // 16) * 40
                key = (item, bx, bz)
                x0, z0, x1, z1 = boxes.get(key, (x, z, x, z))
                boxes[key] = (min(x0, x), min(z0, z), max(x1, x + 40), max(z1, z + 40))
    for (item, bx, bz), box in sorted(boxes.items()):
        print("  %04X acre %d,%d  x %d..%d  z %d..%d" % (item, bx, bz, box[0], box[2], box[1], box[3]))


# Spawn point per scene (src/data/scene/*.c player data)
SCENE_START = {
    "MY_ROOM_LL1": (200, 350), "MY_ROOM_LL2": (160, 200), "MY_ROOM_BASEMENT_LL1": (160, 200),
    "MUSEUM_ENTRANCE": (240, 200), "MUSEUM_ROOM_PAINTING": (120, 150), "MUSEUM_ROOM_FOSSIL": (120, 150),
    "MUSEUM_ROOM_INSECT": (120, 150), "MUSEUM_ROOM_FISH": (120, 150), "DEPART": (320, 540),
    "DEPART_2": (300, 65), "POST_OFFICE": (100, 200), "NEEDLEWORK": (180, 250), "POLICE_BOX": (200, 400),
    "BROKER_SHOP": (100, 200), "SHOP0": (160, 300), "CONVENI": (320, 300), "SUPER": (320, 460),
}


def door_to(w, name):
    # The player's house door leads to scene name from now on (all four house sizes)
    import struct
    scene = list(w.names.values()).index(name)
    x, z = SCENE_START[name]
    data = module_sections(w.d)[5]
    w.d.write_bytes(data + w.door_offs[0], struct.pack(">4i", *[scene] * 4))
    w.d.write_bytes(data + w.door_offs[1], struct.pack(">4h", *[x] * 4))
    w.d.write_bytes(data + w.door_offs[2], struct.pack(">4h", *[z] * 4))


def put_nes(w, ux, uz):
    # RAM only (never saved): Save homes[] at common_data + 0x9CE8, 0x26B0 each, floors[0] (main) layer_main items
    # at +0x38, 16 x 16 u16. Prints what was there; only writes over an empty square.
    bss = module_sections(w.d)[6]
    for h in range(4):
        addr = bss + w.common_off + 0x9CE8 + h * 0x26B0 + 0x38 + (uz * 16 + ux) * 2
        old = int.from_bytes(w.d.read_bytes(addr, 2), "big")
        print("  home %d square %d,%d had %04X" % (h, ux, uz, old), flush=True)
        if old == 0:
            w.d.write_bytes(addr, (0x1DA8).to_bytes(2, "big"))


def walk_to(p, w, x, z, secs=20):
    # closed loop on the player position: stick toward (x, z) (screen up = -z), walk speed in the last 40 units;
    # stops within 6 units, on a scene change or after secs
    import math
    scene, end = w.scene, time.time() + secs
    while time.time() < end and w.scene == scene:
        pos = w.pos()
        if pos is None:
            break
        dx, dz = x - pos[0], z - pos[2]
        dist = math.hypot(dx, dz)
        if dist < 6:
            break
        k = (0.5 if dist > 40 else 0.3) / dist
        p.send("SET MAIN %.2f %.2f" % (0.5 + dx * k, 0.5 - dz * k))
        time.sleep(0.05)
    p.send("SET MAIN 0.5 0.5")


def run_steps(p, w, steps):
    # Comma list: BUTTON or BUTTON*n (tap, 1 s apart), u/d/l/r/ul/ur/dl/dr:secs (stick full; half speed = walk
    # with a trailing "h": u:2h), w:secs (wait), g:x:z (walk_to), p (print position). Prints each step with its
    # time, scene and player position.
    for step in filter(None, (x.strip() for x in steps.split(","))):
        pos = w.pos()
        print("%6.1f s  %-12s scene %-14s pos %s" % (time.time() - w.t0, step, w.names.get(w.scene, w.scene),
              "(%.0f, %.0f, %.0f)" % pos if pos else None), flush=True)
        key, _, arg = step.partition(":")
        if key == "p":
            continue
        if key == "door":  # door:SCENE then walk in: the house front -> that scene
            door_to(w, arg)
            run_steps(p, w, "u:1,ul:0.3,A,w:6")
            continue
        if key == "nes":  # nes:ux:uz  NES (FTR_FAMICOM_COMMON00_SOUTH) on that main-floor square of every house
            put_nes(w, *map(int, arg.split(":")))
            continue
        if key == "sym":  # sym:NAME  print a u32 in foresta's bss
            print("  %s = %d" % (arg, u32(w.d, module_sections(w.d)[6] + find(w.syms, 6, arg))), flush=True)
            continue
        if key == "pads":  # padmgr_class pads[i].now (button, stick, errno) + num_controllers (gc_offsets values)
            bss = module_sections(w.d)[6]
            base = bss + find(w.syms, 6, "padmgr_class")
            raw = w.d.read_bytes(base + 0x3C8, 4 * 0x18)
            print("  num_controllers %d" % u32(w.d, base + 0x440), flush=True)
            for i in range(4):
                b = raw[i * 0x18:i * 0x18 + 6]
                print("  pad %d now button %04X stick %d,%d errno %d" % (
                    i, int.from_bytes(b[0:2], "big"), int.from_bytes(b[2:3], "big", signed=True),
                    int.from_bytes(b[3:4], "big", signed=True), b[4]), flush=True)
            continue
        if key == "rtc":  # Common time.rtc_time / rtc_crashed / rtc_enabled + Save time_delta (gc_offsets values)
            import struct
            base = module_sections(w.d)[6] + w.common_off
            t = w.d.read_bytes(base + 155936, 8)  # lbRTC_time_c: sec min hour day weekday month, u16 year
            print("  rtc_time %04d-%02d-%02d %02d:%02d:%02d wd %d  crashed %d enabled %d  time_delta %d" % (
                struct.unpack(">H", t[6:8])[0], t[5], t[3], t[2], t[1], t[0], t[4],
                w.d.read_bytes(base + 155951, 1)[0], u32(w.d, base + 155952),
                struct.unpack(">q", w.d.read_bytes(base + 140584, 8))[0]), flush=True)
            continue
        if key == "exec":  # the running game state's exec function
            sects = module_sections(w.d)
            game = u32(w.d, sects[6] + w.gcp_off)
            exe = u32(w.d, game + 4) if game else 0
            print("  exec %s" % (nearest(w.syms, 1, exe - sects[1]) if exe >= sects[1] else hex(exe)), flush=True)
            continue
        if key == "map":
            town_map(w)
            continue
        if key == "g":
            gx, gz = arg.split(":")
            walk_to(p, w, float(gx), float(gz))
        elif key == "w":
            time.sleep(float(arg))
        elif key in STICK:
            x, y = STICK[key]
            if arg.endswith("h"):
                x, y, arg = 0.5 + (x - 0.5) * 0.5, 0.5 + (y - 0.5) * 0.5, arg[:-1]
            p.stick(x, y, float(arg))
        elif "+" in step:  # B+Z: press in order (each held), release together
            for b in step.split("+"):
                p.send("PRESS " + b)
                time.sleep(0.15)
            time.sleep(0.15)
            for b in step.split("+"):
                p.send("RELEASE " + b)
            time.sleep(0.5)
        else:
            btn, _, n = step.partition("*")
            for _ in range(int(n or 1)):
                p.tap(btn, after=1.0)
    pos = w.pos()
    print("%6.1f s  steps done, scene %s pos %s" % (time.time() - w.t0, w.names.get(w.scene, w.scene),
          "(%.0f, %.0f, %.0f)" % pos if pos else None), flush=True)


def main():
    import glob
    import gc_ap_e2e
    from dolphin_run import dolphin
    from gc_pad import USER, Pad, pad_setup
    from gc_save_boot import install_gci, sheet
    import shutil
    ap = argparse.ArgumentParser()
    ap.add_argument("which", choices=CONF)
    ap.add_argument("--gci", default=USER_SAVE)
    ap.add_argument("--seconds", type=int, default=60)
    ap.add_argument("--shots", action="store_true")
    ap.add_argument("--tag", default="heap")
    ap.add_argument("--every", type=int, default=300, help="sheet: one picture per N dumped frames")
    ap.add_argument("--steps", default="", help="after the town loads, e.g. 'A*20,u:1.5,w:5' (run_steps)")
    a = ap.parse_args()
    install_gci(a.gci)
    pad_setup()
    shutil.rmtree(USER + "/Dump/Frames", ignore_errors=True)
    extra = ("-v", "Vulkan", "-C", "Dolphin.Movie.DumpFrames=True") if a.shots else ()
    server = None
    if a.which == "build":
        os.makedirs(gc_ap_e2e.E2E, exist_ok=True)
        server = gc_ap_e2e.start_server()
        seed = os.path.basename(sorted(glob.glob(gc_ap_e2e.E2E + "/seed/AP_*.zip"))[-1])[3:-4]
        gc_ap_e2e.write_ap_gci(seed, 0, 1)
    try:
        with dolphin(CONF[a.which][0], extra=extra) as d:
            p = Pad()
            time.sleep(16)
            if server:
                ap_client_thread()  # after the boot wait: the server is listening by then (no reconnect)
            w = Watcher(d, a.which)
            w.start()
            if load_town(p, w):
                run_steps(p, w, a.steps)
            time.sleep(a.seconds)
            w.stop()
            print(w.table())
    finally:
        if server:
            server.stdin.close()
            server.terminate()
            server.wait(10)
    if a.shots:
        sheet(a.tag, a.every)


if __name__ == "__main__":
    main()
