#!/usr/bin/env python3
# The GC client's Wii side (gc_wii.py + ACGCContext.wii_step / _cmd_wii) against a fake Wii loader on 127.0.0.1
# that speaks ap_wait.c's protocol (UDP discovery + TCP card handshake + disc image upload) on a test port, and
# NintendontRAM + Mailbox.find against a fake kernel server (nintendont/kernel/ap_server.c's protocol) over a fake
# MEM1.
# Runs in the Archipelago venv with cwd = ignore/Archipelago (run.sh does both):
#   bash -c 'source scripts/ap_env.sh && python tests/gc/wii_check.py'
import asyncio
import functools
import os
import re
import socket
import struct
import sys
import tempfile
import threading

sys.path.insert(0, os.getcwd())  # Archipelago clone
import ModuleUpdate  # noqa: F401,E402  (AP's import order)
from worlds.animal_crossing import gc_client, gc_wii  # noqa: E402

PORT = 38293  # not the real 38290 (a Wii on the network could answer)
fails = 0


def check(cond, msg):
    global fails
    if not cond:
        fails += 1
        print("  FAIL " + msg)


class FakeWii:
    # ap_wait.c in Python: answers "ACAP?" with its state, takes "CARD <name>" and "ISO <size>" + bytes over TCP
    def __init__(self):
        self.card = ""
        self.game_ok = False
        self.refuse = False  # answer every CARD with ERR
        self.iso = b""  # the last disc image it took (ap_wait.c writes it to /games/ACAP_UPLOAD/game.iso)
        self.iso_error = ""  # answer every complete ISO with this ERR instead of OK
        self.iso_early_error = ""  # answer ISO with this ERR right away, then wait for the client to close
        self.udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.udp.bind(("127.0.0.1", PORT))
        self.tcp = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.tcp.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self.tcp.bind(("127.0.0.1", PORT))
        self.tcp.listen(1)
        self.stop = False
        threading.Thread(target=self.udp_loop, daemon=True).start()
        threading.Thread(target=self.tcp_loop, daemon=True).start()

    def udp_loop(self):
        while not self.stop:
            data, addr = self.udp.recvfrom(64)
            if data.startswith(b"ACAP?"):
                reply = f"ACAP 1 {int(self.game_ok)} {self.card or '-'}\n"
                self.udp.sendto(reply.encode(), addr)

    def tcp_loop(self):
        while not self.stop:
            conn, _ = self.tcp.accept()
            with conn:
                f = conn.makefile("rwb")
                f.write(b"ACAP 1\n")
                f.flush()
                line = f.readline().decode().strip()
                if line.startswith("ISO"):
                    if self.iso_early_error:
                        # ap_wait.c: ERR at once, then ApFinishClient waits for the client to close the connection
                        self.answer(conn, self.iso_early_error)
                        while f.read(4096):
                            pass
                    else:
                        self.take_iso(conn, f, line)
                    continue
                m = re.fullmatch(r"CARD ([A-Za-z0-9_-]{1,40})", line)
                if m and not self.refuse:
                    self.card = m.group(1)
                    f.write(b"OK\n")
                else:
                    f.write(b"ERR expected CARD <name>\n")
                f.flush()

    @staticmethod
    def answer(conn, text):
        conn.sendall(text.encode() + b"\n")

    def take_iso(self, conn, f, line):
        # ap_wait.c's side of "ISO <size>": the size, then exactly that many raw bytes, then OK / ERR (same reasons)
        m = re.fullmatch(r"ISO ([0-9]+)", line)
        if not m or int(m.group(1)) == 0 or int(m.group(1)) > 0xFFFFFFFF:
            self.answer(conn, "ERR bad size")
            return
        size = int(m.group(1))
        data = f.read(size)  # short when the connection ends early
        if len(data) != size:
            self.answer(conn, "ERR short transfer")
            return
        if self.iso_error:
            self.answer(conn, self.iso_error)
            return
        self.iso = data
        self.game_ok = True  # a taken image is this boot's game
        self.answer(conn, "OK")


