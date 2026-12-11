# Easier critter catch (research, 2026-10-14)

Code-read only, nothing run. Frames are 60 Hz (fish/uki and insects step at fixed 60 Hz).

## Fishing: hook window
- Owner: the fish (gyo), `gyo->work0`, set in `aGTT_bite_init` (`src/actor/ac_gyo_test.c:815`) and
  `aGKK_bite_init` (`src/actor/ac_gyo_kaseki.c:769`, sea fish: coelacanth, jelly, sea bass, snapper,
  knifejaw, whale, salmon).
- `work0 = aGYO_bite_time[rod][species.bite_time] * 2`; table `{10,11,12,15,45}` regular rod,
  `{11,12,13,18,60}` golden rod (`ac_gyo_test.c:63`, copy `ac_gyo_kaseki.c:68`). So 20-90 frames
  (0.33-1.5 s); species picks the column (`ac_gyoei_type.c_inc`), size does not.
- Miss: `DECREMENT_TIMER(gyo->work0) == 0` in bite (`ac_gyo_test.c:688`, `ac_gyo_kaseki.c:650`) ->
  fish becomes a fleeing shadow, uki goes back to WAIT. A pressed in the window = catch, no further escape.
- Nibbles: 1 in 4 per nibble is the real bite, forced on the 5th (`touch_counter = 5`). A during a
  nibble or before = fish flees. Not touched by the hook below.
- Uki `aUKI_set_proc_bite` timer[] (`ac_uki_move.c_inc:874`) is the reel-in animation after A, not the window.
- Hook: scale `work0` after the two bite_init lines.

## Bugs: fleeing
- Shared meter: `insect->patience` 0-100, `aINS_calc_patience` (`src/actor/ac_insect_move.c_inc:181`),
  run for every insect each frame. Stress = displacement this frame of the nearest moving actor
  (player, NPCs, ...) within `aINS_MAX_STRESS_DIST` (3 units) + per-type offset, times a closeness
  weight `{0.3,1,2,5,10}`. Stress 0 -> patience falls 0.5/frame; else rises `stress * 0.5`.
- Each `ac_ins_*.c` `check_patience`: flee at patience >= / > 90. Instant scares set 100 directly:
  tree shaken, axe/vibration < 150, net swing 60-70, scoop 30-70, ball 60 (per-file defines).
- No random flee chance anywhere; flee is deterministic.
- Hook: scale the rise `stress * aINS_PATIENCE_STEP` at line 191. Instant scares unaffected (they
  bypass the meter). Not affected: tonbo (patience only while landed; partly), kera (dig only),
  mino, amenbo, ka, hitodama (no proximity flee).

## Bees (2026-10-15, user decision; built, not run in game)
- `ac_bee.c` `aBEE_fly_move_common`: target speed 2.9 + up to 6 when aimed at the player (~8.9 head-on), eased
  in with add_calc. Sting: first frame within 30 units (xz) while `status_for_bee` is ATTACK (normal states), no
  delay (`aBEE_fly`). `aBEE_attack_wait` = hover while the player is busy (no net-catch check there).
- Done: target speed x `pc_ap_qol_bee_speed_scale()` (0.5 with Easier Critter Catch). Sting distance kept on
  purpose (user: players practise the swing distance). Considered and dropped: a sting delay (1 s at the head).
  Bees never give up; entering a building loses them (unchanged). Player run speed vs bee: not measured.

## Flower bugs on tulips (2026-11-14, user decision; built, render-checked, not seen spawning in game)
- Spawn table `aSOI_chk_live_area_data` (`ac_set_ovl_insect.c`): on-flower, raining-on-flower (snail) and
  flying-near-flowers (butterflies) check `FLOWER_PANSIES0..FLOWER_COSMOS2`; tulips (`TULIP0-2`) come right after.
  Landing butterflies already use tulips (`ac_ins_chou.c:169` goes to `FLOWER_TULIP2`).
- Ladybug, spotted ladybug, mantis, snail are all `ac_ins_tentou.c`, placed at ground + 6 (`:69`), no flower model
  height. Render scene `flower_bugs` (tulip row + pansy row, ladybug/mantis/snail): all sit between the tulip heads
  like on pansies, no clipping.
- Done: `aSOI_ins_decide_insect` sets those three rows' max to `FLOWER_TULIP2` when
  `pc_ap_qol_flower_bugs_on_tulips()` (Easier Critter Catch), else `FLOWER_COSMOS2` (vanilla).

## Acre edges (2026-11-14, user decision; built, masks checked in game, edge bugs not seen)
- Vanilla: bugs never spawn in the outer 2 unit rows/columns of an acre. The check is repeated in the per-area
  "can spawn" scans (fg / attr / tree / attr+fg), `aSOI_make_live_ut` and `aSOI_get_live_ut`; the unit list
  `live_ut` had only 12 rows (indexed z - 2).
- Done: `aSOI_UT_ALLOWED(x, z)` macro in all of them (non-PC: the original expression, so MWCC output should be
  unchanged; not checked with MWCC), `live_ut` 16 rows on PC. `aSOI_ins_decide_insect` fills a per-acre mask from
  `pc_ap_qol_insect_unit_mask` (unit-tested in test_pc_ap_qol): with Easier Critter Catch a side's outer rows open
  when the acre across is a town acre (block x 1..5, z 1..6: not border, railroad, sea, island), it isn't the entry
  side (`now_bx/bz` vs `next_bx/bz`), and the unit is >= 4 units (Euclidean, unit coords) from the player.
- Why only town-acre sides: outer units of acres at the town edge hold the border forest / cliffs; not probed whether
  their attributes would pass, closed instead (user).
- In game (`tests/ui_shot/edge_run.py` + a temporary mask print, removed): at spawn time (5 frames into the wade)
  the player is still in the old acre (unit -1 or 16); the 4 entries walked gave the expected masks. Not every acre
  entry rolls (one bug per acre already alive = no set).

---
_Migrated from the legacy notes repository (research/easier_critters.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
