#!/usr/bin/env bash
# Freeze a release's backwards-compat fixtures (once per release, at release time; see index.md here):
#   tests/compat/freeze.sh 0.5.0 [--force]
# Python (freeze.py): yamls, slot_data, ids.json. Then the C tests in dump mode (COMPAT_DUMP): expected/*.txt
# (test_compat_slotdata) and ap_state.ini + ap_settings.ini (test_pc_ap_logic). --force replaces an existing
# folder: only for a release that isn't out yet.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
release="$1"
[ -n "$release" ] || { echo "usage: $0 <release> [--force]" >&2; exit 2; }
if [ -e "$HERE/$release" ]; then
  [ "$2" = "--force" ] || { echo "$HERE/$release exists (frozen fixtures never change; --force if unreleased)" >&2; exit 1; }
  rm -rf "${HERE:?}/$release"
fi
filter='requests|Could not load|^\s|Traceback|ModuleNotFound|ImportError|^WARNING:root'
bash -c 'source "$1/../../scripts/ap_env.sh" && python "$1/freeze.py" "$2" 2> >(grep -vE "$3" >&2)' _ "$HERE" "$release" "$filter"
COMPAT_DUMP="$release" "$HERE/../run.sh" test_compat_slotdata test_pc_ap_logic
echo "froze $HERE/$release"
