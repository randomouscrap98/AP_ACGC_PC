# GC acre-transition freeze (2026-11-27)

User's Dolphin 2606 run on the 0.7.0 tree (build `build/GAFE01_00` 2026-11-27 16:29, diag mailbox). Likely the same
bug as the open player report "GC rc3 softlock on acre transitions" ([plan](../todo.md)). Files (not in git):
`ignore/crash_2026-11-27/` (diag log, client log, screenshot, savestate `frozen_now.sav`).

## What happened (user)
Pause menu open several minutes, closed it, walked east from acre 1,3 toward 2,3; froze on the acre border before
the scroll. Picture frozen, music + water sounds keep playing.

## Diag log
- FROZEN at tick 140969, `pause 0 hold 0` (not the input-hold lead), player action 15, demo 1, acre 1,3 x 1262
  (border at 1280). Watchdog keeps running; the stuck pc never moved (no "still frozen" lines).
- Stack (`tools/gc/diag_addr.py LOG --tree <repo>`): `Camera2_ClearActorTalking_Cull+0x18` <- `Game_play_camera_proc`
  <- `Game_play_move` <- `play_main`. That function only walks every actor list to NULL: a list is a cycle.

## Savestate
`tools/gc/state_actor_walk.py frozen_now.sav --tree <repo> --mbox 81490360` (Dolphin 2606 state = one LZ4 block
at 0x40; MEM1 found through the mailbox magic). Result:
- list 1 (ITEM, where structures live) `num_actors 7`, but walking it gives `WATERFALL_EAST` (slot 1, head, prev 0)
  -> `SIGN01` "aRSV" (slot 0, mv still the init proc) -> back to the waterfall. Both in acre 2,3 (being entered).
- Inserts go at the head (`Actor_info_part_new`), so the only way to get this: SIGN01 inserted while the waterfall was
  head, then **slot 1 inserted again** while SIGN01 was head: slot 1's old occupant was still linked (freed slot,
  never unlinked) or got made twice.
- Structure pool (9 slots on GC, `sizeof(STRUCTURE_ACTOR)`; PC uses 32 x 0x300 because some structure actors are
  bigger with delta time): slots 0, 1 used; 2 = an NPC house (2,5), and **3, 4, 5 all last held `HOUSE3`** at the same
  spot (acre 3,2, 2420,1700): one player house made three times. Slots 6-8 never used.
- 7 counted vs 2 reachable: the count went up 5 more than the list shows.

## Cause (found 2026-11-27)
Structure profile sizes in the GC build (profile `class_size` read from the state, `*_Profile` symbols):
`Shrine_Profile` = **0x2E4**, slot = `sizeof(STRUCTURE_ACTOR)` = 0x2E0 (Dump / Radio 0x2DC, all others 0x2E0).
`SHRINE_ACTOR` got `f32 texture_frame` in the upstream PC port's "Delta time implementation" (b5ac4fec), unguarded;
PC works around it with 0x300 slots (`aSTR_pc_actor_slot`, TARGET_PC only), GC kept the vanilla 0x2E0 slots.
So on GC `aSHR` move (`texture_frame += dt`, every frame) writes a float over the **next slot's first word**:
`id`, `part`, `restore_fg`. E.g. 1000.0f = 447A0000 -> `part` 0 (FG). When that structure is deleted (acre
change), `Actor_info_part_delete` uses `list[actor->part]`: wrong count, wrong head (list 0 `num 0` holding
actors, list 1 `num 7` with 2 reachable in a loop), and the next walk of a list never ends. Every town has the
shrine (wishing well); it bites only when the slot after the shrine holds a structure that then gets deleted, so
it's rare and lands on acre changes.

Fixed 2026-11-27: the PC slot union (9 x 0x300, +288 bytes) on all builds + compile-time checks for SHRINE / TOUDAI (`src/actor/ac_structure.c`). Other option was:
or drop `texture_frame` on GC. Earlier leads (HOUSE3 x3: stale copies in freed slots, normal reuse) not needed.

---
_Migrated from the legacy notes repository (research/gc_acre_freeze.md; first committed 2026-11-27). Original content preserved; links and paths adapted to this records layout._
