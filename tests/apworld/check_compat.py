#!/usr/bin/env python3
# Backwards compat, apworld side (tests/compat/<release>/, written by compat/freeze.sh):
#   every frozen item / location name still exists with the same id;
#   every frozen yaml still loads (only known option keys, and option setup + the generation steps up to the fill
#   pass; no fill, so it stays cheap as releases pile up).
# Real generation only warns about an unknown option key and ignores it, so a removed or renamed option would be
# silently dropped: here it's an error.
# Bump reminder: if the newest frozen release has the current SLOT_DATA_VERSION, the apworld can't have new item /
# location ids or slot_data keys since then, nor changed values (choices, range bounds, set keys) of an option whose
# key is in slot_data: an old client would read a new value as out of range and fall back to the default (bump
# SLOT_DATA_VERSION once per release; reference.md "Versions").
# Upgrade steps (slot_data_upgrades.json): the shared unit cases (slot_data_upgrade_cases.json, also run by
# test_ap_slotdata.cpp); every frozen blob upgrades to the same json as the client's upgrade
# (out/upgraded/<release>/, written by test_compat_slotdata.cpp); after the upgrade, every slot_data key the apworld
# sends today exists in some frozen blob of each release (a new key needs an "added" step).
import json
import os
import sys

import yaml

sys.path.insert(0, os.getcwd())  # Archipelago clone
import ModuleUpdate  # noqa: F401,E402  (AP's import order: settings before worlds)
from Options import CommonOptions, PerGameCommonOptions  # noqa: E402
from test.general import setup_multiworld  # noqa: E402
from worlds.animal_crossing import slot_data_upgrade  # noqa: E402
from worlds.animal_crossing.world import (AnimalCrossingWorld, ITEM_NAME_TO_ID,  # noqa: E402
                                          LOCATION_NAME_TO_ID, SLOT_DATA_VERSION)

TESTS = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
OUT = os.path.normpath(os.path.join(TESTS, "../ignore/out/tests/out"))  # run.sh scratch (ignore/out/tests/out)
COMPAT = os.path.join(TESTS, "compat")
sys.path.insert(0, COMPAT)
from option_values import option_values  # noqa: E402
OPTION_KEYS = (set(AnimalCrossingWorld.options_dataclass.type_hints) | set(PerGameCommonOptions.type_hints)
               | set(CommonOptions.type_hints))


def check_ids(release: str, path: str) -> int:
    with open(path) as f:
        frozen = json.load(f)
    fails = 0
    for kind, current in (("items", ITEM_NAME_TO_ID), ("locations", LOCATION_NAME_TO_ID)):
        for name, id_ in frozen[kind].items():
            if current.get(name) != id_:
                fails += 1
                if fails <= 10:
                    print(f"  FAIL {release} {kind}: {name!r} was {id_:#x}, now {current.get(name)!r}")
    return fails


def frozen_slot_data(release_dir: str) -> list[dict]:
    folder = os.path.join(release_dir, "slot_data")
    out = []
    for name in sorted(os.listdir(folder)):
        with open(os.path.join(folder, name)) as f:
            out.append(json.load(f))
    return out


# slot_data keys only Universal Tracker reads (logic-only options): new ones need no slot_data_version bump
UT_ONLY_KEYS = {"fossil_loans", "extra_bells", "fruit_filler"}


def check_bump(release: str, release_dir: str, keys_now: set) -> int:
    frozen = frozen_slot_data(release_dir)
    versions = {sd.get("slot_data_version", 1) for sd in frozen}
    if versions != {SLOT_DATA_VERSION}:
        return 0  # bumped since (or older format): nothing to remind
    with open(os.path.join(release_dir, "ids.json")) as f:
        ids = json.load(f)
    new = [f"item {n!r}" for n in sorted(set(ITEM_NAME_TO_ID) - set(ids["items"]))]
    new += [f"location {n!r}" for n in sorted(set(LOCATION_NAME_TO_ID) - set(ids["locations"]))]
    new += [f"slot_data key {k!r}" for k in sorted(keys_now - set().union(*frozen) - UT_ONLY_KEYS)]
    values_path = os.path.join(release_dir, "option_values.json")
    if os.path.exists(values_path):
        with open(values_path) as f:
            old_values = json.load(f)
        now = option_values(AnimalCrossingWorld.options_dataclass)
        client_keys = set().union(*frozen) - UT_ONLY_KEYS
        new += [f"values of option {k!r} ({old_values[k]} -> {now.get(k)})" for k in sorted(old_values)
                if k in client_keys and now.get(k) != old_values[k]]
    for what in new[:10]:
        print(f"  FAIL new {what} since {release} (still slot_data_version {SLOT_DATA_VERSION}): bump it")
    return len(new)


