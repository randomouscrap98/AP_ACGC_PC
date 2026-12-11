# GC end-to-end: local AP server + Dolphin (GC build, PC fixture save) + gc_client.py in this process.
# Checks (phase 3): the client finds the mailbox and writes slot_data (layout check passes), the title's Start
# opens only once slot_data is in, the fixture town loads, and the start-inventory Small Bell Credit takes the
# slot_data credit amount off the fixture's loan (facade + credit module on GC). The card gets an AP file for the
# fixture town (this seed, no state yet), as the title's card check refuses a town without one.
# CARD=plain (no AP file) / other (another slot's) / empty (no town): the title check (stage 5) must refuse /
# refuse / allow Start. --save: save in town, the AP file is written, and a second boot reads it.
# Not covered: a real check sent from the game (needs gameplay).
# Setup: dolphin_setup.sh, AP core requirements in gc_venv, seed of tests/gc/players (see the probe log).
# Run: ignore/out/gc_venv/bin/python gc_ap_e2e.py   Logs: ignore/out/gc/e2e/
import asyncio
import glob
import os
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from dolphin_run import OUT, dolphin  # noqa: E402
from gc_boot_check import GC_TREE, REPO, find, load_syms, module_sections, u32  # noqa: E402
from gc_pad import Pad, pad_setup  # noqa: E402
from gc_save_boot import DISC, FIXTURE, USER, install_gci, sheet  # noqa: E402
import shutil  # noqa: E402
import struct  # noqa: E402

AP = REPO + "/ignore/Archipelago"
E2E = OUT + "/e2e"
PORT = 38284  # not the user's 38281, Claude's 38282 or the rig's 38283
FIXTURE_LOAN = 15000  # loan in the PC fixture save

sys.path.insert(0, AP)
os.environ["SKIP_REQUIREMENTS_UPDATE"] = "1"


def start_server():
    seed = sorted(glob.glob(E2E + "/seed/AP_*.zip"))[-1]
    log = open(E2E + "/server.log", "w")
    env = dict(os.environ, PYTHONWARNINGS="ignore")
    env.pop("LD_PRELOAD", None)
    return subprocess.Popen([os.path.join(AP, "../out/claude_venv/sandbox/bin/python"), "MultiServer.py", "--port", str(PORT),
                             "--disable_save", seed], cwd=AP, stdin=subprocess.PIPE, stdout=log,
                            stderr=subprocess.STDOUT, env=env)


async def wait_for(what, cond, secs):
    end = time.time() + secs
    while time.time() < end:
        if cond():
            print("ok:", what, flush=True)
            return True
        await asyncio.sleep(0.25)
    print("FAIL:", what, flush=True)
    return False


