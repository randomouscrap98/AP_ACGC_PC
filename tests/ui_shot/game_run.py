#!/usr/bin/env python3
# The AP text client in the real game: game copy (ROM from build/windows32/bin, everything else from
# ignore/out/ac_build32/bin) under Xvfb + Wine, connected to a local AP server (port 38282) on a seed of ap/players/RigSlot.yaml.
# Presses Esc (pause menu), clicks the AP box, types a chat line, has the server console say something, and saves
# screenshots in ignore/out/tests/ui_shot/game_out/. Run with the AP venv (scripts/ap_env.sh) and python-xlib:
#   bash -c 'source scripts/ap_env.sh && uv run -q --with python-xlib python ../../tests/ui_shot/game_run.py [--linux]'
# --linux: the native build (ignore/out/ac_build_linux/bin) in the linroot chroot (game copy in ignore/linroot/game), SDL on
# EGL (tooling.md "Native Linux build"). --off: with the Settings toggle off (expect no box, no ap_ui.ini).
# --vulkan: the Vulkan renderer (Wine: the host's lavapipe), into game_out_vulkan/.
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
VULKAN = "--vulkan" in sys.argv
OUT = os.path.join(IGN, "out/tests/ui_shot", "game_out_linux" if LINUX else "game_out_off" if OFF else
                   "game_out_vulkan" if VULKAN else "game_out")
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
    # Seed
    if not glob.glob(os.path.join(SEEDS, "AP_*.zip")):
        os.makedirs(SEEDS, exist_ok=True)
        subprocess.run([sys.executable, "Generate.py", "--player_files_path", os.path.join(REPO, "tests/ap/players"),
                        "--outputpath", SEEDS, "--seed", "1"], check=True, stdout=subprocess.DEVNULL)
    zip_ = glob.glob(os.path.join(SEEDS, "AP_*.zip"))[0]
    # Game copy: ROM + fonts from the user's build (read only), the fresh build on top
    for d in ("rom", "fonts"):
        shutil.copytree(os.path.join(REPO, "build/windows32/bin", d), os.path.join(GAME, d))
    shutil.copytree(os.path.expanduser(IGN_OUT + "/ac_build_linux/bin" if LINUX else IGN_OUT + "/ac_build32/bin"), GAME,
                    dirs_exist_ok=True)
    open(os.path.join(GAME, "ap_config.ini"), "w").write(f"host=localhost:{PORT}\nslotname=RigSlot\npassword=\n")
    open(os.path.join(GAME, "settings.ini"), "w").write(f"[Graphics]\nwindow_width = {W}\nwindow_height = {H}\n"
                                                        f"ap_text_client = {0 if OFF else 1}\n"
                                                        f"renderer = {1 if VULKAN else 0}\n")

    server = subprocess.Popen([sys.executable, "MultiServer.py", "--port", str(PORT), "--disable_save",
                               "--hint_cost", "0", zip_],
                              stdin=subprocess.PIPE, stdout=open(os.path.join(OUT, "server.log"), "w"),
                              stderr=subprocess.STDOUT, text=True)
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
        start = time.time()
        if not SLOW:
            key("F3")  # 5x speedhack while loading
        # Esc every 2 s until the pause menu is open (the AP box shows; with --off: until 120 s)
        paused = False
        while time.time() - start < 180 and not paused:
            time.sleep(2)
            key("Escape")
            time.sleep(0.5)
            shot("probe", 0)
            paused, box = box_shown()
            if box and not paused:
                key("Escape")  # paused in a black scene change: unpause, try again
        print(f"paused after {time.time() - start:.0f} s" if paused else "never paused (or --off)")
        if not SLOW:
            key("F3")  # normal speed again
        shot("paused")
        click(40, 24)  # the AP box (top left of the window, which starts at 0,0 on an empty Xvfb)
        shot("expanded")
        click(120, 12 + int(H * 0.55) - 18)  # the text line
        for ch in "hello":
            key(ch)
        key("Return")
        # "!hint progressive h" + Tab: the name list comes from the server's data package
        for ch in "!hint progressive h":
            key({"!": "1", " ": "space"}.get(ch, ch), shift=ch == "!")
        shot("completion", 0.5)
        key("Tab")
        key("Return")
        server.stdin.write("Hello from the server console\n")
        server.stdin.flush()
        shot("chat", 2)
        # The tabs (window at 12,12: tab row at y 84)
        for name, x in (("hints", 72), ("items", 120), ("checks", 170)):
            click(x, 84)
            shot("tab_" + name, 1)
        click(30, 84)  # back to Log
        click(567, 53)  # scale + (the font atlas grows: texture updates)
        shot("scale", 1)
        key("Escape")  # closes the pause menu (box state kept)
        shot("unpaused")
        key("Escape")
        shot("reopened")
    finally:
        game.kill()
        if LINUX:
            subprocess.run(["pkill", "-f", "./AnimalCrossing"])
        else:
            subprocess.run(["wineserver", "-k"], env=env)
        server.kill()
        xvfb.kill()
    print(open(os.path.join(GAME, "ap_ui.ini")).read() if os.path.exists(os.path.join(GAME, "ap_ui.ini"))
          else "no ap_ui.ini")


if __name__ == "__main__":
    main()