class FakeKernel:
    # ap_server.c in Python: P / F / R / W / L over a 24 MB bytearray
    def __init__(self, port):
        self.mem = bytearray(0x1800000)
        self.quit = False
        self.requests = 0
        self.log = b"Animal Crossing AP kernel server 1\r\nnetwork up\r\n"
        self.tcp = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.tcp.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self.tcp.bind(("127.0.0.1", port))
        self.tcp.listen(1)
        threading.Thread(target=self.loop, daemon=True).start()

    @staticmethod
    def recv(c, n):
        data = b""
        while len(data) < n:
            chunk = c.recv(n - len(data))
            if not chunk:
                raise OSError("closed")
            data += chunk
        return data

    def loop(self):
        while True:
            c, _ = self.tcp.accept()
            try:
                while True:
                    cmd, a, b = struct.unpack(">c3xII", self.recv(c, 12))
                    self.requests += 1
                    off = a & 0x3FFFFFFF
                    ok = b <= 4096 and off + b <= len(self.mem)
                    if cmd == b"P":
                        c.sendall(struct.pack(">II", 0x41434150, 1))
                    elif cmd == b"F":
                        pos = self.mem.find(b"ACAPMBOX", off & ~3)
                        while pos >= 0 and pos % 4:
                            pos = self.mem.find(b"ACAPMBOX", pos + 1)
                        c.sendall(struct.pack(">I", 0x80000000 | pos if pos >= 0 else 0))
                    elif cmd == b"R":
                        c.sendall(struct.pack(">I", b if ok else 0) + (bytes(self.mem[off:off + b]) if ok else b""))
                    elif cmd == b"W":
                        data = self.recv(c, b)
                        if ok:
                            self.mem[off:off + b] = data
                        c.sendall(struct.pack(">I", b if ok else 0))
                    elif cmd == b"Q":
                        self.quit = True
                        c.sendall(struct.pack(">I", 1))
                    elif cmd == b"L":
                        c.sendall(struct.pack(">I", len(self.log)) + self.log)
                    else:
                        break
            except OSError:
                pass
            c.close()


def check_kernel():
    print("== NintendontRAM + Mailbox.find vs a fake kernel server")
    kport = PORT + 1
    k = FakeKernel(kport)
    ram = gc_wii.NintendontRAM("127.0.0.1", port=kport)
    check(ram.hook(), "connects and pings")
    data = bytes(range(256)) * 40  # 10 KB: three requests
    ram.write(0x80100000, data)
    check(ram.read(0x80100000, len(data)) == data, "write + read back over 4 KB")
    check(ram.read(0xC0100000, 4) == data[:4], "uncached address = same RAM")
    try:
        ram.read(0x817FFFFF, 8)
        check(False, "read past MEM1 refused")
    except OSError:
        pass
    check("network up" in ram.log(), "log")
    # Pipelined batch: runs in order (a read sees the writes before it, not the ones after), splits at 4 KB
    big = bytes(range(255, -1, -1)) * 40
    reads = ram.batch([("W", 0x80110000, b"old!"), ("R", 0x80110000, 4), ("W", 0x80110000, b"new!"),
                       ("W", 0x80120000, big), ("R", 0x80120000, len(big))])
    check(reads == [b"old!", big], "batch: reads in order, between the writes, over 4 KB")
    check(ram.read(0x80110000, 4) == b"new!", "batch: last write landed")
    try:
        ram.batch([("R", 0x817FFFFF, 8)])
        check(False, "batch read past MEM1 refused")
    except OSError:
        pass
    ram.unhook()
    check(ram.hook(), "reconnects after a refused batch")
    # A false "ACAPMBOX" (no valid header) before the real mailbox
    g = gc_client
    k.mem[0x200000:0x200008] = b"ACAPMBOX"
    words = [0] * g.HEADER_WORDS
    words[g.H_VERSION], words[g.H_SIZE] = g.VERSION, 0x2000
    words[g.H_GSET_OFF], words[g.H_GSET_MAX] = 0x400, len(g.GSET_NAMES)
    from worlds.animal_crossing import gc_diag
    words[g.H_DIAG_OFF], words[g.H_DIAG_SIZE] = 0x800, gc_diag.SIZE
    words[g.H_LOG_OFF], words[g.H_LOG_MAX], words[g.H_LOG_LEN] = 0x800 + gc_diag.SIZE, 64, 80
    hdr = b"ACAPMBOX" + struct.pack(">%dI" % (g.HEADER_WORDS - 2), *words[2:])
    k.mem[0x300000:0x300000 + len(hdr)] = hdr
    k.mem[0x300000 + 0x2000 - 4:0x300000 + 0x2000] = struct.pack(">I", g.TAIL)
    ram.unhook()  # a fresh connection still works (the server takes the next client)
    check(ram.hook(), "reconnects")
    m = g.Mailbox.find(ram)
    check(m is not None and m.addr == 0x80300000, f"mailbox found past the false match: {m and hex(m.addr)}")
    check(g.Mailbox.find(ram, hint=0x80300000).addr == 0x80300000, "mailbox from the address hint")
    asyncio.run(check_sync(k, ram, m))
    ram.quit()
    check(k.quit, "quit request")
    ram.unhook()
    asyncio.run(check_sync_task(k))  # after unhook: the fake kernel serves one client at a time


