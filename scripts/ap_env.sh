# Sourced by ap_generate.sh / ap_server.sh (Claude's AP loop): enters ignore/Archipelago with a Python 3.13 venv.
# The venv is Claude's own, outside the clone in ignore/out/claude_venv/ (glibc on the host, sandbox in Claude's container),
# so it never mixes with generate_release.sh's .venv-release in the clone.
set -e
repo="$(cd "$(dirname "$(readlink -f "${BASH_SOURCE[0]}")")/.." && pwd)"
ign="$repo/ignore"
cd "$ign/Archipelago"
# Our apworld lives in the repo (apworld/); link it into the clone's worlds/
if [ ! -e worlds/animal_crossing ]; then
  ln -s ../../../apworld/animal_crossing worlds/animal_crossing
fi
# Claude's sandbox (podman container, detected by /run/.containerenv) can't use the host's venv (its base
# Python lives outside the container), so it gets its own. It installs the core requirements without
# Kivy (GUI only) and turns off ModuleUpdate's check (it would prompt for kivy every run).
# Claude's seeds go to its sandbox-local ~/ap_output and its server to port 38282, so they never
# mix with the user's output/ or server.
venv="$ign/out/claude_venv/glibc"
sandbox=
outdir="$PWD/output"
port=38281
if [ -f /run/.containerenv ]; then
  venv="$ign/out/claude_venv/sandbox"
  sandbox=1
  outdir="$HOME/ap_output"
  port=38282
  export SKIP_REQUIREMENTS_UPDATE=1
  # The sandbox wipes ~ on restart, so keep uv's Python (the venv's base) next to the venv.
  export UV_PYTHON_INSTALL_DIR="$ign/out/claude_venv/python"
fi
mkdir -p "$outdir"
if [ ! -d "$venv" ]; then
  uv venv --python 3.13 --seed "$venv"
fi
source "$venv/bin/activate"
# Install requirements once (delete $venv/.ap_setup_done to redo, e.g. after changing AP versions).
# ModuleUpdate's installer upgrades typing_extensions past the core pin (zillion's requirements allow
# anything <5), so every later run would prompt again; re-pin it afterwards.
if [ ! -f "$venv/.ap_setup_done" ]; then
  if [ -n "$sandbox" ]; then
    python -m pip install -q -r <(grep -viE '^kivy' requirements.txt)
  else
    python ModuleUpdate.py -y
  fi
  python -m pip install -q "$(grep -E '^typing_extensions==' requirements.txt | cut -d' ' -f1)"
  touch "$venv/.ap_setup_done"
fi
# Generate/MultiServer still run ModuleUpdate's check; hide its pkg_resources deprecation warning
export PYTHONWARNINGS="ignore:pkg_resources is deprecated:UserWarning"
