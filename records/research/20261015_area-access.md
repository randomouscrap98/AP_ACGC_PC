# Area access gates (research, 2026-10-15, code reading only, nothing run)

Idea ([`plan.md`](../todo.md) "More logic gates" #3): passes that physically block parts of town (beach, river mouth,
waterfall, cliff tiers, across the river). Question: cost in the port, and what it buys in logic.

## Town map (code facts)
- Grid 7x10 blocks (`BLOCK_X_NUM`/`BLOCK_Z_NUM`, `include/m_field_make.h:17`); playable fg area 5x6 = bx 1-5,
  bz 1-6. Row bz 0 = top border, bz 1 = tracks row (station, Nook, post office, dump), bz 6 = beach row,
  bz 7-9 = ocean/island. Base layout `l_base_blocks` (`src/game/m_random_field_ovl.c:69`): player house fixed at (3,2).
- Kind flags per block type: `mRF_block_info` (`src/game/m_random_field.c:13`), read with
  `mFI_BkNum2BlockKind(bx,bz)` (`include/m_field_info.h:259`). Relevant: MARINE (beach row + sea), RIVER, WATERFALL,
  POOL (river lake), SLOPE, BRIDGE, CLIFF.
- Generator `mRF_MakeRandomField_ovl` (`m_random_field_ovl.c:1848`) loops until ALL bits of `mRF_MakePerfectBit`
  (`:1811`) are set: SLOPE_LEFT, SLOPE_RIGHT, BRIDGE_UPPER, BRIDGE_LOWER, SHRINE, POLICE, MUSEUM, POOL, NEEDLEWORK
  (enum `:6`). So every town has:
  - 2 tiers (85%) or 3 tiers (15%, `mRF_GetRandomStepMode` `:1844`, 10 fixed layouts `l_mRF_step3_blockss` `:305`).
  - A river from the top border to the beach, splitting town into left/right halves.
  - Slopes: per cliff line one slope left of the river and one right (`mRF_SetSlopeBlock` `:1452`). Cliff lines
    are only crossable at slopes (no other path found: border acres are cliffs) -> 2 slopes (2 tiers) or 4 (3 tiers).
  - Bridges: exactly 1 above the first waterfall crossing (`mRF_SetBridgeBlock` `:1022`, BRIDGE_UPPER) and 1 lower:
    in a 2-tier town 50% a river bridge below the cliff, else the beach bridge (`BEACH_RIVER_BRIDGE`,
    `mRF_SetSeaBlockWithBridgeRiver` `:1795`). 3-tier towns always use the beach bridge. [U] whether the tracks row
    river block (`TRACKS_RIVER`, no BRIDGE kind) is walkable across.
  - 1 waterfall per cliff line (cliff x river blocks, kind WATERFALL); exactly 1 lake (POOL bit, `mRF_SetPoolBlock`
    `:1754`, on a plain river block).
  - Museum, police box, wishing well always BELOW the (first) cliff (`mRF_SetUniqueFlatBlock` `:1652`); house,
    station, Nook, post office, dump always on the top tier (tracks row `:1679`, house (3,2)).
  - Beach row bz 6: BEACH / BEACH_RIVER(_BRIDGE) (`mRF_SetMarinBlock` `:1768`), PORT (dock) at bx 5 and Able Sisters
    (NEEDLEWORK, kind MARINE|TAILORS) on a beach block (`mRF_SetNeedleworkAndWharfBlock` `:1624`). Beach acres also
    have a grass part (palms grow on the whole row, [`research/coconuts.md`](20261014_coconuts.md)). Villager houses in beach acres: [U]
    (house spots are reserved per acre in disc data, `mNpc_SetNpcHome` `src/game/m_npc.c:2740`).
- Ponds: any acre (fish code: "pools can be in any acre", `ac_set_ovl_gyoei.c:2189`; found via sound sources,
  `mRF_SearchPond` `m_random_field.c:150`) -> position is layout-random.