async def check_sync(k, ram, m):
    # Round trips per sync (each is ~44 ms on a real Wii) and the game-restart detection, not connected to AP
    g = gc_client
    base = m.addr & 0x3FFFFFFF
    ctx = g.ACGCContext("archipelago.gg:38281", None)
    ctx.auth = "Tester"
    ctx.ram, ctx.mbox = ram, m
    check(ctx.sync(), "first sync")
    host = bytes(k.mem[base + g.H_HOST:base + g.H_HOST + 15])
    check(host == b"archipelago.gg:", f"host written: {host}")
    k.requests = 0
    check(ctx.sync(), "idle sync")
    check(k.requests == 3, f"idle sync = header read + diag read + tick/state write (one batch): {k.requests} requests")
    tick, state = struct.unpack_from(">Ii", k.mem, base + g.H_CLIENT_TICK * 4)
    check(tick == ctx.client_tick and state == g.CSTATE_CONNECTING, f"tick/state {tick} {state}")
    # The game starts over: .bss zero, then the header again (gset_client_gen 0, no host)
    k.mem[base + g.H_GSET_CLIENT_GEN * 4:base + g.H_GSET_CLIENT_GEN * 4 + 4] = bytes(4)
    k.mem[base + g.H_HOST:base + g.H_HOST + g.HOST_LEN] = bytes(g.HOST_LEN)
    check(ctx.sync(), "sync after a game restart")
    check(k.mem[base + g.H_HOST] != 0, "restart noticed: host written again")
    gen, = struct.unpack_from(">I", k.mem, base + g.H_GSET_CLIENT_GEN * 4)
    check(gen != 0, "restart noticed: gset_client_gen set again")
    k.mem[base:base + 8] = bytes(8)  # mailbox gone
    check(not ctx.sync(), "sync reports a vanished mailbox")
    k.mem[base:base + 8] = b"ACAPMBOX"
    check_wii_log(k, ram)


async def check_sync_task(k):
    # game_sync_task over the fake kernel, Dolphin hooked but running another game: the Wii's game is found, syncs
    # run, status + timing + kernel lines reach the connection tab
    g = gc_client
    kport = k.tcp.getsockname()[1]
    defaults = gc_wii.NintendontRAM.__init__.__defaults__
    gc_wii.NintendontRAM.__init__.__defaults__ = (kport, 5)
    g.save_gsettings({g.WII_ADDRESS_KEY: "127.0.0.1"})
    link_mod = sys.modules[g.GameLink.__module__]
    link_mod.LINK_REPORT_SECONDS, seconds = 0.5, link_mod.LINK_REPORT_SECONDS
    class OtherGameDolphin:  # Dolphin running some other game: hooked, no mailbox
        def hook(self):
            return True

        def unhook(self):
            pass

        def read(self, addr, size):
            return bytes(size)

    dolphin_class, g.DolphinRAM = g.DolphinRAM, OtherGameDolphin
    ctx = g.ACGCContext(None, None)
    task = asyncio.create_task(g.game_sync_task(ctx))
    await asyncio.sleep(3)  # syncs every SYNC_SECONDS (1 s)
    ctx.exit_event.set()
    ctx.watcher_event.set()
    await task
    gc_wii.NintendontRAM.__init__.__defaults__ = defaults
    g.DolphinRAM = dolphin_class
    link_mod.LINK_REPORT_SECONDS = seconds
    g.save_gsettings({g.WII_ADDRESS_KEY: ""})
    text = "\n".join(ctx.link.lines)
    check(ctx.mbox is not None, f"game_sync_task found the mailbox: {ctx.dolphin_status}")
    check(re.search(r"timing: \d+ syncs", text) is not None and "kernel: " in text and
          "Connected to the game in the Wii" in text, f"connection tab lines: {text!r}")
    if ctx.ram is not None:
        ctx.ram.unhook()


