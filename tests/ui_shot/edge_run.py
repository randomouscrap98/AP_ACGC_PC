#!/usr/bin/env python3
# Insect edge spawns (Easier Critter Catch) in the real game: copy of plant_run.py, offline, no AP server; walks
# across acres and keeps game.log (a temporary TMPMASK print in aSOI_ins_decide_insect shows each acre's mask).
# Run: uv run -q --with python-xlib python tests/ui_shot/edge_run.py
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
LINUX = "--linux" in sys.argv
OFF = "--off" in sys.argv  # Settings toggle off: no box, ImGui never started (no ap_ui.ini)
SLOW = "--slow" in sys.argv  # no F3 speedhack while loading (to compare)
OUT = os.path.join(IGN, "out/tests/ui_shot", "game_out_edge")
GAME = os.path.join(IGN, "linroot/game") if LINUX else os.path.join(OUT, "game")
SEEDS = os.path.expanduser("~/ap_output/uishot")
PORT = 38282
DISP = ":95"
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
    shutil.rmtree(GAME, ignore_errors=True)
    os.makedirs(GAME)
    # Game copy: ROM + fonts from the user's build (read only), the fresh build on top
    for d in ("rom", "fonts"):
        shutil.copytree(os.path.join(REPO, "build/windows32/bin", d), os.path.join(GAME, d))
    shutil.copytree(os.path.expanduser(IGN_OUT + "/ac_build_linux/bin" if LINUX else IGN_OUT + "/ac_build32/bin"), GAME,
                    dirs_exist_ok=True)
    # offline mode: intro skipped, start outdoors by the house
    open(os.path.join(GAME, "ap_config.ini"), "w").write("offline=offline.json\n")
    shutil.copy(os.path.join(REPO, "apclient/offline_example.json"), os.path.join(GAME, "offline.json"))
    open(os.path.join(GAME, "settings.ini"), "w").write(f"[Graphics]\nwindow_width = {W}\nwindow_height = {H}\n"
                                                        f"[Gameplay]\neasier_critter_catch = 1\n")

    xvfb = subprocess.Popen(["Xvfb", DISP, "-screen", "0", f"{W}x{H}x24", "-fbdir", OUT],
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    time.sleep(1.5)
    env = dict(os.environ, DISPLAY=DISP, WINEPREFIX=os.path.join(IGN, "out/tests/.wine"), WINEDEBUG="-all",
               WINEDLLOVERRIDES="mscoree,mshtml=d")
    if LINUX:
        cmd = [os.path.join(REPO, "scripts/chroot_build.sh"), "/bin/sh", "-c",
               f"cd /game && DISPLAY={DISP} SDL_VIDEO_X11_FORCE_EGL=1 ./AnimalCrossing"]
        game = subprocess.Popen(cmd, env=dict(os.environ, CB_ROOT=os.path.join(IGN, "linroot")),
                                stdout=open(os.path.join(OUT, "game.log"), "w"), stderr=subprocess.STDOUT)
    else:
        game = subprocess.Popen(["wine", "AnimalCrossing.exe", "--verbose"], cwd=GAME, env=env,
                                stdout=open(os.path.join(OUT, "game.log"), "w"), stderr=subprocess.STDOUT)
    d = display.Display(DISP)

    def shot(name, wait=1.0):
        time.sleep(wait)
        png_from_xwd(os.path.join(OUT, "Xvfb_screen0"), os.path.join(OUT, name + ".png"))
        print("shot", name)

    def key(name, shift=False):
        code = d.keysym_to_keycode(XK.string_to_keysym(name))
        if shift:
            xtest.fake_input(d, X.KeyPress, d.keysym_to_keycode(XK.XK_Shift_L))
        xtest.fake_input(d, X.KeyPress, code)
        d.sync()
        time.sleep(0.15)
        xtest.fake_input(d, X.KeyRelease, code)
        if shift:
            xtest.fake_input(d, X.KeyRelease, d.keysym_to_keycode(XK.XK_Shift_L))
        d.sync()
        time.sleep(0.08)

    def box_shown():
        # The AP box's button (top left): ImGui's blue, much bluer than the game's dark pause dimming
        png_from_xwd(os.path.join(OUT, "Xvfb_screen0"), os.path.join(OUT, "probe.png"))
        d2 = open(os.path.join(OUT, "Xvfb_screen0"), "rb").read()
        hsize, = struct.unpack(">I", d2[0:4])
        bpl, = struct.unpack(">I", d2[48:52])
        ncolors, = struct.unpack(">I", d2[76:80])
        px = d2[hsize + ncolors * 12:]
        o = 31 * bpl + 30 * 4  # x 30, y 31: inside the button
        b, g, r = px[o], px[o + 1], px[o + 2]
        box = b > r + 40 and b > 80
        # The game drawn too (paused during a black scene change: no menu): some bright pixels on a grid
        lit = sum(1 for y in range(100, H - 100, 40) for x in range(100, W - 100, 40)
                  if max(px[y * bpl + x * 4:y * bpl + x * 4 + 3]) > 40)
        return box and lit > 20, box

    def click(x, y):
        xtest.fake_input(d, X.MotionNotify, x=x, y=y)
        d.sync()
        time.sleep(0.3)
        xtest.fake_input(d, X.ButtonPress, 1)
        d.sync()
        time.sleep(0.1)
        xtest.fake_input(d, X.ButtonRelease, 1)
        d.sync()

    try:
        shot("title", 25)
        key("Return")  # Start Game (the pause menu is blocked on the title menu)
        key("F3")  # 5x speedhack while loading and through K.K.'s talk
        time.sleep(5)
        for i in range(120):  # A (space) through the talk and the scene changes
            key("space")
            time.sleep(0.3)
            if i % 20 == 19:
                shot("mash%d" % i, 0)
        key("F3")
        shot("start", 3)
        shot("outdoors", 2)

        def hold(name, secs):
            code = d.keysym_to_keycode(XK.string_to_keysym(name))
            xtest.fake_input(d, X.KeyPress, code)
            d.sync()
            time.sleep(secs)
            xtest.fake_input(d, X.KeyRelease, code)
            d.sync()

        for i, k in enumerate(["s", "s", "d", "d", "w", "w", "a", "a"]):
            hold(k, 4.0)
            shot("walk%d" % i, 0.05)
            shot("walk%d_settled" % i, 0.4)
    finally:
        game.kill()
        if LINUX:
            subprocess.run(["pkill", "-f", "./AnimalCrossing"])
        else:
            subprocess.run(["wineserver", "-k"], env=env)
        xvfb.kill()


if __name__ == "__main__":
    main()
