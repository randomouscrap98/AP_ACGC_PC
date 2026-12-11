#!/usr/bin/env python3
# Universal Tracker, the real thing: needs UT installed as ignore/Archipelago/worlds/tracker (gitignored clone; see
# research/universal_tracker.md). For each yaml in yamls/ (or the given paths): generates a seed with AP's
# Generate + Main, hands its slot_data (json round trip, as the server sends it) to UT's TrackerCore, then walks the
# seed sphere by sphere like UT's own fuzzer_hook.py: UT's in-logic locations must be exactly each sphere.
# Run with run_ut_real.sh (Archipelago venv, cwd = ignore/Archipelago).
import json
import logging
import os
import shutil
import sys
import tempfile
import zipfile

sys.path.insert(0, os.getcwd())  # Archipelago clone
import ModuleUpdate  # noqa: F401,E402
from BaseClasses import ItemClassification  # noqa: E402
from Generate import main as generate_main, mystery_argparse  # noqa: E402
from Main import main as main_main  # noqa: E402
from MultiServer import Context  # noqa: E402
from NetUtils import NetworkItem  # noqa: E402
from worlds.tracker import DeferredEntranceMode, TrackerCore  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
logger = logging.getLogger("check_ut_real")


def generate(yaml_path: str, out: str):
    players = os.path.join(out, "players")
    os.makedirs(players)
    shutil.copy(yaml_path, players)
    args = mystery_argparse([])
    args.player_files_path = players
    args.outputpath = out
    args.multi = 1
    erargs, seed = generate_main(args)
    mw = main_main(erargs, seed)
    with zipfile.ZipFile(os.path.join(out, f"AP_{mw.seed_name}.zip")) as zf:
        data = zf.read(next(f for f in zf.namelist() if f.endswith(".archipelago")))
    slot_data = json.loads(json.dumps(Context.decompress(data)["slot_data"][1]))
    return mw, slot_data


def check(mw, slot_data) -> str | None:
    # Returns an error, None when UT matched every sphere
    core = TrackerCore.TrackerCore(logger, False, False)
    core.enforce_deferred_connections = DeferredEntranceMode.disabled
    core.set_slot_params(mw.worlds[1].game, 1, mw.player_name[1], 1)
    core.initalize_tracker_core(mw.worlds[1].__class__, slot_data)
    if core.multiworld is None:
        return f"UT didn't generate: {core.gen_error}"
    remaining = [loc.address for loc in mw.worlds[1].get_locations() if loc.address is not None]
    inventory = [NetworkItem(item.code, -2, item.player, item.classification)
                 for item in mw.precollected_items[1] if item.code is not None]
    for number, sphere in enumerate(mw.get_sendable_spheres()):
        current = {loc.name: loc for loc in sphere if loc.address is not None}
        if not current:
            return None
        core.set_missing_locations(set(remaining))
        core.set_items_received(inventory)
        in_logic = set(core.updateTracker().in_logic_locations)
        if in_logic != set(current):
            missing = sorted(set(current) - in_logic)[:5]
            extra = sorted(in_logic - set(current))[:5]
            return f"sphere {number}: UT misses {missing}, UT extra {extra}"
        for loc in current.values():
            item = loc.item
            inventory.append(NetworkItem(item.code, loc.address, item.player, item.classification))
            remaining.remove(loc.address)
    return None


def main():
    paths = sys.argv[1:] or sorted(os.path.join(HERE, "yamls", f) for f in os.listdir(os.path.join(HERE, "yamls")))
    failed = 0
    for path in paths:
        with tempfile.TemporaryDirectory() as out:
            mw, slot_data = generate(path, out)
            error = check(mw, slot_data)
        print(f"FAIL {os.path.basename(path)}: {error}" if error else f"ok   {os.path.basename(path)}", flush=True)
        failed += error is not None
    print(f"== {failed} real UT check(s) failed")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