def check_upgrade_cases() -> int:
    with open(os.path.join(TESTS, "slot_data_upgrade_cases.json")) as f:
        cases = json.load(f)["cases"]
    fails = 0
    for c in cases:
        got = slot_data_upgrade.apply(c["in"], c["steps"], c["current"])
        if c["out"] is None:
            got = None if got.get("slot_data_version", 1) > c["current"] else got
        if got != c["out"]:
            fails += 1
            print(f"  FAIL upgrade case {c['name']!r}: got {got}, want {c['out']}")
    return fails


def check_upgrades(release: str, release_dir: str, keys_now: set) -> int:
    fails = 0
    folder = os.path.join(release_dir, "slot_data")
    c_dir = os.path.join(OUT, "upgraded", release)
    upgraded = []
    for name in sorted(os.listdir(folder)):
        with open(os.path.join(folder, name)) as f:
            sd = slot_data_upgrade.upgrade(json.load(f), SLOT_DATA_VERSION)
        upgraded.append(sd)
        if not os.path.isdir(c_dir):
            continue
        with open(os.path.join(c_dir, name)) as f:
            c_sd = json.load(f)
        if sd != c_sd:
            fails += 1
            diff = sorted(k for k in set(sd) | set(c_sd) if sd.get(k) != c_sd.get(k))
            print(f"  FAIL {release}/{name}: Python and client upgrade differ in {diff[:10]}")
    if not os.path.isdir(c_dir):
        print(f"  (no {c_dir}: run test_compat_slotdata first to compare with the client's upgrade)")
    missing = sorted(keys_now - set().union(*upgraded))
    for key in missing:
        print(f"  FAIL slot_data key {key!r} is new since {release}: add an \"added\" step (slot_data_upgrades.json)")
    return fails + len(missing)


def check_yaml(release: str, path: str, keys_now: set) -> int:
    with open(path) as f:
        options = (yaml.safe_load(f) or {}).get("Animal Crossing") or {}
    name = f"{release}/{os.path.basename(path)}"
    unknown = sorted(set(options) - OPTION_KEYS)
    if unknown:
        print(f"  FAIL {name}: unknown option keys {unknown}")
        return 1
    try:
        mw = setup_multiworld(AnimalCrossingWorld, seed=1, options=options)
        keys_now.update(mw.worlds[1].fill_slot_data())
    except Exception as e:
        print(f"  FAIL {name}: {type(e).__name__}: {e}")
        return 1
    return 0


def main() -> int:
    fails = 0
    releases = sorted((r for r in os.listdir(COMPAT) if os.path.isfile(os.path.join(COMPAT, r, "ids.json"))),
                      key=lambda r: tuple(int(n) for n in r.split(".")))
    keys_now = set()  # slot_data keys the current apworld sends for the frozen yamls
    for release in releases:
        fails += check_ids(release, os.path.join(COMPAT, release, "ids.json"))
        yamls = sorted(os.listdir(os.path.join(COMPAT, release, "yamls")))
        for y in yamls:
            fails += check_yaml(release, os.path.join(COMPAT, release, "yamls", y), keys_now)
        print(f"== compat {release}: ids + {len(yamls)} yamls")
    fails += check_upgrade_cases()
    for release in releases:
        fails += check_upgrades(release, os.path.join(COMPAT, release), keys_now)
    if releases:
        fails += check_bump(releases[-1], os.path.join(COMPAT, releases[-1]), keys_now)
    if not releases:
        print("  FAIL no frozen releases in tests/compat/")
        fails += 1
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
