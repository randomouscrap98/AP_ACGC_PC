# Chess goal (research 2026-10-16, code only, nothing run in game)

Goal idea ([`plan.md`](../todo.md) "Chess goal"): a chess board set up in the player's house, any rotation.

## 1. Rooms and pieces
- All 12 pieces are 1x1: `aFTR_SHAPE_TYPEA` (`src/furniture/ac_nog_rookW.c`, `ac_nog_pawnB.c` profile; shape enum
  `include/ac_furniture.h:62`). Chess table too (`ac_sugi_chesstable.c`).
- Room grids (16x16 per layer; rendered from the templates in `src/game/m_home.c:17,50,83,116,149`). Walls and
  doors are all on the outer ring, so every interior tile is plain floor:

| room | when | interior (tiles x1.., z1..) |
|---|---|---|
| main, small | start | 4x4 |
| main, medium | upgrade 1 | 6x6 |
| basement | upgrade 2 (`has_basement`) | 8x8 |
| main, large | upgrade 3 (size LARGE, also UPPER) | 8x8 |
| upstairs | upgrade 4 (size UPPER) | 6x6 |
  Upgrade order Medium -> Basement -> Large -> Upper: `apworld/.../loansanity.py:12`, `pc_ap_stage_from`
  (`pc/src/pc_ap_logic.c:286`). HRA uses the same bounds: `mMkRm_unit_max_table {5,7,9,9}`, loops 1..max-1
  (`m_mark_room_ovl.c:2740`, `:3173`).
- 8x8 with 32 pieces fits exactly in the basement or the large main room: the board IS the whole room (64 tiles,
  ranks 3-6 stay empty for walking). Earliest: 2nd upgrade (basement). Nothing smaller can hold a back rank of 8
  (6x6 max), so every "layout" definition needs an 8x8 room. A size-free fallback is "all 32 pieces placed
  anywhere in the house" (medium room 36 tiles + table tops + other floors).
- Door tiles: the entry/stairs tiles are in the wall ring (e.g. large room row z=9: stairs x1, exit x4-5, basement
  x8). With white/black along z (0/180) the tile in front of the exit (z=8, x4-5) holds a piece; rotated 90/270 it
  is an empty rank-4/5 square. No placement rule against the tile in front of a door was found in
  `ac_my_room*` (grep for DOOR/RSV_DOOR only hits cockroach spawning) - unverified in game whether you can block it
  / still walk in.
- Table tops: `layer_secondary` holds items on surface furniture (`ac_my_room_move.c_inc:133-232`); a piece on a
  table is in layer 1, not layer 0. Simplest: only layer 0 counts for the board.

## 2. Storage and a cheap scan
- `mHm_hs_c.floors[mHm_ROOM_MAIN/UPPER/BASEMENT]` (`include/m_home_h.h:20,133,173`), each `mHm_flr_c` with
  `layer_main` (floor), `layer_secondary` (table tops), `layer_storage1/2`, and `wall_floor {flooring_idx,
  wallpaper_idx}` (`:107`). `mHm_lyr_c.items[UT_Z_NUM=16][UT_X_NUM=16]` (`:121`).
- Item id per tile; furniture id = `0x1000 + ftr*4 + rotation`, rotation = low 2 bits (`FTR_GET_ROTATION`,
  `include/m_room_type.h:97`). So `item & ~3` identifies the piece. Multi-tile furniture fills its other tiles with
  reserved ids; irrelevant for 1x1 pieces.
- Live data: while inside, the room's fg pointer IS the save layer (`m_field_make.c:193`), so reading
  `pc_ap_my_home()->floors[f].layer_main.items` is always current; no hook needed.
- Model scans: HRA main + upper only (`m_mark_room_ovl.c:3660-3672`); feng shui ("huusui") main + upper + basement
  (`m_huusui_room_ovl.c:275-289`) - copy that shape.
- Where: add a branch in `pc_ap_goals_done` (`pc/src/pc_ap_logic.c:388`). It already runs from K.K.
  (`pc_ap_kk_song_started` :419, hook `ac_mikanbox_clip.c_inc:154`) and every in-game tick via `pc_ap_goal_letter`
  (:982). Scan cost: 2 rooms x 4 rotations x 64 tiles = ~512 compares (guess: well under a microsecond-ish, not
  measured), fine per tick; cache only if profiling says so.
- Algorithm (pure function, unit-testable on a 16x16 array): for basement (if `has_basement`) and main (if size >=
  LARGE), for r in 0..3 map board (file, rank) -> tile (x1..8, z1..8) rotated; check rank 1 = R N B Q K B N R white,
  rank 2 = 8 white pawns, rank 7/8 black mirror; ranks 3-6 empty or ignored (decision). DLL side: new
  `AP_GOAL_CHESS` bit (`apclient/include/ap_slotdata.h:16`, parse `ap_slotdata.cpp:89`).

## 3. Facing, rug, HRA
- Facing is stored (low 2 bits) and set when placed/rotated. Pawns draw a billboarded top (`ac_nog_pawnB.c`);
  knights' facing is visible (guess, models not inspected). Recommend ignoring facing.
- Chess pieces have no colour-of-square info; without square colours a mirrored board (king/queen swapped) is a
  reflection, not a rotation. Decide whether to accept it.
- "Chessboard rug" 0x2635 is a FLOORING (carpet idx 53 = `flooring_idx` 53), covers the whole room; it can't mark
  a board position. Checkable trivially (`floors[f].wall_floor.flooring_idx == 53`). Matching wall: "backgammon
  wall" 0x2735 (wall idx 53).
