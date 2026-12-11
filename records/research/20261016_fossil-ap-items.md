# Fossils dug up as AP items (2026-10-16, code reading only, not run)

Idea (user): a dig that would give a fossil the player doesn't have yet gives an AP item instead (Shellsanity's
AP-logo look), sending a check. Line numbers at main repo `6535ebc8`.

## 1. How buried fossils work now

**Placement (daily growth).** Only unknown fossils (`ITM_FOSSIL`) are ever buried; the identity is decided later.
- `mAGrw_RecordDepositFossil` (`m_all_grow_ovl.c:847`) counts buried `ITM_FOSSIL` per acre column during the growth
  pass (`mMsm_RecordDepositFossil`, `m_museum.c:538`: only `item == ITM_FOSSIL` counts).
- `mMsm_DepositFossil` (`m_museum.c:562`, called `m_all_grow_ovl.c:3135` first grow, `:3167` daily) tops up to
  `mMsm_DEPOSIT_FOSSIL_MAX` (5), at most one per column without one, random acre in the column (no player house,
  shrine, station, pool, dump; `:485`), random hole-able empty unit (`mMsm_DepositItemBlock_cancel` `:416`).
- Buried = item id in the FG layer + bit in `Save deposit[]`. Every buried thing draws as the same crack
  (`bg_item_common.c_inc:2614-2636`), so what is buried is invisible until dug.
- Port hook: `pc_ap_fossils_spawn` (`m_museum.c:570`) buries none under Progressive before the first series item.

**Dig.** Not the "thrown out of the hole" path (that is `DIG_SCOOP` on empty ground; [`research/museum.md`](20261008_museum.md) Q10 is
wrong there). A buried item:
- `mPlib_Check_scoop_after` (`m_player_lib.c:2931`) -> `mFI_GetDigStatus` (`m_field_info.c:2370`) ->
  `mFI_CheckDigGetItem` (`:2338`, deposit bit + item) -> `mPlayer_INDEX_GET_SCOOP` (`m_player_lib.c:3311`,
  request `m_player_common.c_inc:4386`).
- `Player_actor_setup_main_Get_scoop` (`m_player_main_get_scoop.c_inc:16`): **port hook `pc_ap_dug_item` at :28**,
  hole effect clears FG to `RSV_NO` + deposit bit (`bIT_actor_dig_hole_effect_entry`, `bg_item_common.c_inc:1155`),
  then straight into the pockets (`Player_actor_putin_item`, :49-54). Pockets full: `success_flag = FALSE`,
  message 0x17B3 with a choice (:213-235): swap via inventory (putaway_scoop, `m_player_main_putaway_scoop.c_inc:71`)
  or drop it on the ground (`settle`, :70).
- "You got X" message: `Player_actor_Get_scoop_demo_ct` (:160, msg 0x17AF, name via `mIN_copy_name_str` +
  article); **port hook `pc_ap_dug_item_shown` at :171**. Item in hand drawn by `bg_item_clip->single_draw_proc`
  (`m_player_draw.c_inc:335-352`), i.e. the bg_item draw type via `mNT_get_itemTableNo`.

**Identity.** `mMsm_GetFossil` (`m_museum.c:66`, un-static on PC) -> `pc_ap_pick_fossil` (`pc_ap_logic.c:1041`):
`pc_ap_museumsanity_pick_fossil` (`pc_ap_museumsanity.c:310`) = Fossil Availability (all / season / progressive
series) x Fossil Odds (vanilla 50/50 single vs multi, normalized, dynamic = `wanted` x weight,
`pc_ap_museumsanity_fossil_wanted` `:245`: find or donate check unsent; without museumsanity "not on display").
Used by mail appraisal (`m_museum.c:289-303`) and by instant fossils.

