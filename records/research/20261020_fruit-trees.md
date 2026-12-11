# AP fruit trees (2026-10-20, code reading only; agent sweep, not verified in game)

For the "AP fruit trees" idea in [`plan.md`](../todo.md).

## Facts
1. **Ids**: one fg id range per fruit (`include/m_name_table.h:716-816`): apple 0x805-0x80C, orange 0x80D-0x814,
   peach 0x815-0x81C, pear 0x81D-0x824, cherry 0x825-0x82C, palm 0x854-0x85B (+ DEAD_PALM_SAPLING 0x85C). Order in
   a range: SAPLING, S0, S1, S2, NOFRUIT_0, NOFRUIT_1, NOFRUIT_2, FRUIT. Fruit type = range.
2. **Planting**: `bIT_common_bury_after` (`src/bg_item/bg_item_common.c_inc:598-619`, `fr2tr_f`): ITM_FOOD_X ->
   TREE_X_SAPLING.
3. **Growth / regrowth**: `grow_check` table in `bg_item_fg_sub_tree_grow` (`src/game/m_name_table.c:270-320`), one
   step per day: SAPLING -> S0 -> S1 -> S2 -> (skip 4) FRUIT, so a new tree first appears bearing. After a shake
   NOFRUIT_0 -> 1 -> 2 -> FRUIT (3 days). Runs on field load past 6 AM: `mAGrw_RenewalFgItem` (`m_all_grow.c:284`,
   from `m_field_make.c:1240`) -> `mAGrw_RenewalFgItem_ovl` (`m_all_grow_ovl.c:3086`) -> ... -> `mAGrw_GrowTree_sub`
   (`:635`). No per-tree state beyond the u16 fg id.
4. **Shaking**: `drop_fruit` (`bg_item_common.c_inc:1026-1094`): fruit trees drop 3 ITM_FOOD_X and become NOFRUIT_0,
   palms 2 coconuts. `fruit_set(item, ut_x, ut_z, count, ...)` (~820-1006) spawns one id `count` times at `pos_part`.
   Hook: swap `drop_item` before `fruit_set` at `:1086` (like Catalogsanity at `:1070`); a mix = several calls with
   count 1. `bIT_IS_SHELL` (`:7`) already includes the AP beach items.
5. **Drawing**: fruit is its own display list, not baked in: `tree_DL_table` (`bg_item_data.c_inc:274-299`), the
   fruit geometry `obj_s_tree5_apple_appleT_gfx_model` with a per-fruit material (cherry = nuts), lists
   `tree4_ap_list` etc. (`:324-330`); palm `palm5_coco_list` (`:531, :563`). Copies in 4 variants (`bg_item_data`,
   `bg_cherry_item_data:336`, `bg_winter_item_data:336`, `bg_xmas_item_data:340`), all using
   `bg_item_common.c_inc`, so one hook covers them. Precedent: `bIT_pc_bee_hint_draw` (`:3256-3296`, called `:3344`)
   draws an item at acre unit matrices with `bit_cmn_single_drawS`. AP logos at `pos_part` (`:854-858`) / palm
   `pos_part_palm_cc` (`:869`); the FRUIT id still draws its fruit list, so skip that list for AP trees.
6. **Shellsanity reuse** (`pc/src/pc_ap_shellsanity.c`, facade `pc_ap_logic.c:737-787`): ground item ids
   `PC_AP_BEACH_ITEM_START + month`, unsent count from `ap_locations_checked`, cap counts AP items on beach acres
   only. Pickup hook `m_player_main_pickup.c_inc:62`, name `m_item_name.c:513`, draw type `m_name_table.c:182`, logo
   draw `pc/include/pc_ap_beach_draw.c_inc`; also `m_police_box.c:84/142`, `m_field_info.c:3022`. Fruit needs its
   own id range + location base and a field-wide ground count.
7. **Nook**: `mSP_SelectPlant` (`m_shop.c:1024-1060`, from `mSP_MakeGoodsList` `:1090`): optional cedar sapling,
   `sapling_count` saplings (2-3), `flower_count` bags (4-5). Fruit shop models exist
   (`ac_shop_goods_data.c_inc:422-504`). One hook in the sapling loop. Not checked: shelf layout by goods type, the
   buy price of fruit at Nook's (`m_shop.c:717` is the foreign fruit price lookup).
8. **Fruit Filler** (`pc/src/pc_ap_fruit.c`): received ITM_FOOD_APPLE..ORANGE (no coconut), AP id = game id,
   mailed with the sender's name, `[fruit] mailed` in the sidecar. Received fruit is derivable from `ap_getitem`.

## Open decisions
See [`plan.md`](../todo.md) "AP fruit trees".

---
_Migrated from the legacy notes repository (research/fruit_trees.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
