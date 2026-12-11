# Outdoor furniture (static, rotated) — feasibility

Research 2026-10-24 (agent sweep, read-only, not runtime-verified). Goal: furniture dropped outdoors shows as the
real model, facing the player's direction, blocks movement, picks back up. No push/pull/interaction.

## Paths
- Drop: `mTG_drop_proc` (m_tag_ovl.c:7348) -> `mTG_field_put_proc` (3944) -> `mTG_common_throw_put_field` (2891), the
  single choke point (signs -> `aSIGN_set_white_sign`, else `bg_item_clip->player_drop_entry_proc`). Facing:
  `GET_PLAYER_ACTOR(play)->actor_class.shape_info.rotation.y`.
- FG write: `bIT_actor_player_drop_entry` (bg_item_common.c_inc:1332), RSV_NO then the item after the drop anim.
- Leaf: `fg_no2fg_type` FTR0/FTR1 case (bg_item_common.c_inc:1977-1987) -> `bIT_TYPE_CAT_FTR`.
- Pickup: `Player_actor_CheckAndRequest_main_pickup_all` (m_player_common.c_inc:7495), outdoor branch 7570-7608
  reads FG via `mFI_GetUnitFG`; FTR is pickable from FG already. Don't use `request_main_pickup_furniture` (needs
  `my_room_clip`, NULL outdoors). Precedent: `pc_ap_ground_pickup` (m_player_main_pickup.c_inc:58-77).
- Room comparison: `mTG_room_put_proc` (4021) -> `mTG_drop_furniture` (3056).

## Drawing
- Profile: `aMR_GetFurnitureProfile` (ac_my_room.c:213), `furniture_quality[]` static in that TU -> needs an exported
  accessor. `mRmTp_FtrItemNo2FtrIdx`, `FTR_GET_ROTATION`.
- Models are linked symbols, loaded at startup on PC (pc_assets.c). Per-room banks only matter for furniture with
  `vtable->dma_proc` (umbrellas, mannequins, haniwa, famicom).
- `aMR_DrawOneFurniture` (ac_my_room_draw.c_inc:192) is nearly self-contained: lights, textures/palette, env map,
  translate -> RotateY -> scale, `aMR_DrawRegistModel` (plain DLs). Skeleton (`rig`) and unique (`vtable`) draws need
  FTR_ACTOR state / my_room actor -> exclude at first.
- No my_room actor in field scenes. No existing outdoor furniture rendering (`ac_arrange_ftr.c` is a stub).
- Draw hook: `bg_item_common_draw` (3394), port hooks 3436-3439, visible-block loop like `bIT_pc_tree_ap_draw` (3347).
  Reset render state after bg_item's billboard modes.

## Footprint / rotation
- Shapes (ac_furniture.h:58-63): TYPEA 1x1, TYPEB_* 1x2, TYPEC 2x2. Units: `aMR_SetInfoFurnitureTable` (779);
  TYPEB_0 rotation via `l_typeB0_table` (161); anchor `aMR_UnitNumber2Position` (695, TYPEC +half unit).
- Facing -> rotation: `aMR_JudgeBreedNewFurniture` (ac_my_room_move.c_inc:1938-1956): angle = rot.y + 0x8000,
  buckets S/E/N/W; special cases stego head/balloons +1, frog +2. 2x2 shift `square_offset_data` (1680).

## Collision
- Trees/rocks: columns from FG in `mCoBG_MakeOneColumnCollisionData` (m_collision_bg_column.c_inc:136-282), radius ~19.
  Easiest hook (no live data edits); 1x2/2x2 need a column per unit.
- Alternatives: `mCoBG_SetPlussOffset` (edits live data, redo per scene, undo on pickup); move-bg
  `mCoBG_RegistMoveBg` (proper rotated rects, 64 slots shared with structures, register per loaded block).

## Designs
1. Sidecar positions, FG stays empty: biggest risk is everything else thinking the unit is free (drops, digging,
   planting, weeds, tree growth, spawns, money rock, fruit). Many guards.
