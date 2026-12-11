# GC end-to-end: beach hints (mailbox v5 + gc_client.py) with a real server and Dolphin.
# Copy of scripts/gc/gc_ap_e2e.py (same server/Dolphin/fixture setup) with the beach hint checks:
#  - the client writes hint_eligible (its own missing, unhinted locations) into the mailbox
#  - an AP Hint (PC_AP_HINT_ITEM 0x2545) written into the town FG next to the player and picked up by pad
#  - the client scouts it (LocationScouts create_as_hint=2): the server log gets a [Hint] line, the mailbox gets the
#    hint's names + hint_req_done, and a letter with the body is in Now_Private->mail[]
# Setup: dolphin_setup.sh, the GC build (gc_build.sh) + its disc (gc_disc_build.sh), the fixture save (gc_save_boot)
# and a seed, generated once:
#   cd ignore/Archipelago && ../out/claude_venv/sandbox/bin/python Generate.py \
#     --player_files_path ../../tests/gc/players_beach --outputpath ../out/gc/e2e_beach/seed
# (tests/gc/players_beach/GcSlotBeach.yaml: Beach Hint Percentage 100, letters on). Rebuild the disc after any C change.
# Run: ignore/out/gc_venv/bin/python scripts/gc/gc_ap_e2e_beach.py [--shots]
# Logs: ignore/out/gc/e2e_beach/{server.log,run.log}; frames with --shots -> ignore/out/gc/shots/e2e_beach_sheet.png
import asyncio
import glob
import math
import os
import shutil
import struct
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPTS = HERE
sys.path.insert(0, SCRIPTS)
from dolphin_run import OUT, dolphin  # noqa: E402
from gc_boot_check import GC_TREE, REPO, find, load_syms, module_sections, u32  # noqa: E402
from gc_pad import Pad, pad_setup  # noqa: E402
from gc_save_boot import DISC, FIXTURE, USER, install_gci, sheet  # noqa: E402
from gc_offsets import gc_values  # noqa: E402

AP = REPO + "/ignore/Archipelago"
E2E = OUT + "/e2e_beach"
PORT = 38285  # the user's is 38281, Claude's 38282, the PC hint rig 38283-38284
HINT_ITEM = 0x2542  # PC_AP_HINT_ITEM: PC_AP_TREE_ITEM_END = ITM_ETC_START + 0x32 + 12 + 5 (pc_ap_hint.h)
EMPTY = 0  # EMPTY_NO

sys.path.insert(0, AP)
os.environ["SKIP_REQUIREMENTS_UPDATE"] = "1"

fails = 0
FG_SCENE = None  # set in main(): the town's scene number (m_scene_table.h)


def check(ok, what, extra=""):
    global fails
    print(("ok:   " if ok else "FAIL: ") + what + ((" " + extra) if extra else ""), flush=True)
    if not ok:
        fails += 1
    return ok


def start_server():
    seed = sorted(glob.glob(E2E + "/seed/AP_*.zip"))[-1]
    log = open(E2E + "/server.log", "w")
    env = dict(os.environ, PYTHONWARNINGS="ignore")
    env.pop("LD_PRELOAD", None)
    return subprocess.Popen([os.path.join(AP, "../out/claude_venv/sandbox/bin/python"), "MultiServer.py",
                             "--port", str(PORT), "--disable_save", seed], cwd=AP, stdin=subprocess.PIPE,
                            stdout=log, stderr=subprocess.STDOUT, env=env)


def write_ap_gci(seed, team, slot):
    # An AP file as gc_ap_state_card.c writes it, empty ini texts (an AP town saved before any AP state)
    head = bytearray(open(FIXTURE, "rb").read(64))
    head[8:40] = b"DobutsunomoriP_AP".ljust(32, b"\0")
    head[0x2C:0x34] = b"\xff\xff\xff\xff\0\0\0\0"  # no icon
    head[0x38:0x3A] = struct.pack(">H", 1)  # blocks
    head[0x3C:0x40] = struct.pack(">I", 0)  # comment at the start
    data = (b"Animal Crossing AP".ljust(32, b"\0") + b"Archipelago state".ljust(32, b"\0") +
            struct.pack(">4I", 0x41434150, 1, 0, 0) + seed.encode().ljust(64, b"\0") + struct.pack(">2i", team, slot))
    data = data.ljust(0x2000, b"\0")
    open(USER + "/GC/USA/Card A/01-GAFE-DobutsunomoriP_AP.gci", "wb").write(bytes(head) + data)


