# Map divination: ball locations

Research (by another AI, copied from `ignore/oracle/`) for the player request "show where the balls are on the town map" (2026-11-24), against the code
(`0.7.0` tree). Verdict first: **the kickable town ball is easy and exact on PC and GC**; the other things called
"balls" are a different, smaller story.

The answer has three parts because the game has three unrelated ball-ish things:

| Thing | How many | Where | Map-divination value |
|---|---|---|---|
| Town ball (the one kicked in the soccer contest) | 1 per town, always spawned | `Common_Get(ball_pos)` | **Yes, exact** |
| Snowballs (snowman parts) | 2 per day, Dec 25 - Feb 17 | move actors, per-block runtime list | Possible, but needs actor + move-actor bookkeeping |
| Sports Fair balls (red / white baskets) | event structures | reserved event acre | No: event decoration, not a lost object |

The rest of this page is the evidence.

## The town ball (the requested one)

### It is exactly one control actor

`Ball_Profile` (`src/actor/ac_ball.c:31-43`) is `mAc_PROFILE_BALL`, part `ACTOR_PART_BG`, name `ETC_BALL`, with
`ACTOR_STATE_NO_MOVE_WHILE_CULLED` (so it keeps moving/being tracked even when off camera). `Global_Actor_p`
(`:45`) is singular and no code creates another one; the ball is spawned as a **control actor**, not a field
move actor:

- `SCENE_FG` (outdoors) uses `test_fd_npc_land_info` (`src/game/m_play.c:976`), whose control-actor list has
  `mAc_PROFILE_BALL` at index 15 (`src/data/scene/test_fd_npc_land.c:26-45`).
- Control actors are made once per scene load with no block/position (`src/game/m_actor.c:416-423`).
- There is no other `Actor_info_make_actor` call for `mAc_PROFILE_BALL`; the other scene tables that list it
  (`test01`, `test02`, `test03`, `water_test`) are debug scenes.

So the ball is present in town even if it is nowhere near the player, and its position is a plain global.

### Where its position lives

`Common_Get(ball_pos)` is `xyz_t` in the runtime `Common` data, next to `Common_Get(ball_type)`
(`include/m_common_data.h:288-289`). It is **not** in the save file and is not written to the memory card:

- spawn: `aBALL_actor_ct` (`src/actor/ac_ball.c:148-189`) stores the chosen position and type;
- movement: `aBALL_actor_move` writes `Common_Set(ball_pos, actor->world.position)` every moving frame
  (`:791`);
- destruction: `aBALL_actor_dt` (`:195-206`) writes the position back, or zeroes it when the ball is
  dead / in a hole / out of valid position;
- loading a town: `mCD_toNextLand` zeroes it (`src/game/m_card.c:7247`), so every save load respawns the ball.

The vanilla game itself uses this global as "where the ball is": insects flee from it and the snowman placement
check uses it (`src/game/m_roll_lib.c:332-345`); the villager soccer contest is the ball's own collision
(`mQst_CheckSoccerTarget`, `src/actor/ac_ball.c:333`).

### Spawn / respawn rules

If `ball_pos` is zero, `aBALL_Random_pos_set` (`src/actor/ac_ball.c:105-146`) picks an acre:

- random acre order over the loaded town field, wrapping;
- excludes `mRF_BLOCKKIND_PLAYER | SHOP | STATION | POOL | OCEAN | ISLAND | OFFING`;
- needs a settable ground unit with a 2-unit margin (`mNpc_GetMakeUtNuminBlock_hard_area(..., 2)`), then uses
  that unit's centre.

`Common(ball_type) = RANDOM(3.0f)`, i.e. type 0/1/2 → `act_ball_b_model`, `act_ball_d_model`,
`act_ball_s_model` (`:20-24`). The code never names the three skins; the type is runtime-only too.

The ball is lost when it:

- falls in water: `aBALL_status_check` sets `aBALL_STATE_DEAD` (`:758-760`);
- settles in a hole: `aBALL_process_ground` sets `aBALL_STATE_IN_HOLE` (`:483-497`); the scoop can pop it back
  out (`aBALL_status_check`, `:730-743`);