def check_wii_log(k, ram):
    g = gc_client
    t = gc_wii.log_tail
    check(t("a\nb\n", "b\nc\n") == "c\n" and t("x\nx\n", "x\nx\nx\n") == "x\n" and t("ab", "zz") is None,
          "log_tail: ring start dropped, repeated lines, no overlap")
    link = g.GameLink()
    link.syncs = [0.05, 0.09, 0.2]
    timing = link.take_timing()
    check(timing.startswith("3 syncs") and "median 90 ms, worst 200 ms" in timing and not link.syncs, f"timing: {timing}")
    lines = link.kernel_lines(ram)
    check(lines == ["kernel: Animal Crossing AP kernel server 1", "kernel: network up"], f"first fetch: {lines}")
    k.log += b"client gone (quiet too long)\r\n"
    lines = link.kernel_lines(ram)
    check(lines == ["kernel: client gone (quiet too long)"], f"only the new line: {lines}")
    k.log = b"Animal Crossing AP kernel server 1\r\n"  # the Wii restarted
    lines = link.kernel_lines(ram)
    check("missed" in lines[0] and lines[1] == "kernel: Animal Crossing AP kernel server 1", f"gap: {lines}")
    # add(): the tab's lines + Archipelago's file-only logger (main_log: CommonClient's logger instead)
    import logging
    seen = []

    class Grab(logging.Handler):
        def emit(self, record):
            seen.append((record.name, record.getMessage(), getattr(record, "NoStream", False)))
    grab = Grab()
    logging.getLogger().addHandler(grab)
    logging.getLogger("FileLog").setLevel(logging.INFO)
    client_level = logging.getLogger("Client").level  # main() quiets it
    logging.getLogger("Client").setLevel(logging.INFO)
    gen = link.generation
    link.add("kernel: x")
    link.add("Connected to the game in Dolphin", main_log=True)
    logging.getLogger().removeHandler(grab)
    logging.getLogger("Client").setLevel(client_level)
    check(link.generation == gen + 2 and link.lines[-1].endswith("Connected to the game in Dolphin"), "tab lines")
    check(("FileLog", "[Game link] kernel: x", True) in seen, f"file-only line: {seen}")
    check(any(n == "Client" and m == "Connected to the game in Dolphin" for n, m, _ in seen), f"main log line: {seen}")


def check_names():
    print("== card_name / parse_reply")
    check(gc_wii.card_name("12345678901234567890", 0, 1) == "ap_12345678901234567890_0_1", "plain seed")
    check(gc_wii.card_name("a b/c", 2, 3) == "ap_a_b_c_2_3", "odd characters become _")
    long = gc_wii.card_name("9" * 60, 0, 12345)
    check(len(long) == gc_wii.CARD_NAME_MAX and long.endswith("_0_12345"), f"long seed cut: {long}")
    r = gc_wii.parse_reply(b"ACAP 1 1 ap_x_0_1\n", "10.0.0.5")
    check(r == gc_wii.WiiReply("10.0.0.5", True, "ap_x_0_1"), f"reply {r}")
    check(gc_wii.parse_reply(b"ACAP 1 0 -\n", "a") == gc_wii.WiiReply("a", False, ""), "no card")
    check(gc_wii.parse_reply(b"ACAP 2 0 -\n", "a") is None, "other protocol version")
    check(gc_wii.parse_reply(b"hello", "a") is None, "garbage")


async def find(finder):
    finder.probe(["127.0.0.1"])
    await asyncio.sleep(0.3)
    return finder.replies()


