#!/usr/bin/env bash
# Generates a seed from ignore/Archipelago/Players/*.yaml into $outdir (see ap_env.sh)
source "$(dirname "$(readlink -f "$0")")/ap_env.sh"
python Generate.py --outputpath "$outdir" "$@"
