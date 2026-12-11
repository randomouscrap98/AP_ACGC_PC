#!/usr/bin/env python3
# gc_client.py's DeathLink side without a game or server (fast check of ACGCContext.sync_death_req /
# on_deathlink and Mailbox.push_deaths): a fake mailbox that records writes and answers reads, a fake send_death
# and a fake server. Runs in the Archipelago venv with cwd = ignore/Archipelago (like gc/check_client_hints.py).
# Run: ignore/pi-scratch/run_gc_death.sh (or: python gc/check_client_death.py from the venv)
import asyncio
import os
import sys

sys.path.insert(0, os.getcwd())  # Archipelago clone
import ModuleUpdate  # noqa: F401,E402  (AP's import order)
from worlds.animal_crossing import gc_client  # noqa: E402

fails = 0


def check(cond, what):
    global fails
    print(("  ok   " if cond else "  FAIL ") + what)
    if not cond:
        fails += 1


class FakeRAM:
    # Just enough of a RAM bridge for Mailbox (writes recorded, reads zeroes unless set)
    def __init__(self):
        self.reads = {}   # offset -> bytes
        self.writes = {}  # offset -> bytes (the last write to it)

    def read(self, addr, size):
        return self.reads.get(addr, b"\0" * size)

    def write(self, addr, data):
        self.writes[addr] = bytes(data)


class FakeMailbox:
    # ACGCContext.sync_death_req's side: the cause text (read) and the header fields written
    def __init__(self, cause=""):
        self.cause = cause
        self.reads = []   # (offset, size)
        self.written = {}

    def read_text(self, offset, size):
        self.reads.append((offset, size))
        return self.cause

    def put(self, field, value, signed=False):
        self.written[field] = value


def header(**fields):
    # A mailbox header as read_header() returns it (HEADER_WORDS u32s)
    h = [0] * gc_client.HEADER_WORDS
    for name, value in fields.items():
        h[getattr(gc_client, "H_" + name.upper())] = value
    return tuple(h)


def make_ctx(slot_data=None, mbox=None, dead_link=True):
    ctx = gc_client.ACGCContext(None, None)
    ctx.slot, ctx.team = 1, 0
    ctx.slot_data = {"death_link": dead_link} if slot_data is None else slot_data
    ctx.mbox = mbox
    ctx.sent = []
    ctx.tasks = []

    def run_soon(coro):
        ctx.tasks.append(coro)

    ctx.run_soon = run_soon

    def send_death(text=""):
        # run_soon(self.send_death(...)): the call runs now, what it returns is what run_soon sees
        ctx.sent.append(text)

    ctx.send_death = send_death
    return ctx


def send(ctx, m, h, connected=True):
    ctx.sent = []
    ctx.sync_death_req(m, h, connected)
    return ctx.sent


async def test_send():
    # A death_req change: one death, the cause from the mailbox
    ctx = make_ctx()
    m = FakeMailbox("Alice was stung by a bee")
    check(send(ctx, m, header(death_req=0)) == [], "death_req 0 = no request")
    check(send(ctx, m, header(death_req=1, death_req_off=1000, death_req_len=64))
          == ["Alice was stung by a bee"], "death_req 1 sends the cause")
    check(m.reads and m.reads[-1] == (1000, 64), "the cause is read with the header's offset and length")
    check(send(ctx, m, header(death_req=1)) == [], "the same death_req again sends nothing")
    check(send(ctx, m, header(death_req=2)) == ["Alice was stung by a bee"], "the next one is sent")
    check(send(ctx, m, header(death_req=3)) == ["Alice was stung by a bee"], "every further one too (3)")

    # Two deaths between two reads: one send is fine (the latest cause)
    ctx = make_ctx()
    m = FakeMailbox("Bob drowned")
    send(ctx, m, header(death_req=1))
    check(send(ctx, m, header(death_req=3)) == ["Bob drowned"], "a jump of 2 sends one death")

    # The game restarted: the counter went back (or is 0 again): nothing sent, the new run counts from there
    ctx = make_ctx()
    m = FakeMailbox("Alice was stung by a bee")
    send(ctx, m, header(death_req=5))
    check(send(ctx, m, header(death_req=2)) == [], "restart (5 -> 2): no send")
    check(ctx.death_seen_req == 2, "the client starts over from the mailbox's 2")
    check(send(ctx, m, header(death_req=3)) == ["Alice was stung by a bee"], "then sends again (2 -> 3)")
    check(send(ctx, m, header(death_req=0)) == [], "0 again (restart): no send")

    # No server connection: dropped, and not sent later when the slot is back
    ctx = make_ctx()
    m = FakeMailbox("Alice was stung by a bee")
    check(send(ctx, m, header(death_req=1), connected=False) == [], "not connected: no send")
    check(send(ctx, m, header(death_req=1), connected=True) == [], "connected again: still nothing (no resend)")
    check(ctx.death_seen_req == 1, "the request counts as handled")

    # death_link off in slot_data: nothing is sent either
    ctx = make_ctx(dead_link=False)
    m = FakeMailbox("Alice was stung by a bee")
    check(send(ctx, m, header(death_req=1)) == [], "death_link off: no send")
    check(not m.reads, "and the cause text isn't read")


