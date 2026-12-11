#!/usr/bin/env python3
# Universal Tracker regeneration: for each yaml in yamls/ (or the given paths), generates a seed, then regenerates
# it the way UT does (re_gen_passthrough = slot_data, only generate_early..generate_basic) with a different seed and
# WRONG options (empty, and the next yaml's), and checks the regenerated world matches: locations, item pool,
# classifications, and what is reachable / the goal for random sets of received items.
# Run with run.sh (Archipelago venv, cwd = ignore/Archipelago).
import glob
import os
import random
import sys
from collections import Counter

import yaml

sys.path.insert(0, os.getcwd())  # Archipelago clone
import ModuleUpdate  # noqa: F401,E402  (AP's import order: settings before worlds)
from BaseClasses import CollectionState, ItemClassification  # noqa: E402
from Fill import distribute_items_restrictive  # noqa: E402
from test.general import setup_multiworld  # noqa: E402
from worlds.AutoWorld import call_all  # noqa: E402
from worlds.animal_crossing.world import AnimalCrossingWorld  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
# The player docs' example yamls (docs/example_yamls) run with the test yamls, so they stay valid
EXAMPLE_YAMLS = sorted(glob.glob(os.path.join(HERE, "../../docs/example_yamls/*.yaml")))
UT_STEPS = ("generate_early", "create_regions", "create_items", "set_rules", "connect_entrances", "generate_basic")
SAMPLES = 40  # random received-item sets per pair


def load_options(path: str) -> dict:
    with open(path) as f:
        return yaml.safe_load(f).get("Animal Crossing") or {}


def generate(options: dict, seed: int):
    random.seed(seed)  # "random" option values
    mw = setup_multiworld(AnimalCrossingWorld, seed=seed, options=options)
    distribute_items_restrictive(mw)
    call_all(mw, "post_fill")
    return mw


def regenerate(slot_data: dict, options: dict, seed: int):
    random.seed(seed)
    mw = setup_multiworld(AnimalCrossingWorld, steps=(), seed=seed, options=options)
    mw.generation_is_fake = True
    mw.re_gen_passthrough = {AnimalCrossingWorld.game: AnimalCrossingWorld.interpret_slot_data(slot_data)}
    for step in UT_STEPS:
        call_all(mw, step)
    return mw


def pool(mw) -> Counter:
    # Non-filler items with their classification (filler names are random rolls; UT doesn't care about them)
    return Counter((item.name, item.classification) for item in mw.itempool
                   if item.classification != ItemClassification.filler)


def reachable(mw, names: list[str]) -> tuple[frozenset, bool]:
    state = CollectionState(mw)
    world = mw.worlds[1]
    for name in names:
        state.collect(world.create_item(name), True)
    locations = frozenset(loc.name for loc in mw.get_locations(1) if loc.can_reach(state))
    return locations, mw.completion_condition[1](state)


def compare(real, regen) -> list[str]:
    errors = []
    a, b = real.worlds[1], regen.worlds[1]
    if {loc.name for loc in real.get_locations(1)} != {loc.name for loc in regen.get_locations(1)}:
        errors.append("location names differ")
    if pool(real) != pool(regen):
        diff = (pool(real) - pool(regen)) + (pool(regen) - pool(real))
        errors.append(f"item pool differs: {sorted(diff.items())[:5]}")
    for attr in ("museum_progression", "museum_goal_count", "catalog_pools", "catalog_goal_count", "loan_checks",
                 "starting_tool"):
        if getattr(a, attr) != getattr(b, attr):
            errors.append(f"{attr} differs")
    # Received items: random subsets of the real pool's progression items (UT counts only those)
    progression = [item.name for item in real.itempool if item.advancement]
    progression += [item.name for item in real.precollected_items[1]]
    rng = random.Random(1)
    for i in range(SAMPLES):
        names = [n for n in progression if rng.random() < i / SAMPLES] if i else []
        if reachable(real, names) != reachable(regen, names):
            errors.append(f"reachability differs with {len(names)} items")
            break
    if reachable(real, progression) != reachable(regen, progression):
        errors.append("reachability differs with every item")
    return errors


def check_seed_tables() -> int:
    # The pass / fossil tables come from the seed (slot_data), not the apworld's constants: a seed keeps its
    # meaning if a later apworld changes them. Change entries in a real seed's slot_data, regenerate, check the rules.
    from worlds.animal_crossing import museumsanity
    options = {"museumsanity": True, "bug_checks": "journal", "fish_checks": "journal", "fossil_checks": "instant",
               "bug_availability": "progressive", "fish_availability": "progressive",
               "fossil_availability": "progressive", "timesanity": False, "tools_in_pool": False}
    real = generate(options, seed=77)
    slot_data = real.worlds[1].fill_slot_data()
    bugs = [name for name, _ in museumsanity.BUGS]
    fish = [name for name, _ in museumsanity.FISH]
    spider, carp, tricera = bugs.index("spider"), fish.index("crucian carp"), 0
    if (slot_data["bug_passes"][spider], slot_data["fossil_series"][tricera]) != (0, 0) or \
            [carp, ""] not in slot_data["fish_passes"][1]:
        print("FAIL seed tables: unexpected 0.5.0 entries (spider Tree Bugs, crucian carp Medium River, tricera)")
        return 1
    slot_data["bug_passes"][spider] = 3     # Tree Bugs -> Ground Bugs
    slot_data["fish_passes"][1].remove([carp, ""])  # Medium River Fish -> Large River Fish
    slot_data["fish_passes"][2].append([carp, ""])
    slot_data["fossil_series"][tricera] = 7  # Tricera Fossils -> Single Fossils
    regen = regenerate(slot_data, options, seed=78)
    world = regen.worlds[1]
    progression = [item.name for item in real.itempool if item.advancement]
    progression += [item.name for item in real.precollected_items[1]]
    cases = [("Catch spider", "Ground Bugs", "Tree Bugs"),
             ("Catch crucian carp", "Large River Fish", "Medium River Fish"),
             (museumsanity.museum_find_name(museumsanity.MUSEUM_FOSSIL, museumsanity.FOSSILS[tricera]),
              "Single Fossils", "Tricera Fossils")]
    failed = 0
    for location, needed, old in cases:
        without_needed, _ = reachable(regen, [n for n in progression if n != needed])
        without_old, _ = reachable(regen, [n for n in progression if n != old])
        if location in without_needed or location not in without_old:
            failed += 1
            print(f"FAIL seed tables: {location} should need {needed} (the seed's table), not {old}")
    print("ok   seed tables (UT reads them from slot_data)" if not failed else "")
    return failed


def main():
    paths = sys.argv[1:] or sorted(os.path.join(HERE, "yamls", f) for f in os.listdir(os.path.join(HERE, "yamls"))) + EXAMPLE_YAMLS
    all_options = [load_options(p) for p in paths]
    failed = 0
    for i, path in enumerate(paths):
        real = generate(all_options[i], seed=1000 + i)
        slot_data = real.worlds[1].fill_slot_data()
        wrong = [("empty yaml", {}), ("next yaml", all_options[(i + 1) % len(paths)])]
        ok = True
        for label, options in wrong:
            errors = compare(real, regenerate(slot_data, options, seed=5000 + i))
            if errors:
                failed += 1
                ok = False
                print(f"FAIL {os.path.basename(path)} ({label}): " + "; ".join(errors))
        if ok:
            print(f"ok   {os.path.basename(path)}")
    failed += check_seed_tables()
    print(f"== {failed} UT regen(s) failed")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