async def run(d, p, reload=False):
    from CommonClient import server_loop
    from worlds.animal_crossing.gc_client import ACGCContext, H_ITEM_COUNT, H_SLOTDATA_READY, dolphin_sync_task
    from gc_offsets import gc_values
    syms = load_syms(GC_TREE + "/build/GAFE01_00/foresta/foresta.plf")
    now_private_off, loan_off = gc_values(["offsetof(common_data_t, now_private)",
                                           "offsetof(Private_c, inventory.loan)"],
                                          ["m_common_data.h", "m_private.h"])
    common = find(syms, 6, "common_data")

    def loan():
        priv = u32(d, module_sections(d)[6] + common + now_private_off)
        return u32(d, priv + loan_off) if 0x80000000 <= priv < 0x81800000 else -1

    ctx = ACGCContext("localhost:%d" % PORT, None)
    ctx.auth = "GcSlot"
    ctx.server_task = asyncio.create_task(server_loop(ctx))
    sync = asyncio.create_task(dolphin_sync_task(ctx))
    ok = await wait_for("mailbox found", lambda: ctx.mbox is not None, 40)
    ok = ok and await wait_for("slot connected", lambda: ctx.slot is not None, 30)
    ok = ok and await wait_for("slot_data in the mailbox", lambda: ctx.mbox.get(H_SLOTDATA_READY) == 1, 10)
    ok = ok and await wait_for("item in the mailbox", lambda: ctx.mbox.get(H_ITEM_COUNT) >= 1, 10)
    credit = (ctx.slot_data or {}).get("bell_credits", {}).get("Small Bell Credit", 0)
    if ok and reload:
        # second boot on the saved card: the AP card file's [credit] applied must keep the credit from being
        # paid again (loan stays at the saved value)
        await asyncio.get_running_loop().run_in_executor(None, load_town, p)
        ok = await wait_for("town loaded with loan %d" % (FIXTURE_LOAN - credit),
                            lambda: loan() == FIXTURE_LOAN - credit, 120)
        if ok:
            await asyncio.sleep(20)
            ok = loan() == FIXTURE_LOAN - credit
            print("ok:" if ok else "FAIL:", "credit not paid twice (AP card file read), loan", loan(), flush=True)
    elif ok:
        await asyncio.get_running_loop().run_in_executor(None, load_town, p)
        ok = await wait_for("loan %d -> %d (Small Bell Credit from slot_data)" % (FIXTURE_LOAN, FIXTURE_LOAN - credit),
                            lambda: credit > 0 and loan() == FIXTURE_LOAN - credit, 120)
        if not ok:
            print("  loan now:", loan(), "credit:", credit)
    if ok and SAVE and not reload:
        # --save: save in town (Start -> the save talk), then the AP card file must exist next to the town
        await asyncio.get_running_loop().run_in_executor(None, save_town, p)
        ok = await wait_for("AP card file written (with the credit)", ap_file_saved, 60)
    ctx.exit_event.set()
    ctx.watcher_event.set()
    await ctx.shutdown()
    await sync
    return ok


def load_town(p):
    # title -> "who are you" -> town (as gc_save_boot.py); Start only works once slot_data is in
    for _ in range(10):
        p.tap("START", after=1.0)
        for _ in range(3):
            p.tap("A", after=1.0)
    for _ in range(6):  # close the inventory / any talk
        p.tap("B", after=0.7)


def write_ap_gci(seed, team, slot):
    # An AP file as gc_ap_state_card.c writes it (gc_ap_card_file, big-endian), empty ini texts: an AP town saved
    # before any AP state. GCI = the 64-byte directory entry (fields as the fixture's town file) + the 8 KB block.
    head = bytearray(open(FIXTURE, "rb").read(64))
    head[8:40] = b"DobutsunomoriP_AP".ljust(32, b"\0")
    head[0x2C:0x34] = b"\xff\xff\xff\xff\0\0\0\0"  # no icon
    head[0x38:0x3A] = struct.pack(">H", 1)  # blocks
    head[0x3C:0x40] = struct.pack(">I", 0)  # comment at the start
    data = (b"Animal Crossing AP".ljust(32, b"\0") + b"Archipelago state".ljust(32, b"\0") +
            struct.pack(">4I", 0x41434150, 1, 0, 0) + seed.encode().ljust(64, b"\0") + struct.pack(">2i", team, slot))
    data = data.ljust(0x2000, b"\0")
    open(USER + "/GC/USA/Card A/01-GAFE-DobutsunomoriP_AP.gci", "wb").write(bytes(head) + data)


def check_state(d, syms):
    # (step, refusal) of the title card check (gc_ap_state_card.c statics); step 5 = done
    sects = module_sections(d)
    step = u32(d, sects[6] + find(syms, 6, "s_check_step"))
    ref = u32(d, sects[6] + find(syms, 6, "s_check_refusal"))
    text = d.read_bytes(ref, 80).split(b"\0")[0].decode() if ref else None
    return step, text


