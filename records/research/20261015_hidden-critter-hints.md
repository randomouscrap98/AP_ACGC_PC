# Hints for hidden bugs (mole cricket, tree bugs), research 2026-10-15

User question: QoL marking where a mole cricket is, what else is underground, which trees have bugs.

## Underground
- Mole cricket (`ac_ins_kera.c`): a real insect actor placed at a unit when the acre is entered (spawn area
  UNDERGROUND), invisible in `aIKR_hide`; vanilla's only hint is its positional chirp
  (`NA_SE_MOLE_CRICKET_HIDE`, `aIKR_hide`). Digging that unit makes it appear (dig-mud effects, `eEC_EFFECT_DIG_MUD`).
- Everything else buried is an fg item with the deposit bit: fossils, gyroids, player-buried items, buried bells.
  bg_item draws a crack mark on every deposited unit (`bg_item_common.c_inc:~2613`, `bIT_TYPE_CAT_CRACK`), so they
  are already marked. The mole cricket is the only unmarked underground thing.

## Trees
- Not random on shake. Bagworm and Spider (`ac_ins_mino.c`) are insect actors placed in one tree when the acre is
  entered (spawn area ON_TREE), hidden until that tree is shaken (`aIMN_hide` / `aIMN_check_shake_tree`) or cut.
  Cicadas, beetles and the purple butterfly sit visibly on trunks.
- Bee: bee trees are their own fg items (TREE_BEES / CEDAR_TREE_BEES / GOLD_TREE_BEES), placed by the daily grow
  (one per acre column, `mAGrw_SetHoneycombTree`); shaking one spawns the bee (`bg_item_common.c_inc:1132`).
- Same mechanism, not bugs: furniture trees (TREE_FTR etc.) and the like also drop their thing on shake.

## Possible hints
- Mole cricket: in `aIKR_hide`, every N frames a small `eEC_EFFECT_DIG_MUD` puff at its unit (effect already used
  when it is dug up).
- Bagworm/Spider: in `aIMN_hide`, a periodic leaf effect on its tree (effect candidates `eEC_EFFECT_KAZE_HAPPA`,
  `eEC_EFFECT_BUSH_HAPPA`; not checked how they look).
- Bee trees: a draw-time or periodic effect per TREE_BEES unit near the player; needs a place that runs per frame
  for visible fg items (bg_item), more work than the two actor ones.

## Built 2026-10-15 (QoL "Hidden Bug Hints", default on)
- Mole cricket: `aIKR_pc_hint` in `aIKR_hide` (`ac_ins_kera.c`): `eEC_EFFECT_DIG_MUD` (arg 0x4000|3, one of the
  three the dig-up plays) at its position.
