# Resetti setting on GC (Settings > Gameplay "Resetti", gset disable_resetti): boots the user's save (a PC save:
# its reset code is armed, so vanilla GC sends Resetti) with the client's stored settings set to the given value,
# and reads common_data.reset_flag once the town is in. Expect flag 0 with disable_resetti=1, 1 with 0.
# Usage: ignore/out/gc_venv/bin/python gc_resetti_check.py 0|1   (needs gc_ap_e2e.py's seed; see tooling.md)
import glob
import json
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gc_ap_e2e  # noqa: E402  (also puts Archipelago on sys.path)
import gc_heap_watch as hw  # noqa: E402
from dolphin_run import dolphin  # noqa: E402
from gc_boot_check import module_sections, u32  # noqa: E402
from gc_pad import Pad, pad_setup  # noqa: E402
from gc_save_boot import install_gci  # noqa: E402


def main():
    value = int(sys.argv[1])
    gset_file = os.path.join(gc_ap_e2e.E2E, "resetti_gsettings.json")
    os.makedirs(gc_ap_e2e.E2E, exist_ok=True)
    with open(gset_file, "w") as f:
        json.dump({"disable_resetti": value}, f)
    from worlds.animal_crossing import gc_client
    gc_client.gsettings_path = lambda: gset_file

    install_gci(hw.USER_SAVE)
    pad_setup()
    server = gc_ap_e2e.start_server()
    seed = os.path.basename(sorted(glob.glob(gc_ap_e2e.E2E + "/seed/AP_*.zip"))[-1])[3:-4]
    gc_ap_e2e.write_ap_gci(seed, 0, 1)
    try:
        with dolphin(hw.CONF["build"][0]) as d:
            p = Pad()
            time.sleep(16)
            hw.ap_client_thread()
            w = hw.Watcher(d, "build")
            w.no_resetti = False
            w.start()
            # stops pressing once in town; Resetti's talk (if any) is still running then
            ok = hw.load_town(p, w)
            flag = d.read_bytes(module_sections(d)[6] + w.common_off + 0x28868, 1)[0]
            w.stop()
    finally:
        server.stdin.close()
        server.terminate()
        server.wait(10)
    stored = json.load(open(gset_file))
    print("town %s, disable_resetti=%d -> reset_flag %d (client JSON now %s)" % (
        "loaded" if ok else "NOT loaded", value, flag, stored))
    expect = 0 if value else 1
    print("RESULT:", "PASS" if ok and flag == expect else "FAIL")


if __name__ == "__main__":
    main()
