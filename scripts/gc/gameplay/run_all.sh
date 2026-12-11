#!/bin/sh
# Everything the report quotes, one command:  sh run_all.sh
# Each run boots the GC build (disc_build) in the sandbox Dolphin with the fixture save and a fresh card; the nine
# Gameplay gset values come from gsettings_on.json / gsettings_off.json written to ignore/out/gc/gameplay by "$S/gc_gameplay_probe.py".
# Takes ~25 min. Logs: run_*.log, RAM results: result_*.json, pictures: shots/*.png.
set -e
S="$(cd "$(dirname "$0")" && pwd)"
O="$S/../../../ignore/out/gc/gameplay"; mkdir -p "$O"; cd "$O"
PY=../../gc_venv/bin/python

# 1 plumbing (all nine gset values in g_pc_settings) + 2 no_cockroaches + 3 hidden_item_hints + 4 instant_text
$PY "$S/gc_gameplay_probe.py" on  --tests 1,2 --text > run_on.log 2>&1
$PY "$S/gc_gameplay_probe.py" off --tests 1,2 --text > run_off.log 2>&1
$PY "$S/gc_gameplay_probe.py" on  --tests 1,3 > run_hints_on.log 2>&1
$PY "$S/gc_gameplay_probe.py" off --tests 1,3 > run_hints_off.log 2>&1

# 6 hidden_bug_hints: frame dump at a bee tree, pictures from the last frames
rm -rf dolphin_user/Dump/Frames/*
$PY "$S/gc_gameplay_probe.py" on  --tests 6 --shots > run_bug_on.log 2>&1
$PY "$S/frames.py" --tag on --tail 120 --every 20
rm -rf dolphin_user/Dump/Frames/*
$PY "$S/gc_gameplay_probe.py" off --tests 6 --shots > run_bug_off.log 2>&1
$PY "$S/frames.py" --tag off --tail 120 --every 20

# 7 less_mail: 12 town loads with a stale HRA report date each, count the HRA letters that arrive
$PY "$S/gc_gameplay_probe.py" on  --tests 7 --rounds 12 > run_mail_on.log 2>&1
$PY "$S/gc_gameplay_probe.py" off --tests 7 --rounds 12 > run_mail_off.log 2>&1

echo "all runs done; see run_*.log, result_*.json, shots/"
