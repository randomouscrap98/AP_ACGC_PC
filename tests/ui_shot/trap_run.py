#!/usr/bin/env python3
# Traps in the real game (Wine) on a local AP server (port 38282), seed of ap/players_tracker/TrackSlot.yaml: a new
# town, then the server console's /send pushes each trap item (no trap needs to be in the seed) and a shot follows.
# Covers: face, colour, bee held while paused, three traps at once, the Resetti trap at the pause Save reload (face /
# colour kept), then a game restart (sidecar: face back, colour with new hues). Shots + server/game logs + the
# sidecar in ignore/out/tests/ui_shot/game_out_traps/.
#   bash -c 'source scripts/ap_env.sh && uv run -q --with python-xlib --with websockets python ../../tests/ui_shot/trap_run.py'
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
OUT = os.path.join(IGN, "out/tests/ui_shot", "game_out_traps")
GAME = os.path.join(OUT, "game")
SEEDS = os.path.expanduser("~/ap_output/uishot_traps")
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
        subprocess.run([sys.executable, "Generate.py", "--player_files_path", os.path.join(REPO, "tests/ap/players_tracker"),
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
        # A town loaded from its save (a new town's first session has no reset code yet; the trap arms it anyway)
        pause_save("first_save_cursor")
        shot("first_saved", 20)

        send("Gyroid Face Trap")
        shot("face", 3)
        send("Color Trap")
        shot("color", 3)

        key("Escape")  # paused: not in game, the bee has to wait
        send("Bee Trap")
        shot("bee_held_paused", 3)
        key("Escape")
        shot("bee_0s", 0.5)
        shot("bee_2s", 1.5)
        shot("bee_6s", 4)
        talk(8)  # the sting's "OWWWW!" talk (traps wait while it is up)
        shot("after_sting", 2)

        send("Pitfall Trap", "Weed Trap", "Cockroach Trap")
        shot("three", 3)
        talk(3)  # in case the pitfall caught the player
        shot("three_later", 3)

        send("Resetti Trap")
        time.sleep(2)
        pause_save("save_cursor")
        for i in range(4):
            shot(f"after_save_{i}", 5)
        talk(40, 0.8)  # through Resetti
        shot("after_resetti", 3)
        shot("after_resetti_later", 10)

        # Restart: the sidecar brings the face back and the colour with new hues
        key("Escape")
        game.kill()
        subprocess.run(["wineserver", "-k"], env=env)
        time.sleep(2)
        game = launch(2)
        shot("title2", 25)
        key("Return")
        key("F3")
        talk(25)
        key("F3")
        shot("restart", 5)
        talk(40, 0.8)  # through the restart's own Resetti (the kill was a real reset)
        shot("restart_talked", 3)
        shot("restart_later", 10)
    finally:
        game.kill()
        subprocess.run(["wineserver", "-k"], env=env)
        server.kill()
        xvfb.kill()
        for p in glob.glob(os.path.join(GAME, "saves/ap_*/*.ini")):
            shutil.copy(p, OUT)


if __name__ == "__main__":
    main()
