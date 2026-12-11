#!/usr/bin/env python3
# Pause AP list "Other" page in the real game (Wine) on a local AP server (port 38282), seed of
# ap/players_other/OtherSlot.yaml (Furniture Set + Chess Set goals, Radiosanity, Shellsanity, Treesanity): the AP
# list, each Other tab (right wraps), then the Go mode only "Goals" page. Shots in
# ignore/out/tests/ui_shot/game_out_other/.
#   bash -c 'source scripts/ap_env.sh && uv run -q --with python-xlib --with websockets python ../../tests/ui_shot/other_run.py'
import glob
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
OUT = os.path.join(IGN, "out/tests/ui_shot", "game_out_other")
GAME = os.path.join(OUT, "game")
SEEDS = os.path.expanduser("~/ap_output/uishot_other")
SLOT = "TrackSlot"
PORT = 38282
DISP = ":96"
W, H = 1280, 720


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


def main():
    shutil.rmtree(OUT, ignore_errors=True)
    os.makedirs(OUT)
    os.makedirs(GAME)
    if not glob.glob(os.path.join(SEEDS, "AP_*.zip")):
        os.makedirs(SEEDS, exist_ok=True)
        subprocess.run([sys.executable, "Generate.py", "--player_files_path", os.path.join(REPO, "tests/ap/players_other"),
                        "--outputpath", SEEDS, "--seed", "1"], check=True, stdout=subprocess.DEVNULL)
    zip_ = glob.glob(os.path.join(SEEDS, "AP_*.zip"))[0]
    for d in ("rom", "fonts"):
        shutil.copytree(os.path.join(REPO, "build/windows32/bin", d), os.path.join(GAME, d))
    shutil.copytree(os.path.expanduser(IGN_OUT + "/ac_build32/bin"), GAME, dirs_exist_ok=True)
    open(os.path.join(GAME, "ap_config.ini"), "w").write(f"host=localhost:{PORT}\nslotname={SLOT}\npassword=\n")
    open(os.path.join(GAME, "settings.ini"), "w").write(f"[Graphics]\nwindow_width = {W}\nwindow_height = {H}\n")

    server = subprocess.Popen([sys.executable, "MultiServer.py", "--port", str(PORT), "--disable_save", zip_],
                              stdin=subprocess.PIPE, stdout=open(os.path.join(OUT, "server.log"), "w"),
                              stderr=subprocess.STDOUT, text=True)
    xvfb = subprocess.Popen(["Xvfb", DISP, "-screen", "0", f"{W}x{H}x24", "-fbdir", OUT],
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    time.sleep(8)  # server loads the seed
    env = dict(os.environ, DISPLAY=DISP, WINEPREFIX=os.path.join(IGN, "out/tests/.wine"), WINEDEBUG="-all",
               WINEDLLOVERRIDES="mscoree,mshtml=d")
    logs = []

    def launch(n):
        log = open(os.path.join(OUT, f"game{n}.log"), "w")
        logs.append(log)
        return subprocess.Popen(["wine", "AnimalCrossing.exe", "--verbose"], cwd=GAME, env=env,
                                stdout=log, stderr=subprocess.STDOUT)

    game = launch(1)
    d = display.Display(DISP)

    def shot(name, wait=1.0):
        time.sleep(wait)
        png_from_xwd(os.path.join(OUT, "Xvfb_screen0"), os.path.join(OUT, name + ".png"))
        print("shot", name, flush=True)

    def key(name):
        code = d.keysym_to_keycode(XK.string_to_keysym(name))
        xtest.fake_input(d, X.KeyPress, code)
        d.sync()
        time.sleep(0.15)
        xtest.fake_input(d, X.KeyRelease, code)
        d.sync()
        time.sleep(0.08)

    def send(*items):
        for item in items:
            server.stdin.write(f"/send {SLOT} {item}\n")
        server.stdin.flush()
        print("sent", items, flush=True)

    def pause_save(name):
        key("Escape")
        for _ in range(4):  # Resume -> AP, Date & Time, Storage, Save
            key("Down")
        shot(name, 1)
        key("Return")

    def talk(n, gap=0.6):
        for _ in range(n):
            key("space")
            time.sleep(gap)

    try:
        shot("title", 25)
        key("Return")  # Start Game
        key("F3")  # 5x speedhack while loading
        talk(50)  # through K.K.'s intro talk into town
        key("F3")
        shot("town", 5)
        key("Escape")
        key("Down")  # AP
        key("Return")
        shot("ap_list", 1)
        for _ in range(3):  # Bugs -> Fish, Fossils, Other
            key("Down")
        key("Return")
        shot("other_0", 1)
        for i in range(1, 6):  # through the tabs, wrapping back to the first
            key("Right")
            shot(f"other_{i}", 1)
        key("Shift_L")  # B: back to the AP list
        key("Down")  # Goals
        key("Return")
        shot("goals", 1)
    finally:
        game.kill()
        subprocess.run(["wineserver", "-k"], env=env)
        server.kill()
        xvfb.kill()


if __name__ == "__main__":
    main()