class Game:
    # The few game addresses the hint needs (gc_offsets.py: the build's own layout)
    def __init__(self, d):
        self.d = d
        syms = load_syms(GC_TREE + "/build/GAFE01_00/foresta/foresta.plf")
        self.sects = module_sections(d)
        self.common = find(syms, 6, "common_data")
        self.gcp = find(syms, 6, "game_class_p")
        (self.now_private_off, self.fg_off, self.mail_off, self.mail_size, self.mail_count,
         self.pos_off, self.rot_off, self.field_type_off) = gc_values(
            ["offsetof(common_data_t, now_private)", "offsetof(common_data_t, save.save.fg)",
             "offsetof(Private_c, mail)", "sizeof(Mail_c)", "mPr_INVENTORY_MAIL_COUNT",
             "offsetof(ACTOR, world.position)", "offsetof(ACTOR, shape_info.rotation.y)",
             "offsetof(common_data_t, field_type)"],
            ["m_common_data.h", "m_private.h", "m_mail.h", "m_actor.h"])

    def common_addr(self):
        return self.sects[6] + self.common

    def now_private(self):
        return u32(self.d, self.common_addr() + self.now_private_off)

    def field_type(self):
        return u32(self.d, self.common_addr() + self.field_type_off) & 0xFF

    def scene(self):
        # Save scene_no (common_data + 0x14, as gc_heap_watch.py); the town's is FG
        return u32(self.d, self.common_addr() + 0x14)

    def player(self):
        # The player ACTOR (GAME_PLAY actor_info player list head 0x1DC8) or 0
        play = u32(self.d, self.sects[6] + self.gcp)
        actor = u32(self.d, play + 0x1DC8) if play else 0
        return actor if 0x80000000 <= actor < 0x81800000 else 0

    def pos(self):
        actor = self.player()
        if not actor:
            return None
        return struct.unpack(">3f", self.d.read_bytes(actor + self.pos_off, 12))

    def rot(self):
        actor = self.player()
        if not actor:
            return None
        return struct.unpack(">h", self.d.read_bytes(actor + self.rot_off, 2))[0]

    def fg_addr(self, bx, bz, ut_x, ut_z):
        # save.save.fg[bz][bx].items[ut_z][ut_x], 5 x 6 acres of 16 x 16 u16
        return self.common_addr() + self.fg_off + ((bz * 5 + bx) * 256 + (ut_z * 16 + ut_x)) * 2

    def fg_get(self, bx, bz, ut_x, ut_z):
        return int.from_bytes(self.d.read_bytes(self.fg_addr(bx, bz, ut_x, ut_z), 2), "big")

    def fg_put(self, bx, bz, ut_x, ut_z, item):
        self.d.write_bytes(self.fg_addr(bx, bz, ut_x, ut_z), item.to_bytes(2, "big"))

    def letters(self):
        # All pocket letters' bodies as bytes
        priv = u32(self.d, self.common_addr() + self.now_private_off)
        if not 0x80000000 <= priv < 0x81800000:
            return []
        data = self.d.read_bytes(priv + self.mail_off, self.mail_size * self.mail_count)
        return [data[i * self.mail_size:(i + 1) * self.mail_size] for i in range(self.mail_count)]


async def wait_for(what, cond, secs):
    end = time.time() + secs
    while time.time() < end:
        try:
            if cond():
                print("ok:", what, flush=True)
                return True
        except Exception as e:
            print("  (waiting:", what, e, ")", flush=True)
        await asyncio.sleep(0.25)
    print("FAIL:", what, flush=True)
    return False


