#!/usr/bin/env python3
# Outdoor furniture in the real game: Place / pickup / Drop / pause Save, shots in game_out_ftr/.
# Needs a build with this temporary block at the top of pc_outdoor_ftr_draw (and #include "m_private.h"); remove it
# afterwards (it gives the player furniture when PC_OFTR_TEST is set):
#     // TEMP TEST: furniture into the first pockets: 1x2, 2x2, 1x2, 2x2
#     {
#       static int given = FALSE;
#       if(!given && pc_outdoor_ftr_own_town() && getenv("PC_OFTR_TEST") != NULL) {
#         static const int want[4] = { aFTR_SHAPE_TYPEB_0, aFTR_SHAPE_TYPEC, aFTR_SHAPE_TYPEB_0, aFTR_SHAPE_TYPEC };
#         given = TRUE;
#         for(int n = 0; n < 4; n++) {
#           int seen = 0;
#           for(int f = 40; f < FTR_NUM; f++) {
#             if(aMR_pc_CanDrawPlain(f) && aMR_pc_GetShape(f) == want[n] && seen++ == n / 2 * 3) {
#               mPr_SetPossessionItem(Now_Private, n, mRmTp_FtrIdx2FtrItemNo(f, mRmTp_DIRECT_SOUTH), mPr_ITEM_COND_NORMAL);
#               break;
#             }
#           }
#         }
#       }
#     }
# --rig: places 4 skeleton pieces and takes animation shots instead (snippet condition for that:
#   aMR_pc_CanDrawPlain(f) && aMR_pc_HasRig(f) && (f % 5) == 0, one per pocket, n < 4).
# --grid N: no menu; the temporary block in ftr_grid_block.c.txt (pasted into pc_outdoor_ftr_draw, PC_OFTR_GRID=N)
#   finds open ground near the player, puts unique-code candidates 12*N.. there in a 4x3 grid and moves the player
#   south of it; shots + the [grid] lines in game.log say which is where.
# --walkgrab: places the train set, steps back, walks at it pressing A: the grab starts without stopping (train snippet).
# --switch: places the train set, A stops it, pause Save reloads it (bursts run_/stopped_/reloaded_; train snippet).
# --sit: places a chair, walks into its front, then stands up (bursts sit_ / stand_; the seat snippet).
# --pull: places a 1x2, holds A and the stick toward the player for 4 s (burst pull_; the 1x2 / 2x2 snippet).
# --push: places a 1x2, holds A and the stick away for 3 s (burst push_; the 1x2 / 2x2 snippet).
# --turn: places a 1x2, holds A, turns it left then right (bursts turn_left_ / turn_right_; the 1x2 / 2x2 snippet).
# --fx: places a 2x2 and grabs frames of the pop / the shrink on pickup (the 1x2 / 2x2 snippet).
# (copy of game_run.py: same start, then walks around outdoors and
# takes shots into game_out_ftr/). Original header:
# The AP text client in the real game: game copy (ROM from build/windows32/bin, everything else from
# ignore/out/ac_build32/bin) under Xvfb + Wine, connected to a local AP server (port 38282) on a seed of ap/players/RigSlot.yaml.
# Presses Esc (pause menu), clicks the AP box, types a chat line, has the server console say something, and saves
# screenshots in ignore/out/tests/ui_shot/game_out/. Run with the AP venv (scripts/ap_env.sh) and python-xlib:
#   bash -c 'source scripts/ap_env.sh && uv run -q --with python-xlib python ../../tests/ui_shot/game_run.py [--linux]'
# --linux: the native build (ignore/out/ac_build_linux/bin) in the linroot chroot (game copy in ignore/linroot/game), SDL on
# EGL (tooling.md "Native Linux build"). --off: with the Settings toggle off (expect no box, no ap_ui.ini).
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
GRID = sys.argv[sys.argv.index("--grid") + 1] if "--grid" in sys.argv else None  # vtable candidate batch
OUT = os.path.join(IGN, "out/tests/ui_shot", "game_out_ftr" if GRID is None else "game_out_ftr_grid%s" % GRID)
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
    # offline mode: intro skipped, start outdoors by the house
    open(os.path.join(GAME, "ap_config.ini"), "w").write("offline=offline.json\n")
    shutil.copy(os.path.join(REPO, "apclient/offline_example.json"), os.path.join(GAME, "offline.json"))
    open(os.path.join(GAME, "settings.ini"), "w").write(f"[Graphics]\nwindow_width = {W}\nwindow_height = {H}\n"
                                                        f"ap_text_client = 1\n")

    server = subprocess.Popen([sys.executable, "MultiServer.py", "--port", str(PORT), "--disable_save",
                               "--hint_cost", "0", zip_],
                              stdin=subprocess.PIPE, stdout=open(os.path.join(OUT, "server.log"), "w"),
                              stderr=subprocess.STDOUT, text=True)
    xvfb = subprocess.Popen(["Xvfb", DISP, "-screen", "0", f"{W}x{H}x24", "-fbdir", OUT],
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    time.sleep(1.5)
    env = dict(os.environ, PC_OFTR_TEST="1", **({"PC_OFTR_GRID": GRID} if GRID is not None else {}), DISPLAY=DISP, WINEPREFIX=os.path.join(IGN, "out/tests/.wine"), WINEDEBUG="-all",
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

        def place(slot, tag, name):
            # Inventory (Start), cursor to pocket slot, A, tag row (0 Grab, 1 Drop, 2 Place), A
            time.sleep(2.0)
            key("Return")
            time.sleep(1.5)
            for _ in range(slot):
                key("d")
                time.sleep(0.2)
            key("space")
            shot("tag_" + name, 0.8)
            for _ in range(tag):
                key("s")
                time.sleep(0.2)
            key("space")
            shot("placed_" + name, 2.5)

        def burst(name, secs):
            # raw framebuffer grabs as fast as possible, converted afterwards
            raws = []
            t0 = time.time()
            while time.time() - t0 < secs:
                raws.append(open(os.path.join(OUT, "Xvfb_screen0"), "rb").read())
                time.sleep(0.03)
            for i, r in enumerate(raws):
                tmp = os.path.join(OUT, "burst.xwd")
                open(tmp, "wb").write(r)
                png_from_xwd(tmp, os.path.join(OUT, "%s_%02d.png" % (name, i)))
            print("burst", name, len(raws))

        if "--walkgrab" in sys.argv:
            # Place the train set, step back, walk at it and press A while walking: grabbed without stopping
            hold("s", 0.12)
            place(0, 2, "train")
            hold("w", 0.5)
            time.sleep(0.5)
            s_code = d.keysym_to_keycode(XK.string_to_keysym("s"))
            a_code = d.keysym_to_keycode(XK.string_to_keysym("space"))
            xtest.fake_input(d, X.KeyPress, s_code)
            d.sync()
            time.sleep(0.35)
            xtest.fake_input(d, X.KeyPress, a_code)
            d.sync()
            burst("walkgrab", 1.0)
            xtest.fake_input(d, X.KeyRelease, a_code)
            xtest.fake_input(d, X.KeyRelease, s_code)
            d.sync()
            return
        if "--switch" in sys.argv:
            # Place the train set (2x2, unique code with a switch), A to stop it, save + reload: still stopped
            hold("s", 0.12)
            place(0, 2, "train")
            burst("run", 1.0)
            time.sleep(0.5)
            key("space")  # A tap, facing it: the player grabs it briefly, the switch flips
            time.sleep(4.0)
            burst("stopped", 1.0)
            # A held: the hold pose, no switch on release
            code = d.keysym_to_keycode(XK.string_to_keysym("space"))
            xtest.fake_input(d, X.KeyPress, code)
            d.sync()
            burst("hold", 1.0)
            xtest.fake_input(d, X.KeyRelease, code)
            d.sync()
            time.sleep(1.5)
            burst("released", 0.5)
            time.sleep(1.0)
            key("Escape")
            time.sleep(1.0)
            for _ in range(3):
                key("s")
                time.sleep(0.25)
            key("Return")
            time.sleep(15.0)
            burst("reloaded", 1.0)
            return
        if GRID is not None:
            shot("grid_a", 5.0)
            shot("grid_b", 0.7)
            return
        if "--sit" in sys.argv:
            # Place a chair (pocket 0; it faces the player), walk into its front: sit; stick away: stand up (bursts;
            # the seat snippet: pocket 0 a 1x1 chair, pocket 1 a sofa)
            hold("s", 0.12)
            place(0, 2, "chair")
            time.sleep(1.0)
            s_code = d.keysym_to_keycode(XK.string_to_keysym("s"))
            xtest.fake_input(d, X.KeyPress, s_code)  # walk into it
            d.sync()
            burst("sit", 2.5)
            xtest.fake_input(d, X.KeyRelease, s_code)
            d.sync()
            time.sleep(1.0)
            shot("sitting", 0)
            hold("w", 0.3)  # stand up
            burst("stand", 1.5)
            return
        if "--pull" in sys.argv:
            # Place a 1x2 (pocket 0), hold A on it, hold the stick toward the player (strain, then pulls; bursts).
            # Walk away from the house first: its step behind the player refuses the pull (the puff)
            hold("d", 0.9)
            hold("s", 0.12)
            place(0, 2, "bed")
            time.sleep(1.0)
            a_code = d.keysym_to_keycode(XK.string_to_keysym("space"))
            w_code = d.keysym_to_keycode(XK.string_to_keysym("w"))
            xtest.fake_input(d, X.KeyPress, a_code)
            d.sync()
            time.sleep(1.5)  # grabbed, walking to the middle of the edge
            shot("held", 0)
            xtest.fake_input(d, X.KeyPress, w_code)  # stick up = toward the player
            d.sync()
            burst("pull", 4.0)
            xtest.fake_input(d, X.KeyRelease, w_code)
            xtest.fake_input(d, X.KeyRelease, a_code)
            d.sync()
            time.sleep(1.0)
            shot("released", 0)
            return
        if "--push" in sys.argv:
            # Place a 1x2 (pocket 0), hold A on it, hold the stick away (strain, then a push), twice (bursts)
            hold("s", 0.12)
            place(0, 2, "bed")
            time.sleep(1.0)
            a_code = d.keysym_to_keycode(XK.string_to_keysym("space"))
            s_code = d.keysym_to_keycode(XK.string_to_keysym("s"))
            xtest.fake_input(d, X.KeyPress, a_code)
            d.sync()
            time.sleep(1.5)  # grabbed, walking to the middle of the edge
            shot("held", 0)
            xtest.fake_input(d, X.KeyPress, s_code)  # stick down = away from the player
            d.sync()
            burst("push", 3.0)
            xtest.fake_input(d, X.KeyRelease, s_code)
            xtest.fake_input(d, X.KeyRelease, a_code)
            d.sync()
            time.sleep(1.0)
            shot("released", 0)
            return
        if "--turn" in sys.argv:
            # Place a 1x2 (pocket 0), hold A on it, flick the stick left, then right (bursts; the 1x2 / 2x2 snippet)
            hold("s", 0.12)
            place(0, 2, "bed")
            time.sleep(1.0)
            a_code = d.keysym_to_keycode(XK.string_to_keysym("space"))
            xtest.fake_input(d, X.KeyPress, a_code)
            d.sync()
            time.sleep(1.5)  # grabbed, walking to the middle of the edge
            shot("held", 0)
            hold("a", 0.4)  # stick left: a left turn
            burst("turn_left", 1.2)
            time.sleep(0.5)
            hold("d", 0.4)  # stick right: back
            burst("turn_right", 1.2)
            xtest.fake_input(d, X.KeyRelease, a_code)
            d.sync()
            time.sleep(1.0)
            shot("released", 0)
            return
        if "--fx" in sys.argv:
            # Place a 2x2 and grab the pop, then pick it up and grab the shrink
            hold("s", 0.12)
            time.sleep(2.0)
            key("Return")
            time.sleep(1.5)
            key("d")
            time.sleep(0.2)
            key("space")
            time.sleep(0.8)
            for _ in range(2):
                key("s")
                time.sleep(0.2)
            key("space")
            burst("pop", 2.0)
            time.sleep(1.0)
            code = d.keysym_to_keycode(XK.XK_Shift_L)  # B, grabbing from the press on
            xtest.fake_input(d, X.KeyPress, code)
            d.sync()
            burst("bye", 0.7)
            xtest.fake_input(d, X.KeyRelease, code)
            d.sync()
            burst("bye2", 1.2)
            return
        if "--rig" in sys.argv:
            hold("s", 0.12)
            place(0, 2, "rig0")
            hold("d", 0.12)
            place(1, 2, "rig1")
            hold("a", 0.12)
            place(2, 2, "rig2")
            hold("w", 0.12)
            place(3, 2, "rig3")
            for i in range(4):  # animation frames
                shot("anim%d" % i, 0.25)
            return
        hold("s", 0.12)  # face south (toward the camera)
        place(0, 2, "bed_south")
        time.sleep(1.0)
        key("Shift_L")   # B: pick it up again (facing it)
        shot("pickup", 2.5)
        time.sleep(1.0)
        key("Return")
        shot("inv_after_pickup", 1.5)
        key("Return")
        time.sleep(1.5)
        hold("s", 0.12)
        place(0, 2, "bed_again")
        hold("d", 0.5)   # walk east a bit, face east
        place(1, 2, "table_east")
        hold("w", 0.6)   # walk north, then face west
        hold("a", 0.12)
        place(2, 1, "bed_leaf")    # Drop: a leaf
        hold("a", 0.12)
        place(3, 2, "table_west")
        for i, k in enumerate(["s", "s", "d", "d"]):
            hold(k, 0.5)
            shot("walk%d" % i, 0.4)
        # Pause menu Save (save + reload): the models come back from the sidecar
        time.sleep(2.0)
        key("Escape")
        time.sleep(1.0)
        for _ in range(3):
            key("s")
            time.sleep(0.25)
        key("Return")
        shot("after_save", 15.0)
    finally:
        game.kill()
        if LINUX:
            subprocess.run(["pkill", "-f", "./AnimalCrossing"])
        else:
            subprocess.run(["wineserver", "-k"], env=env)
        server.kill()
        xvfb.kill()


if __name__ == "__main__":
    main()
