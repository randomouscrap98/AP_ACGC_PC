# Settings > Video > Window size in the real game (Wine, offline json, title screen Settings): starts at a hand-sized
# 1000x700 window, cycles right (1024x768), Back -> Apply, reopens, Fullscreen grays the row. Shots + settings.ini
# in ignore/out/tests/ui_shot/winsize_out/. Run: uv run -q --with python-xlib python tests/ui_shot/winsize_run.py
import json, os, shutil, subprocess, sys, time
IGN_OUT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../ignore/out"))  # build caches live in ignore/out
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from storage_run import png_from_xwd, REPO, IGN
from Xlib import X, XK, display
from Xlib.ext import xtest
OUT = os.path.join(IGN, "out/tests/ui_shot/winsize_out")
GAME = os.path.join(OUT, "game"); DISP = ":93"
shutil.rmtree(OUT, ignore_errors=True); os.makedirs(OUT)
for dd in ("rom", "fonts"):
    shutil.copytree(os.path.join(REPO, "build/windows32/bin", dd), os.path.join(GAME, dd))
shutil.copytree(os.path.expanduser(IGN_OUT + "/ac_build32/bin"), GAME, dirs_exist_ok=True)
off = json.load(open(os.path.join(REPO, "apclient/offline_example.json"))); off["seed"] = "uishot_winsize"
json.dump(off, open(os.path.join(GAME, "offline.json"), "w"))
open(os.path.join(GAME, "ap_config.ini"), "w").write("offline=offline.json\n")
open(os.path.join(GAME, "settings.ini"), "w").write("[Graphics]\nwindow_width = 1000\nwindow_height = 700\n")
xvfb = subprocess.Popen(["Xvfb", DISP, "-screen", "0", "1600x1000x24", "-fbdir", OUT], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
time.sleep(1.5)
env = dict(os.environ, DISPLAY=DISP, WINEPREFIX=os.path.join(IGN, "out/tests/.wine"), WINEDEBUG="-all",
           WINEDLLOVERRIDES="mscoree,mshtml=d", WINESDL_AUDIODRIVER="dummy")
game = subprocess.Popen(["wine", "AnimalCrossing.exe", "--verbose"], cwd=GAME, env=env,
                        stdout=open(os.path.join(OUT, "game.log"), "w"), stderr=subprocess.STDOUT)
d = display.Display(DISP)
def shot(n, wait=1.0):
    time.sleep(wait); png_from_xwd(os.path.join(OUT, "Xvfb_screen0"), os.path.join(OUT, n + ".png")); print("shot", n)
def key(k, hold=0.08):
    c = d.keysym_to_keycode(XK.string_to_keysym(k))
    xtest.fake_input(d, X.KeyPress, c); d.sync(); time.sleep(hold)
    xtest.fake_input(d, X.KeyRelease, c); d.sync(); time.sleep(0.4)
try:
    time.sleep(30); key("Escape"); time.sleep(3)
    key("s"); key("Return"); shot("settings", 2)
    key("s"); key("s"); shot("row_custom")
    key("d"); shot("row_1024")
    key("Shift_L"); shot("confirm")
    key("space"); shot("applied", 3)
    key("Return"); time.sleep(2)  # reopen Settings
    key("s"); key("s"); shot("reopened")
    key("w"); key("d"); key("s"); shot("fullscreen_gray")
finally:
    game.kill(); subprocess.run(["wineserver", "-k"], env=env); xvfb.kill(); xvfb.wait()
print(open(os.path.join(GAME, "settings.ini")).read()[:200])