async def run_refused(d, p, expect):
    # CARD=plain/other/empty: the check's verdict, and (refused) Start doesn't load the town
    from CommonClient import server_loop
    from worlds.animal_crossing.gc_client import ACGCContext, H_SLOTDATA_READY, dolphin_sync_task
    syms = load_syms(GC_TREE + "/build/GAFE01_00/foresta/foresta.plf")
    ctx = ACGCContext("localhost:%d" % PORT, None)
    ctx.auth = "GcSlot"
    ctx.server_task = asyncio.create_task(server_loop(ctx))
    sync = asyncio.create_task(dolphin_sync_task(ctx))
    ok = await wait_for("mailbox found", lambda: ctx.mbox is not None, 40)
    ok = ok and await wait_for("slot_data in the mailbox", lambda: ctx.mbox.get(H_SLOTDATA_READY) == 1, 30)
    ok = ok and await wait_for("card check done", lambda: check_state(d, syms)[0] == 5, 20)
    if ok:
        got = check_state(d, syms)[1]
        ok = (got is None) if expect is None else (got is not None and expect in got)
        print("ok:" if ok else "FAIL:", "card check verdict %r (want %r)" % (got, expect), flush=True)
    if ok and expect is not None:
        # Start must not leave the title: the check is still refusing after the presses
        await asyncio.get_running_loop().run_in_executor(None, load_town, p)
        step, got = check_state(d, syms)
        ok = step == 5 and got is not None
        print("ok:" if ok else "FAIL:", "still on the title, refused", flush=True)
    ctx.exit_event.set()
    ctx.watcher_event.set()
    await ctx.shutdown()
    await sync
    return ok


def card_file():
    found = glob.glob(USER + "/GC/USA/Card A/*DobutsunomoriP_AP.gci")
    return found[0] if found else None


def ap_file_saved():
    # the game's write, not the harness's empty one: the state text has the paid credit
    path = card_file()
    return path is not None and b"applied=" in open(path, "rb").read()


def save_town(p):
    # The fixture player stands right of the house door; the gyroid left of it saves (ac_haniwa: talk ->
    # save scene). Walk left past the door, face up, A through the talk (first choice = save and continue).
    # Pipe stick: 0..1, 0.5 = centre (gc_pad.py)
    p.stick(0.25, 0.5, 1.0)  # walk (not run) left into the gyroid: solid, so the player stops facing it
    time.sleep(0.5)
    for _ in range(30):
        p.tap("A", after=1.0)


SAVE = "--save" in sys.argv


def main():
    os.makedirs(E2E, exist_ok=True)
    server = start_server()
    card = os.environ.get("CARD", "ap")
    seed = os.path.basename(sorted(glob.glob(E2E + "/seed/AP_*.zip"))[-1])[3:-4]
    install_gci(FIXTURE)
    if card == "ap":
        write_ap_gci(seed, 0, 1)
    elif card == "other":
        write_ap_gci("12345", 0, 1)
    elif card == "empty":
        os.remove(glob.glob(USER + "/GC/USA/Card A/*MURA.gci")[0])
    pad_setup()
    try:
        # --shots: frame dump (Vulkan on lavapipe, slower) and a contact sheet, ignore/out/gc/shots/e2e_sheet.png
        shots = "--shots" in sys.argv
        extra = ("-v", "Vulkan", "-C", "Dolphin.Movie.DumpFrames=True") if shots else ()
        shutil.rmtree(USER + "/Dump/Frames", ignore_errors=True)
        with dolphin(DISC, extra=extra) as d:
            p = Pad()
            time.sleep(16)  # title
            if card == "ap":
                ok = asyncio.run(run(d, p))
            else:
                want = {"plain": "has no AP file", "other": "another AP slot", "empty": None}[card]
                ok = asyncio.run(run_refused(d, p, want))
        if ok and SAVE:
            # --save: boot again on the same card (Dolphin writes the GCI folder on exit).
            # DROP_AP_CARD=1: negative check, the AP file deleted first (the credit must then be paid again: FAIL)
            if os.environ.get("DROP_AP_CARD"):
                os.remove(card_file())
            with dolphin(DISC, extra=extra) as d:
                p = Pad()
                time.sleep(16)
                ok = asyncio.run(run(d, p, reload=True))
    finally:
        server.stdin.close()
        server.terminate()
        server.wait(10)
    if shots:
        sheet("e2e", int(os.environ.get("SHOT_EVERY", "300")))
    print("RESULT:", "PASS" if ok else "FAIL")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
