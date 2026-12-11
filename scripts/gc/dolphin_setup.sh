#!/bin/sh
# One-time setup for dolphin_run.py in Claude's sandbox (after a reset): shm shim + venv with a patched
# dolphin_memory_engine (accepts the shim's /tmp/shm_shim mapping). Needs gcc + uv + net.
# Uses uv's managed Python so the venv survives sandbox resets (base Python in ~ is wiped).
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
OUT=$(cd "$HERE/../.." && pwd)/ignore/out
mkdir -p "$OUT/gc"
gcc -shared -fPIC -O2 -Wall -o "$OUT/gc/shm_shim.so" "$HERE/shm_shim.c"
rm -rf "$OUT/gc_venv" "$OUT/gc/dme_src"
uv venv -q --seed --managed-python --python 3.12 "$OUT/gc_venv"
mkdir -p "$OUT/gc/dme_src"
"$OUT/gc_venv/bin/pip" download -q --no-binary :all: --no-deps -d "$OUT/gc/dme_src" dolphin-memory-engine==1.3.1
cd "$OUT/gc/dme_src"
tar xzf dolphin_memory_engine-1.3.1.tar.gz
cd dolphin_memory_engine-1.3.1
patch -p1 < "$HERE/dme_shm_shim.patch"
VIRTUAL_ENV="$OUT/gc_venv" uv pip install -q .
VIRTUAL_ENV="$OUT/gc_venv" uv pip install -q av pillow  # Dolphin frame dumps (AVI) -> PNG
# AP core requirements (no kivy) so gc_ap_e2e.py runs the apworld's gc_client.py next to the patched DME
VIRTUAL_ENV="$OUT/gc_venv" uv pip install -q -r /dev/stdin <<EOF
$(grep -viE '^kivy' "$OUT/../Archipelago/requirements.txt")
EOF
echo "ok: run with $OUT/gc_venv/bin/python $HERE/dolphin_run.py"