**Instant fossils (Fossil Checks = Instant / Instant Donate, `AP_MUSEUM_FIND`).** `pc_ap_dug_item`
(`pc_ap_logic.c:1063`): an `ITM_FOSSIL` dig is appraised on the spot (`mMsm_GetFossil`), the appraised fossil goes
to the pockets, and "Dig Up X" (`PC_AP_LOC_FIND_BASE + slot`, `pc_ap_museumsanity.h`; apworld
`museumsanity.py:22-24`) is held in `g_ap.dug_check` and sent when the message opens (`:1080`). Already-sent X:
same, no check. Fossil Checks = Vanilla (donate only): the dig stays `ITM_FOSSIL`, appraisal by mail, donate = check.
Under Instant only (no donate bit), Blathers refuses the fossil (`pc_ap_museum_display_info` `pc_ap_logic.c:986`
says already donated), so the pocket fossil is just furniture / sell value.

## 2. Shellsanity's AP shells (what's reusable)

- Ids: `PC_AP_BEACH_ITEM_START = ITM_ETC_START + 0x31`, 12 ids (one per month) (`pc_ap_shellsanity.h:24`);
  ETC 0x253D+ still unused (grep).
- Draw: `mNT_get_itemTableNo` returns `PC_AP_ITEM_TYPE_BEACH` (`m_name_table.c:181`) -> `bIT_DRAW_TYPE_AP_BEACH`
  (enum entry in `bg_item.c:144`, `bg_cherry_item.c:145`, `bg_winter_item.c:145`, `bg_xmas_item.c:147`;
  draw part `pc/include/pc_ap_beach_draw.c_inc`, included by the 4 `*_data.c_inc`): shell A quad + logo material
  `pc_ap_beach_mat_model` (`pc/src/pc_ap_beach_logo.c`, generated from `pc/res/ap_shell.png`).
  **Fully reusable**: any new id that `mNT_get_itemTableNo` maps to `PC_AP_ITEM_TYPE_BEACH` gets the logo, also
  in the hand (same single_draw path). No new draw type needed.
- Name / article: `mIN_copy_name_str` (`m_item_name.c:512`) -> `pc_ap_beach_item_name` ("AP Shell Jan", 16 chars,
  `pc_menu_fixtext`), article AN (`:589`). A fossil id needs its own name ("AP Fossil") in the same two spots.
- Pickup: `Player_actor_setup_main_Pickup` (`m_player_main_pickup.c_inc:60`) -> `pc_ap_beach_pickup`
  (`pc_ap_logic.c:608`): send, clear FG, never pocketed. **Not reusable** for digs (Get_scoop, not Pickup).
- Lost & found filter (`m_police_box.c:83,141`), shell count (`m_field_info.c:3022`), position offset
  (`bg_item_common.c_inc:7`): only matter for items lying on the ground; a dug AP item never does (below).
- Nothing saved: an item whose check got lost is just replaced later. Same property holds here.

## 3. Shape: convert at dig time, not at bury time

Recommended: keep burying `ITM_FOSSIL`; decide in `pc_ap_dug_item` (already the hook) whether this dig becomes
the AP item. Burying AP ids instead gives nothing visible (cracks look alike) and breaks the top-up count
(`mMsm_RecordDepositFossil` counts only `ITM_FOSSIL`, so the game would bury 5 more next day), plus ids in saves.

Dig-time flow: `pc_ap_dug_item` rolls X (`mMsm_GetFossil`, as now); if X counts as "new" -> return the AP fossil
id, store the check in `g_ap.dug_check`; in `setup_main_Get_scoop` skip `putin_item` for that id and set
`success_flag = TRUE` (new `#ifdef TARGET_PC` lines at :37-54, decomp edit). Hand shows the logo, message
"You got an AP Fossil!", check sent at :171, pockets untouched (no full-pockets prompt, no drop).

## 4. What "doesn't have yet" means / locations (options)

