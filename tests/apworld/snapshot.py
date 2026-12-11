#!/usr/bin/env python3
# Refactor safety net: writes one JSON per yaml x seed with everything generation decides (placements, item
# classifications, spheres, slot_data, generation errors) plus which locations and the goal are reachable for
# random item subsets (a direct check that rules didn't change). Run before and after a refactor, then diff:
#   source scripts/ap_env.sh; python ../../tests/apworld/snapshot.py OUT_DIR [yaml...]
#   diff -r BEFORE AFTER
# Same seeds -> same output means the refactor changed nothing generation can see.
import json
import os
import random
import sys

import yaml

sys.path.insert(0, os.getcwd())  # Archipelago clone
import ModuleUpdate  # noqa: F401,E402  (AP's import order: settings before worlds)
from BaseClasses import CollectionState  # noqa: E402
from Fill import distribute_items_restrictive  # noqa: E402
from test.general import setup_multiworld  # noqa: E402
from worlds.AutoWorld import call_all  # noqa: E402
from worlds.animal_crossing.world import AnimalCrossingWorld  # noqa: E402

SEEDS = int(os.environ.get("SEEDS", 4))
SUBSETS = 24  # random item subsets per seed for the reachability check
HERE = os.path.dirname(os.path.abspath(__file__))


def snapshot(options: dict, seed: int) -> dict:
    random.seed(seed)  # "random" option values (as check_spheres.py)
    try:
        mw = setup_multiworld(AnimalCrossingWorld, seed=seed, options=options)
        distribute_items_restrictive(mw)
        call_all(mw, "post_fill")
    except Exception as e:
        return {"error": f"{type(e).__name__}: {e}"}
    world = mw.worlds[1]
    out = {}
    out["placements"] = {loc.name: loc.item.name for loc in sorted(mw.get_locations(1), key=lambda l: l.name)}
    out["precollected"] = sorted(item.name for item in mw.precollected_items[1])
    out["classifications"] = {}
    for item in mw.itempool + mw.precollected_items[1]:
        out["classifications"][item.name] = int(item.classification)
    out["spheres"] = [sorted(loc.name for loc in sphere) for sphere in mw.get_spheres()]
    out["slot_data"] = world.fill_slot_data()
    # Reachability with random subsets of the pool (sorted by name, so pool order doesn't matter)
    rng = random.Random(seed)
    pool = sorted(mw.itempool, key=lambda i: (i.name, i.code))
    locations = sorted(mw.get_locations(1), key=lambda l: l.name)
    reach = []
    for _ in range(SUBSETS):
        p = rng.choice((0.05, 0.2, 0.4, 0.6, 0.9))
        state = CollectionState(mw)
        for item in pool:
            if rng.random() < p:
                state.collect(item, True)
        reach.append({
            "reachable": [loc.name for loc in locations if loc.can_reach(state)],
            "goal": mw.has_beaten_game(state, 1),
        })
    out["reach"] = reach
    return out


def main():
    out_dir = sys.argv[1]
    yamls = sys.argv[2:] or sorted(os.path.join(HERE, "yamls", f) for f in os.listdir(os.path.join(HERE, "yamls")))
    os.makedirs(out_dir, exist_ok=True)
    for path in yamls:
        with open(path) as f:
            options = (yaml.safe_load(f) or {}).get("Animal Crossing") or {}
        label = os.path.basename(path)[:-5]
        for seed in range(1, SEEDS + 1):
            with open(os.path.join(out_dir, f"{label}_{seed}.json"), "w") as f:
                json.dump(snapshot(options, seed), f, indent=1, sort_keys=True, default=str)
        print(f"  {label}")


if __name__ == "__main__":
    main()
