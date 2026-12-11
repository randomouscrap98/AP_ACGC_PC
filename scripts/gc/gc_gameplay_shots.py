# Screenshots of the GC gameplay settings that draw something: plant vision (marks around the player) and map
# divination (town map acre bubble). User save, gc_ap_e2e's seed/server, the client's stored settings forced on
# (planting_marks, map_divination). Loads the town, walks a little, opens the map (X) and moves the cursor.
# Usage: ignore/out/gc_venv/bin/python gc_gameplay_shots.py [--every N]
# Output: ignore/out/gc/shots/gameplay_NNNN.png + gameplay_sheet.png (frame numbers of the dump).
import argparse
import glob
import json
import os
import shutil
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gc_ap_e2e  # noqa: E402
import gc_heap_watch as hw  # noqa: E402
from dolphin_run import dolphin  # noqa: E402
from gc_pad import USER, Pad, pad_setup  # noqa: E402
from gc_save_boot import install_gci, sheet  # noqa: E402


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--every", type=int, default=60)
    a = ap.parse_args()
    gset_file = os.path.join(gc_ap_e2e.E2E, "shots_gsettings.json")
    os.makedirs(gc_ap_e2e.E2E, exist_ok=True)
    with open(gset_file, "w") as f:
        json.dump({"planting_marks": 1, "map_divination": 1}, f)
    from worlds.animal_crossing import gc_client
    gc_client.gsettings_path = lambda: gset_file

    install_gci(hw.USER_SAVE)
    pad_setup()
    shutil.rmtree(USER + "/Dump/Frames", ignore_errors=True)
    server = gc_ap_e2e.start_server()
    seed = os.path.basename(sorted(glob.glob(gc_ap_e2e.E2E + "/seed/AP_*.zip"))[-1])[3:-4]
    gc_ap_e2e.write_ap_gci(seed, 0, 1)
    try:
        with dolphin(hw.CONF["build"][0], extra=("-v", "Vulkan", "-C", "Dolphin.Movie.DumpFrames=True")) as d:
            p = Pad()
            time.sleep(16)
            hw.ap_client_thread()
            w = hw.Watcher(d, "build")
            w.start()
            ok = hw.load_town(p, w)
            print("town loaded" if ok else "town NOT loaded", flush=True)
            # walk: down, left, down (marks follow the player), then the map, cursor over every acre (snake from A-1)
            hw.run_steps(p, w, "w:2,d:1.0,w:1,l:1.0,w:1,d:0.6,w:2,X,w:3,D_UP,w:1,D_LEFT,w:1,D_LEFT,w:1,D_RIGHT,w:1,D_RIGHT,w:1,D_RIGHT,w:1,D_RIGHT,w:1,D_DOWN,w:1,D_LEFT,w:1,D_LEFT,w:1,D_LEFT,w:1,D_LEFT,w:1,D_DOWN,w:1,D_RIGHT,w:1,D_RIGHT,w:1,D_RIGHT,w:1,D_RIGHT,w:1,D_DOWN,w:1,D_LEFT,w:1,D_LEFT,w:1,D_LEFT,w:1,D_LEFT,w:1,D_DOWN,w:1,D_RIGHT,w:1,D_RIGHT,w:1,D_RIGHT,w:1,D_RIGHT,w:1,D_DOWN,w:1,D_LEFT,w:1,D_LEFT,w:1,D_LEFT,w:1,D_LEFT,w:1,B,w:2")
            w.stop()
    finally:
        server.stdin.close()
        server.terminate()
        server.wait(10)
    sheet("gameplay", a.every)


if __name__ == "__main__":
    main()
