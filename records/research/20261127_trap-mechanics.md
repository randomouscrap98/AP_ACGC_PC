# Trap mechanics: research

How each trap in [traps](20261127_traps.md) can be triggered (PC + GC). pi report 2026-11-27, reviewed by Claude; copied
unchanged below the line (brief: `ignore/pi-briefs/2026-11-27_trap_research.md`). Open questions at the end: answered in [traps](20261127_traps.md) "Decisions after the mechanics research".

**GC palette probe (pi, 2026-11-28, Dolphin 2609; supersedes the "GC: unknown" in section 7):** writing the field
palettes in RAM shows on GC within one frame, no forced reload: `emu64_init()` bzeroes the whole emu64 state,
`tlut_addresses[]` included, at the start of every frame (`graph_task_set00`, `src/graph.c:198`). Which palette paints
what: `earth_pal_dummy` = ground, `bush_pal_dummy` = hedges, trees = `mFM_pal_area[8]` (`cedar_tree_pal`, what
`bg_item` loads as `bIT_PAL_TREE`); `mFM_pal_area[0..2]` and `[7]` are filled but never read. Real hardware: `GXLoadTlut`
DMAs from RAM; Dolphin has no data-cache model, so do a `DCStoreRange` after writing on GC (cheap). Probe:
`scripts/gc/gc_palette_probe.py <earth|area|distinct|tlut>` + `scripts/gc/gc_palette_analyze.py`; pictures were in
`ignore/out/pi_palette/report/`.

---

Status: DONE

### Summary
All seven traps can be fired from port code (`pc/src/`, `pc_ap_tick`); only the Resetti trap needs a decomp edit
(two one-line `#ifdef AP_HOOKS` conditions in `m_card.c`, both GC only). Clearing is a decomp change or a ~30 line
port copy. Everything else is port-side: the bee actor can be spawned anywhere, the "gyroid face" is
`Common_Get(player_decoy_flag)` plus a face-texture reload, pitfalls are `mFI_UtNumtoFGSet_common(0x2A + hole_no)`,
weeds are 5 per game-day and redraw live with `mFI_SetFGUpData()`, cockroaches are a saved counter, and the field
palettes are RAM buffers that are live on PC (content-hashed texture cache) but probably need a forced TLUT reload
on GC (the game's own GBI emulator skips a TLUT load when the palette address is unchanged). No source file was
changed; nothing was probed at runtime (see "Where I got stuck"/confidence per section).

### 1. Bees

### Mechanism (verified in code)
- Spawn: `Actor_info_make_actor(&play->actor_info, game, mAc_PROFILE_BEE, x, y, z, 0,0,0, block_x, block_z, -1,
  EMPTY_NO, 0, -1, -1)` — exactly what the bee-tree shake does (`src/bg_item/bg_item_common.c_inc:1168`). No hive,
  no tree, no `mPlib_able_birth_bee` check (that only gates the vanilla spawn, `m_player_main_shake_tree.c_inc:73`,
  `m_player_lib.c:3635`). The vanilla call passes `wait_pos = {-1,-1,-1}` and the honeycomb drop animation carries
  the actor to the tree; a direct spawn passes the real position.
- Behaviour (`src/actor/ac_bee.c`): `aBEE_ACT_APPEAR` (`:150`) fades in in place (alpha +3/frame, ~85 frames =
  1.4 s at 60 Hz), then `aBEE_ACT_FLY` (`:171`), which first spends ~29 frames (~0.5 s) tilting down
  (`aBEE_calc_fly_angle`, `:145`, 1000 short units/frame) before it may move. In `aBEE_appear_init` (`:311`) it
  sets `Common_Set(player_bee_chase_flag, TRUE)` (blocks new bee trees, villager "bee" greetings,
  `mPlib_able_birth_bee`).
- Chase: `aBEE_fly_move_common` (`:87`) eases `world.angle.y` towards `actor.player_angle_y` (recomputed every
  frame in `Actor_info_call_actor`, `m_actor.c:516`) and flies at `speed = 2.9 + (180° - angle)/30°` ≈ **8.9
  units/frame** (the `abs_speed_angle` normalisation in `:112-115` collapses to 0 for any angle, so it is always
  the max). `Actor_position_moveF` halves it → 4.45 world units per 60 Hz frame; a tile is 40 units
  (`mFI_UNIT_BASE_SIZE`). The player's run is `4.875` (`m_player_main_walk.c_inc:158-161`) → 2.44 units/frame,
  dash 7.5 → 3.75. **A bee closes ~2 units/frame on a running player: it cannot be outrun** (except with QoL
  "Easier Critter Catch", whose 0.5x multiplier `pc_ap_qol_bee_speed_scale()` (`ac_bee.c:112`) makes the bee
  slower than a run).
- Sting: in FLY (`:171-201`) and ATTACK_WAIT (`:252`) it asks `mPlib_Get_status_for_bee()`; `ATTACK` (= sting when
  `player_distance_xz < 30`, i.e. under one tile) for main indices WAIT/WALK/RUN/DASH/TURN_DASH/SLIP_NET/
  READY_NET/READY_WALK_NET/RELAX_ROD (`m_player_common.c_inc:1314-1350`); `ENTER_BUILDING` (main index DOOR) →
  `aBEE_ACT_DISAPPEAR` (`:295`, fade + `Actor_delete`); anything else → ATTACK_WAIT, where it hovers and waits.
  Pitfall states (`mPlib_check_player_actor_main_index_Pitfall`) also send it to ATTACK_WAIT.
- Give up: never by time. Only DISAPPEAR (enter a door), `aBEE_ACT_CAUGHT` (net, `:222`), the sting completing
  (`:282-286`), `play_cleanup` (scene change), or wading (position frozen, `:359-371`). Actors are **not** deleted
  on an acre change (`Actor_info_dt` only runs in `play_cleanup`, `m_play.c:383`), and the bee has
  `ACTOR_STATE_NO_MOVE_WHILE_CULLED`, so it follows across acres and off-screen.
- No bee-chase music from a bare spawn: `BGM_BEE_CHASE` is started by the *shock* state
  (`m_player_main_shock.c_inc:47`), which the trap would skip; the bee itself plays `NA_SE_B0` every frame
  (`ac_bee.c:362`).

### Trigger plan
In `pc_ap_tick`, when the safe point says "own town, outdoors" (reuse `pc_ap_time_change_allowed(play)`,
`pc_ap_logic.c:1396`): pick an angle, spawn 1 (or N) bees at `player.pos + 40..160 units` (1-4 tiles) in that
direction, `y = player.y`, `block_x/block_z = play->block_table.block_x/_z` (as vanilla does), then clear the trap
cursor. Timing (measured from the code, not run): ~1.9 s of fade-in and descent before it moves, then it closes
about 2 world units per frame (120/s) on a running player, so 1 tile ≈ +0.3 s, 3 tiles ≈ +1 s, 4 tiles ≈ +1.3 s
before the first possible sting. That is the "no instant sting" the design wants; 3-4 tiles is the useful range.
Adding a `mPlib_request_main_shock_type1` would also give the vanilla surprise jingle/chase BGM (not researched:
shock + trap interaction).

### Hooks needed
None. `Actor_info_make_actor` is in `m_actor.h`; `pc_ap_tick` runs at the end of `Game_play_move`
(`m_play.c:621`), after the actor list was walked, so adding an actor there is safe (vanilla adds the bee from
inside the actor walk).

### Risks
- Actor budget (`mAc_MAX_ACTORS`); 1-5 bees is nothing.
- `player_bee_chase_flag` stays TRUE if the bee is deleted without a sting/catch (net code clears it at
  `m_player_main_notice_net.c_inc:104`, sting at `m_player_main_stung_bee.c_inc:80`); it is common data, cleared at
  every load anyway.
- Spawning while the player relaxes a rod: the sting request only sets `relax_rod.bee_flag`
  (`m_player_main_stung_bee.c_inc:5-9`); gate that out or accept a delayed sting.
- A bee counts as an insect for the QoL/insect systems; catching it gives a bee for the museum/journal (harmless,
  arguably nice).

Confidence: **verified in code**; not run.

### 2. Gyroid face

### Mechanism (verified in code)
The "gyroid face" is the **decoy face**: `Common_Get(player_decoy_flag)` (`m_common_data.h:253`), set by the
anti-cheat path when the player's data is loaded with `exists == FALSE` ("was out travelling", i.e. the game was
reset during a visit): `src/game/m_start_data_init.c:438` with the comment `// set "gyroid face" flag`, next to the
punishment (pockets/wallet/deliveries erased).
- Face source: `mPlib_Get_UseFaceRom_index` (`m_player_lib.c:971-986`) adds `decoy * 32` (texture) / `decoy * 32`
  (palette offset), i.e. a second set of 32 face textures+palettes lives in `RESOURCE_FACE_BOY`;
  `mPlib_Get_UseFaceTexRom_p_common` / `mPlib_Get_UseFacePalletRom_p` (`:990-1020`) select it.
