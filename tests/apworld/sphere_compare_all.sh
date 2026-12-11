#!/usr/bin/env bash
# sphere_compare.py over every installed game (default options), SEEDS seeds each (default 5), TIMEOUT seconds per
# game (default 180). Prints one summary block per game; games that fail or time out say so.
#   bash tests/apworld/sphere_compare_all.sh > out.txt
HERE="$(cd "$(dirname "$0")" && pwd)"
source "$HERE/../../scripts/ap_env.sh"  # cd's into ignore/Archipelago with the venv
export SEEDS="${SEEDS:-5}"
python - 2>/dev/null <<'PY' | while IFS= read -r game; do
import os, sys
sys.path.insert(0, os.getcwd())
import ModuleUpdate  # noqa: F401
import worlds  # noqa: F401
from worlds.AutoWorld import AutoWorldRegister
for name, world in sorted(AutoWorldRegister.world_types.items()):
    if not getattr(world, "hidden", False):
        print(name)
PY
  out="$(timeout "${TIMEOUT:-180}" python "$HERE/sphere_compare.py" "$game" </dev/null 2>/dev/null | head -3)"
  if [ -n "$out" ]; then echo "$out"; else echo "== $game: failed or timed out"; fi
done