2. Recommended: keep the furniture item in FG (vanilla allows it, shows a leaf). Sidecar stores only rotation per unit
   (or default south). Swap leaf -> model in `fg_no2fg_type`/draw, column hook keyed on FTR in FG. Pickup, occupancy,
   save compat free; vanilla shows leaves. Start 1x1 + no vtable/rig; 1x2/2x2 need extra-unit occupancy (placeholder
   FG or guards) later.

## Risks
- Lighting/fog/env-map (`kankyo_map`) look outdoors; vtable/rig/tex_anim furniture; island + other-town keys.

## Decisions (2026-10-24, user)
- Safest storage: save FG keeps the plain (south) furniture item; a small per-save file holds `{unit, rotation,
  shown-as-model}`. Vanilla sees leaves. Entry dropped when the unit no longer holds that furniture (load + lazy).
- v1: 1x1 only, no vtable/rig; other shapes + animations wanted later (file format must allow them).
- Furniture on furniture wanted eventually (needs a second layer in the file; invisible/lost in vanilla).
- Placing only via a new item-menu "Place" option (hold R on Drop as fallback if the menu gets messy). Drop = leaf.
  Never convert an existing leaf.
- Own town only: island / other towns -> leaf.
- Gameplay setting to show models (on); interaction with stacked furniture when off still open.
- Outdoor lighting/look: prototype first (hardcoded piece by the house + screenshot).

## v1 built (2026-10-25, Claude; Wine-tested with tests/ui_shot/ftr_run.py, not user-tested)
- `pc/src/pc_outdoor_ftr.c` + sidecar section `[outdoor_ftr] pieces=ux:uz:rot:item,...` in ap_state.ini (not a
  new file after all: written with the save, so it can't get ahead of the save's FG). A piece is a model only while
  the save FG at its unit holds its item (`pc_outdoor_ftr_at`); pruned on sidecar save. A plain Drop on a unit
  clears its piece.
- Hooks (all `#ifdef TARGET_PC`): `m_tag_ovl.c` (tag types `mTG_TYPE_PC_FIELD_FTR(_BURY)`, "Place" wraps
  `mTG_field_put_proc`, `mTG_common_throw_put_field` reports drops), `bg_item_common.c_inc` (no leaf under a model;
  draw after bg_item), `m_collision_bg_column.c_inc` (signboard-like column r19 h45), `m_player_common.c_inc`
  (`Player_actor_Search_putin_item`: reached from the signboard probe at 35, else the column keeps the hand out of
  pickup range), `ac_my_room.c` (`aMR_pc_DrawPlain` etc.).
- Found while testing: round column = the player slides around a piece when walking into it off-centre (as with
  trees). Night lighting looks right; daytime not seen. The drop animation still shows a falling leaf, then the
  model appears.
- Next (wanted): 1x2/2x2 (extra units need blocking/guards), skeleton/unique-draw furniture, furniture on furniture.
- Kill switch (2026-10-25): every decomp hook is `#if defined(TARGET_PC) && defined(PC_OUTDOOR_FTR)` (the bg_item
  leaf skip a nested `#ifdef PC_OUTDOOR_FTR`); the define is in `pc/CMakeLists.txt` (on). Off = no Place, leaves,
  no column; pc_outdoor_ftr.c and the sidecar load/save stay, so the placed list survives. `aMR_pc_*` in
  ac_my_room.c stay un-gated (pc_outdoor_ftr.c links them; unused when off). Both builds warning-free.