- Applied to the live face bank by `mPlib_change_player_face(game)` (`:1288`): 0xE00 byte texture DMA + palette DMA
  into `mPlib_get_player_face_p(game)`. Called from `Player_actor_ct` (`m_player.c:665`, every scene load) and the
  bee-sting swell (`m_player_main_stung_bee.c_inc:81`).
- The flag is **not saved** (common data; `common_data_reinit()` bzeroes it at every load, `m_common_data.c:13`).
  So "set flag + call `mPlib_change_player_face`" is reload-scoped by construction.
- Save-path audit (the risk): `m_card.c` (GC only, excluded on PC, `pc/CMakeLists.txt:207-208`) uses the flag at
  `:3437-3443` (save BAK: player 1 keeps `exists = TRUE`, others clear the flag), `:4828-4830` (load, start_cond 1:
  `exists = FALSE`) and `:5102` (write main: `exists = TRUE`, equipment cleared). Because `common_data_reinit()`
  clears the flag at every load, `:4828` can only fire on the load whose own `mSDI_StartDataInit` just ran the
  punish path — i.e. a trap-set flag can never reach that line. Net effect on GC: a normal save clears the flag
  (`:3442`, face texture stays until the next player ct), nothing else. On PC `pc_m_card.c` never reads the flag
  (verified: no reference) and `exists = FALSE` is only set by travelling (`pc_m_card.c:1098`). So the trap is save
  safe on both.
- Side effect worth knowing: while the flag is set, `Player_actor_set_eye_pattern_Notice_bee`
  (`m_player_main_notice_bee.c_inc:53`) does not restore the normal eye pattern after a bee notice — cosmetic only.