## What spawns where
- Fish list is chosen per ACRE (`aSOG_gyoei_make_range_data`, `ac_set_ovl_gyoei.c:2144`): MARINE -> sea list,
  RIVER -> river list (or tourney), else pond list. Rows then filtered by `aSOG_gyoei_place_check` (`:1300`):
  WATERFALL rows need a WATERFALL acre, POOL rows a POOL acre, RIVER_MOUTH rows (US build, VERSION=0) a RIVER acre.
  Only MARINE acres use the sea list, so river mouth salmon (`SALMON2`, Sept, `:772/:823`) = the BEACH_RIVER acre only.
- Unit choice (`:1500-1600`): Large Char only on WATERFALL attribute units; sea fish on SEA units with >= 20 water
  depth, not sand; salmon on river or deep sea units; whale needs inner units.
- Per area: Sea 4 + Coelacanth (beach row only), river mouth = Salmon (also river), Waterfall 1 (Large Char),
  lake 3, ponds 3 ([`research/fish_passes.md`](20261014_fish-passes.md)).
- Bugs: no beach-only bug (no hermit crab in GC; insect tables [`research/bug_passes.md`](20261015_bug-passes.md)). Pond skater needs a pond
  acre that is not river/waterfall/marine (`aSOI_ins_chk_live_area_type_pond`, `ac_set_ovl_insect.c:1870`).
- Shells/Shellsanity: beach acres bx 1-5, bz 6 (`l_sandy_beach_bx/bz`, `m_field_info.c:3029`), wash-up hook
  `pc_ap_shell_item` (`m_field_info.c:3204`) -> `pc_ap_shellsanity_wash_up` (`pc/src/pc_ap_shellsanity.c:37`).
  Default 3 checks/month = 36 locations; apworld rule is month-only, and only under Timesanity
  (`apworld/.../world.py:476`), i.e. sphere 1 without Timesanity.
- Already gated by items (built): Fish Availability "Small/Medium/Large River Fish", "Pond Fish" (ponds + lake),
  "Sea Fish" (`apworld/.../museum.py:88`; row lock `pc_ap_museumsanity_fish_lock` `pc_ap_museumsanity.c:456`,
  area -> pass map `:436`: river/mouth/waterfall -> river size pass, pool/pond -> Pond, sea -> Sea).

## How the player is kept in bounds
- Player BG check: every moving state calls `Player_actor_BGcheck_common_type1` (vanilla, adds
  `Player_actor_CorrectWadeBlockBorder` = clamp inside the current acre, `m_player_common.c_inc:2578/1738`) or
  `_type2` (borderless, no clamp, `:2583`); ~74 state files use them. Type3 (`:2587`) = ground only (furniture etc.).
- Vanilla acre change: `Player_actor_CheckAbleMoveWadeBlock` -> `Player_actor_CheckAbleMoveWadeBG`
  (`m_player_common.c_inc:1551`, `mCoBG_ScrollCheck`) starts the wade scroll. Borderless: the block change is
  detected after the move in `Player_actor_Set_ScrollDemo_forWade` (`:3679`), called from each state's request proc
  AFTER its BG check (e.g. walk `m_player_main_walk.c_inc:288-290`).
- Rectangle clamp helper exists: `mCoBG_ScopeWallCheck(actor, base, x, z, range, y_ofs)`
  (`m_collision_bg_block.c_inc:45`).
- Collision rewrite exists: `mCoBG_SetPlussOffset(wpos, change, attr)` (`m_collision_bg_rewrite.c_inc:42`) raises a
  unit; the tug-of-war rope blocks 3 units with +2 (`src/actor/ac_rope.c:41`), houses/shrine/windmill do the same.
  In-memory field collision, so per scene (structures re-apply in their ct).
- Hook order: `Player_actor_move` (`m_player.c:1599`): main proc (move + BG check + scroll check), then
  `Player_actor_move_other_func2` (`m_player_other_func.c_inc:256`, `mFI_SetPlayerWade`).

