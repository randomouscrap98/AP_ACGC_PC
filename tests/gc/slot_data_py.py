#!/usr/bin/env python3
# The Python half of test_pc_ap_slotdata_parse (run.sh runs it before the test): for every slot_data fixture it
# does what gc_client.py does for the GC game, slot_data_upgrade.upgrade + json.dumps(separators=(",", ":")),
# into out/sd_py/<fixture>; a fixture the client refuses (newer apworld / too large) gets sd_py/<fixture>.refused
# with the status text, and manifest.txt lists all of them ("<fixture> sent|refused"). The C++ test reads those,
# applies the C parser, and requires the same JSON and the same struct bytes as the C++ path (ap_slotdata_upgrade
# + dump).
# Runs in the Archipelago venv with cwd = ignore/Archipelago.
import json
import logging
import os
import sys

OUT = sys.argv[1]
HERE = os.path.dirname(os.path.abspath(__file__))  # tests/gc
TESTS = os.path.dirname(HERE)  # tests
sys.path.insert(0, os.getcwd())  # Archipelago clone
import ModuleUpdate  # noqa: F401,E402  (AP's import order)
from worlds.animal_crossing import gc_client  # noqa: E402

logging.getLogger("Client").setLevel(logging.CRITICAL)  # bad_values.json warns a lot, as it should

DST = os.path.join(OUT, "sd_py")


def sources():
    # The same fixtures the C++ test's predecessor compared, in a stable order
    for rel in sorted(os.listdir(os.path.join(TESTS, "compat"))):
        d = os.path.join(TESTS, "compat", rel, "slot_data")
        if os.path.isdir(d):
            for f in sorted(os.listdir(d)):
                yield "compat/%s/slot_data/%s" % (rel, f), os.path.join(d, f)
    for f in sorted(os.listdir(os.path.join(HERE, "slotdata_cases"))):
        yield "gc/slotdata_cases/" + f, os.path.join(HERE, "slotdata_cases", f)
    # TESTS/../apclient = the repo's apclient/
    yield "offline_example.json", os.path.join(TESTS, "..", "apclient", "offline_example.json")


def main() -> int:
    os.makedirs(DST, exist_ok=True)
    manifest = []
    sent = refused = longest = 0
    for name, path in sources():
        with open(path, encoding="utf-8") as f:
            data = json.load(f)
        out = os.path.join(DST, name)
        os.makedirs(os.path.dirname(out) or ".", exist_ok=True)
        try:
            text = gc_client.slotdata_json(data)
        except ValueError as e:
            with open(out + ".refused", "w", encoding="utf-8") as f:
                f.write(str(e))
            manifest.append(f"{name} refused")
            refused += 1
        else:
            with open(out, "w", encoding="ascii") as f:
                f.write(text)
            manifest.append(f"{name} sent")
            sent += 1
            longest = max(longest, len(text))
    with open(os.path.join(DST, "manifest.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(manifest) + "\n")
    print(f"  {sent + refused} slot_data: {sent} sent by gc_client ({longest} bytes max), {refused} refused")
    return 0


if __name__ == "__main__":
    sys.exit(main())