- Bagworm/Spider: `aIMN_pc_hint` in `aIMN_hide` (`ac_ins_mino.c`): `Player_actor_Set_EffectBgTree(..,
  EffectBG_EFFECT_SHAKE_SMALL, ..)` on its tree (un-static'd in m_player_common.c_inc). SHAKE_SMALL = the bump
  wiggle (`Player_actor_check_little_shake_tree`, little_flag) and the shovel bounce: 18 frames, a leaf at timer
  0 and 16, no sound (the bump's rustle is played by the player code). The real shake is SHAKE_LARGE (82 frames).
- Both: only within 400 units (10 tiles, `player_distance_xz`), when `(game_frame + ut_x*7 + ut_z*13) % 150 == 0`
  (no stored state). Effect BG has a fixed entry pool; a hint could take the oldest entry if all are busy.
- Pill bug (added same day): hidden under a rock (`ac_ins_dango.c`, `aIDG_hide`, not drawn) until the rock is
  struck (`aIDG_check_strike_stone`). Hint `aIDG_pc_hint`: the same clod 20 units toward the camera (+z) from its
  position, since the rock model hides its own center.
- The clod: `DIG_MUD` arg 3 with 0x4000 (`ef_dig_mud.c`: 0x4000 = half scale; arg 3-5 = small hop, 32/30/28
  frames). Seen in vanilla when a dug-up mole cricket scurries (`ac_ins_kera.c:361`) and comes out (3 of them);
  weed pulling uses the same effect at full size (arg 8, straight up).
- Crickets, grasshopper, locusts (`ac_ins_batta.c`): visible on grass (IN_BUSH = bush attribute), no hide state.
  Hidden bugs overall: mole cricket, bagworm, spider, pill bug, bee (bee tree).

## Fix 2026-10-15 (user: mole cricket clods never seen)
- The hidden mole cricket sits at y = 0: spawn pos from `mFI_BkandUtNum2Wpos` (`m_field_info.c:485`, y = 0.0), and
  `aIKR_hide_init` sets no gravity / bg check (only `drawn = FALSE`), so the clod spawned under the ground. The pill
  bug's `aIDG_hide_init` sets `bg_type = 4` + gravity 2, so it lands on the ground (why its clod showed).
- Fix: clod y = `mCoBG_GetBgY_OnlyCenter_FromWpos2(pos, 0.0f)`, rotation 0 (as the pill bug). Period 150 -> 75
  frames for both (`PC_AP_QOL_CLOD_PERIOD`, pc_ap_qol.h); tree wiggle stays 150. Built, not run in game.

## Money rock sparkle 2026-10-15 (user request, built, not run in game)
- Money rock = fg items MONEY_ROCK_A..E (`bIT_actor_ten_coin_entryR` treats them so). Hook: `bIT_pc_money_rock_hint`
  at the end of `bg_item_common_move` (per frame; unit world pos from `draw_pos[ut + 1].mtxf`, filled at classify
  time, so valid in move). Every `PC_AP_QOL_SPARKLE_PERIOD` (60) frames per rock (unit/block frame offset), within
  400 units of the player, under Hidden Bug Hints.
- Effect `eEC_EFFECT_MAKE_HEM_KIRA` (Gracie's sewing twinkle, `ef_make_hem.c`): same star model as TAKURAMI_KIRA,
  plain world position, drifts down and dies below ground. TAKURAMI_KIRA uses camera-relative head offsets (no).
  Spawned 25-35 above the rock's base, +-10 x/z. Size/height are guesses until seen.

## Hive vanishing with borderless acres (2026-10-16, fixed, not run in game)
- `bg_item_draw_table_c.bx/bz` are read by nothing in vanilla (only our hints). They're set only for newly assigned
  tables on the `flags & 2` (item born / wade end) refresh; the `flags & 1` (FG update) refresh recomputes the acre
  set (`m_GetCItTable_TreeTblChk`, player position) and rebuilds every table's draw_pos without touching them.
  Borderless acres change the acre set without a wade, so a table could hold acre B's units while saying A.
- Use instead: `for i < item_table.count`: acre `item_table.block_info_tbl[i]` (`.items` = its live FG) with
  `draw_table[_139F4[i]]`, the pairing every refresh rebuilds together.

## Churning dirt clods (2026-10-25)
- `pc_ap_qol_churn_clod` (pc_ap_qol.c): mole cricket / pill bug hints add one `eEC_EFFECT_DIG_MUD` every
  `PC_AP_QOL_CHURN_PERIOD` (20) frames, 0-10 units from the spot (pill bug: +z half only), random direction,
  `arg1` 3-7, half size (`0x4000`). The big clod every 75 frames is unchanged. Tuned in game: radius 8-20 and the
  fast spray (`arg1` 0-2, up to ~90 units out) looked too far.
- DIG_MUD is the only dirt clod effect. `arg1` motions (`ef_dig_mud.c` ct, angle = 4th make arg): 0-2 fast spray
  ~60 deg up, 3-5 gentle 3-way fan (0.4 sideways, ~13 units), 6-7 medium arc along the angle (1 sideways, ~28),
  8 straight up (weed pull). Sizes: full (0.01) or `0x4000` half; nothing smaller. Shovel dig = 6 clods arg1 0-5.
  Tile = 40 units.
- Idea if asked (smaller clods): a `TARGET_PC` flag bit (e.g. `0x2000`) in `eDig_Mud_ct` that picks a random
  smaller scale (~0.25-0.5x) and slower upward speed itself (args can't carry values). Decomp edit, additive guarded
  branch, low MWCC risk. Not done: same-size clods looked fine (user, 2026-10-25).

---
_Migrated from the legacy notes repository (research/hidden_critter_hints.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
