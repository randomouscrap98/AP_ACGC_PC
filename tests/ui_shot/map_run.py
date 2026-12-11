#!/usr/bin/env python3
# Map divination in the real game (Wine, offline json, no server): new town, X opens the town map, the cursor
# walks over the acres, one shot per acre. Shots in ignore/out/tests/ui_shot/game_out_map/.
# PC_MAP_DIV_TEST=N in the environment fakes 3 dig spots + N walking villagers on every acre, with this temporary
# block (+ #include <stdlib.h>) after the pc_map_div_walking call in pc_map_div_info; remove it afterwards:
#     {
#       const char* fake = getenv("PC_MAP_DIV_TEST");
#       if (fake != NULL) {
#         int n = atoi(fake);
#         info->dig_spots = 3;
#         info->walking_num = 0;
#         for (i = 0; i < ANIMAL_NUM_MAX && info->walking_num < n; i++) {
#           if (!mNpc_CheckFreeAnimalInfo(&Save_Get(animals[i]))) {
#             info->walking[info->walking_num++] = i;
#           }
#         }
#       }
#     }
# Run with the AP venv (for uv) and python-xlib:
#   bash -c 'source scripts/ap_env.sh && uv run -q --with python-xlib python ../../tests/ui_shot/map_run.py [--name X]'
import json
import os
IGN_OUT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../ignore/out"))  # build caches live in ignore/out
import shutil
import subprocess
import sys
import time

from Xlib import X, XK, display
from Xlib.ext import xtest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from storage_run import png_from_xwd  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
IGN = os.path.join(os.path.dirname(os.path.dirname(HERE)), "ignore")  # local scratch
REPO = os.path.dirname(IGN)
NAME = sys.argv[sys.argv.index("--name") + 1] if "--name" in sys.argv else "map"
OUT = os.path.join(IGN, "out/tests/ui_shot", "game_out_map")
GAME = os.path.join(OUT, "game")
DISP = ":95"
W, H = 1280, 960
SEED = "uishot_map"


def setup_game():
    shutil.rmtree(GAME, ignore_errors=True)
    os.makedirs(OUT, exist_ok=True)
    for d in ("rom", "fonts"):
        shutil.copytree(os.path.join(REPO, "build/windows32/bin", d), os.path.join(GAME, d))
    shutil.copytree(os.path.expanduser(IGN_OUT + "/ac_build32/bin"), GAME, dirs_exist_ok=True)
    offline = json.load(open(os.path.join(REPO, "apclient/offline_example.json")))
    offline["seed"] = SEED
    json.dump(offline, open(os.path.join(GAME, "offline.json"), "w"), indent=2)
    open(os.path.join(GAME, "ap_config.ini"), "w").write("offline=offline.json\n")
    open(os.path.join(GAME, "settings.ini"), "w").write(f"[Graphics]\nwindow_width = {W}\nwindow_height = {H}\n")


def main():
    setup_game()
    xvfb = subprocess.Popen(["Xvfb", DISP, "-screen", "0", f"{W}x{H}x24", "-fbdir", OUT],
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    time.sleep(1.5)
    env = dict(os.environ, DISPLAY=DISP, WINEPREFIX=os.path.join(IGN, "out/tests/.wine"), WINEDEBUG="-all",
               WINEDLLOVERRIDES="mscoree,mshtml=d", WINESDL_AUDIODRIVER="dummy")
    game = subprocess.Popen(["wine", "AnimalCrossing.exe", "--verbose"], cwd=GAME, env=env,
                            stdout=open(os.path.join(OUT, NAME + "_game.log"), "w"), stderr=subprocess.STDOUT)
    d = display.Display(DISP)

    def shot(shot_name, wait=1.0):
        time.sleep(wait)
        png_from_xwd(os.path.join(OUT, "Xvfb_screen0"), os.path.join(OUT, f"{NAME}_{shot_name}.png"))
        print("shot", shot_name)

    def key(k, hold=0.15):
        code = d.keysym_to_keycode(XK.string_to_keysym(k))
        xtest.fake_input(d, X.KeyPress, code)
        d.sync()
        time.sleep(hold)
        xtest.fake_input(d, X.KeyRelease, code)
        d.sync()
        time.sleep(0.15)

    try:
        shot("title", 25)
        key("Return")  # Start Game
        key("F3")      # 5x speedhack while loading
        for i in range(50):
            key("space", 0.08)
            time.sleep(0.6)
        key("F3")
        shot("town", 5)
        key("x")       # town map
        shot("acre_here", 2)
        # Cursor: up to row A, then row by row (snake), one shot per acre
        for _ in range(6):
            key("w", 0.1)
        key("a", 0.1)
        key("a", 0.1)
        key("a", 0.1)
        key("a", 0.1)
        for row in range(6):
            for col in range(5):
                shot(f"acre_{'ABCDEF'[row]}{col + 1 if row % 2 == 0 else 5 - col}", 0.4)
                if col < 4:
                    key("d" if row % 2 == 0 else "a", 0.1)
            key("s", 0.1)
    finally:
        game.kill()
        subprocess.run(["wineserver", "-k"], env=env)
        xvfb.kill()
        xvfb.wait()


if __name__ == "__main__":
    main()
