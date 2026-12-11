# GC end-to-end: DeathLink (mailbox v7 + gc_client.py) with a real server and Dolphin.
# Same server / Dolphin / fixture setup as gc_ap_e2e_beach.py. A listener client on the slot (tag DeathLink) logs
# every DeathLink bounce. Checks:
#  - a death from "Alice": the client writes it into the mailbox ring (death_head), the game takes it (death_tail),
#    its Bee Trap bee stings (diagnostics log: player action 96 = mPlayer_INDEX_STUNG_BEE) and nothing goes out
#    (death_req stays, the listener sees no game death)
#  - a Bee Trap item (server console /send): its sting goes out (death_req +1, the listener sees
#    "<name> was stung by a bee" from the slot)
# Setup: as gc_ap_e2e_beach.py; seed generated once:
#   cd ignore/Archipelago && ../out/claude_venv/sandbox/bin/python Generate.py \
#     --player_files_path ../../tests/gc/players_deathlink --outputpath ../out/gc/e2e_deathlink/seed
# Run: xvfb-run -a ignore/out/gc_venv2/bin/python scripts/gc/gc_ap_e2e_deathlink.py
# Logs: ignore/out/gc/e2e_deathlink/server.log; the client's diagnostics log in ignore/Archipelago/logs/
import asyncio
import glob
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
E2E = OUT + "/e2e_deathlink"
PORT = 38286  # the user's is 38281, Claude's 38282, the PC hint rig 38283-38284, beach e2e 38285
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


async def listener(log):
    # Same slot, tag DeathLink, no items: every DeathLink bounce into log (source, cause, time); sends what's in send
    import json
    import uuid
    import websockets
    send = []
    async with websockets.connect("ws://localhost:%d" % PORT, max_size=None) as ws:
        await ws.recv()
        await ws.send(json.dumps([{"cmd": "Connect", "password": "", "game": "Animal Crossing", "name": "GcSlot",
                                   "uuid": str(uuid.uuid4()), "items_handling": 0, "tags": ["DeathLink"],
                                   "version": {"major": 0, "minor": 6, "build": 0, "class": "Version"}}]))
        log["send"] = send
        while True:
            try:
                for pkt in json.loads(await asyncio.wait_for(ws.recv(), 0.2)):
                    if pkt["cmd"] == "Bounced" and "DeathLink" in pkt.get("tags", []):
                        log["got"].append(pkt["data"])
                        print("  listener: bounce %s" % pkt["data"], flush=True)
            except asyncio.TimeoutError:
                pass
            while send:
                data = send.pop(0)
                await ws.send(json.dumps([{"cmd": "Bounce", "tags": ["DeathLink"], "data": data}]))


def stings():
    # player action 96 (mPlayer_INDEX_STUNG_BEE) lines in the newest client diagnostics log
    logs = sorted(glob.glob(AP + "/logs/AnimalCrossingGCDiag_*.txt"), key=os.path.getmtime)
    if not logs:
        return 0
    return sum(1 for line in open(logs[-1], errors="replace") if "player action 96" in line)


async def run(d, p, server):
    from CommonClient import server_loop
    from worlds.animal_crossing.gc_client import ACGCContext, H_DEATH_HEAD, H_DEATH_REQ, H_DEATH_TAIL, \
        dolphin_sync_task
    g = Game(d)
    ctx = ACGCContext("localhost:%d" % PORT, None)
    ctx.auth = "GcSlot"
    ctx.server_task = asyncio.create_task(server_loop(ctx))
    sync = asyncio.create_task(dolphin_sync_task(ctx))
    ok = await wait_for("mailbox found", lambda: ctx.mbox is not None, 40)
    ok = ok and await wait_for("slot connected", lambda: ctx.slot is not None, 30)
    ok = ok and await wait_for("DeathLink tag on", lambda: "DeathLink" in ctx.tags, 10)
    mbox = ctx.mbox
    await asyncio.get_running_loop().run_in_executor(None, load_town, p)
    ok = ok and await wait_for("player in town (scene FG, outdoors)",
                               lambda: g.pos() is not None and g.scene() == FG_SCENE and g.field_type() == 0, 120)
    log = {"got": []}
    lis = asyncio.create_task(listener(log))
    ok = ok and await wait_for("listener connected", lambda: "send" in log, 15)

    # 1. A death from Alice: into the ring, taken by the game, its bee stings, nothing goes out
    head0, req0, sting0 = mbox.get(H_DEATH_HEAD), mbox.get(H_DEATH_REQ), stings()
    log["send"].append({"time": time.time(), "source": "Alice", "cause": "Alice fell off a cliff"})
    ok = await wait_for("client wrote the death into the ring (death_head +1)",
                        lambda: mbox.get(H_DEATH_HEAD) == head0 + 1, 15) and ok
    ok = await wait_for("game took it (death_tail == death_head)",
                        lambda: mbox.get(H_DEATH_TAIL) == mbox.get(H_DEATH_HEAD), 15) and ok
    for _ in range(8):  # the sting's talk closes with A; the bee needs a few seconds to arrive
        await asyncio.sleep(3)
        p.tap("A", after=0.3)
    ok = check(stings() > sting0, "the death's bee stung (diag player action 96)", "%d -> %d" % (sting0, stings())) and ok
    ok = check(mbox.get(H_DEATH_REQ) == req0, "no death requested for that sting", "death_req %d" % mbox.get(H_DEATH_REQ)) and ok
    game_deaths = [x for x in log["got"] if x.get("source") != "Alice"]
    ok = check(not game_deaths, "listener saw no death from the game", str(game_deaths)) and ok

    # 2. A Bee Trap item: its sting goes out
    sting1 = stings()
    server.stdin.write(b"/send GcSlot Bee Trap\n")
    server.stdin.flush()
    ok = await wait_for("game requested a death (death_req +1)", lambda: mbox.get(H_DEATH_REQ) == req0 + 1, 60) and ok
    ok = await wait_for("listener got the game's death",
                        lambda: any("stung by a bee" in x.get("cause", "") for x in log["got"]), 15) and ok
    print("  deaths seen: %s" % log["got"], flush=True)
    check(stings() > sting1, "the item bee stung (diag player action 96)")
    for _ in range(4):
        p.tap("A", after=0.5)
    lis.cancel()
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
            ok = asyncio.run(run(d, p, server))
    finally:
        server.stdin.close()
        server.terminate()
        server.wait(10)
    if shots:
        sheet("e2e_deathlink", int(os.environ.get("SHOT_EVERY", "300")))
    print("RESULT:", "PASS" if ok else "FAIL")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
