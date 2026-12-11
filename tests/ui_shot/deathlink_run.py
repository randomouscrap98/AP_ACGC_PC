#!/usr/bin/env python3
# DeathLink in the real game (Wine) on a local AP server (port 38282), seed of ap/players_deathlink/TrackSlot.yaml
# (DeathLink on, received deaths always pick Bee Trap). A listener client on the same slot (tag DeathLink) sends a
# death from "Alice" while the game is on the title screen (toast there, the bee comes in town; its sting must NOT go
# out), then the server sends a Bee Trap item (its sting MUST go out). Every death the listener sees goes to
# deaths.log ("GAME" = sent by the game, "echo" = the listener's own). Shots + logs in
# ignore/out/tests/ui_shot/game_out_deathlink/.
#   bash -c 'source scripts/ap_env.sh && uv run -q --with python-xlib --with websockets python ../../tests/ui_shot/deathlink_run.py'
import glob
import os
IGN_OUT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../ignore/out"))  # build caches live in ignore/out
import shutil
import struct
import subprocess
import sys
import time
import zlib
import threading
import asyncio
import json
import uuid
import queue

from Xlib import X, XK, display
from Xlib.ext import xtest

HERE = os.path.dirname(os.path.abspath(__file__))
IGN = os.path.join(os.path.dirname(os.path.dirname(HERE)), "ignore")  # local scratch
REPO = os.path.dirname(IGN)
OUT = os.path.join(IGN, "out/tests/ui_shot", "game_out_deathlink")
GAME = os.path.join(OUT, "game")
SEEDS = os.path.expanduser("~/ap_output/uishot_deathlink")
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



class Listener(threading.Thread):
    # Same slot, tag DeathLink, no items: logs every DeathLink bounce, sends the deaths put in self.todo
    def __init__(self, log_path):
        super().__init__(daemon=True)
        self.todo = queue.Queue()
        self.log = open(log_path, "w")
        self.sent = set()

    def run(self):
        asyncio.run(self.main())

    async def main(self):
        import websockets
        async with websockets.connect(f"ws://localhost:{PORT}", max_size=None) as ws:
            await ws.recv()  # RoomInfo
            await ws.send(json.dumps([{"cmd": "Connect", "password": "", "game": "Animal Crossing", "name": SLOT,
                                       "uuid": str(uuid.uuid4()), "items_handling": 0, "tags": ["DeathLink"],
                                       "version": {"major": 0, "minor": 6, "build": 0, "class": "Version"}}]))
            while True:
                try:
                    msg = await asyncio.wait_for(ws.recv(), 0.2)
                    for p in json.loads(msg):
                        if p["cmd"] == "Bounced" and "DeathLink" in p.get("tags", []):
                            d = p["data"]
                            mine = d.get("time") in self.sent
                            self.log.write(f"{time.strftime('%X')} {'echo' if mine else 'GAME'} {d}\n")
                            self.log.flush()
                except asyncio.TimeoutError:
                    pass
                while not self.todo.empty():
                    source, cause = self.todo.get()
                    t = time.time()
                    self.sent.add(t)
                    await ws.send(json.dumps([{"cmd": "Bounce", "tags": ["DeathLink"],
                                               "data": {"time": t, "source": source, "cause": cause}}]))


def main():
    shutil.rmtree(OUT, ignore_errors=True)
    os.makedirs(OUT)
    os.makedirs(GAME)
    if not glob.glob(os.path.join(SEEDS, "AP_*.zip")):
        os.makedirs(SEEDS, exist_ok=True)
        subprocess.run([sys.executable, "Generate.py", "--player_files_path", os.path.join(REPO, "tests/ap/players_deathlink"),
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

    listener = Listener(os.path.join(OUT, "deaths.log"))
    listener.start()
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
        listener.todo.put(("Alice", "Alice fell off a cliff"))
        shot("title_death", 2)
        key("Return")  # Start Game
        key("F3")  # 5x speedhack while loading
        talk(50)  # through K.K.'s intro talk into town (the queued bee waits for it)
        key("F3")
        for i in range(4):
            shot(f"town_{i}", 2)
        talk(8)  # the sting talk
        shot("after_first_sting", 3)
        send("Bee Trap")
        for i in range(4):
            shot(f"item_bee_{i}", 2)
        talk(8)
        shot("after_second_sting", 3)
    finally:
        game.kill()
        subprocess.run(["wineserver", "-k"], env=env)
        server.kill()
        xvfb.kill()


if __name__ == "__main__":
    main()
