# Per-sphere detail of one yaml (default: all defaults), solo seeds: location kinds, item classes,
# locations / progression items per sphere. Run like run.sh:
#   bash -c 'source scripts/ap_env.sh; python ../../tests/apworld/sphere_report.py [yaml]'
import os, sys
from collections import Counter
import yaml
sys.path.insert(0, os.getcwd())
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check_spheres as cs
OPTIONS = {}
if len(sys.argv) > 1:
    with open(sys.argv[1]) as f:
        OPTIONS = yaml.safe_load(f).get("Animal Crossing") or {}

def kind(name):
    if " Loan " in name:  # "<Starting|Medium|...> Loan <n>"
        return "Loan"
    for p in ("Loan", "Favor", "Catalog", "Catch", "Dig", "Donate", "Find"):
        if name.startswith(p):
            return p
    return name.split(":")[0].split(" ")[0]

N = int(os.environ.get("SEEDS", 20))
agg = []
for seed in range(1, N + 1):
    mw = cs.generate(OPTIONS, seed)
    w = mw.worlds[1]
    spheres = [s for s in mw.get_spheres() if s]
    if seed == 1:
        print("locations:", Counter(kind(l.name) for l in mw.get_locations(1)))
        items = [l.item for l in mw.get_filled_locations(1)]
        print("items: prog", sum(i.advancement for i in items), "useful", sum(i.useful and not i.advancement for i in items),
              "filler", sum(not i.advancement and not i.useful for i in items), "total", len(items))
        print("progression items:", Counter(i.name for i in items if i.advancement).most_common(40))
        print("start:", [i.name for i in mw.precollected_items[1]])
    row = []
    for s in spheres:
        prog = [l.item.name for l in s if l.item.advancement]
        row.append((len(s), len(prog)))
    slot = next((i.name for i in mw.precollected_items[1] if i.name.endswith("Hours")), "-")
    agg.append((slot, row))
    if seed <= 3:
        print(f"\nseed {seed}: {len(spheres)} spheres")
        for i, s in enumerate(spheres):
            prog = sorted(l.item.name for l in s if l.item.advancement)
            print(f"  {i+1:2d}: {len(s):3d} locs {dict(Counter(kind(l.name) for l in s))}  prog: {prog}")
print("\nper seed (locs/prog per sphere):")
for slot, r in agg:
    print(f"  {slot[:7]:7s}", " ".join(f"{a}/{b}" for a, b in r))
s1 = [r[0][0] for _, r in agg]
s2 = [r[0][0] + (r[1][0] if len(r) > 1 else 0) for _, r in agg]
depth = [len(r) for _, r in agg]
print(f"sphere 1: min {min(s1)} avg {sum(s1)/len(s1):.0f} max {max(s1)}; spheres 1+2: min {min(s2)} "
      f"avg {sum(s2)/len(s2):.0f} max {max(s2)}; depth {min(depth)}-{max(depth)} avg {sum(depth)/len(depth):.1f}")
for slot in sorted({s for s, _ in agg}):
    v = [r[0][0] for s, r in agg if s == slot]
    print(f"  start {slot}: {len(v)} seeds, sphere 1 avg {sum(v)/len(v):.0f}")