## 1x2 / 2x2 (2026-10-25, Claude; Wine-tested with ftr_run.py: red sofa, Papa bear, round table; not user-tested)
- Profiles only use TYPEA (526), TYPEB_0 (118, turned by rotation: l_typeB0_table) and TYPEC (55).
- Placeholders: ITM_PAPER00 (one sheet) on the non-anchor units, via mFI_SetFG_common. Vanilla shows papers and can
  pick them up (fails safe; RSV_FE1F would block forever if the anchor leaf is picked up in vanilla). Nothing in
  m_all_grow sweeps paper (only spoiled turnips, shine spots, dead saplings, the dump's contents).
- Town rating: only the three trash items count as ground litter (mFAs_CheckDust), so no rating hook was needed.
- Sidecar unchanged: anchor + rot + item; units come from shape + rot. Intact = item on the anchor (or RSV_NO while
  falling) + placeholder on the rest; only intact pieces are models / columns / pickup redirects. Not intact: the
  leaf and papers show as items; picking up the anchor (any state) clears the papers still in place.
- Place no longer wraps the field drop (that tries the player's own unit first: the model would sit on the player,
  with no column there). `pc_outdoor_ftr_place`: the room's 5 look-at tries at the player's facing (no rotation
  retries), 2x2 tries the 4 squares around the looked-at unit; every unit empty, mCoBG_CheckPlace, in the town's
  acres, not the player's unit, within 4 of the player's ground height. Anchor via bg_item's drop entry (falling
  leaf), placeholders written at once.
- Pickup: `Player_actor_Search_putin_item` redirects any unit of an intact piece to its anchor (all 3 probes);
  `Player_actor_putin_item` calls `pc_outdoor_ftr_picked_up`.

## Skeleton furniture (2026-10-25, Claude; Wine-tested: 3 bug cases + the asteroid animate; not user-tested)
- Rough grep over src/furniture (profile initializers): plain 419, rig only 70 (39 fish, 26 insects, 5 other; no
  interactions, nothing in the room reads the FISH/INSECT flags), vtable ~210 (~60 look self-contained, ~65 switch /
  sound, ~75 reference the room actor, 4 need room banks). tex_anim: none outside vtable furniture.
- Rig: `aMR_pc_RigCt` / `aMR_pc_RigPlay` (the room's ct and per-frame play at speed 0.5) on an FTR_ACTOR per piece
  from a 24-slot pool in pc_outdoor_ftr.c (least recently drawn reused; played once per game frame), drawn with
  `aMR_DrawSkelShape` after the plain model. `aMR_pc_CanDrawPlain` = no vtable now.
- Next: vtable furniture through an allow-list, verified one kind at a time.

## Pop / shrink (2026-10-25, Claude; Wine burst-tested with ftr_run.py --fx; sounds not heard)
- Birth = aMR_FtrBirth's math (`pc_outdoor_ftr_birth_step`: sine squash, x0.4 / +1500 step per swing, done below
  0.02, dust pairs at frames 2 and 6, NA_SE_ITEM_HORIDASHI), started when the placed piece's leaf lands (anim state
  LANDING -> BIRTH in draw). Dust corners from the footprint's bounding box like aMR_GetDust4Position. Scale is
  pivoted at the middle of a 1x2 (the room only does that during birth).
- Bye = aMR_FtrBye: `pc_outdoor_ftr_picked_up` copies an intact piece into an 8-slot list drawn shrinking 1/12 per
  frame (gone below 0.25), dust at the start. No NA_SE_CLEAN_UP_FTR (the outdoor pickup has its own sound).
- Animations step once per frame (frame_counter dedupe) with dt (dt_num_60fps_frames).

## Unique-code (vtable) furniture (2026-10-25, Claude; Wine grid-tested, sounds not heard; not user-tested)
- Runner in ac_my_room.c: `aMR_pc_ActorCt` (aMR_FurnitureCt standing + placed switch default: on unless TOGGLE /
  START_DISABLED, rig ct, vtable ct_proc(actor, NULL bank)), `aMR_pc_ActorMove` (texture scroll, rig play,
  move_proc(actor, NULL room, game, NULL bank), switch_changed_flag cleared), `aMR_pc_ActorDt`; draw_proc after the
  plain model with the room's matrix loads. Same 24-slot pool as the skeletons (dt on reuse).
- Allow-list `pc/src/pc_outdoor_ftr_allow.c` (profile pointers, 114): the vtable profiles whose file doesn't touch
  the room actor / my_room clip / aMR_*, the bank arg, or the player (grep classification), minus gyroid (HANIWA)
  and umbrella; iam_ike_k_count01 has no item index. All 10 grid batches (tests/ui_shot/ftr_run.py --grid N with
  ftr_grid_block.c.txt pasted in) placed, no crash, every model drawn as expected (clocks show the time, fires
  burn, train set, birdcage = sum_pet01). Unsure: yaz_mario_flower / kon_cracker look (not compared with indoors).