### Trigger plan
Trap fires (any play scene): `Common_Set(player_decoy_flag, TRUE)`, then if
`Common_Get(player_actor_exists)` call `mPlib_change_player_face((GAME*)play)`. Each play frame while the sidecar
timer runs: if the flag is FALSE (fresh load, or GC cleared it at a save) set it + reload the face once. Nothing to
undo at expiry: the timer only stops re-applying, so the face stays until the next load (which is exactly the
design: "clears on the first reload after >= 10 minutes of play").

Safer alternative with no flag at all (if GC testing shows surprises): copy the decoy texture+palette bytes
yourself (`JW_GetAramAddress(RESOURCE_FACE_BOY)` + `(32 + face + sex*8 + swell*16) * 0xE20`, palette at +0xE00)
into `mPlib_get_player_face_p()`; restore by calling `mPlib_change_player_face` at expiry. ~20 lines, no flag, no
save-path questions, but duplicates the (static) index math.

### Timer / play-time counter
`pc_ap_session_seconds()` (`pc_ap_logic.c:1287`) is wall clock since the first play frame this launch and
`g_ap.play_frames` is play frames this launch — neither survives a reload. Keep it in the sidecar, in play frames
(the tick does not run while paused):
`[traps] face_frames = 36000` (10 min of play at 60 Hz), decremented once per play frame while > 0; saved with every
sidecar write (so a reload's save writes the remaining value). 0 = expired → never re-applied → gone after that
load. Same field shape for the foliage trap (`foliage_frames`).

### Hooks needed
None.

Confidence: **verified in code** (flag, index math, reload behaviour, save paths). Not visually verified (I did not
render the decoy face; the "gyroid" name comes from the decomp comment at `m_start_data_init.c:438`).

### 3. Resetti on the next load

### Mechanism (verified in code)
`Private_c.reset_code` is armed by the game while playing and detected on the next load:
- PC (`pc/src/pc_m_card.c`, `m_card.c` is not compiled): `pc_save_pre_write_side_effects(save_mode)` (`:235-268`)
  clears the code on a full save (`save_mode == 0`, i.e. quit save, pause Save and Date & Time — all go through
  `mCD_SaveHome_bg(0)`, `pc_ap_logic.c:1564` and `:1510`) and arms it on a door save. The load side
  (`mCD_InitGameStart_bg`, `:788-806`) sets `reset_flag` and bumps `reset_count` if the code is still set, then
  arms a new code and (start_cond 1) writes the save back.
- GC: `mCD_SaveHome_bg_set_data` (`m_card.c:3325-3345`) calls `mCD_ClearResetCode()` when `_04 == 0`; the load side
  is `mCD_InitGameStart_bg_make_data` case 1 → `mCD_SetResetInfo` (`m_card.c:3301`) + `mCD_SetResetCode`.
- `reset_flag` → `mAc_PROFILE_RESET_DEMO` when player select exits (`ac_npc_p_sel2_talk.c_inc:520-539`), i.e.
  Resetti appears in the town right after the load. While it is set, submenus and our Date & Time / Save are
  blocked (`pc_ap_logic.c:1390`) and no new bee trees (`m_player_lib.c:3635`).
- The AP reloads take this path: `aNPS2_pc_reload` (`ac_npc_p_sel2_talk.c_inc:1275-1320`) calls
  `aNPS2_setup_load_data` → `mCD_InitGameStart_bg(..., mCD_START_COND_1, ...)` on both platforms, so the reset
  check runs for the pause Save and for Date & Time exactly like a normal load.
- "Disable Resetti": `g_pc_settings.disable_resetti` is checked in `pc_m_card.c:794` (PC) and inside the existing
  `#ifdef AP_HOOKS` block of `mCD_SetResetInfo` (`m_card.c:3303-3308`, GC). `ZURUMODE2` suppresses it too.
- Birthday: `mCD_CheckResetCode` (`m_card.c:3281`) / `pc_check_reset_code` (`pc_m_card.c:220`) zero the code when
  `mPr_FLAG_BIRTHDAY_ACTIVE`, and the PC
  shim clears it explicitly before checking (`:791-794`). The flag is (re)computed in the AP reload path as well
  (`aNPS2_pc_reload` → `aNPS2_chk_setup_birthday_demo`). So a pending Resetti trap that lands on the birthday load
  is silently eaten.

### Trigger plan
Trap fires anywhere (no scene gate): set a pending flag and make sure the save keeps the code armed.
- PC: in `pc_save_pre_write_side_effects`, with `save_mode == 0` and pending set: skip `priv->reset_code = 0`
  (keep the armed code), or arm one if it is 0, then clear the pending flag. Everything else unchanged. No decomp
  edit.
- GC: same idea needs one condition in `mCD_SaveHome_bg_set_data`, e.g.

  ```c
  if (_04 == 0
  #ifdef AP_HOOKS
      && !pc_tr_resetti_pending() /* keeps the armed code */
  #endif
     ) {
      mCD_ClearResetCode();
  }
  ```

  plus one term in the existing AP block of `mCD_SetResetInfo` so the trap is not suppressed by Disable Resetti:
  `if (g_pc_settings.disable_resetti && !pc_tr_resetti_pending()) return;`
- The trap needs **no sidecar field**: `reset_code` lives in the player save, and while playing the on-disk save
  already has a code armed (both platforms re-write the save at load with a fresh code). A save while the trap is
  pending is the only case that would disarm it — that is what the two hooks handle.
- Escalation: each Resetti adds 1 to the permanent `reset_count` (`reset_count == 4` is the long lecture,
  `m_player_common.c_inc:4300-4314`). A trap should probably set/cap the count (open question 3 in deathlink.md).

### Risks
- The pending flag lives in memory; if the player quits *without* saving after the trap fires, the code is already
  armed from the load → Resetti still happens. Only "trap fires, then a save, then a crash" loses it, which is
  fine (an armed code is on disk again from the next load).
- A DeathLink/inventory-clearing punishment is *not* involved: `exists` is untouched.
- Multiworld deaths/traps before the next load: one Resetti (the code is one bit of state).
- Birthday eats it (see above); could keep the pending flag set until a load actually shows Resetti if that
  matters.
- While `reset_flag` is set, `pc_ap_time_change_allowed` and `mPlib_able_submenu_type1` block menus, so a trap
  cannot be applied during Resetti — the safe point already handles that.

Confidence: **verified in code** on both platforms' paths (not run).

### 4. Pitfalls

### Mechanism (verified in code)
- Storage: the tile's FG item becomes `BURIED_PITFALL_HOLE_START + hole_no` = `0x2A..0x42`
  (`bIT_common_bury_after`, `src/bg_item/bg_item_common.c_inc:660-668`; **no deposit bit** is set, unlike buried
  items — `bIT_common_hole_throw` `:690-700` sets `mFI_Wpos2DepositON` only for the plain BURY case). `hole_no`
  is the ground-shape index 0..24 from `mCoBG_GetHoleNumber(pos)` (`m_collision_bg_info.c_inc:449`). `0x43..0x5B`
  (`BURIED_PITFALL_HOLE_RSV`) are the transient "fallen in" items (`bIT_actor_pit_fall`, `:3154`).
- Visible: `0x2A..0x42` map to `bIT_DRAW_TYPE_CRACK00_G` (`bg_item/bg_winter_item_data.c_inc:44-70`), a **ground
  crack** (sand variant if the unit is sand/beach, `fg_no2fg_type` `bg_item_common.c_inc:1962-1968`). So a buried
  pitfall shows a crack — a trap leaves 1-5 cracks around the player, which is visible but not a big sign.
- Trigger: `Player_actor_check_pitfall` (`m_player_common.c_inc:6578`, called every frame from
  `m_player_other_func.c_inc:271`). It needs (a) the main index in `{WAIT, WALK, RUN, DASH, TURN_DASH, SLIP_NET,
  READY_NET, READY_WALK_NET, PUSH_SNOWBALL}` (`:6586-6700`) — **WAIT is included, so standing on it also triggers
  it** — and (b) the player within 19 units of the *tile centre* (`:6720`), i.e. the middle 38 of the 40 unit
  square. Then `pit_fall_proc` → `bIT_actor_pit_fall` → the fall animation, the tile becomes RSV then a plain
  hole. Villagers fall in too (`ac_npc_think.c_inc:528-530`).
- Valid tiles: `mCoBG_GetHoleNumber(pos) != -1` (diggable ground shape) and `mCoBG_CheckHole_OrgAttr(attr)`
  (`m_collision_bg_info.c_inc:465`, grass/soil/sand/hole attributes), FG item `EMPTY_NO`
  (`mFI_GetUnitFG(pos)`), no deposit bit (`mFI_Wpos2DepositGet(pos)`), and no water (wrong attribute → filtered).
  Build/bridge footprints normally need the `cancel` table (`mAGrw_SetCancelUtInfo`), but there the player cannot
  stand on the unit centre, so the pitfall can never fire and only an invisible crack appears — acceptable
  (rail/bridge attributes are not diggable anyway).
- Tile math: `mFI_Wpos2UtNum` for the player's unit, ±2 in `ut_x`/`ut_z`, `mFI_UtNum2CenterWpos` both validates
  and gives the centre (global UT coordinates; a neighbour acre is fine).
- Snow: no re-check found; the crack draw type is the same all year (the winter table is the same table).

### Trigger plan
In `pc_ap_tick` at the town-outdoors safe point: roll 1-5, then for each count pick a random unused tile of the
5x5 (player tile included), validate, and `mFI_UtNumtoFGSet_common(BURIED_PITFALL_HOLE_START + hole_no, ut_x,
ut_z, FALSE)`; one `mFI_SetFGUpData()` at the end (rebuilds bg item draw+collision tables, same call
`mFI_SetFG_common(..., TRUE)` uses). Burying under the player stings immediately on the next frame (WAIT is in the
list) — that is the requested behaviour but it is the harshest variant of the trap.

### Hooks needed
None (all functions exported: `m_field_info.h:286-341`, `m_collision_bg.h:442-455`).

### Risks
- If the 5x5 has fewer than 5 valid tiles (beach, river bank, dense trees) place fewer; never overwrite an item.
- Nothing prevents a *second* trap from re-using tiles that already hold a pitfall: the `EMPTY_NO` requirement
  already covers it (a buried pitfall is not `EMPTY_NO`).
- The crack uses the pre-computed hole variant; a wrong `hole_no` would look misplaced on slopes, so use
  `mCoBG_GetHoleNumber`, do not invent one.
- A buried pitfall in the save survives reloads until triggered/dug up (fine) and a villager can fall in first.

Confidence: **verified in code**; not run.

### 5. Weeds

### Mechanism (verified in code)
- Daily growth: `mAGrw_SetGrass(now_time, grow_time, cancel)` (`src/game/m_all_grow_ovl.c:2864`), called once per
  real day from `mAGrw_RenewalFgItem_ovl` (`:3183`), which runs at every land-scene init
  (`mFM_FieldInit` → `mAGrw_RenewalFgItem`, `m_field_make.c:1240`) but only proceeds when the 6 AM grow boundary
  has passed.
- Rate: `mAGrw_GetGrassMax` (`:2773-2789`) = `(interval_days(grow_time, now) + 1) * mAGrw_GRASS_PER_DAY`, with
  `mAGrw_GRASS_PER_DAY 5` (`m_all_grow_ovl.h:25`). A normal play day gives 5; three days away gives
  `(2+1)*5 = 15`. **"2-3 days of weeds" is only 10-15 weeds in the whole town** — flag for the design.
- Placement rule per unit: FG item `EMPTY_NO`, `mCoBG_Attribute2CheckPlant(attr, &pos) == mCoBG_PLANT4`
  (fully growable/plantable ground, `m_collision_bg.h:24`), cancel bit clear (structure footprints:
  `mAGrw_SetblockCancelUtInfo`, `:2198`), a random candidate unit (0..`u8` count) per chosen acre; the 12-slot
  grass table is 4x `GRASS_A`, 4x `GRASS_B`, 4x `GRASS_C` shuffled (`mAGrw_MakeGrassTable`, `:763`).
- Live redraw: the FG item array the growth writes is **the save** (`g_fdinfo->block_info[].fg_info.items_p`
  aliases `Save_Get(fg[bz][bx])`, `m_field_make.c:169-205`), and `mFI_SetFGUpData()` makes
  `bg_item_common_move` rebuild its draw and collision tables next frame
  (`bg_item_common.c_inc:3109-3111`, `m_field_info.c:1585`). So **no acre reload is needed** — but the flag must be
  set by hand: the vanilla daily growth runs at field init, before the tables are built, so it never needs it.
- QoL "no weeds" (`pc_ap_qol_no_weeds`, `m_all_grow_ovl.c:3113-3120`) forces `clear_grass` at every day start,
  which calls `mAGrw_ClearGrass()` (`:2949`) and wipes the whole town. Trap weeds therefore disappear at the next
  6 AM while that setting is on (a few hours at most).

### Trigger plan
Two options:
1. **Port copy (~30 lines, no decomp edit)**: count candidates in one pass (25 acres x 256 units, `EMPTY_NO` +
   `mCoBG_Attribute2CheckPlant`), then place `weeds` items by reservoir/second-pass selection so the whole town is
   covered, using the 12-slot GRASS_A/B/C pattern, `mFI_UtNumtoFGSet_common(..., FALSE)`, then
   `mFI_SetFGUpData()`.
2. **Un-static the vanilla function (decomp edit, same pattern as `mAGrw_ClearAllCarp`)**:
   `mAGrw_SetGrass` and `mAGrw_SetCancelUtInfo` get `#if !defined(TARGET_PC) && !defined(AP_HOOKS) static #endif`
   plus header externs (precedent: `m_all_grow_ovl.c:1612-1615`, `include/m_all_grow_ovl.h:171`,
   called from `pc_ap_timesanity.c:246`). Then call
   `mAGrw_SetCancelUtInfo(cancel); mAGrw_SetGrass(now, &grow_time, cancel);` with `cancel` a
   `u16[FG_BLOCK_TOTAL_NUM * UT_Z_NUM]` static in port code. `grow_time` = now minus `N-1` days gives exactly
   `N*5` weeds (see the formula above), `N = 2..3`.

I would pick 1 (zero decomp risk, and the simplified rule is easier to reason about); 2 is less code but touches a
matching overlay.

### Hooks needed
None with option 1; two `#if` guards + two header lines with option 2.

### Risks
- 10-15 weeds over ~200 acres is almost invisible (and the town rating barely notices); consider exposing the day
  count or a bigger multiplier (open question).
- "No weeds" QoL wipes it at the next day start (see above). A full bypass would need either a one-line hook
  around `mAGrw_ClearGrass` while a weed trap is pending, or re-applying; simplest is to accept losing them at
  6 AM.
- Placing weeds under a build footprint draws them into the building (invisible); harmless, skipped entirely with
  option 2.

Confidence: **verified in code**; not run.

### 6. Cockroaches

### Mechanism (verified in code)
- Per-house saved counter `homes[0..3].goki.num` (0..10, `mCkRh_MAX_NUM`, `include/m_cockroach.h`), plus
  `homes[].goki.time` (last visit) and the island cottage's own copy.
- Daily: `mCkRh_DecideNowGokiFamilyCount(player_no)` (`m_cockroach.c:187`) at every load/day change
  (`m_start_data_init.c:430/445/527`): after a >6 day gap it adds `days - 6` (or `days` if already infested),
  clamped to 10. Ends with the QoL hook `pc_ap_qol_cockroaches()` (`:223`, `pc_ap_qol.c:196`) which zeroes all
  houses when "no cockroaches" is on.
- Spawn: on entering the room, `My_Room_Actor_ct` sets `goki_ct_proc = aMR_GokiInfoCt`
  (`ac_my_room.c:1798`), the first room move runs it (`ac_my_room_move.c_inc:2996`): `min(num, 3)` cockroaches
  (`aMR_GOKI_MAX 3`), the first one next to the player (+ surprise), each spawn decrements the saved count
  (`mCkRh_MinusGokiN_NowRoom`) and the exit adds the visible ones back (`aMR_GokiInfoDt`). More appear when the
  player moves furniture (`aMR_MakeGokiburi`). Your own house only (`mCkRh_NowSceneGokiFamilyCount`,
  `m_cockroach.c:284`).

### Trigger plan
Set the count directly, no scene requirement:
`pc_ap_my_home()->goki.num = 3..10` (own house index via `mHS_get_arrange_idx(player_no)`, `goki.num` is u8) — or
`mCkRh_PlussGokiN_NowRoom(n, Save_Get(scene_no))` (`m_cockroach.c:233`) when the player is inside. They show up
the next time the house is entered, max 3 at a time.
To survive a day change while "no cockroaches" is on (that QoL wipes the counter at 6 AM), keep a sidecar
`[traps] goki = n` and re-assert `home->goki.num = n` in the tick until the player has been inside the house
(cheap, idempotent), then clear it. That also covers "trap fired outdoors, player saves and quits before entering".

### Hooks needed
None.

### Risks
- Value must stay within 0..10 (`mCkRh_GokiFamilyCount2Good` clamps on the engine side; a raw write should clamp).
- Writing the file's `goki.num` while the room is already open does nothing until the next visit.
- The daily `goki.time` update (`mCkRh_SavePlayTime`, called from the save path on both platforms) is untouched, so
  vanilla cockroach growth still happens as usual afterwards.

Confidence: **verified in code**; not run.

### 7. Foliage colour

### Mechanism (verified in code, one GC unknown)
Two separate palette sets feed the field:

1. **Ground / cliff / bush / beach (+ rail)**: RAM TLUTs `earth_pal_dummy`, `cliff_pal_dummy`, `bush_pal_dummy`,
   `rail_pal_dummy`, `beach_pal_dummy2` (16 u16 RGB5A3 each) in `src/game/m_bg_tex.c`, declared in
   `include/m_bg_tex.h`. They are filled by `mFM_LoadBGCommonMonthlyPal` (`m_field_make.c:1074-1099`) from the
   season table `mFM_{earth,cliff,bush,rail,beach}_pal[12][16]`, called from `mFM_LoadBGCommonTex` (`:1101`), which
   runs at every land-scene init (`mFM_FieldInit`, `:1221`) and on the island season swaps `mFM_toSummer` /
   `mFM_returnSeason` (`:1744-1757`). The ROM ground display lists load them per frame with
   `gsDPLoadTLUT_Dolphin(15, 16, 1, earth_pal_dummy)` (e.g. `src/data/model/rom_museum4.c:182`).
2. **Weeds / flowers / trees**: `mFM_pal_area[11][16]` (`m_field_make.c:77`), filled by
   `mFM_SetFieldPal` (`:629`) + `mFM_SetFGPal` (`:606`) at field make (`:875`), reached through
   `mFI_GetFieldPal()` → `g_fdinfo->field_palette` (`m_field_info.h`/`m_field_make.h:194-208`). The bg item actor
   copies those pointers once at ct (`bg_item.c:262-268`) and re-uploads all 7 as TLUTs every frame
   (`bg_item_common.c_inc:420-426`).

Cache behaviour:
- **PC: works live.** The texture cache keys CI textures on a content hash of the TLUT data
  (`pc_gx_texture.c:41-44, 91-108, 628-637`), dereferencing the palette pointer at bind time, and `GXLoadTlut`
  stores only the pointer (`:818-826`). Overwriting the buffer in place changes the hash → new texture with the new
  colours. `emu64::dl_G_LOADTLUT` skips a TLUT reload when the address is unchanged (`emu64.c:3844-3860`) but its
  PC-only first-word check forces one when entry 0 changes.
- **GC: unknown, likely needs help.** The same emu64 skip exists, and the `s_tlut_first_word` re-check is
  `#ifdef TARGET_PC`. If it really skips, the TLUT hardware state keeps the old palette until something else
  occupies that TLUT slot, so writing RAM alone would show nothing. Two candidate fixes: (a) include palette entry
  0 in the transform on PC only won't help GC; (b) reset `tlut_addresses[]` (needs a tiny `#ifdef AP_HOOKS` helper
  in `emu64.c`) or (c) point the display lists at a second palette buffer (they are ROM display lists with a baked
  address: `mFM_pal_area` is fixed, so for the ground palettes we would have to patch the DL word — not worth it).
  Also worth checking whether `GXLoadTlut` is a CPU copy (then no `DCStoreRange` is needed) — the game itself
  never flushes these palettes.
  A cheap probe settles it: on a GC build, write a constant colour into `earth_pal_dummy` from the tick and look
  at the ground in Dolphin; if unchanged, the address skip is the cause.

