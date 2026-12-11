#!/usr/bin/env python3
# Global Storage page in the real game (Wine, offline json with global_storage=1; no server). Two runs:
#   1. new town, Pause > Save (writes the GCI + ap_state.ini), quit;
#   2. a few items put into the sidecar's [storage] player0, load, Pause > Storage: take / put / sides, shots.
# Shots in ignore/out/tests/ui_shot/game_out_storage/. Run with the AP venv (for uv) and python-xlib:
#   bash -c 'source scripts/ap_env.sh && uv run -q --with python-xlib python ../../tests/ui_shot/storage_run.py'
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
OUT = os.path.join(IGN, "out/tests/ui_shot", "game_out_storage")
GAME = os.path.join(OUT, "game")
DISP = ":94"
W, H = 1280, 720
SEED = "uishot_storage"
# apple, pear, cherry, a 1000 Bell bag, then 12 more apples (more than the 10 rows: scrolling)
STORED = ["2800", "2802", "2801", "2100"] + ["2800"] * 12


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


def setup_game():
    shutil.rmtree(OUT, ignore_errors=True)
    os.makedirs(OUT)
    for d in ("rom", "fonts"):
        shutil.copytree(os.path.join(REPO, "build/windows32/bin", d), os.path.join(GAME, d))
    shutil.copytree(os.path.expanduser(IGN_OUT + "/ac_build32/bin"), GAME, dirs_exist_ok=True)
    offline = json.load(open(os.path.join(REPO, "apclient/offline_example.json")))
    offline["seed"] = SEED
    offline["global_storage"] = 1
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


def run1_steps(shot, key):
    key("Escape")
    shot("paused")
    for _ in range(4):  # Resume, AP, Date & Time, Storage, Save
        key("Down")
    key("Return")       # Save: reload, then back in town
    time.sleep(45)
    shot("saved")


def run2_steps(shot, key):
    key("Escape")
    shot("paused")
    for _ in range(3):  # Resume, AP, Date & Time, Storage
        key("Down")
    key("Return")
    shot("storage")
    key("Right")        # storage side
    key("Return")       # take the apple
    shot("took_apple")
    for _ in range(11):
        key("Down")     # scroll the storage list
    shot("scrolled")
    key("Left")         # pockets side: the apple went to the first empty pocket
    shot("pockets")
    key("Return")       # put it back (whatever is in the selected pocket)
    shot("put_back")
    key("Escape")       # back to the main list
    shot("back")
    # Indoors: the player starts just below the house door
    key("Escape")       # unpause
    time.sleep(1.5)     # unpause drains held keys first
    key("a", 0.35)      # one step left, in front of the door
    key("w", 3.0)       # walk up into the house
    time.sleep(10)
    shot("house", 0)
    key("Escape")
    shot("house_paused")
    for _ in range(3):
        key("Down")
    key("Return")
    shot("house_storage")
    # Held direction repeats (pc_menu_repeat: 400 ms delay, then every 70 ms): ~8 rows in 1 s
    key("Right")
    key("Down", 1.0)
    shot("held_down")


def main():
    # --run2: keep the game copy and save from the last run, only rewrite storage and do run 2
    if "--run2" not in sys.argv:
        setup_game()
        run("run1", run1_steps)
    states = glob.glob(os.path.join(GAME, "saves", "ap_" + SEED + "*", "card_a", "ap_state.ini"))
    print("sidecars:", states)
    if not states:
        sys.exit("no ap_state.ini after run 1")
    text = open(states[0]).read().split("[storage]")[0]
    print(text)
    open(states[0], "w").write(text.rstrip("\n") + "\n[storage]\nplayer0=" + ",".join(STORED) + "\n")
    run("run2", run2_steps)
    print(open(states[0]).read())


if __name__ == "__main__":
    main()