- Not done: A-press switching (+ saving each piece's switch), room-dependent vtable furniture (~88 files).
- Harness: the grid block finds the nearest 14x10 structure-free, placeable, level area (within 24 units), clears it,
  places 12 candidates (4x3, 2 apart / 3 rows) and moves the player south of it (the camera shows ~9 units across).

## Design cleanup (2026-10-25, Claude; Wine burst-tested pop/shrink with the train set)
- Room helpers reused instead of copied: `aMR_GetPlayerLookAtUnit`, `aMR_GetDustAngle` un-static on PC
  (`#ifndef TARGET_PC static`); the unit test keeps an equivalent look-at stub only so placement order is real.
- Logic out of draw: `pc_outdoor_ftr_update` (bg_item_common_move, behind PC_OUTDOOR_FTR) steps the pop / shrink
  and the actor pool once a frame; draw only draws (no more frame dedupe). Squash scale stored in the anim state.
- Prune is explicit: `pc_ap_before_save()` (pc_m_card.c, home-town saves) runs it before the game save is copied out.
  Fixes a bug where prune ran inside pc_ap_save, after the .gci was written, so cleared placeholders only reached
  the game save on the next save.
- Kept as copies on purpose: aMR_pc_DrawPlain (aMR_DrawOneFurniture needs the room, decomp must match),
  aMR_pc_ActorCt (aMR_SystemAnimeCt_UniqueCt passes aMR_FtrNo2BankAddress, stale outside a room), birth/bye math
  (room versions use room fields / collision edges), rotation buckets and 1x2 offsets (inline in room code).
- Shelved (user, 2026-10-25): A-press switch on/off + per-piece switch in the sidecar (optional 5th field). Done
  later the same day, see "Switch".

## Sounds (2026-10-25, Claude; Wine: quiet path hit once for the placed train set, leaf still falls; sounds not heard)
- Placed piece's leaf lands silently like indoors: one gated condition at bg_item's landing sound 0x128
  (bIT_actor_drop_move_fly) -> `pc_outdoor_ftr_quiet_landing(item, target)`: a piece anchored at the target unit, same
  item, still LANDING. Only one drop can fall on a unit (RSV_NO); the sound fires before touchdown and our update
  (end of bg_item_common_move) runs after the drop code, so the state is still LANDING. Not used: drop flag 0x20 (also
  changes the drop motion, line ~1722).
- Pickup plays the room's NA_SE_CLEAN_UP_FTR when the shrink starts.

## Switch (2026-10-25, Claude; Wine: train set runs, A stops it, stays stopped after pause Save; sounds not heard)
- `Player_actor_pc_outdoor_ftr_switch` (m_player_common.c_inc, called from the wait main after tree shaking): A via
  `Player_actor_CheckController_forShake_tree` (empty-handed; net/rod too on PC), priority 5 free, the 35 probe +
  the anchor redirect -> `pc_outdoor_ftr_switch(ux, uz)`: intact allow-listed piece only; flips piece.sw (from
  `aMR_pc_DefaultSwitch` if never switched) and the actor's switch_bit + switch_changed_flag (the room's
  aMR_OperateSwitchBit; the piece's own code plays its switch sound, flag cleared after the next move).
- Sidecar: optional 5th field `ux:uz:rot:item:sw`, written only once switched; 4 fields / a bad 5th = default.
  Not in any release yet: no version bump.
- Skipped: the room's messages for Super Tortimer / lovely phone / tanabata palm (they just switch). A villager in
  front at the same time could also start talking (talk is the NPC side, not a player request) - not seen, untested.

## Hold (2026-10-25, Claude; Wine: tap stops the train set, hold pose shown, long hold no switch; first slice of movement)
- A now grabs like the room: `Player_actor_pc_outdoor_ftr_hold` (wait main) -> `pc_outdoor_ftr_hold_begin` +
  `mPlib_request_main_hold_type1` (direction from the player's facing, grab position = where the player stands).
- `Player_actor_request_proc_index_fromHold`: gated `else` when there's no my_room_clip ->
  `pc_outdoor_ftr_hold_judge(game, A held)` with the room's state codes: 0 let go (wait; tap < 14 frames, like the
  room's switch_timer, flips the switch), 1 keep holding. Movement later = codes 2-5 (push / pull / rotate) here.
- Without the branch the player would stay in hold forever outdoors (the hold only ends through the room's judge).
- Grab also from walking (walk main, after pickup), like the room which grabs from wait/walk/run/dash; user: walking
  only, not run/dash. Nothing in hand at all (`!mPlayer_ITEM_KIND_VALID`): no tools, and no umbrella / balloon /
  pinwheel / fan either (the fan swings with A; the others could be allowed). Wine: grab while walking, no stop first.

## Push / pull / rotate: the room's rules (2026-10-25, subagent, read-only, not runtime-verified)
MV = src/actor/ac_my_room_move.c_inc, ACT = ac_my_room_action.c_inc, DATA = ac_my_room_data.c_inc.
1. Choosing: raw stick (screen-relative, +Y = -z). `contact.direction` = side the player stands on = pull dir;
   push = opposite (MV:1233). Room states: 1 grabbed (player add_calc to nice_pos), 6 settled hold (pos == nice_pos,
   MV:2819), 7 strain push (judge 9, HOLD_WAIT_O1), 8 strain pull (judge 10, HOLD_WAIT_H1), 2 push, 3 pull, 4 rotate.
   Push: stick full (mag >= 0.8, axis > 0.8, MV:504) toward push dir, timer > 16 (~17 frames, 60 Hz) (ACT:481/500).
   Pull: stick within ~+-37 deg of pull dir, mag >= 0.8 (MV:436), timer > 16 + stick full (ACT:393/412).
   Rotate: state 6 + allow_rotation_flag + stick full sideways: rotateDt[dir] (DATA:13) {L, R}; one per flick
   (flag back when |x|,|z| <= 0.086, MV:2281). Each repeat waits ~17 frames again. Blocked: BUBU effect (ACT:165,
   sound 0x100A in ef_bubu.c:33), timers 0, no retry until the stick leaves the direction. No new move while the
   player is in push/pull (m_player_lib.c:3656). Contact must be the centre part of the edge (MV:563); within 20.5 of
   the edge, facing within 60 deg, flat, <= 100 (MV:609-651). Only the room owner moves furniture.
2. Space: push target = anchor + push_move_table[dir] (ACT:466), pull = + move_table[dir] (ACT:377), one unit.
   Own units cleared first; every target unit empty (place table + FG == EMPTY_NO) (MV:538). Push doesn't check the
   player. Pull: player's unit + dir not wall / FE1C / door / furniture with collision (ACT:333); target pos =
   player + 40 in dir; slip snap (ACT:252/287). Rotate 1x1/2x2: same units, pivot centre (friction check only for
   check_rotation pieces, ACT:709). Rotate 1x2: re-anchor to a pivot unit (type_target_table, DATA:25, by
   contact_percent >= 0.5), then rotate_forbid_table (DATA:105): swept diagonal + destination unit empty and not the
   player's; L = rot+1, R = rot-1 (matches l_typeB0_table). Which half is the pivot: not determined (test indoors).
3. Units are committed at the START (push ACT:515, pull ACT:431, rotate ACT:1253); the end snaps to the target.
   Furniture push/pull: 3 / 2 frame delay, then 25-frame eased keyframe (furniture_push.c/_pull.c: 0 -> 40 units;
   push f3 19, f5 126, f7 400, ~22-25/frame mid, f23 3912, f25 4000, x0.01). Player push: ply_1_push1 25 frames root
   motion from hold.player_pos, then request hold. Player pull: root motion + ofs * clamp((t-6)/28), settles at wpos1.
   nice_pos (MV:817): edge midpoint (1-unit edge) or clamped to 25-75% (2-unit edge). Rotate: delay 3, then +-90 deg
   ellipse ease-out from 5.6 deg/frame, ~22 frames; judge 5 = L, 4 = R. Possible double push if the judge keeps
   returning 2/3 after the player's anim ends: latch (return once per move).
4. Hold switch (m_player_main_hold.c_inc:96-160) is all inside my_room_clip != NULL: the outdoor branch must copy
   2/3/4/5/9/10/1/0 (request functions are static in that TU). Push/pull player states: no clip calls. Rotate setup
   guarded and harmless; rotate EXIT (:91-110) only via my_room_clip: outdoors the player would stay rotating forever
   -> needs an else-branch asking our judge.
5. Sounds: move start `aMR_SetMoveSE` (ACT:195) = floor sound (room floor; meaningless outdoors; stone coin / mower
   specials); rotate NA_SE_ROTATE (house rooms only, ACT:246); fail = BUBU. No dust.
6. Stego / balloons / frog: only a placement offset. Items on top move with the piece indoors (not needed outdoors).

### Decisions (user, 2026-10-25)
Input as the room; grab snaps to the edge middle; targets = Place's rules; pull needs a walkable unit behind; move
sound = the carpet floor sound (plush carpet, FLOOR_NPC000); 1x2 turns around the held end (the user checked indoors:
"like a lever, the part closest to you stays"). Order: rotate, push, pull.

Correction (2026-10-25, verified in code): the furniture push/pull keyframes play at speed 0.5, not 1.0
(`cKF_SkeletonInfo_R_init_standard_stop`, src/c_keyframe.c:370; PAL sets 0.5 explicitly too): the 25-frame curve
takes ~48 frames. The user saw the 1.0 version slide "way faster".

## GameCube feasibility (2026-11-22, Claude; sizes measured, rest not measured)
Question: does outdoor furniture fit the GC memory budget? **Yes, memory isn't the constraint.**

- Models: linked data in `foresta.rel` on GC too (`data/model/int_*.c` in `config/GAFE01_00/foresta/splits.txt`), no
  loading. Room banks (`aMR_FtrNo2BankAddress`, 100 slots) only matter for `vtable->dma_proc` pieces (umbrellas,
  mannequins, haniwa, famicom).
- Our static state (mingw 32-bit `sizeof` probe, ILP32 like MWCC): `FTR_ACTOR` 2168 B -> 24 rigs ~52 KB;
  `pc_outdoor_ftr_piece` 96 B -> 512 pieces 48 KB; byes ~1 KB. Code ~1,500 lines C, guess 20-30 KB PPC (not compiled).
- Budget ([gamecube_heap_peaks](20261120_gamecube-heap-peaks.md)): town 2.55 MB free, every play scene >= 2.47 MB, NES 1.20 MB.
  REL growth costs every scene incl. the NES: ~130 KB unshrunk = ~11% of the NES margin.
- Cheap cuts: rigs `zelda_malloc`ed in town scenes only (-52 KB elsewhere); runtime `anim` out of the stored piece;
  lower `PC_OUTDOOR_FTR_MAX`.

Real open questions for the GC port:
1. Storage: no sidecar on GC. The list (anchor:rot:item:switch, ~3 KB at 512) needs a home, likely the AP card file;
   must stay in step with the save like the PC sidecar (written with it, can't get ahead of the FG).
2. Display list: `POLY_OPA_SIZE` 9952 Gfx (~78 KB, `include/sys_dynamic.h`) fixed per frame; town already fills part
   of it. Not measured: poll the THA_GA fill in a dense town spot with
   `gc_heap_watch.py` before building.
3. CPU/GPU time with many pieces in view on real hardware (not measured).
4. Decomp hooks behind `PC_OUTDOOR_FTR` -> the GC guard scheme (AP_HOOKS / GAME_ENHANCEMENTS); unique-code pieces'
   `zelda_malloc` palettes need the same scene-lifetime handling as on PC.

---
_Migrated from the legacy notes repository (research/outdoor_furniture.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._

_Code, test and tool paths mentioned above still live in the legacy notes repository; see the migration report for the pending code move._