### Transform proposal (readable, absurd)
RGB5A3: bit 15 set = opaque, R5 G5 B5 in bits 14-10/9-5/4-0; bit 15 clear = A3 R4 G4 B4 in 14-12/11-8/7-4/3-0.
Keep alpha and luma, rotate the channels (a ~120° hue rotation), and leave very dark entries alone (they are
outlines/shadows):

```c
// rotate channels: r'=g, g'=b, b'=r (green grass/trees go red, brown earth goes blue)
// entries with luma < ~6% stay untouched so nothing turns into a black blob
if (v & 0x8000) {
    int r = (v >> 10) & 0x1F, g = (v >> 5) & 0x1F, b = v & 0x1F;
    if (r + g + b >= 6) v = 0x8000 | (g << 10) | (b << 5) | r;
} else {
    int a = (v >> 12) & 0x7, r = (v >> 8) & 0xF, g = (v >> 4) & 0xF, b = v & 0xF;
    if (r + g + b >= 3) v = (a << 12) | (g << 8) | (b << 4) | r;
}
```

No entry can become black or lose contrast, alpha is preserved. Transform all 16 entries of the 5 bg palettes and
the 11 `mFM_pal_area` palettes (the earth/cliff/bush entries exist in both sets; transforming both keeps BG and
effect/actor draws agreeing).

