#!/usr/bin/env python3
# Fossils pause page in the real game (Wine, offline json; no server, so no Progressive). Two runs, each a new
# town: fossil_availability all (series sections, 25 fossils) and season locked (< Season >, left/right).
# Shots in ignore/out/tests/ui_shot/game_out_fossil/. Run with the AP venv (for uv) and python-xlib:
#   bash -c 'source scripts/ap_env.sh && uv run -q --with python-xlib python ../../tests/ui_shot/fossil_run.py'
import glob
import json
import os
IGN_OUT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../ignore/out"))  # build caches live in ignore/out
import shutil
import struct
import subprocess
import sys
import time
import zlib

from Xlib import X, XK, display
from Xlib.ext import xtest

HERE = os.path.dirname(os.path.abspath(__file__))
IGN = os.path.join(os.path.dirname(os.path.dirname(HERE)), "ignore")  # local scratch
REPO = os.path.dirname(IGN)
OUT = os.path.join(IGN, "out/tests/ui_shot", "game_out_fossil")
GAME = os.path.join(OUT, "game")
DISP = ":95"
W, H = 1280, 720
SEED = "uishot_fossil"


def png_from_xwd(src, dst):
    d = open(src, "rb").read()
    hsize, = struct.unpack(">I", d[0:4])
    w, h = struct.unpack(">II", d[16:24])
    bpl, = struct.unpack(">I", d[48:52])
    ncolors, = struct.unpack(">I", d[76:80])
    px = d[hsize + ncolors * 12:]
    rows = []
    for y in range(h):
        line = px[y * bpl:y * bpl + w * 4]
        rows.append(b"\0" + b"".join(bytes((line[i + 2], line[i + 1], line[i])) for i in range(0, w * 4, 4)))
    chunk = lambda t, b: struct.pack(">I", len(b)) + t + b + struct.pack(">I", zlib.crc32(t + b) & 0xffffffff)
    open(dst, "wb").write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
                          + chunk(b"IDAT", zlib.compress(b"".join(rows))) + chunk(b"IEND", b""))


def setup_game(availability):
    shutil.rmtree(GAME, ignore_errors=True)
    os.makedirs(OUT, exist_ok=True)
    for d in ("rom", "fonts"):
        shutil.copytree(os.path.join(REPO, "build/windows32/bin", d), os.path.join(GAME, d))
    shutil.copytree(os.path.expanduser(IGN_OUT + "/ac_build32/bin"), GAME, dirs_exist_ok=True)
    offline = json.load(open(os.path.join(REPO, "apclient/offline_example.json")))
    offline["seed"] = SEED
    offline["fossil_availability"] = availability
    json.dump(offline, open(os.path.join(GAME, "offline.json"), "w"), indent=2)
    open(os.path.join(GAME, "ap_config.ini"), "w").write("offline=offline.json\n")
    open(os.path.join(GAME, "settings.ini"), "w").write(f"[Graphics]\nwindow_width = {W}\nwindow_height = {H}\n")


def run(name, steps):
    xvfb = subprocess.Popen(["Xvfb", DISP, "-screen", "0", f"{W}x{H}x24", "-fbdir", OUT],
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    time.sleep(1.5)
    env = dict(os.environ, DISPLAY=DISP, WINEPREFIX=os.path.join(IGN, "out/tests/.wine"), WINEDEBUG="-all",
               WINEDLLOVERRIDES="mscoree,mshtml=d", WINESDL_AUDIODRIVER="dummy")
    game = subprocess.Popen(["wine", "AnimalCrossing.exe", "--verbose"], cwd=GAME, env=env,
                            stdout=open(os.path.join(OUT, name + "_game.log"), "w"), stderr=subprocess.STDOUT)
    d = display.Display(DISP)

    def shot(shot_name, wait=1.0):
        time.sleep(wait)
        png_from_xwd(os.path.join(OUT, "Xvfb_screen0"), os.path.join(OUT, f"{name}_{shot_name}.png"))
        print("shot", name, shot_name)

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
        # A (Space) through K.K.'s new game / continue talk until the town loads (intro skip: right into town)
        for i in range(50):
            key("space", 0.08)
            time.sleep(0.6)
            if i % 10 == 9:
                shot(f"intro{i // 10}", 0)
        key("F3")
        shot("town", 5)
        steps(shot, key)
    finally:
        game.kill()
        subprocess.run(["wineserver", "-k"], env=env)
        xvfb.kill()
        xvfb.wait()  # else the next run's Xvfb can find the display still taken



def fossil_steps(seasons):
    def steps(shot, key):
        key("Escape")
        key("Down")      # AP
        key("Return")
        shot("ap_list")
        key("Down")      # Bugs, Fish, Fossils
        key("Down")
        key("Return")
        shot("fossils")
        for i in range(3):
            for _ in range(8):
                key("Down")
            shot(f"scroll{i}")
        if seasons:
            for i in range(4):
                key("Right")
                shot(f"season{i}")
    return steps


def main():
    runs = (("all", 0), ("season", 1))
    if "--season" in sys.argv:  # only the season locked run
        runs = runs[1:]
    for name, availability in runs:
        setup_game(availability)
        run(name, fossil_steps(availability == 1))


if __name__ == "__main__":
    main()