async def test_tag():
    # Connected: the DeathLink tag follows slot_data (CommonClient's update_death_link)
    calls = []

    def make(dead_link):
        ctx = make_ctx(dead_link=dead_link)
        ctx.scouts = []

        async def update_death_link(on):
            calls.append(on)

        async def send_msgs(msgs):
            return None

        ctx.update_death_link = update_death_link
        ctx.send_msgs = send_msgs
        ctx.run_soon = lambda coro: ctx.scouts.append(coro)
        return ctx

    ctx = make(True)
    ctx.on_package("Connected", {"slot_data": {"death_link": True}})
    for coro in ctx.scouts:
        await coro
    check(calls == [True], "Connected with death_link: the tag goes on")

    calls.clear()
    ctx = make(False)
    ctx.on_package("Connected", {"slot_data": {"death_link": False}})
    for coro in ctx.scouts:
        await coro
    check(calls == [False], "Connected without it: off")
    check(not gc_client.ACGCContext(None, None).death_link_on(), "no slot_data = off")


async def test_receive():
    # Received deaths go into the list the mailbox ring is filled from; without a game they are dropped
    ctx = make_ctx(mbox=object())
    ctx.player_names[1] = "Me"
    ctx.on_deathlink({"time": 1.0, "source": "Alice", "cause": "Alice was stung by a bee"})
    check(ctx.deaths == [("Alice", "Alice was stung by a bee")], "a received death waits for the mailbox")
    ctx.on_deathlink({"time": 2.0, "source": "Bob", "cause": "Bell\x01trap"})
    check(ctx.deaths[-1] == ("Bob", "Bell trap"), "control characters become spaces (toast text)")
    ctx.on_deathlink({"time": 3.0, "source": "Eve"})
    check(ctx.deaths[-1] == ("Eve", ""), "a death without a cause")

    ctx.mbox = None
    ctx.on_deathlink({"time": 4.0, "source": "Mallory", "cause": "x"})
    check(ctx.deaths[-1] != ("Mallory", "x") and len(ctx.deaths) == 3, "no game attached: dropped")

    # More than DEATHS_PENDING waiting: the oldest goes
    ctx = make_ctx(mbox=object())
    for i in range(gc_client.DEATHS_PENDING + 3):
        ctx.on_deathlink({"time": i, "source": f"P{i}", "cause": "x"})
    check(len(ctx.deaths) == gc_client.DEATHS_PENDING, f"{gc_client.DEATHS_PENDING} kept at most")
    check(ctx.deaths[-1][0] == f"P{gc_client.DEATHS_PENDING + 2}", "the newest is kept")


def make_mailbox(addr=0x81000000):
    ram = FakeRAM()
    h = list(header())
    h[gc_client.H_DEATH_OFF] = 0x1000
    h[gc_client.H_DEATH_MAX] = 4
    h[gc_client.H_DEATH_NAME_LEN] = gc_client.DEATH_NAME_LEN
    h[gc_client.H_DEATH_CAUSE_LEN] = gc_client.DEATH_CAUSE_LEN
    return gc_client.Mailbox(ram, addr, tuple(h)), ram


