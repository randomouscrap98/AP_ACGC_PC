# Furniture in wardrobes / dressers / closets (research 2026-10-24, code reading only)

User question: why can't furniture go into storage furniture, can it be allowed, would it break saves?

## Why not
- The only gate is the put-in item filter `mSM_check_item_for_furniture` (`src/game/m_submenu.c:432`): only
  `NAME_TYPE_ITEM1`, minus fish, bugs, turnips, knife and fork, exercise cards. Furniture (FTR0/FTR1 ids) fails the
  type check. No other check found on the put-in path (`ac_my_room_msg_ctrl.c_inc` -> inventory `PUTIN_FTR` ->
  `mTG_TYPE_PUTIN_ITEM` -> `aMR_ItemPutInFurniture`).

## How storage is saved
- A storage furniture holds 3 items (`aFTR_KEEP_ITEM_COUNT` = `mCoBG_LAYER_NUM - 1`). In the save they live in the
  room's upper layers at the furniture's unit (`mHm_flr_c`, `include/m_home_h.h:134`):
  slot 0 = `layer_secondary` (**also the table-top layer**), slot 1 = `layer_storage1`, slot 2 = `layer_storage2`.
  Plain u16 item ids, so a furniture id fits; no format change.
- Load (`aMR_actor_ct`, `ac_my_room.c:1807-1811`): furniture actors are made from layer 0 **and layer 1** first,
  then `aMR_MakeItemDataInFurniture` moves the upper-layer ids over storage units into `ftr_actor->items`.
- Save: `aMR_KeepItem2Fg` (`ac_my_room.c:1865`) writes `items[]` back to the layers.

## The catch: slot 0
- A furniture id in slot 0 (layer_secondary) would be spawned on load as a furniture actor standing on top of the
  wardrobe (`aMR_MakeFurnitureActor(LAYER1)` only checks `ITEM_IS_FTR`), before the storage pass runs.
- Slots 1 and 2 are never spawned: furniture there loads as a stored item, also in older clients.
- `aMR_TidyItemInFurniture` (`ac_my_room.c:238`) compacts items toward slot 0 after taking one out, so furniture
  in slot 1 can drift into slot 0.
- Other readers of layer_secondary would see slot-0 furniture as placed: Furniture Set / Chess Set house scan
  (`pc_ap_furniture.c:101`, floors + table tops), probably HRA scoring (not checked).

## Options
A. **Furniture only in slots 1-2** (max 2 furniture per storage): filter allows FTR ids; put-in picks slot 1/2 for
   furniture; tidy never moves furniture into slot 0. Saves stay readable by 0.5.x clients (they just see a stored
   item). Small, all in the put-in/tidy functions (decomp, `#ifdef TARGET_PC`).
B. **Any slot + skip spawning over storage units** in `aMR_MakeFurnitureActor(LAYER1)` (port-side check). Full 3
   slots, but an older client loading such a save spawns the slot-0 furniture on top of the wardrobe (likely also
   keeps a copy in the wardrobe: duplicate). Downgrade isn't covered by the compat policy, but it's ugly.
User 2026-10-24: B is effectively breaking, since the save is also unusable in other builds of the game (vanilla /
upstream port: slot-0 furniture spawns on the wardrobe). A's saves should load anywhere (furniture as a stored
item; vanilla take-out with a furniture id not checked).
Correction 2026-10-24 (code reading, not tested): A is not vanilla-safe either. Vanilla compacts storage toward
slot 0 on every open and take-out (`aMR_TidyItemInFurniture`, `ac_my_room_msg_ctrl.c_inc:210/260/334`; the take-out
choice list indexes items[0..count-1]). So in vanilla, opening/emptying a wardrobe can move furniture into slot 0;
after a save + reload vanilla then spawns it as a layer-1 furniture actor on the wardrobe AND stores it (dupe).
Worse: `aMR_SetFurniture2FG` (`ac_my_room_move.c_inc:2187`) writes a multi-unit piece's extra units as `RSV_FE1F`
into layer 1, overwriting neighbouring table-top items or the slot-0 item of an adjacent storage furniture (item
loss). Our client could stay clean (save-time remap in `aMR_KeepItem2Fg`: slot 0 never furniture; filter: < 2
furniture per storage); loading needs nothing. Open: is a vanilla/upstream glitch acceptable at all?
Not checked yet: take-out path with a furniture id (pockets accept furniture; menu icon/name should work, since
it's the same item drawing as pockets), what happens when moving/picking up a storage furniture that holds
furniture, HRA scoring layers, Catalogsanity / blocked-furniture hooks (putting a blocked piece away is harmless).

---
_Migrated from the legacy notes repository (research/furniture_in_storage.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
