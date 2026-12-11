# Local AP server (port 38285, the GC e2e seed: scripts/gc/gc_ap_e2e.py makes it) + gc_client's game_sync_task
# against the Wii's kernel server. Settings json in a temp dir (not the clone's). Prints the client status every
# 10 s for 90 s. Run in Claude's AP venv: bash -c "source scripts/ap_env.sh && python scripts/wii/wii_ap_client.py IP"
import asyncio, os, subprocess, sys, tempfile, time, glob, logging
REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
AP = os.path.join(REPO, "ignore/Archipelago")
os.chdir(AP); sys.path.insert(0, AP)
import ModuleUpdate  # noqa
from worlds.animal_crossing import gc_client
from CommonClient import server_loop
logging.getLogger("Client").setLevel(logging.INFO)
tmp = tempfile.mkdtemp()
gc_client.gsettings_path = lambda: os.path.join(tmp, gc_client.GSET_FILE)
seed = sorted(glob.glob(os.path.join(REPO, "ignore/out/gc/e2e/seed/AP_*.zip")))[-1]
srv = subprocess.Popen([sys.executable, "MultiServer.py", "--port", "38285", "--disable_save", seed],
                       stdin=subprocess.PIPE, stdout=open(tmp + "/server.log", "w"), stderr=subprocess.STDOUT)
time.sleep(8)

async def main():
    ctx = gc_client.ACGCContext("localhost:38285", None)
    ctx.auth = "GcSlot"
    ctx.wii_address = sys.argv[1] if len(sys.argv) > 1 else "192.168.3.185"
    ctx.server_task = asyncio.create_task(server_loop(ctx))
    sync = asyncio.create_task(gc_client.game_sync_task(ctx))
    t0 = time.time()
    while time.time() - t0 < 90:
        await asyncio.sleep(10)
        print(f"t={time.time()-t0:.0f} status={ctx.dolphin_status!r} slot={ctx.slot}", flush=True)
    ctx.exit_event.set()
    ctx.server_address = None
    await ctx.shutdown()
    await sync

try:
    asyncio.run(main())
finally:
    srv.kill()
