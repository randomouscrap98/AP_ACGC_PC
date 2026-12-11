#!/usr/bin/env bash
# Hosts the newest generated seed (or the one given) on ws://localhost:$port (38281, or 38282 in Claude's sandbox)
source "$(dirname "$(readlink -f "$0")")/ap_env.sh"
seed="${1:-$(ls -t "$outdir"/AP_*.zip 2>/dev/null | head -n1)}"
if [ -z "$seed" ]; then
  echo "No seed in $outdir, run ap_generate.sh first" >&2
  exit 1
fi
echo "Hosting $seed"
python MultiServer.py --port "$port" "$seed"
