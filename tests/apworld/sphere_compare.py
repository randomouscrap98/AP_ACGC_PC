# Solo spheres of any installed AP game with its default options (or a yaml's options for that game):
# locations, item classes, sphere sizes. Event locations (address None) are left out.
#   bash -c 'source scripts/ap_env.sh; SEEDS=10 python ../../tests/apworld/sphere_compare.py "Ocarina of Time" [yaml]'
import os, sys, random
from collections import Counter
import yaml
sys.path.insert(0, os.getcwd())
import ModuleUpdate  # noqa: F401
import worlds  # noqa: F401  (load every world before Fill: some worlds import Fill, circularly otherwise)
from worlds.AutoWorld import AutoWorldRegister, call_all
from Fill import distribute_items_restrictive
from test.general import setup_multiworld

game = sys.argv[1]
options = {}
if len(sys.argv) > 2:
    with open(sys.argv[2]) as f:
        options = yaml.safe_load(f).get(game) or {}
N = int(os.environ.get("SEEDS", 10))
world_type = AutoWorldRegister.world_types[game]
rows = []
for seed in range(1, N + 1):
    random.seed(seed)
    mw = setup_multiworld(world_type, seed=seed, options=options)
    distribute_items_restrictive(mw)
    call_all(mw, "post_fill")
    real = [l for l in mw.get_locations(1) if l.address is not None]
    items = [l.item for l in real]
    spheres = [[l for l in s if l.address is not None] for s in mw.get_spheres()]
    spheres = [s for s in spheres if s]
    prog = sum(i.advancement for i in items)
    useful = sum(i.useful and not i.advancement for i in items)
    rows.append((len(real), prog, useful, [(len(s), sum(l.item.advancement for l in s)) for s in spheres],
                 len(mw.precollected_items[1])))
print(f"== {game}: {N} seeds")
locs = [r[0] for r in rows]
print(f"  locations {min(locs)}-{max(locs)}; progression {sum(r[1] for r in rows)/sum(locs):.0%}, "
      f"useful {sum(r[2] for r in rows)/sum(locs):.0%}; start items avg {sum(r[4] for r in rows)/N:.1f}")
s1 = [r[3][0][0] for r in rows]
s12 = [r[3][0][0] + (r[3][1][0] if len(r[3]) > 1 else 0) for r in rows]
d = [len(r[3]) for r in rows]
print(f"  sphere 1: {min(s1)}/{sum(s1)/N:.0f}/{max(s1)} ({sum(a/b for a, b in zip(s1, locs))/N:.0%}); "
      f"spheres 1+2 avg {sum(s12)/N:.0f} ({sum(a/b for a, b in zip(s12, locs))/N:.0%}); depth {min(d)}-{max(d)} avg {sum(d)/N:.1f}")
for r in rows:
    print("   ", " ".join(f"{a}/{b}" for a, b in r[3]))
