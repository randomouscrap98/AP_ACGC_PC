#!/usr/bin/env bash
# Sphere checks of the apworld over yamls/*.yaml (or the given yaml paths), SEEDS seeds each (default 12),
# then Universal Tracker regeneration checks over the same yamls, the frozen backwards-compat fixtures
# (check_compat.py), then Archipelago's own test/general suite
# against our world (check_ap_general.py; only on a full run).
HERE="$(cd "$(dirname "$0")" && pwd)"
args=()
for a in "$@"; do args+=("$(readlink -f "$a")"); done
source "$HERE/../../scripts/ap_env.sh"  # cd's into ignore/Archipelago with the venv
filter='requests|Could not load|^\s|Traceback|ModuleNotFound|ImportError'
python "$HERE/check_spheres.py" "${args[@]}" 2> >(grep -vE "$filter" >&2) || fails=1
python "$HERE/check_ut.py" "${args[@]}" 2> >(grep -vE "$filter" >&2) || fails=1
python "$HERE/check_compat.py" 2> >(grep -vE "$filter" >&2) || fails=1
if [ ${#args[@]} -eq 0 ]; then
  PYTHONPATH="$PWD" python "$HERE/check_ap_general.py" 2> >(grep -vE "$filter|^ERROR:root:Could not load world" >&2) || fails=1
fi
exit "${fails:-0}"
