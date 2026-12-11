#!/usr/bin/env python3
# Python half of freeze.sh: writes compat/<release>/ with the current apworld:
#   yamls/<name>.yaml      the apworld test yamls that generate (the ones meant to fail are skipped)
#   slot_data/<name>.json  slot_data of seed 1 of each
#   ids.json               every item and location name -> id
#   option_values.json     every option's possible values (option_values.py)
# Run from the Archipelago clone with its venv (freeze.sh does).
import json
import os
import shutil
import sys

import yaml

sys.path.insert(0, os.getcwd())  # Archipelago clone
import ModuleUpdate  # noqa: F401,E402  (AP's import order: settings before worlds)
from Fill import distribute_items_restrictive  # noqa: E402
from test.general import setup_multiworld  # noqa: E402
from worlds.AutoWorld import call_all  # noqa: E402
from worlds.animal_crossing.world import (AnimalCrossingWorld, ITEM_NAME_TO_ID,  # noqa: E402
                                          LOCATION_NAME_TO_ID)

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from option_values import option_values  # noqa: E402
YAMLS = os.path.join(HERE, "..", "apworld", "yamls")


def main():
    out = os.path.join(HERE, sys.argv[1])
    os.makedirs(os.path.join(out, "yamls"))
    os.makedirs(os.path.join(out, "slot_data"))
    for name in sorted(os.listdir(YAMLS)):
        path = os.path.join(YAMLS, name)
        with open(path) as f:
            options = (yaml.safe_load(f) or {}).get("Animal Crossing") or {}
        try:
            mw = setup_multiworld(AnimalCrossingWorld, seed=1, options=options)
            distribute_items_restrictive(mw)
            call_all(mw, "post_fill")
            slot_data = mw.worlds[1].fill_slot_data()
        except Exception as e:
            print(f"  skip {name}: {type(e).__name__}")
            continue
        shutil.copy(path, os.path.join(out, "yamls", name))
        with open(os.path.join(out, "slot_data", name[:-5] + ".json"), "w") as f:
            json.dump(slot_data, f, indent=1, sort_keys=True)
        print(f"  {name}")
    with open(os.path.join(out, "ids.json"), "w") as f:
        json.dump({"items": ITEM_NAME_TO_ID, "locations": LOCATION_NAME_TO_ID}, f, indent=1, sort_keys=True,
                  ensure_ascii=False)
    with open(os.path.join(out, "option_values.json"), "w") as f:
        json.dump(option_values(AnimalCrossingWorld.options_dataclass), f, indent=1, sort_keys=True)


if __name__ == "__main__":
    main()
