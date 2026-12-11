# Shellsanity feasibility (2026-10-14, subagent sweep + spot checks, code only)

Idea: AP "shells" wash up on the town beach (from the normal shell roll), logo look, picked up = check, never
in the pockets. Persistence/top-up facts: [`research/coconuts.md`](20261014_coconuts.md).

## Ids + drawing
- ETC category (0x25xx) uses 0x2500-0x2530 (`ETC_NUM 49`, `m_name_table.h:161`); 0x2531+ free (12 month ids fit).
- Draw type of an ITEM1 fg item = `bIT_TYPE_BASE + mNT_get_itemTableNo(id)` (`bg_item_common.c_inc:1970-1980`).
  `mNT_get_itemTableNo` (`m_name_table.c:171`) indexes `item1_5_tableNo` (49 entries) with no bounds check:
  a new id reads out of bounds (spot-checked). NULL draw parts crash (types 86/90/97 are `{NULL,1}`,
  deref `:1889`, `:3127`). So new ids need a TARGET_PC hook at the top of `mNT_get_itemTableNo` (also used by
  the in-hand pickup draw `m_player_draw.c_inc:349`, `mPr_GetAmountForMoneyItem` `m_private.c:1507`,
  handOverItem, bg_police_item). Returning `mNT_ITEM_TYPE_SHELLA` (24) = shell model, no other change.
- Own look: display lists are compiled C (`src/data/model/obj_item_shellA.c`); on PC only tex/pal/vtx arrays
  are filled from disc (`pc_load_asset`). Shell = 4-vertex quad, 16x16 CI4. A PC-only copy of the `mat_model`
  pointing `SetTextureImage_Dolphin` at our own RGBA16 (GX RGB5A3, `emu64.c:310`; GC tiled, big-endian,
  `pc_gx_texture.c:252`) array works; reuse the shell's gfx_model + vertices. Texture cache keyed by
  pointer + hash, texture pack by content hash: real shells unaffected. No existing PC-only DL example.
  Wiring: new draw type enum entry in bg_item.c / bg_cherry_item.c / bg_winter_item.c / bg_xmas_item.c (~:140)
  + a `bg_item_draw_part_c` in each `*_data.c_inc` (~:2573), under TARGET_PC (decomp edits). Hack alternative:
  fill NULL slot 86 (CAGE) and map to 18 (not verified safe).

## Pickup
- All outdoor pickups: `Player_actor_CheckAndRequest_main_pickup_all` (`m_player_common.c_inc:7567-7604`) ->
  `Player_actor_setup_main_Pickup` (`m_player_main_pickup.c_inc:21`). Full pockets outdoors still pick up
  (`can_exchange`, slot -1); only indoors refuses.
- Template: the PC_ENHANCEMENTS bells block (`:53-75`): `mFI_SetFG_common(EMPTY_NO, pos, TRUE)`,
  `exchange_flag = FALSE`. Hook before `mPr_GetAmountForMoneyItem`. Item still animates into the hand.

## Message
- In-game box possible: `mDemo_Request(mDemo_TYPE_REPORT, actor, ct)` + `mDemo_Set_msg_num` /
  `mMsg_Set_item_str_art` / `mMsg_Set_free_str` (examples `refuse_pickup.c_inc:10-34`, `notice_rod.c_inc:165-218`);
  text via `pc_ap_msg_patch`. Message id + timing after the pickup animation not verified.
- Easy: `pc_ap_overlay_toast`.

## Other fg systems
- Need a hook: lost and found (`mPB_keep_item`, fed by `mFI_SetFGStructureKeep` `m_field_info.c:2460`,
  villager house placement `m_npc.c:2708`, event clears `ac_event_manager.c:901,1177`): filter our ids or they
  can reach the pockets. Name bubble (`m_watch_my_step.c:165`): shows "unknown" safely; hook for a real name.
- Safe: villagers walk over ITEM1, shovel bounces, burying is pocket-only, saves store u16, the shell count
  treats our tile as occupied (not a shell), shell offsets cosmetic.
- Town ranking (checked 2026-10-14): `mFAs_GetBlockTreeNum2` (`m_field_assessment.c:88`) counts only
  ITEM0 trees/flowers/grass and the 3 dust items (`mFAs_CheckDust` `:78`); ITEM1 beach items are ignored. Safe.
- Wisp (checked 2026-10-14): his weed choice only sets `clear_grass`; `mAGrw_ClearGrass` (`m_all_grow_ovl.c:2936`)
  removes `IS_ITEM_GRASS` only. Appearance check counts GRASS_A-C (`ac_ev_ghost.c:173`). Spirits are insect
  actors (not fg items); gift/roof choices don't touch the field. Safe.
- Name: "AP Shell Jan".."Dec" via a hook in `mIN_copy_name_str` (+ article AN in `mIN_get_item_article`, which
  read `itemArt_Etc` out of bounds).

---
_Migrated from the legacy notes repository (research/shellsanity.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
