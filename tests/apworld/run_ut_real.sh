#!/usr/bin/env bash
# Real Universal Tracker check (check_ut_real.py) over yamls/*.yaml or the given paths.
# Needs UT in ignore/Archipelago/worlds/tracker (see research/universal_tracker.md).
HERE="$(cd "$(dirname "$0")" && pwd)"
args=()
for a in "$@"; do args+=("$(readlink -f "$a")"); done
source "$HERE/../../scripts/ap_env.sh"  # cd's into ignore/Archipelago with the venv
if [ ! -d worlds/tracker ]; then
  echo "UT not installed in ignore/Archipelago/worlds/tracker" >&2
  exit 1
fi
python -u "$HERE/check_ut_real.py" "${args[@]}" </dev/null 2>/dev/null