async def check_client(wii):
    print("== discovery + wii_step against the fake Wii")
    gc_wii.send_card = functools.partial(gc_wii.send_card, port=PORT)  # wii_step looks it up in the module
    finder = gc_wii.WiiFinder(port=PORT)
    found = await find(finder)
    check([(r.address, r.game_ok, r.card) for r in found] == [("127.0.0.1", False, "")], f"found {found}")

    ctx = gc_client.ACGCContext(None, None)
    await ctx.wii_step(found)
    check("connect to the AP server" in ctx.wii_status, f"not connected: {ctx.wii_status}")
    check(wii.card == "", "no card before the slot is known")

    ctx.seed_name, ctx.team, ctx.slot = "777", 0, 4
    await ctx.wii_step(await find(finder))
    check(wii.card == "ap_777_0_4", f"card sent: {wii.card!r}")
    check("pick the disc image" in ctx.wii_status, f"waiting for the disc: {ctx.wii_status}")

    wii.game_ok = True
    await ctx.wii_step(await find(finder))
    check("starts the game" in ctx.wii_status, f"both ready: {ctx.wii_status}")
    await ctx.wii_step([])  # the loader is gone: the game boots; one or two silent rounds aren't reported yet
    await ctx.wii_step([])
    check("starts the game" in ctx.wii_status, f"two silent rounds: {ctx.wii_status}")
    await ctx.wii_step([])
    check("is starting the game" in ctx.wii_status, f"after boot: {ctx.wii_status}")

    ctx.slot = 5  # another slot before boot: the card is renamed
    wii.game_ok = False
    await ctx.wii_step(await find(finder))
    check(wii.card == "ap_777_0_5", f"renamed card: {wii.card!r}")

    wii.refuse = True
    ctx.slot = 6
    await ctx.wii_step(await find(finder))
    check("didn't take" in ctx.wii_status and "ERR" in ctx.wii_status, f"refused: {ctx.wii_status}")
    wii.refuse = False

    two = [gc_wii.WiiReply("10.0.0.9", False, ""), gc_wii.WiiReply("127.0.0.1", False, "")]
    await ctx.wii_step(two)
    check(ctx.wii_address == "127.0.0.1", f"keeps the Wii it talked to: {ctx.wii_address}")
    finder.close()


async def check_command():
    print("== /wii")
    ctx = gc_client.ACGCContext(None, None)
    proc = gc_client.ACGCCommandProcessor(ctx)
    out = []
    proc.output = out.append
    proc._cmd_wii("not.an.ip")
    check(gc_client.wii_saved_address() == "" and "Not an IPv4" in out[-1], f"bad address: {out}")
    proc._cmd_wii("192.168.1.50")
    check(gc_client.wii_saved_address() == "192.168.1.50", "address saved")
    check(any("192.168.1.50" in line for line in out), f"status names it: {out}")
    proc._cmd_wii("off")
    check(gc_client.wii_saved_address() == "", "off forgets it")

    # /wii_iso: no path, no file, no Wii known (ctx.loop/send_iso are not reached in any of these)
    gc_client.save_gsettings({gc_client.WII_LAST_KEY: ""})  # wii_step above saved the Wii it talked to
    proc._cmd_wii_iso()
    check("Usage" in out[-1], f"no path: {out[-1]}")
    proc._cmd_wii_iso("/nonexistent/game.iso")
    check("No file" in out[-1], f"no file: {out[-1]}")
    with tempfile.NamedTemporaryFile(suffix=".iso") as f:
        proc._cmd_wii_iso(f.name)
    check("No Wii known" in out[-1], f"no Wii: {out[-1]}")


def read_line(s, limit=256):
    # A line from a blocking test socket
    data = b""
    while len(data) < limit:
        c = s.recv(1)
        if not c or c == b"\n":
            break
        data += c
    return data.decode("ascii", "replace").strip()


def iso_talk(line, payload=b"", half_close=False):
    # The loader's ISO protocol as a raw client: one line, then payload, then the answer ("" = no answer at all)
    with socket.create_connection(("127.0.0.1", PORT), timeout=5) as s:
        s.settimeout(5)
        greeting = read_line(s)
        check(greeting == "ACAP 1", f"ISO greeting: {greeting!r}")
        s.sendall(line.encode() + b"\n" + payload)
        if half_close:
            s.shutdown(socket.SHUT_WR)
        return read_line(s)