## Mechanisms
| # | Mechanism | Decomp hooks | Port code | Effort (guess) | Risk / notes |
|---|-----------|--------------|-----------|----------------|--------------|
| A | Soft gate: no AP shells (and no sea fish) until Beach Pass; no blocking | 0 | few lines in `pc_ap_shellsanity_wash_up` + reuse Sea Fish row lock | 0.5 day incl. apworld | None. Not "metroidvania", same logic as B |
| B | Sand wall: player can't step from non-sand onto SAND/WAVE units in MARINE acres; revert that axis + toast (cooldown) | 2 lines (type1/type2 BG check) | ~40 lines (`mCoBG_Wpos2Attribute` old vs new pos) | ~1 day + Wine test | Precise: beach grass, Able Sisters, houses stay open. Sand->sand allowed (spawned on sand = can walk off). [U] can the rod reach sea fish from the grass edge |
| C | Acre wall: player can't enter a locked acre (row, kind) | 2 lines (type1/type2) + 1 in `CheckAbleMoveWadeBG` for vanilla transitions | ~50 lines | 1-1.5 days | Coarse: locks houses/shops in those acres; doors inside a locked acre (Able Sisters, museum) let the player out inside it unless doors are gated too |
| D | Collision rewrite at chokepoints (slopes, bridges) like `ac_rope.c` | 0-1 (field ct) | needs which units are ramp/bridge per acre variant (disc acre data, not in code) | 2-4 days | Floating items on raised units, villagers blocked too, re-apply per scene |
| E | Visible fence/sign actor | new actor profile + draw | model reuse or new | 3+ days | Cosmetic; pair with B/C |
| F | Push-back + message box (Kapp'n style) | as B/C | + `mDemo_Request` talk box | +0.5 day over B/C | Toast (`pc_ap_overlay_toast`) is enough |

Cheapest physical block: B (or C) with the clamp inside the two BG-check wrappers. That runs before the borderless
scroll check, so the player never enters the locked acre (no acre reload ping-pong); a clamp after the main proc
(`m_player.c:1733`) would be too late for borderless.

## Areas: what each would gate, and can logic model it
| Area | Gates | Layout-independent? | Notes |
|------|-------|---------------------|-------|
| Beach (sand) | 36 Shellsanity checks (default), 5 sea fish, river mouth salmon variant, coconuts (QoL), dock (island closed anyway) | yes (fixed row) | Best candidate. Sea fish already gated by "Sea Fish": merge into one "Beach Pass" |
| River mouth | Salmon only (also in river) | yes | Nothing to gain |
| Waterfall | Large Char only | count fixed, position random | Already in Large River Fish; acre block may cut paths |
| Lake (pool) | 3 fish | 1 per town, position random | Already in Pond Fish |
| Ponds | 3 fish, pond skater | random acres | Already in Pond Fish / bug passes |
| Lower tier (block slopes) | museum (all donations), police box, wishing well, beach, lower river | yes (buildings always below) | Huge single gate; overlaps Museum Pass (#2). Ramp units unknown (D) or slope acres via C |
| Upper tier | house, station, Nook, post office | - | Not possible: player starts there |
| Across the river (bridges) | one half of town | NO: side of museum/shop/houses is random per town, generated after AP generation | Can't be put in logic |

Logic: physical blocking only adds logic where non-fish checks sit in a fixed area. Fish are already split by
area items, so the only real gain is the beach (Shellsanity) and, much bigger, the lower tier (museum). Per
[`fish_passes.md`](20261014_fish-passes.md), stacking gates on the same checks (month AND pass) adds depth; Beach Pass on shells does that
under Timesanity and turns 36 sphere-1 checks into gated ones without it.

## Proposed shape
- "Beach Pass" item (replaces "Sea Fish" when Fish Availability is progressive, else its own progression item):
  sea fish rows locked (existing code), AP shells don't wash up (A). apworld: beach locations + sea fish need it.
- Optional, later: sand wall (B) for the feel, same item, toast "Beach Pass needed". Keep acre/collision walls out.
- Skip waterfall/lake/river-mouth/bridge gates. Lower-tier gate only if Museum Pass (#2) is rejected; then C on
  SLOPE acres.

## Open decisions
1. Soft (A) or physical (B)? Same logic; B is flavour + ~1 day + a Wine test of fishing from the grass edge.
2. Merge Sea Fish into Beach Pass, or keep both (Beach Pass = shells only)?
3. Should Beach Pass also stop plain shells/coconuts (only matters with B)?
4. Offline mode: forced open (AP-only like other passes)?
5. Lower-tier gate at all, given Museum Pass covers the museum more cheaply?

---
_Migrated from the legacy notes repository (research/area_access.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