Apply idempotently: snapshot the pristine 16 values per palette when the trap starts (and again when
`Save_Get(scene_no)` / `Common_Get(time.term_idx)` changes), then each play frame in the town write
`transform(snapshot)` (16 x 16 u16 = 512 bytes/frame, negligible). At expiry write the snapshot back (or leave it:
the next scene load restores vanilla via `mFM_LoadBGCommonTex`/`mFM_SetFieldPal`).

### Hooks needed
None, if the palettes are written from the tick as above.

### Risks
- GC TLUT upload (above) — the main open item.
- Entering the insect museum room forces `term = mTM_TERM_4` (`m_field_make.c:643-645`), the island uses
  `mFM_toSummer`/`mFM_returnSeason`: both refill the palettes, so the tick must re-apply (it does) and the
  snapshot must be refreshed when the term changes, else the restoration writes a stale season.
- Restoring a stale snapshot after a season change mid-trap would show the wrong season until the next scene load
  (rare: needs the 25 Feb/May/Aug/Nov boundary inside 10 minutes).
- PC: each distinct palette set creates a new cached texture (fine, 1-2 entries per trap).

Confidence: mechanism **verified in code**; PC live update **verified in code** (content hash), GC **guess**
(needs the probe above).

### Item tracking (fire once)
Received items are the DLL's list: `ap_getitemcount()` / `ap_getitem(idx)` / `ap_getitem_sender(idx)`, rebuilt from
the server's `ReceivedItems` on every (re)connect, so all items come again after a reconnect. The established
pattern is a **cursor = "number of my items already handled"**, stored as an int in the AP sidecar, and a scan for
the N-th matching item in list order:
`pc_ap_money_next_unmailed` / `pc_ap_money_mark_mailed` (`pc_ap_money.c:28-46`, `[money] mailed`), same in
`pc_ap_tools.c`, `pc_ap_fruit.c`, `pc_ap_furniture.c`. Cursors survive reloads and reconnects; `ap_item_count(id)`
(`pc_ap_ftr_received`) is the count-based alternative (not enough here: a trap may repeat).
For traps: `[traps] applied = N`, `next = the N-th item in the list whose id is a trap id`, and `applied++` only
after the trap was actually applied (so a queued trap is retried after a load). One cursor for all trap kinds,
applied in list order; a trap that cannot be applied yet keeps the cursor where it is (everything behind it waits —
which also keeps the ordering reproducible). Where to put the module: `pc/src/pc_ap_traps.c` /
`pc/include/pc_ap_traps.h`, registered in `g_ap` (`pc_ap_logic.c:123-162`), its `init`/`load`/`save` next to the
others (`pc_ap_init` `:168`, `pc_ap_load` `:287`, `pc_ap_save` `:317`), and called from `pc_ap_tick` (`:1658`).
`PC_AP_STATE_VERSION` needs no bump for new keys (`pc_ap_state.h:9-12`: a missing key means the old behaviour,
upgrades only for removed/changed keys); the GC card file has room (`gc_ap_state_card.c:GC_AP_STATE_MAX`), so a
`[traps]` section is free. `PC_AP_STATE_VERSION`/`slot_data_version` only if trap options go into slot_data (they
would, for `trap_weights`).