- Vanilla HRA chess THEME series: `mMkRm_SERIES_CHESS` `{THEME, wall/floor 53}` (`m_mark_room_ovl.c:39`), members
  = the 12 pieces (ftr info `:2016-2038`); not the chess table (SERIES_OTHER). Bonus per [`research/hra.md`](20261014_hra.md) (theme
  complete +7000/piece +15000 with rug+wall). The HRA cares about kinds, not 32 pieces or layout.

## 4. Sources
| piece | list (`src/data/item/ftr_list.c`) | sources | price |
|---|---|---|---|
| white pawn 0x1eb4 | A `:86` | Nook stock, all ABC sources; Catalogsanity pool item | 1000 |
| black pawn 0x1eb8 | B `:193` | same | 1000 |
| chess table 0x3250 | C `:310` | same | 2200 |
| rooks, bishops, knights (W/B) | Event `:377-382` | Redd, Wisp, fishing tourney prize (unowned), bulletin board treasure, lucky tree shake, island (closed) | 2800 |
| queens, kings (W/B) | Lottery `:431-434` | Nook raffle (last day of month, tickets; slot 0 = an unowned lottery item, `m_shop.c:1089`), Wisp, tourney, board, lucky tree shake | 23200 |
| chessboard rug 0x2635 | carpet Event (`carpet_list.c`) | Saharah (random of 18), Wisp | not orderable |
Prices: `ftr_price.c` by ftr index (931-942, 1172). Source table: [`research/catalog.md`](20261012_catalog.md) "Item sources".
- Redd: 3 items, each 50-70% from the Event list (67 items) else A/B/C (`ac_event_manager.c:517-519`). Guess: ~2-3%
  per visit for one specific Event piece.
- Duplicates: once a kind is registered, the catalog orders it (Event/Lottery furniture are priced, so orderable:
  `m_catalog_ovl.c:346-352`, [`research/catalog.md`](20261012_catalog.md) Rule). Max 5 pending orders per delivery (`mPr_CATALOG_ORDER_NUM`),
  2 deliveries/day. Duplicate orders of the same item in one batch: unverified.
  -> 32 pieces = register 12 kinds + 20 orders (14 pawns + 1 more of each rook/knight/bishop per colour)
  = ~4 deliveries, ~30.8k Bells. The grind is registering the 10 Event/Lottery kinds, not the count.
- Port: Catalogsanity only touches A/B/C pool items; Event/Lottery picks stay vanilla (`pc_ap_catalogsanity_allowed`
  `pc_ap_catalogsanity.c:133`: non-pool = allowed; Wisp `:262`). Pawns (and the table) are in `CATALOG_ITEMS`
  (`apworld/.../catalog_data.py:33`, 0x1eb4/0x1eb8; 0x3250 `:36`), so locked until their pool opens. Rug and the 10
  Event/Lottery pieces are not pooled (`catalog_data.py` carpets lack 0x2635).

### Apworld logic sketch
```
def chess_goal(world):
    rules = []
    if world.options.loansanity: rules.append(has(PROGRESSIVE_HOUSE, 2))   # basement = first 8x8 room
    if world.options.catalogsanity: rules.append(has(PROGRESSIVE_CATALOG_POOL, 1 + max(pool_of(0x1eb4), pool_of(0x1eb8))))
    # Event/Lottery pieces: no AP item, like Froggy Chair (always reachable, but a random grind)
    # Timesanity: catalog orders/raffle need shop hours (timesanity.shop_open_rule)
```
Without Loansanity the house upgrades are vanilla (Bells only): always reachable.

## 5. Effort (guesses)
- Port: board check as a pure function + `goals_done` branch + DLL goal bit: ~80-120 lines, ~half a day incl.
  unit tests (`ignore/claude/tests`). Tracker line ("Chess: n / 32 placed") +~20 lines.
- Apworld: option key + rule + slot_data: ~30 lines, an hour.
- If the 10 Event/Lottery kinds become AP items or get a port-side boost (decision 3): +half a day to a day.
- In-game checks needed: blocking the door tile, duplicate orders per batch, rotate/push pieces into a full room.

## Open decisions
1. Board definition: strict 8x8 layout (needs basement/large room) vs. "all 32 pieces placed anywhere" vs. option
   with both. Recommend strict layout, rotations 0/90/180/270, ranks 3-6 ignored (not required empty).
2. Accept mirrored boards (king/queen swapped)? Recommend yes (no square colours to tell).
3. Event/Lottery pieces (10 kinds) are a long random grind and can't be gated. Options: (a) vanilla, out of logic
   like Froggy Chair; (b) one AP item "Chess Set" (progression) that mails one of each of the 12 kinds, rest by
   catalog; (c) port nudge: Redd/raffle/Wisp prefer missing chess kinds while the goal is on. Recommend (b).
4. Require the chessboard rug as the room's floor? Recommend no (Saharah 1/18, not orderable) - or only if (b)
   also mails it.
5. Count table tops (layer 1) as board squares? Recommend no.
6. Which rooms count: basement + large main only (upstairs and earlier rooms are too small). Check the current
   player's house only (`pc_ap_my_home`).
7. Facing ignored? Recommend yes.
8. Offline mode: AP-only goal like the others (goals are forced off offline) - confirm.

---
_Migrated from the legacy notes repository (research/chess_goal.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
