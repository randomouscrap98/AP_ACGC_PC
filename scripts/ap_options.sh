#!/usr/bin/env bash
# Opens the Archipelago Options Creator (kivy GUI) to make player yamls
source "$(dirname "$(readlink -f "$0")")/ap_env.sh"
python OptionsCreator.py "$@"