Two traps in the same tick: fine to apply all due ones; the Resetti one only sets a flag.

**New-save hazard**: a fresh sidecar means `applied = 0`, so a player who already has 20 trap items would get all
of them at the first play frame of a new town. The trap loader should, when the sidecar is missing, start
`applied` at the current number of trap items in the list (skip the backlog). The other modules deliberately do
not (bags and fruit should be paid out on a new town); traps are different.

### Safe-point gate
Reuse the existing one: `pc_ap_time_change_allowed(play)` (`pc_ap_logic.c:1396`) =
`Save_Get(scene_no) == SCENE_FG` + `pc_ap_own_town_menu_allowed` (`:1386-1394`: `pc_ap_in_game` +
not island + not a foreigner + no `reset_flag` + no first intro + no Nook job + `mPlib_able_submenu_type1`).
`pc_ap_in_game` (`:546`) additionally requires `mSM_PROCESS_WAIT` (no menu), no demo/talk, no scene wipe.
Per trap:
- Bees, pitfalls, weeds: `pc_ap_time_change_allowed` (own town, outdoors).
- Cockroaches: no scene requirement (write the save + re-assert); optionally only when not in a menu, for the
  toast.
- Gyroid face: `pc_ap_in_game` is enough (any scene with the player actor).
- Foliage: `pc_ap_time_change_allowed` (the palettes only matter in the town; the island is closed in AP mode).
- Resetti: no gate (it is a flag/state change).
`pc_ap_tick` runs once per play frame at the end of `Game_play_move`, after the actor walk and the message system,
so actor spawning and FG item writes are safe there.