def entry(ram, addr, index):
    # What the game would read for ring entry `index`
    off = 0x1000 + index * gc_client.DEATH_SIZE
    data = ram.writes.get(addr + off, b"")
    name_len = gc_client.DEATH_NAME_LEN
    return (data.split(b"\0", 1)[0].decode(),
            data[name_len:].split(b"\0", 1)[0].decode())


def test_ring():
    # The ring: entries then death_head; a full ring overwrites the oldest
    m, ram = make_mailbox()
    addr = m.addr
    check(entry(ram, addr, 0) == ("", ""), "nothing written before a death")
    m.push_deaths([("Alice", "was stung by a bee"), ("Bob", "drowned")], 0)
    check(entry(ram, addr, 0) == ("Alice", "was stung by a bee"), "entry 0")
    check(entry(ram, addr, 1) == ("Bob", "drowned"), "entry 1")
    head = ram.writes[addr + gc_client.H_DEATH_HEAD * 4]
    check(head == b"\0\0\0\x02", f"death_head = 2 (got {head!r})")

    # 4 more into a ring of 4: the 2 old ones are written over (the game skips ahead by death_head - death_tail)
    m.push_deaths([(f"P{i}", "x") for i in range(4)], 2)
    check(entry(ram, addr, 0) == ("P2", "x"), "entry 0 overwritten by the 3rd new death")
    check(entry(ram, addr, 1) == ("P3", "x"), "entry 1 overwritten by the 4th")
    check(entry(ram, addr, 2) == ("P0", "x") and entry(ram, addr, 3) == ("P1", "x"), "entries 2, 3")
    head = ram.writes[addr + gc_client.H_DEATH_HEAD * 4]
    check(head == b"\0\0\0\x06", "death_head = 6 (the game skips to head - 4)")

    # Only the newest 4 of a longer list reach the ring
    m, ram = make_mailbox()
    m.push_deaths([(f"D{i}", "x") for i in range(6)], 0)
    check([entry(ram, m.addr, i)[0] for i in range(4)] == ["D2", "D3", "D4", "D5"], "the last 4 are kept")
    check(ram.writes[m.addr + gc_client.H_DEATH_HEAD * 4] == b"\0\0\0\x04", "death_head = 4 (only what fit)")

    # head wrapping (u32)
    m, ram = make_mailbox()
    m.push_deaths([("Wrap", "x")], 0xFFFFFFFF)
    check(entry(ram, m.addr, 3) == ("Wrap", "x"), "head 0xFFFFFFFF writes entry 3")
    check(ram.writes[m.addr + gc_client.H_DEATH_HEAD * 4] == b"\0\0\0\0", "then death_head wraps to 0")

    # Long text is cut to one byte less (zero-terminated)
    m, ram = make_mailbox()
    m.push_deaths([("N" * 40, "C" * 100)], 0)
    name, cause = entry(ram, m.addr, 0)
    check(name == "N" * 31 and cause == "C" * 63, "cut to name_len - 1 / cause_len - 1")

    # A received death goes through the list into the ring
    ctx = make_ctx(mbox=m)
    ctx.on_deathlink({"time": 1.0, "source": "Alice", "cause": "was stung by a bee"})
    m.push_deaths(ctx.deaths, 0)
    ctx.deaths.clear()
    check(entry(ram, m.addr, 0) == ("Alice", "was stung by a bee"), "on_deathlink -> push_deaths -> entry 0")


def test_read_text():
    # The game's cause text, zero-terminated and plain (sync_death_req's read)
    m, ram = make_mailbox()
    ram.reads[m.addr + 0x2000] = b"Alice was stung\0garbage" + b"\0" * 40
    check(m.read_text(0x2000, 64) == "Alice was stung", "read up to the zero")
    ram.reads[m.addr + 0x2000] = b"Bell\x01wind\0"
    check(m.read_text(0x2000, 64) == "Bell wind", "control characters to spaces")
    check(m.read_text(0x3000, 64) == "", "nothing written = empty")


async def run_checks():
    print("send (death_req -> send_death)")
    await test_send()
    print("receive (on_deathlink -> the ring)")
    await test_receive()
    print("tag (Connected -> update_death_link)")
    await test_tag()
    print("mailbox ring (push_deaths / read_text)")
    test_ring()
    test_read_text()
    sys.exit(1 if fails else 0)


asyncio.run(run_checks())