def load_town(p):
    # title -> "who are you" -> town (as gc_ap_e2e.py); Start only works once slot_data is in
    for _ in range(10):
        p.tap("START", after=1.0)
        for _ in range(3):
            p.tap("A", after=1.0)
    for _ in range(6):  # close the inventory / any talk
        p.tap("B", after=0.7)


def place_scroll_next_to_player(g):
    # The pickup checks the tile under the hand position (20 units ahead of the player, shape_info rotation), 15
    # units from that tile's centre: write the scroll there (or on a free neighbour) each attempt
    pos, rot = g.pos(), g.rot()
    if pos is None or rot is None:
        return None
    angle = rot * 6.283185307179586 / 65536.0
    hand_x = pos[0] + 20.0 * math.sin(angle)
    hand_z = pos[2] + 20.0 * math.cos(angle)
    bx, bz = int(hand_x / 640.0) - 1, int(hand_z / 640.0) - 1
    ut_x, ut_z = int(hand_x / 40.0) & 0xF, int(hand_z / 40.0) & 0xF
    if not (0 <= bx < 5 and 0 <= bz < 6):
        return ("outside the town acres", bx, bz)
    seen = []
    for dz in (0, -1, 1, -2, 2):
        for dx in (0, -1, 1):
            x = min(max(ut_x + dx, 0), 15)
            z = min(max(ut_z + dz, 0), 15)
            old = g.fg_get(bx, bz, x, z)
            if old == EMPTY:
                g.fg_put(bx, bz, x, z, HINT_ITEM)
                return ("placed", bx, bz, x, z, "pos %s" % (pos,))
            seen.append("%d,%d=%04X" % (x, z, old))
    return ("no free square", bx, bz, ut_x, ut_z, " ".join(seen))


