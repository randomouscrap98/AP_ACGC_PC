# Read-only look at an AP slot: connects as a TextOnly client (never sends checks),
# prints checked / missing locations in an id range and received item counts.
# usage: uv run --with websockets ap_peek.py wss://host:port SLOT [first_hex last_hex]
import asyncio, json, ssl, sys, uuid
import websockets

async def main():
    url, slot = sys.argv[1], sys.argv[2]
    first = int(sys.argv[3], 16) if len(sys.argv) > 3 else 0
    last = int(sys.argv[4], 16) if len(sys.argv) > 4 else 1 << 62
    async with websockets.connect(url, max_size=None, ssl=ssl.create_default_context() if url.startswith("wss") else None) as ws:
        await ws.recv()  # RoomInfo
        await ws.send(json.dumps([{"cmd": "Connect", "password": "", "game": "", "name": slot,
            "uuid": str(uuid.uuid4()), "version": {"major": 0, "minor": 6, "build": 0, "class": "Version"},
            "items_handling": 0b111, "tags": ["TextOnly", "Tracker"], "slot_data": False}]))
        connected = None
        items = []
        while connected is None or not items:
            for p in json.loads(await ws.recv()):
                if p["cmd"] == "Connected":
                    connected = p
                elif p["cmd"] == "ConnectionRefused":
                    sys.exit(f"refused: {p}")
                elif p["cmd"] == "ReceivedItems":
                    items += p["items"]
            if connected is not None and not items:
                try:
                    for p in json.loads(await asyncio.wait_for(ws.recv(), 5)):
                        if p["cmd"] == "ReceivedItems":
                            items += p["items"]
                except asyncio.TimeoutError:
                    break
        rng = lambda ids: sorted(i for i in ids if first <= i <= last)
        print("checked:", [hex(i) for i in rng(connected["checked_locations"])])
        print("missing:", [hex(i) for i in rng(connected["missing_locations"])])
        counts = {}
        for it in items:
            counts[it["item"]] = counts.get(it["item"], 0) + 1
        print("items:", {hex(k): v for k, v in sorted(counts.items())})

asyncio.run(main())
