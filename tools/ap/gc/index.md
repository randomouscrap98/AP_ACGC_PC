# tools/gc

- [strip_pc.py](strip_pc.py): minimal unifdef for `TARGET_PC` (the source MWCC sees); used to diff the fork against
  ac-decomp ([GameCube port](../../../records/research/20261119_gamecube-port.md) "Probe log").
- [unit_diff.py](unit_diff.py): classifies the GC build's non-matching units (objdiff report) as source-changed vs
  header-only against ac-decomp's base; output = [gamecube_unit_baseline.txt](../../../records/research/assets/gamecube_unit_baseline.txt).
- [hook_sites.py](hook_sites.py): every pc_ap_* call in src/ with its #if stack (`--pc-only`: still TARGET_PC).
- [state_actor_walk.py](state_actor_walk.py): Dolphin savestate (LZ4) -> actor lists (cycles) + structure slot pool
- [diag_addr.py](diag_addr.py): names for the addresses in a GC diagnostics log (FROZEN / CRASH / game state), via the log's REL anchors and the build's static.elf + foresta.plf
- [stack_depth.py](stack_depth.py): worst-case stack depth per function from the GC objects (stwu frames + bl calls; no function pointers). The game runs on the 8 KB graph thread stack.
- [hook_blocks.py](hook_blocks.py): `#ifdef TARGET_PC` blocks calling pc_ap_*: pure / mixed; `--convert` flips the
  pure ones to AP_HOOKS (phase 3 stage 4).