async def run(d, p):
    from CommonClient import server_loop
    from worlds.animal_crossing.gc_client import (ACGCContext, H_HINT_ELIGIBLE, H_HINT_NAME_LEN, H_HINT_OFF,
                                                  H_HINT_REQ, H_HINT_REQ_DONE, dolphin_sync_task)
    g = Game(d)
    ctx = ACGCContext("localhost:%d" % PORT, None)
    ctx.auth = "GcSlot"
    ctx.server_task = asyncio.create_task(server_loop(ctx))
    sync = asyncio.create_task(dolphin_sync_task(ctx))
    ok = await wait_for("mailbox found", lambda: ctx.mbox is not None, 40)
    ok = ok and await wait_for("slot connected", lambda: ctx.slot is not None, 30)
    mbox = ctx.mbox
    ok = ok and await wait_for("hint_eligible in the mailbox > 0",
                               lambda: mbox.get(H_HINT_ELIGIBLE) > 0, 20)
    count = (ctx.slot_data or {}).get("beach_hint_count", 0)
    check(count > 0, "slot_data beach_hint_count > 0", "%s (letter %s)" %
          (count, (ctx.slot_data or {}).get("beach_hint_letter")))
    await asyncio.get_running_loop().run_in_executor(None, load_town, p)
    ok = ok and await wait_for("player in town (scene FG, outdoors)",
                               lambda: g.pos() is not None and g.scene() == FG_SCENE and g.field_type() == 0, 120)
    if os.environ.get("DEBUG_STATE"):
        print("  state: pos %s scene %s now_private %s" %
              (g.pos(), g.scene(), g.now_private()), flush=True)

    # Pick the scroll up by pad. The scene may need a moment to run its first frames after the town loads.
    picked = False
    hints_before = mbox.get(H_HINT_REQ)
    for attempt in range(24):
        what = await asyncio.get_running_loop().run_in_executor(None, place_scroll_next_to_player, g)
        print("  attempt %d: scroll %s pos %s scene %s" % (attempt, what, g.pos(), g.scene()), flush=True)
        p.tap("B", after=0.4)  # AC picks items up with B (Player_actor_CheckController_forPickup)
        if mbox.get(H_HINT_REQ) != hints_before:
            picked = True
            print("ok:   scroll picked up (hint_req %d -> %d) after %d B presses" %
                  (hints_before, mbox.get(H_HINT_REQ), attempt + 1), flush=True)
            break
        # a small step so the hand lands elsewhere next time (the pickup needs it within 15 units of a centre)
        p.stick(0.5, 0.5 + (0.25 if attempt % 2 else -0.25), 0.15)
        await asyncio.sleep(0.2)
    ok = check(picked, "AP Hint picked up by pad (B)") and ok
    ok = ok and await wait_for("client answered: hint_req_done == hint_req",
                               lambda: mbox.get(H_HINT_REQ_DONE) == mbox.get(H_HINT_REQ)
                               and mbox.get(H_HINT_REQ) != hints_before, 30)
    names = None
    if mbox.get(H_HINT_REQ_DONE) == mbox.get(H_HINT_REQ):
        off, size = mbox.h[H_HINT_OFF], mbox.h[H_HINT_NAME_LEN]
        raw = mbox.ram.read(mbox.addr + off, 3 * size)
        names = [raw[i * size:(i + 1) * size].split(b"\0")[0].decode("ascii", "replace") for i in range(3)]
        print("  mailbox hint:", names, flush=True)
        ok = check(all(names), "mailbox has the hint's player / item / location") and ok
    # the letter: the same body the PC build makes ("<player>'s\\n<item>\\ncan be found at:\\n<location>")
    def letter_bodies():
        return [m for m in g.letters() if b"can be found at:" in m]
    ok = await wait_for("letter in Now_Private->mail[]", letter_bodies, 20) and ok
    bodies = letter_bodies()
    if bodies:
        body = bodies[0]
        at = body.find(b"can be found at:")
        text = body[max(0, at - 96):at + 80]
        print("  letter body:", text.replace(b"\0", b" ").decode("ascii", "replace").strip("/ "), flush=True)
        ok = check(b"can be found at:" in body, "letter body has 'can be found at:'") and ok
        if names:
            ok = check(names[0].encode() in body or names[1].encode() in body,
                       "letter body names the hinted item / player") and ok
    # the server's hint list: the log line (the server prints every new hint)
    with open(E2E + "/server.log", "r", errors="replace") as f:
        log = f.read()
    hint_lines = [line for line in log.splitlines() if line.startswith("[Hint]") or "[Hint]" in line]
    ok = check(hint_lines, "server log has the [Hint] line", hint_lines[0] if hint_lines else "")
    ctx.exit_event.set()
    ctx.watcher_event.set()
    await ctx.shutdown()
    await sync
    return ok


def scene_number(name):
    # index of SCENE_<name> in m_scene_table.h's enum (as gc_heap_watch.py's scene_names)
    import re
    n = 0
    for line in open(REPO + "/include/m_scene_table.h"):
        m = re.match(r"\s*(SCENE_\w+)\s*,", line)
        if m:
            if m.group(1) == "SCENE_" + name:
                return n
            n += 1
    return -1


def main():
    global FG_SCENE
    FG_SCENE = scene_number("FG")
    print("  town scene number:", FG_SCENE, flush=True)
    os.makedirs(E2E, exist_ok=True)
    server = start_server()
    seed = os.path.basename(sorted(glob.glob(E2E + "/seed/AP_*.zip"))[-1])[3:-4]
    install_gci(FIXTURE)
    write_ap_gci(seed, 0, 1)
    pad_setup()
    ok = False
    shots = "--shots" in sys.argv
    extra = ("-v", "Vulkan", "-C", "Dolphin.Movie.DumpFrames=True") if shots else ()
    if shots:
        shutil.rmtree(USER + "/Dump/Frames", ignore_errors=True)
    try:
        with dolphin(DISC, extra=extra) as d:
            p = Pad()
            time.sleep(16)  # boot to the title
            ok = asyncio.run(run(d, p))
    finally:
        server.stdin.close()
        server.terminate()
        server.wait(10)
    if shots:
        sheet("e2e_beach", int(os.environ.get("SHOT_EVERY", "300")))
    print("RESULT:", "PASS" if ok else "FAIL")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