- gets under a house/tree: `aBALL_House_Tree_Rev_Check` deletes it (`:408-413`).

Once dead / in a hole and off camera, `aBALL_actor_move` deletes the actor (`:783-789`; the `NO_CULL` test means
"while it is visible it stays"), and `dt` zeroes `ball_pos`. There is no in-town respawn: a new ball appears only
when the FG scene is loaded again (leave town and come back, or load a save). Entering a building and returning
with a *live* ball keeps it in place, because `dt` saves its position.

### Using it in map divination

`pc_map_divination.c` already runs on PC and GC (GC gameplay batch 2) and only looks at the selected acre
(`map_ovl->sel_bx`, `map_ovl->sel_bz`; 0-based). The ball row is the same shape as Dig Spots:

1. `pc_map_div_info` (`pc/src/pc_map_divination.c:199-225`): add a field to `PcMapDivInfo` (e.g.
   `int ball;`), compute it from `Common_Get(ball_pos)`:
   - absent if `ball_pos.x == 0 && ball_pos.z == 0` (the game's own "unset" test; y is also 0 but x/z is enough);
   - otherwise the acre is `(int)(ball_pos.x / mFI_BK_WORLDSIZE_X_F) - 1` and the same for z, exactly as
     `pc_map_div_walking` compares positions today (`:163-166`; it compares the 1-based value to `bx + 1`).
   - count one more row in `info->height` (`:224`). The bubble growth already takes arbitrary extra rows; one
     more row no problem (12 slices max, the 8-wrapped-Walking worst case still fits).
2. `pc_map_div_draw` (`:336+`): draw `Ball` (or `Ball here`) with the existing `pc_map_div_text`, after the
   Dig Spots row and before Walking, or first; own decision. Use the head colour for the label.
3. Nothing else: the bubble code, the GC hooks and the settings toggle already exist. No new source file, no
   GC-specific code.

Two ways to read the position, both work:

- `Common_Get(ball_pos)` (cheap, canonical, zero when gone). It can lag a drowned ball until its actor is
  destroyed, but that only matters for a ball the player just lost in water.
- Find the live actor by iterating `ACTOR_PART_BG` for `actor->id == mAc_PROFILE_BALL`, like
  `mPlib_Search_exist_ball_forScoop` (`src/game/m_player_lib.c:2903-2929`), then use `world.position` and read
  `state_flags` (`DEAD` / `IN_HOLE`). More accurate for the just-drowned / in-hole cases; slightly more code.
  Note `Actor_info_fgName_search(..., ETC_BALL, ...)` does **not** work: control actors are made with
  `npc_id = EMPTY_NO`, so search by profile id, not by name.

### Row vs marker

The bubble is per selected acre, so "Ball" only shows after the player hovers the right acre. A marker on the
ball's acre would be the real "find it" feature. Feasible places:

- `mMP_set_house_dl` (`src/game/m_map_ovl.c:1002-1068`) already loops every acre and draws house / current-acre
  icons. The ball acre can be drawn there with the same tile formula (`base_x + bx * mMP_BLOCK_SIZE_F`,
  `base_y - bz * mMP_BLOCK_SIZE_F`) if the marker is a display list. A text marker (needing `GAME*`) belongs in
  `pc_map_div_draw`, which also gets `map_ovl` and `xpos/ypos`, and can compute the same screen position.
- There is **no ball icon in the map assets**: the map itself is `kan_tizu_*` (acre tiles), and the window /
  bubble / acre-number / house / current-acre (`kan_win_genzaiT_model`) / cursor icons are all `kan_win_*`.
  Reusing one of those would be confusing. Low-risk options: a short `Ball` text label at ~0.5 scale over the
  acre, or a font glyph if a suitable one exists (`CHAR_SYMBOL_STAR`, `CHAR_SYMBOL_SMILE`, ...). Drawing the 3D
  ball model is not safe: its object bank is not guaranteed while the map is open indoors.

MVP: the bubble row. Nice-to-have: the acre marker.

## Snowballs (winter)

Not the same actor.

- `Snowman_Profile` is `mAc_PROFILE_SNOWMAN`, part BG, profile name `ETC_SNOWMAN_BALL_A`
  (`src/actor/ac_snowman.c:20-34`); the two parts are distinguished by `npc_id`
  `ETC_SNOWMAN_BALL_A` / `ETC_SNOWMAN_BALL_B` (`include/m_name_table.h:3153-3154`).
- The Snowman season event `mEv_EVENT_SNOWMAN_SEASON` runs Dec 25 - Feb 17 (`src/game/m_event_schedule.c_inc:17`).
  `snowman_start` (`src/actor/ac_event_manager.c:3505-3513`) spawns one A and one B as **move actors** in free
  blocks when the season event runs, only if no `SNOWMAN0/3/6` item exists and `mEv_snowman_born_check`
  (`src/game/m_event.c:2817-2852`) allows it (it compares today with the date/time of the last completed
  snowman, so a fresh pair waits for the next day).
- Move actors are per-block *runtime* entries (`mFM_fg_info_c.move_actors`, `include/m_field_make.h:250-254`);
  the save side `mFM_fg_c` has only items (`:178-181`). They are born as real actors only for the player's
  current block and the three corner-nearby blocks (`src/actor/ac_birth_control.c:215-264` setup,
  `:317-350` nearby spawn), and on acre/quadrant changes. A snowball in an acre the player has never been near
  exists only as a move-actor list entry with its spawn unit.
- Once born, the actor's profile flag is `NO_MOVE_WHILE_CULLED`, so it is not deleted just for being far away;
  its live position then exists in the actor list.
- The two can combine into a snowman (`aSMAN_FLAG_COMBINED`) and eventually become furniture/mail; then the
  move-actor entry is no longer a loose ball. `aSMAN_actor_dt` stores `move_dist` in the event common area, not
  the move-actor unit.

So a town-wide snowball row is *possible* but not free: scan every block's move-actor list for
`ETC_SNOWMAN_BALL_A/B`, use the live actor position when a matching actor exists (same block + list index),
otherwise the list's spawn unit, and drop combined/stale entries. Probably not worth it until someone asks for
snowballs specifically. A "nearby snowballs" line would be simpler but only covers the blocks with actors.

## Sports Fair balls

`SPORTSFAIR_BALLS_RED/WHITE` are `mAc_PROFILE_TAMA` structures (`src/actor/ac_tama.c:14-34`), placed with the
baskets by the Sports Fair event (`src/game/m_event.c:2098-2101`) in its reserved event acre. They are event
decoration / minigame props, not an object the player has to find, and they only exist during the fair. No map
work suggested.

## Test plan

- PC: `tests/ui_shot/map_run.py` already fakes map-divination data with a temporary `PC_MAP_DIV_TEST` block in
  `pc_map_div_info`. Extend it (or add `PC_MAP_DIV_BALL`) to `Common_Set(ball_pos, ...)` at a known acre centre,
  screenshot 0 / 1-walker / 3-walker cases and the bubble growth; then a real new town: find the spawned ball,
  confirm the row's acre, kick it, confirm it follows.
- GC: the same unit; `scripts/gc/gc_ap_e2e.py` PASS plus a map screenshot (the ball acre is random, so read it
  from the game / walk to it, or temporarily print the computed acre in verbose mode).
- Real play: ball live / kicked / in a hole while visible / drowned and gone / after entering a building with a
  live ball / after leaving town with a lost ball (new ball at a new acre).

## Open decisions

- Bubble row only, or an acre marker (text label / glyph) on top of it? Marker is the better UX, row is the
  smaller change.
- Row wording: "Ball", "Ball here", or the three type names? The game never names the skins.
- Row order: before Dig Spots (most actionable), or after Walking (dig spots and walkers are already there).
- Show a ball in a hole? It is recoverable only while visible; once off camera it is deleted and `ball_pos`
  is zeroed, so a persistent "lost ball" row is not possible without changing the ball's lifetime.
- Snowballs / Sports Fair: leave out of scope for now.

---
_Migrated from the legacy notes repository (research/map_divination_ball.md; first committed 2026-11-27). Original content preserved; links and paths adapted to this records layout._