def check_iso(wii, tmp):
    print("== disc image upload (/wii_iso) against the fake Wii")
    path = os.path.join(tmp, "test.iso")
    data = bytes(range(256)) * 8192  # 2 MB: two gc_wii.ISO_CHUNK sends
    with open(path, "wb") as f:
        f.write(data)
    progress = []
    ok, answer = gc_wii.send_iso("127.0.0.1", path, port=PORT,
                                progress=lambda sent, size: progress.append((sent, size)))
    check(ok and answer == "OK", f"upload accepted: {ok} {answer!r}")
    check(wii.iso == data, f"the Wii got every byte ({len(wii.iso)} of {len(data)})")
    check(wii.game_ok, "a taken image is the game")
    check(progress and progress[-1] == (len(data), len(data)), f"progress: {progress[-1:]}")

    # A full transfer the Wii refuses (a full card, say): the reason comes back, the old image stays
    wii.iso, wii.iso_error = b"", "ERR write error / disk full"
    ok, answer = gc_wii.send_iso("127.0.0.1", path, port=PORT)
    check(not ok and answer == "ERR write error / disk full", f"refused: {ok} {answer!r}")
    check(wii.iso == b"", "a refused upload changed nothing")
    wii.iso_error = ""

    # The Wii answers ERR before it has the image (it can't create the folder): the client shows that reason
    wii.iso_early_error = "ERR cannot create /games/ACAP_UPLOAD"
    ok, answer = gc_wii.send_iso("127.0.0.1", path, port=PORT)
    check(not ok and answer == "ERR cannot create /games/ACAP_UPLOAD", f"early ERR: {ok} {answer!r}")
    wii.iso_early_error = ""

    # A connection that announces more than it sends and closes: ERR, or the loader can no longer answer it
    answer = iso_talk(f"ISO {len(data) + 10}", data[:1000], half_close=True)
    check(answer == "" or answer.startswith("ERR"), f"short transfer: {answer!r}")
    check(wii.iso == b"", "a short transfer changed nothing")
    # A size the loader cannot use
    check(iso_talk("ISO 0").startswith("ERR"), "zero size")
    check(iso_talk("ISO x").startswith("ERR"), "not a number")
    check(iso_talk("ISO").startswith("ERR"), "no size at all")

    # The loader's own side over a real gc_wii client: bad greeting is refused (nothing is sent)
    ok, answer = gc_wii.send_iso("127.0.0.1", path, port=PORT + 5)
    check(not ok and answer, f"no loader on that port: {answer!r}")


async def check_iso_command(wii, tmp):
    print("== /wii_iso end to end (command -> send_iso -> fake Wii)")
    path = os.path.join(tmp, "test image.iso")  # a space: the command takes the path as it is (mark_raw)
    data = bytes(range(256)) * 256  # 64 KB
    with open(path, "wb") as f:
        f.write(data)
    g = gc_client
    ctx = g.ACGCContext(None, None)
    proc = g.ACGCCommandProcessor(ctx)
    out = []
    proc.output = out.append
    g.save_gsettings({g.WII_ADDRESS_KEY: "127.0.0.1"})
    real = gc_wii.send_iso
    gc_wii.send_iso = functools.partial(real, port=PORT)
    wii.iso = b""
    ctx.loop = asyncio.get_running_loop()
    try:
        proc(f"/wii_iso {path}")
        for _ in range(100):  # the command runs its coroutine on ctx.loop
            if any("The Wii has the disc image" in line or "didn't take" in line for line in out):
                break
            await asyncio.sleep(0.05)
    finally:
        gc_wii.send_iso = real
        g.save_gsettings({g.WII_ADDRESS_KEY: ""})
    check(any(line.startswith("Sending 0.1 MB to the Wii at 127.0.0.1") for line in out), f"start line: {out}")
    check(any(line.strip().startswith("Wii image 100%") for line in out), f"progress line: {out}")
    check(any("The Wii has the disc image" in line for line in out), f"answer line: {out}")
    check(wii.iso == data, f"the Wii got the bytes: {len(wii.iso)} of {len(data)}")


def main():
    tmp = tempfile.mkdtemp()
    gc_client.user_file = lambda name: os.path.join(tmp, name)  # not the user's settings / log files
    import logging
    logging.getLogger("Client").setLevel(logging.ERROR)
    check_names()
    wii = FakeWii()
    asyncio.run(check_client(wii))
    asyncio.run(check_command())
    check_iso(wii, tmp)
    asyncio.run(check_iso_command(wii, tmp))
    check_kernel()
    print("wii_check: " + ("OK" if fails == 0 else f"{fails} FAILED"))
    sys.exit(1 if fails else 0)


main()
