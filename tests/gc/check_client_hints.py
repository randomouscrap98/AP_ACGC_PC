#!/usr/bin/env python3
# gc_client.py's beach hint side without a game or server (fast check of ACGCContext.sync_hints): a fake mailbox
# that only records writes, a hint list set by hand, and a fake send_msgs. Runs in the Archipelago venv with cwd =
# ignore/Archipelago (like tests/gc/check_slotdata.py).
# Run: ignore/pi-beach-hints-gc/check_client_hints.sh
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


class FakeMailbox:
    def __init__(self):
        self.written = {}   # header field index -> value
        self.hint = None    # the three names

    def put(self, field, value, signed=False):
        self.written[field] = value

    def put_hint(self, player, item, location):
        self.hint = (player, item, location)


class FakeNames:
    # Names.NameLookupDict stand-in
    def lookup_in_slot(self, code, slot=None):
        return {66306: "Large Bell Credit", 66307: "Small Bell Credit",
                65537: "Starting Loan 1", 65538: "Starting Loan 2", 65539: "Starting Loan 3",
                65540: "Starting Loan 4"}.get(code, f"Unknown (ID: {code})")


def make(missing=(65537, 65538, 65539, 65540), hints=(), slot=1):
    ctx = gc_client.ACGCContext(None, None)
    ctx.slot, ctx.team = slot, 0
    ctx.missing_locations = set(missing)
    ctx.stored_data = {f"_read_hints_0_{slot}": list(hints)}
    ctx.player_names = {1: "Beach10", 2: "OtherPlayer"}
    ctx.item_names = ctx.location_names = FakeNames()
    ctx.scouts = []
    ctx.send_msgs = lambda msgs: msgs  # run_soon hands the coroutine's result on
    ctx.run_soon = lambda coro: ctx.scouts.append(coro)
    return ctx


def run(ctx, request):
    m = FakeMailbox()
    h = [0] * gc_client.HEADER_WORDS
    h[gc_client.H_HINT_REQ] = request
    ctx.sync_hints(m, h)
    return m


def main():
    asyncio.run(run_checks())


async def run_checks():
    # eligible count = missing minus hinted with us as the finder (someone else's hint doesn't count)
    w = make(hints=[{"location": 65537, "finding_player": 2, "receiving_player": 1, "item": 66306},
                    {"location": 65538, "finding_player": 1, "receiving_player": 2, "item": 66307}])
    m = run(w, request=0)
    check(m.written.get(gc_client.H_HINT_ELIGIBLE) == 3, "eligible 4 missing - 1 hinted by us = 3")

    # a request: pick one of the eligible ones, scout it as a hint, no answer yet
    w = make()
    m = run(w, request=1)
    check(len(w.scouts) == 1 and w.scouts[0][0]["cmd"] == "LocationScouts", "request 1 scouted")
    check(w.scouts and w.scouts[0][0]["create_as_hint"] == 2, "create_as_hint=2 (a real server hint)")
    check(w.scouts and w.scouts[0][0]["locations"] in ([65537], [65538], [65539], [65540]), "scouted an eligible location")
    check(gc_client.H_HINT_REQ_DONE not in m.written, "no answer before the hint list has it")

    # the hint shows up in the server's list: names + hint_req_done
    location = w.scouts[0][0]["locations"][0]
    hint = {"receiving_player": 1, "finding_player": 1, "item": 66306, "location": location}
    w.stored_data["_read_hints_0_1"] = [hint]
    want = ("Beach10", "Large Bell Credit", f"Starting Loan {location - 65536}")
    m = run(w, request=1)
    check(m.hint == want, f"answer names {m.hint}")
    check(m.written.get(gc_client.H_HINT_REQ_DONE) == 1, "hint_req_done = the request")

    # the same request again: done, nothing scouted twice or answered twice
    w.scouts.clear()
    m = run(w, request=1)
    check(m.hint is None and not w.scouts, "a handled request isn't handled again")
    check(not w.scouts, "no second scout for the same request")

    # nothing eligible: answered with empty names
    w = make(missing=(), hints=())
    m = run(w, request=2)
    check(m.hint == ("", "", "") and m.written.get(gc_client.H_HINT_REQ_DONE) == 2, "no eligible left: empty answer")
    check(m.written.get(gc_client.H_HINT_ELIGIBLE) == 0, "eligible 0 written")

    # a scout whose hint never arrives (sent as the connection dropped): the game gives up and asks again, and the
    # client must drop the old one and answer the new request
    w = make()
    run(w, request=3)
    w.scouts.clear()
    m = run(w, request=4)
    check(len(w.scouts) == 1, "a stuck scout is dropped when the game asks again (new request scouted)")
    location = w.scouts[0][0]["locations"][0] if w.scouts else 0
    w.stored_data["_read_hints_0_1"] = [{"receiving_player": 1, "finding_player": 1, "item": 66306,
                                         "location": location}]
    m = run(w, request=4)
    check(m.written.get(gc_client.H_HINT_REQ_DONE) == 4, "the new request is answered")

    # hint_req 0 = the game asked nothing since it started
    w = make()
    m = run(w, request=0)
    check(not w.scouts, "hint_req 0 = no request")

    sys.exit(1 if fails else 0)


main()
