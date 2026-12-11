# Mosquitoes flying low / into the ground, 2026-10-15 (vanilla, left as is)

User report: mosquitoes sometimes spawn at water level, then chase into the ground and get stuck.
Code reading only, not reproduced or probed; judged vanilla (no port code involved). User: leave it.

- Spawn area FLYING = any unit whose fg is EMPTY_NO (`aSOI_make_live_ut`, FG_ITEM_RANGE EMPTY_NO..EMPTY_NO), which
  includes river/pond water units.
- `aIKA_actor_init` (`ac_ins_ka.c`) sets y once: `mCoBG_GetBgY_OnlyCenter_FromWpos(pos, 30)` = ground + 30; over
  water the ground is the bed, so it hovers near the water surface.
- Height never follows terrain afterwards: `aIKA_fuwafuwa` only bobs it (+-10..20) around that y.
- `aIKA_search` (chase) steers at the player every frame and, unlike `aIKA_fly`, has no `aIKA_BGcheck`
  turn-around, so it pushes into the bank below land level and the wall check pins it there. Chase allowed while
  |player dy| < 60 (`aIKA_check_condition`), so a cliff could do the same.
- Fix if ever wanted: TARGET_PC floor in the mosquito move (ease up to ground under it + ~10), covers banks and
  cliffs; or exclude water units from its spawn (doesn't cover cliffs).

---
_Migrated from the legacy notes repository (research/mosquito_underground.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
