# Furniture Set goal (research, 2026-10-16; code reading + table dump, nothing run in game)

BUILT 2026-10-16 as two goals (Furniture Set, Chess Set); see plan.md. Piece sources verified: the 122 piece ids
are only in ftr_listA/B/C/Event/Lottery (scan of ftr_list.c).

Idea (user): goal option "Furniture Set" (pick a set, default random). Goal = every piece of the set in the player's
house (any room), allowed once the basement is built. Set pieces leave normal acquisition and the Catalogsanity pool;
each is an AP item in the general pool, mailed. Only sets with "all the main items" (bed, dresser, ...). Chess is
special: one AP item per piece kind (12), the player orders the rest to reach a full board (per colour 8 pawns,
2 rooks/knights/bishops, 1 queen/king), anywhere in the house.
Legend: [V] read in code/tables, [G] guess.

## Chess is already orderable [V]
- Rook/bishop/knight are Event list, queen/king Lottery, pawns A/B; `mCL_furniture_init` prices anything in
  A/B/C/Train/Event/Lottery/EventPresentChumon (`src/game/m_catalog_ovl.c:345-355`). No hook needed.
- Prices (`ftr_price.c`): pawn 1000, rook/bishop/knight 2800, queen/king 23200. 20 extra copies after the 12 kinds
  (14 pawns + 1 more R/N/B per colour) = 30,800 Bells, ~4 deliveries (max 5 per delivery, `m_private.h:85`;
  duplicate orders fine, `aNSC_getP_free_ftr_order` `ac_npc_shop_common.c:480-497`).
- Chess is a THEME series of 12 kinds (0x1e8c-0x1eb8); the chess table 0x3250 isn't in it.

## Series data [V]
- Type + matching wall/floor: `mMkRm_series_info` (`src/game/m_mark_room_ovl.c:18-79`); per furniture
  `mMkRm_ftr_info[FTR_NUM]` (`:153-2686`). Item id = 0x1000 + idx*4 (idx < 0x400), else 0x3000 + (idx-0x400)*4;
  all piece ids already in `game_items.py`.
- BASE series (10 pieces, include the 5 necessities wardrobe/dresser/table/chair/bed) = the "main items" sets.
  - Shop sets (7 A/B/C + 2 Event + 1 Lottery each, all orderable once registered): Exotic, Lovely, Classic, Ranch,
    Cabana, Blue, Modern, Regal, Green, Cabin, Kiddie.
  - Event-only (not orderable, price 0): Spooky (Halloween/Jack), Jingle (Christmas), Snowman (snowman mail,
    `ac_snowman.c:222-260`), Harvest (Franklin, `ac_ev_turkey.c:56-67`).
  - HRA "complete": all 10 on one floor (`:3332`); wall/floor bonus only.
- THEME series (complete = every piece on one floor, `:3254`): Garden 6, Rock garden 6, Construction 20, Space 9,
  School 14, Chess 12, Western 10, Backyard 15, Boxing 10, Mario 10 (password only); Japanese / Public bath 0 pieces.
- SET series 2-7 pieces (too small); 7 fossil sets; Daruma 0.

## Orderability [V]
- Only the catalog price decides: price != 0 = orderable (`m_catalog_ovl.c:181`, `:345-355`; order blocked at
  `m_tag_ovl.c:4882`). All base/theme series orderable once registered except Spooky, Jingle, Snowman, Harvest, Mario.
- Hook if needed: `|| pc_ap_ftr_orderable(item_no)` in the list test at `m_catalog_ovl.c:345` (decomp line, TARGET_PC).
  Price then from `mSP_ItemNo2ItemPrice` (`m_shop.c:668`): Spooky 41,240, Jingle 48,960, Snowman 35,552,
  Harvest 13,332 per piece, Mario 1,024 (override maybe).
- Catalogsanity pool: A/B/C only (minus Papa bear 0x10e8, froggy chair 0x10a4; `gen_catalog_data.py` EXCLUDED).

## Detecting placed pieces [V]
- `pc_ap_my_home()->floors[mHm_ROOM_MAIN/UPPER/BASEMENT]` (`include/m_home_h.h:133-173`); per floor `layer_main` and
  `layer_secondary` (table tops), `items[16][16]`; storage layers unused. The save layer is live while in the room.
- Rotation in the low 2 bits (`FTR_GET_ROTATION` `include/m_room_type.h:97`): compare `item & ~3`. Multi-tile
  furniture: id on one tile, the rest `RSV_FE1F`, so counting copies is safe. HRA counts layers 0 and 1 (`:3565`).
- Check: count array over 3 floors x 2 layers x 256 tiles (basement only if has_basement, upper only at UPPER).
  Set: every count >= 1; chess: per-kind minimums. Hook: `pc_ap_goals_done` (`pc_ap_logic.c:410`) + new `AP_GOAL_*`
  bit (`apclient/include/ap_slotdata.h:14-17`).

## Keeping pieces out of normal sources [V hooks, gaps partly G]
- `pc_ap_catalog_pick` (`m_shop.c:531` -> `pc_ap_logic.c:677-700`) filters only ABC/COMMON/UNCOMMON/RARE lists;
  Event/Lottery/Halloween/Christmas picks are vanilla today.
- `pc_ap_catalogsanity_allowed` (`pc_ap_catalogsanity.c:133`): passwords (`m_mail_password_check.c:1199`),
  favor/trade items (`ac_quest_talk_init.c:1210`, `ac_quest_talk_normal_init.c:993`). Wisp: `pc_ap_wisp_item`
  (`ac_ev_ghost_talk.c_inc:294`).
- Plan: "blocked set piece" predicate (in the set, not received; gate on `ap_item_count`, not catalog bit) in the
  picker for all list types (Redd, raffle, board, lucky tree, Jack, Jingle), in `_allowed`, and Wisp candidates.
- Gaps: unowned pickers `mSP_GetNonePossessionItem_*` (`m_shop.c:2144-2249`: fishing prize, villager birthday)
  prefer exactly the unreceived pieces -> own hook; fallback when blocked unread. Fixed tables: snowman, Franklin,
  Jack's trick swap. Island closed in AP.

## Mailing [V]
- `pc_ap_mail_send(..., present)` attaches any id; opening registers it (`m_tag_ovl.c:3168`), enabling orders.
  Same mailed-counter pattern as `pc_ap_money.c`. AP id == game item number, ids exist already.

## Basement gate [V]
- `homes[].flags.has_basement` (`m_home.c:555`); upgrade order Medium -> Basement -> Large -> Upper
  (`loansanity.py:12`): basement = 2nd Progressive House (`state.has(PROGRESSIVE_HOUSE, player, 2)` with Loansanity;
  off = no rule, client still checks has_basement).

## Recommendation
- Pool of goal sets: the 11 shop base series (10 pieces each, no orderability hook). Their 7 A/B/C pieces leave the
  Catalogsanity pool. Plus Chess (special counts, 12 items, no hook).
- Optional: Spooky/Jingle/Snowman/Harvest (need the orderability hook + blocking fixed tables + price decision).
- Leave out: theme series (no bed/dresser), set series, fossil sets, Mario.

## Open decisions
1. Which sets: 11 shop base + Chess (recommended), add seasonal base series?
2. Seasonal prices if added: vanilla (13k-49k per piece) or override?
3. Unowned pickers (fishing prize, birthday) when everything left is blocked: read `m_shop.c:2172-2249` first.
4. Goal sent at K.K. like the others; combinable with the other goals?

---
_Migrated from the legacy notes repository (research/furniture_set_goal.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
