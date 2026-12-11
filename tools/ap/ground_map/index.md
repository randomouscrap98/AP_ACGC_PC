# ground_map

`ground_map.py`: what a planted sapling does on each square of a town acre (grows / stunted / dies / removed),
from the collision attributes in `src/data/field/bg/acre/bg_data.c` and `l_attribute_action_info`. No args: a
summary line per acre type; BG_TYPE substrings: those acres' 16x16 maps; `--save <gci>`: that town's 5x6 acres
with trees marked (F fruit tree, s fruit sapling, T other) and the runtime poor columns applied. Research:
[sapling death](../../../records/research/20261020_sapling-death.md).