- **A. Presentation of the existing "Dig Up X" (Instant only).** New = "Dig Up X" unsent. AP item replaces the
  appraised fossil in the pocket; sent X -> normal appraised fossil. No apworld change (maybe option text).
  Dynamic odds already favour unsent X. Loses only the junk pocket fossil (furniture/sell; value not checked).
- **A'. Instant Donate too.** The player needs fossil X to donate it. Either (i) no AP look when X's donate check
  is unsent (AP look only once the fossil is useless), (ii) AP look in hand/message, then the fossil also goes
  in the pocket (two things from one dig; pocket-full path stays), or (iii) leave Instant Donate as now.
- **B. New location set "Dig: k" (counter, like Shellsanity/favors), independent of museumsanity.** Needs a
  "new" rule: rolled X not on display (museum bits = received MacGuffins under museumsanity, so meaningless
  there), not in the catalog (fossils are furniture with catalog bits; not in Catalogsanity pools), or simply
  "k unsent + chance". Conflicts with donate checks: converting a new X takes the fossil the player needed to
  donate (slows "Donate X"). Fits only when fossils have no checks, or with "convert repeats only" (the
  opposite of the idea).
- **C. Vanilla Fossil Checks (donate only).** The dig is an unknown fossil; "new" can't be known without
  appraising at dig time. Would need A's instant appraisal first, so effectively A or B.
- Journal: fossils have none (only bugs/fish).

## 5. Edge cases

- Full pockets: handled by skipping the pocket (above). Without that hook the AP id would hit 0x17B3 and could be
  dropped on the ground / swapped into pockets (then lost & found and pickup filters would be needed).
- Other buried things: gyroids (`mAGrw_SetDigItem` `m_all_grow_ovl.c:2479`), pitfalls, shine-spot bells,
  golden-shovel 100 bells (`m_field_info.c:2398`), player-buried items: none are `ITM_FOSSIL`, untouched.
  A player-buried `ITM_FOSSIL` (from mail/old pockets) converts too: harmless.
- Island: fossils are only buried in town (`mMsm_DepositFossil` walks `Save fg`); island closed in AP anyway.
- Resetti / quit without save: fossil still buried on reload, check already sent -> next dig gives the next new X
  or a normal fossil. Not accepting (`pc_ap_accepting`): `pc_ap_dug_item` returns `ITM_FOSSIL` unchanged (as now).
- Mid-day reload: nothing new in the save; `g_ap.dug_check` lives only between setup and message.
- Offline: museumsanity forced off -> no find checks -> feature off (A). B would need its own offline rule.
- Progressive with no series item: nothing buried, nothing to convert.
- Tracker "Fossils sent/open/total" unchanged under A.

## 6. Effort (guesses, not measured)

- A: ~1/2 day. New id (`ITM_ETC_START + 0x3D`), `mNT_get_itemTableNo` / name / article hooks (or one shared
  `pc_ap_is_logo_item`), `pc_ap_dug_item` returns it for unsent X, Get_scoop skip-pocket lines (decomp, MWCC risk
  low: `#ifdef TARGET_PC`), unit test for the "new" decision. ~60-100 lines.
- A' (ii): +1-2 h (pocket the fossil after the message).
- B: ~1-1.5 days: apworld locations/ids/option/rules (shovel via `tools_in_pool.py:13`, Fossil Availability
  rules), slot_data, client counter + tracker line, offline decision.

## Open decisions

1. A (presentation of "Dig Up X") vs B (new "Dig: k" locations)? Recommendation: A.
2. Instant Donate: (i) AP look only when the donate check is sent, (ii) AP item + fossil both, or (iii) unchanged?
3. One generic "AP Fossil" id/name, or the fossil's name with an AP prefix (16-char limit: "AP Ptera Right Wing"
   doesn't fit)?
4. Make this always on under Instant, or a toggle (option / Settings > AP)?
5. Under A, should a sent X still give the appraised fossil (as now) or nothing/unknown fossil?

---
_Migrated from the legacy notes repository (research/fossil_ap_items.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