### Files changed
- none (research only). This report is the only new file.

### Acceptance
- Task asked for a report only, no code: `ignore/pi-reports/2026-11-27_trap_research.md` written (this file). No
  source file changed, nothing built (this task has no build/test acceptance and `ignore/` is gitignored).

```
$ git status --short
(no output: the tree is clean; the report lives under the gitignored ignore/)
```

### Assumptions and deviations
- Traps are identified by their AP item ids; the report assumes a new id range that is not a valid game item
  (like `PC_AP_BEACH_ITEM_START`, `pc_ap_shellsanity.h:27`) and that trap items are filler-classified in the
  apworld. Not designed here (apworld work, out of scope).
- "2-3 days of weeds" read literally as the game's daily growth (5/day → 10-15 weeds).
- 10 minutes = 10 min of *play frames* (600 s x 60 Hz = 36000 frames), matching "10 minutes of play".
- I did not run any runtime probe. Building the game and driving a render test would have settled (a) what the
  decoy face looks like and (b) whether the PC palette recolour shows immediately; both are already answered by
  the code for PC (content-hashed TLUT cache, `pc_gx_texture.c:628-637`) and the GC question needs hardware/Dolphin
  anyway, which the runtime rules reserve for the user.

### Where I got stuck
- The GC TLUT-reload question (foliage): `emu64::dl_G_LOADTLUT` (`emu64.c:3826-3886`) skips the `GXLoadTlut` when
  the palette address is unchanged, and the content-change re-check is PC only. Whether the GC build therefore
  needs a forced reload is unresolvable by reading alone; I could not run a GC build. I did not change or probe
  `emu64.c`.
- `player_decoy_flag` on GC looked dangerous at first (`m_card.c:4828` writes `exists = FALSE`, and
  `m_start_data_init.c:424-450` then wipes the inventory). Tracing `common_data_reinit` (every load clears the
  flag) showed the trap-set flag can never be TRUE at that point, so it is save safe on both platforms. Wrong turn
  worth recording: the teardown is only reachable from the punish path itself.
- I could not find any vanilla code that changes an *existing* palette's contents at the same address at runtime
  (season swaps reload at scene init), so the game itself gives no evidence about the GC emu64 skip.

### Open questions for the user
1. Weeds: vanilla growth really is 5 weeds per game-day (whole town), so "2-3 days" = 10-15 weeds. Keep that, or
   scale it up (e.g. 3 days = 15 but spread over the player's acre) / make the day count an option?
2. Bees: the bee is faster than a running player (8.9 vs 4.875 server units), so the only reliable escapes are a
   door, a net or the QoL "Easier Critter Catch". Spawn distance is therefore the real difficulty knob (1-4
   tiles). Also: also request the shock (surprise jingle + bee chase BGM), or spawn silently?
3. Gyroid face: use `player_decoy_flag` (1 line, reload-scoped, save safe) or copy the decoy texture bytes
   directly (no flag, ~20 lines)? And is "visible until the next reload after 10 minutes of play" still what you
   want (it can be minutes of real time if the player reloads early)?
4. Resetti: should the trap's Resetti add to the permanent `reset_count` (lecture escalates, 4 = long) or stay at
   the current level? And keep it when the next load is the player's birthday (currently vanilla clears it)?
5. Pitfalls: burying one under the player triggers the fall on the next frame (standing counts as a trigger). Keep
   "player's tile allowed", or exclude it so the player sees the cracks first?
6. Cockroaches: re-assert the counter until the player enters the house (bypasses "no cockroaches" fully), or just
   set it once and accept the 6 AM wipe while that QoL is on?
7. Foliage: OK to gate to the town outdoors, and to accept "restores on the next scene load" rather than an
   exact restore? Any preference for the absurd transform (channel rotation = red grass, or a hue shift)?
8. New save with trap backlog: skip traps received before the town was created (recommended) or fire them?

### Notes for later
- `pc_ap_tick` (`m_play.c:621`) is the safe per-play-frame hook; it runs after `Actor_info_call_actor`, so actor
  spawning from the AP layer is fine.
- Facts worth keeping: `mFI_SetFGUpData()` is required after any runtime FG write done outside `mFI_SetFG_common`;
  `g_fdinfo->...fg_info.items_p` aliases `Save_Get(fg[bz][bx])`; the bee is always at max speed (the
  `abs_speed_angle` normalisation collapses); buried pitfalls show as `CRACK00_G` and do *not* set a deposit bit;
  `mAGrw_GRASS_PER_DAY` is 5.
- PC's texture cache is TLUT-content keyed (`tlut_hash`), `GXLoadTlut` stores only the pointer — palette recolours
  are live on PC without any invalidation. The open GC question is emu64's `tlut_addresses` skip.
- `player_decoy_flag` = the gyroid/decoy face; only the GC save path touches it, and only in paths a runtime set
  flag cannot reach.
- Resetti: PC `pc_save_pre_write_side_effects` vs GC `mCD_SaveHome_bg_set_data`; both platforms run the reset check
  in `mCD_InitGameStart_bg` on the AP reload path (`aNPS2_pc_reload` → `aNPS2_setup_load_data` → start_cond 1).

---
_Migrated from the legacy notes repository (research/trap_mechanics.md; first committed 2026-11-27). Original content preserved; links and paths adapted to this records layout._
