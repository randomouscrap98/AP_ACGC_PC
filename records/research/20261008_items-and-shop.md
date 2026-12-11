# Items, tools, shop, mail, catalog

Split out of the old `apworld.md` (2026-10-08). **Line numbers** (`file.c:123`) refer to the main repo at
commit **`9920d6f`** unless a section says otherwise; re-check against current code before relying on them.
Reference AP source: `ignore/Archipelago` (tag 0.6.7).

## Q12: Tools as items: every source and how to block it

Subagent research; shop (`mSP_SelectTool`), lost & found and axe damage spot-checked. Not tested.
Ids (`m_name_table.h:2016-2086`): `ITM_NET` 0x2200, `ITM_AXE` 0x2201, `ITM_SHOVEL` 0x2202, `ITM_ROD` 0x2203,
golden 0x2239-0x223C, worn axe `ITM_AXE_USE_1..7` 0x223D-0x2243, wrapped golden `ITM_GOLDEN_*_PRESENT`
(`:2450`, unwrap in `mPr_SetPossessionItem`, `m_private.c:622`). No slingshot or watering can on GC.

| Source | Tools | Where | Block |
|---|---|---|---|
| **Nook's shop** | shovel/net/rod/axe (+ umbrella) | `mSP_SelectTool` (`m_shop.c:913`), called from `mSP_MakeGoodsList` `:1043`; Cranny unlocks net/rod/axe by sales (3000/8000/12000, `m_shop.h:23`), bigger stores sell all 4; 2-3 tools per day | skip the tool loop (keep paint/sign/umbrella); optional backstop at purchase (`ac_npc_shop_common.c:2433`). Lineup is saved, rebuilt daily (`mSP_ExchangeLineUp_InGame` `:1256`) and at our new game (`pc_ap_newgame_finalise`) |
| **Police lost & found** | net/axe/shovel/rod (~5% x 1/6 each per refill) | `mPB_get_force_set_item_item` (`m_police_box.c:211`) | replace the 4 tools with saplings |
| **Golden rod / net** (Tortimer, all fish / all bugs) | golden rod, golden net | `aPRD_setup_present` (`ac_present_demo_move.c_inc:28`), given `ac_present_npc_schedule.c_inc:94`, triggered `ac_npc_p_sel2_talk.c_inc:523` | replace the item (or make it a check) |
| **Golden axe** (wishing well, 15-day perfect town) | golden axe | `ac_npc_hem.c_inc:140` (`:114` visual), spawn `ac_shrine_move.c_inc:179` | replace / check |
| **Golden shovel** (bury a shovel in a glowing spot -> gold tree) | golden shovel | drop table `bg_item_common.c_inc:1037`, burying `:651` | change the drop / check |
| **Passwords** (Nook's codes, by talk or mail) | any tool via "user" codes (`:991`); wrapped golden tools via other types (guess) | `mMpswd_check_present` (`m_mail_password_check.c:1168`) | reject tools, golden tools, `*_PRESENT`, tool furniture there (covers all paths) |
| Part-time job axe (jobs 6, 9) | axe with quest condition | `ac_npc_rcn_guide2_talk.c_inc:59-112` | not a source: quest items can't be equipped and are taken back (guess-level, verify) |

**No tools from:** catalog, grab bags, villager quests/trades/letters/birthdays, mom (1 umbrella), lighthouse,
Wisp (umbrellas), tourney, Jingle, Jack (only returns yours), Redd, Saharah, Gracie, Wendell, raffle, sale days,
dump (umbrellas), trees/balloons/buried items (except the gold tree), island, starting inventory/intro. Debug item
menu only in debug mode.

**Back door:** tool furniture (`FTR_TOOL0..3`, `FTR_GOLD_ITEM0..3`) turns into a working tool when picked up in a
room (`mRmTp_FtrItemNo2Item1ItemNo`, `m_room_type.c:1981`). Unobtainable normally (not in catalog/shop/Wisp
lists); reachable only via passwords (blocked above) or if a villager house layout contains one (not checked).

**Axe breaks:** every 9 damage (1 per tree hit, 3 if reflected) steps AXE -> USE_1..7 -> gone (~72 hits),
`Player_actor_GetitemNo_forDamageAxe` (`m_player_common.c_inc:3446`). Golden axe never breaks. Needs a hook
(return the axe unchanged) or the AP axe is lost.

**Minimal hook set:** shop tool loop, lost & found table, golden rod/net present, golden axe (well), gold-tree
drop, password filter, axe damage. 7 small hooks; the golden ones could become checks instead of being removed.
A catch-all in `mPr_SetPossessionItem` was considered but would also block moving your own tools, and
equipment swaps bypass it (`m_player.c:1494/1519`).

### To research: passwords (user, 2026-10-01)

Nook's passwords (by talk or mail) can produce odd/unintended items, not just tools. Research what they can
yield in general (beyond the tool filter above): checks in `mMpswd_check_present_user` / `_other`
(`m_mail_password_check.c:969/1078`, entry `mMpswd_check_present` `:1168`), which categories slip through
(e.g. ETC items, wrapped golden tools, unobtainable furniture), and whether to filter, whitelist, or disable
passwords entirely in AP.

## Q13: AP items in Nook's shop: model and visuals (dropped 2026-10-13)

Read in code, not tested. User direction: AP items are bought in the shop only, never reach the pocket or a house.
- **Shelf model:** non-furniture shop goods are drawn by `ac_shop_goods.c` from `l_shop_goods_dsp_table`
  (`ac_shop_goods_data.c_inc:150`, ~90 entries): item id range -> opaque/translucent display lists (mat + gfx).
  Small display models (paper, clothes bundle, tools, fruit...), not the full furniture model; the table has no
  furniture ranges (furniture in the shop is drawn by the furniture system). Drawn per tile from the FG layer
  (`aSG_DrawGoodsPicture`, `ac_shop_goods.c:478`).
- **AP model:** one new table entry for an AP item id range pointing at our own display lists: call an existing
  goods model (e.g. a present/grab-bag one) and then a textured quad with the AP logo (texture as a C array in a
  GX format). Models are already C display lists with ROM-loaded data on PC, so no export/import step.
  Decomp change (TARGET_PC entry in the table). Preview: `--model-viewer` (`pc/src/pc_model_viewer.c`) has no
  shop-goods category yet.
- **"Got item" visual:** the hand-over actor shows a 2D icon by item type (`aHOI_get_item_type`,
  `ac_handOverItem_move.c_inc:372`: item sprite, mail in the post office, fish model; leaf for furniture,
  present for wrapped), so an existing type (leaf or present) works, no new model.
- **Not needed:** pocket icon, ground (bg_item) model, room/furniture model.
- **Still to work out:** the purchase hook (`ac_npc_shop_common.c:2433`: send the check instead of
  `mPr_SetPossessionItem`), the shown name and price (from ROM name/price tables; would need our text, Q11),
  and which item id range to use for AP shop items.

### Item id space (for AP shop items)

- `mActor_name_t` is u16: top nibble = name type (`m_name_table.h:20`, ITEM0, FTR0, ITEM1 0x2xxx, FTR1, ...;
  types 6, 7, B, C, F marked unused, but 0xFExx codes are used as special shop/list codes, e.g. 0xFE0E sold-out),
  next nibble = ITEM1 category (16 categories, all used, `:45`), low byte = index.
- Measured from `items.py` (ROM name tables): highest used index per ITEM1 category: paper 0xFF (full), money 0x03,
  tools 0x5B, fish 0x27, cloth 0xFE (full), etc 0x30, carpet/wall 0x42, fruit 0x07, plant 0x0A, minidisk 0x36,
  diary 0x0F, ticket 0x5F, insect 0x2C, grab bag 0x01, turnip 0x03. ~3000 of 4096 ITEM1 ids are past the
  end of their category.
- **Unused does not mean safe:** name, price and icon lookups index per-category tables sized to the real
  count, so an id past the end reads out of bounds unless those lookups are intercepted for our range.
- **Shopsanity doesn't need one game id per location.** One AP id (or a few, for different looks) is enough; the
  location a shelf item stands for lives in our own data (per-day shop slot -> location). The shop only shows a
  handful of items per day anyway. So there's no practical cap from the id space.

## Q15: Delivering AP items as mail presents (queue = free mailbox slots)

Idea (user, 2026-10-01): every physical AP item arrives as a letter with a present; the queue only drains while
the mailbox has room. Bells preferably straight into the account (Q14) instead.

- **Sizes:** mailbox 10 letters per house (`HOME_MAILBOX_SIZE`, `m_home_h.h:16`); post office overflow storage is
  only 5 for the whole town (`mPO_MAIL_STORAGE_SIZE`, `m_post_office.h:13`).
- **Timing:** normal delivery is at 9:00 / 17:00 (`mPO_set_next_delivery_time`, `m_post_office.c:441`), checked
  against `post_office.delivery_time`; with frozen time that only happens on time/date changes. Not a problem if we
  write straight into `homes[].mailbox` ourselves (the special-mail path, `mPO_delivery_one_address_special_mail`
  `:299`, already delivers outside the schedule). Then items show up whenever a slot is free.
- **Catch: the mailbox is shared with game mail.** Villager letters, favor replies, HRA gifts (skipped while full,
  [`hra.md`](20261014_hra.md)), fossil assessments, Nook flyers. If AP keeps the box full, game mail backs up into the 5-slot post
  office storage or is lost. Fix: only fill while >= N slots stay free (e.g. keep 3 free).
- **Bells as presents:** money bags exist: 100 / 1,000 / 10,000 / 30,000 (`ITM_MONEY_*`, `m_name_table.h:2010`).
- **Non-physical items** (Progressive House, months, time blocks, MacGuffins) have nothing to attach: apply on
  receipt, at most a notice letter; don't hold them behind a full mailbox.
- **Volume:** one letter per filler item can mean hundreds of letters; consider bundling or bells-to-account.
- Taking a present needs a free pocket slot; otherwise it stays on the letter (natural second queue).

Read in code only; nothing tested in game. Not checked: `Mail_c` fields for a custom sender/text (Q11 covers
custom message text, not letters).

### Mail vs lost and found (which is faster to claim)
- **Lost and found** (police station, `ac_npc_police2_move.c_inc`): items stand in the room as `RSV_POLICE_ITEM_*`
  spots; per item: walk up, A, Copper's "is this yours?" yes/no (`aPOL2_check_answer` `:449`), into a pocket.
  Storage is 20 for the whole town (`mPB_POLICE_BOX_ITEM_STORAGE_COUNT`), shared with items the game files there
  (dropped items, random "grow" items below 5, `mPB_MAX_GROW_SIZE`).
- **Mail:** all menu, no dialogue. The mailbox menu can mark several letters at once (`mark_bitfield`,
  `m_mailbox_ovl.c`) and move them to the pocket letter slots (`Private_c.mail`); the present is taken off the
  letter with the hand (`m_hand_ovl.c:249/504`). Not checked: whether that needs opening each letter.
- Mail is faster; lost and found is one dialogue per item.

## Q16: Full catalog unlock (QoL) to shrink the filler pool

Idea (user, 2026-10-01): filler is nearly all Bells (to loan/savings), plus an option that unlocks Nook's whole
catalog; the only non-Bells filler is what the catalog can't sell. Full list and rule: [`catalog.md`](20261012_catalog.md).
- **Unlock:** set every bit in `Private_c` `furniture/wall/carpet/paper/music_collected_bitfield`
  (`m_private.h:240`), per player. Data only, no code hook needed.
- **Orderable = in a shop list** (price != 0); same set in every town. Not for sale: 156 of 601 furniture
  (event series Jingle/spooky/harvest/Snowman, Mario, travel souvenirs, camping/summer/winter sets, trophies and
  medals, some NES games, all town/station models incl. the HRA house/manor), 34 of 247 clothes, 23 of 67
  wallpaper, 23 of 67 carpet, 4 of 64 paper, and all gyroids (127), fossils (25), music (55). Umbrellas all orderable.
- So the non-Bells filler pool would be up to ~450 items (fewer if fossils/gyroids/music are handled elsewhere).
- Catch: only 5 pending orders, delivered by mail at the next 9:00/17:00 delivery (with frozen time: on a
  time/date change, or force delivery ourselves).

### How catalog bits work (and unlock side effects)
- A bit is set the first time you hold/own an item (hand menu `m_hand_ovl.c:687`, wearing clothes
  `m_player_main_change_cloth.c_inc:124`); not-for-sale items count and show as "Not for Sale".
- No in-game reward for a full catalog found in code (not searched exhaustively). Community "100%" (speedrun
  rules) = full catalog incl. not-for-sale items, gyroids, all K.K. songs, plus museum, golden tools, statues, etc.
- **Don't set every furniture bit:** the journal's fish/bug pages read the furniture bits of the fish/bug models
  (`m_inventory_ovl.c:118/127`). Those models are not in the catalog list (`FTR_SUM_FUNA` idx 0x31a isn't), so set
  only the indices from the catalog lists; otherwise the journal (our checks) would fill.
- The game prefers giving uncollected items (event/lottery prizes, fishing tourney present, some shop stock:
  `mSP_GetNonePossessionItem_InList` `m_shop.c:2099`, `mSP_CountElementInCommonList_collect` `:278`). With all bits
  set they fall back to plain random picks. Harmless but makes duplicates more likely.
- Music bits (stereo/music box `m_music_ovl.c:65` uses `ChkRoomMusicBox`, not these bits; not traced further).

## Nook store upgrades (2026-10-12, code only)
- Level: `Save shop.shop_info.shop_level` (0 Cranny/ZAKKA, 1 Nook 'n' Go/COMBINI, 2 Nookway/SUPER, 3 Nookington's/DSUPER),
  read by `mSP_GetShopLevel` (`m_shop.c:1317`). Target level: `mSP_GetRealShopLevel` (`:1331`) from `sales_sum`
  (25k / 90k / 240k, `m_shop.h:27-29`) + `visitor_flag` for Nookington's; already has a TARGET_PC hook for
  `disable_shop_visitor_req`. Single gate for every upgrade.
- `mSP_PlusSales` (`:1283`) clamps `sales_sum` at the next level's threshold, so it never runs ahead of the level.
- Flow (`ac_shop_level.c`): `aSL_JudgeRenewShop` (`:281`), in town, when level < real level: turns on
  `mEv_SAVED_RENEWSHOP`, `renewal_time` = today + 2 at opening hour, upgrade notice flags. Skipped (retried later) if a
  Nook sale/bargain day, the last day of a month (raffle) or the day after Thanksgiving is within 2 days. Notices go
  on the board/mail (`aSL_SetRenewalChiraswhi_Notice` `:70`). Day before renewal_time the shop is closed
  (`mSP_InRenewal` `m_shop.c:1754`). On/after renewal_time in town, `aSL_RenewShop` (`:220`) rewrites the shop
  building on the map (`aSL_RewriteShopFg`), sets the level, rerolls stock. Clears itself if the date goes backwards
  (`:339-348`): now before renewal_time - 2 (the day it was set), checked every frame in town; the next frame
  re-judges and starts a new 2-day countdown. Normalized Time Travel shifts renewal_time instead (days left - 1 from
  the new date, `pc_ap_timesanity_shift_renewal`, 2026-10-14) while `mEv_SAVED_RENEWSHOP` is on (save copy:
  `event_save_data.flags` bit 0, kept in sync by mEv_EventON/OFF). User hit it: Dec 8 (closed) -> Nov 8, open, no upgrade.
- Level also used for: stock counts (research/catalog.md), tools in Cranny by sales_sum (`m_shop.c:915`, already
  AP-hooked by tools in pool), saplings/rare/diary at Nookway+, close time (`:1750`), leaflets, Nook's name
  (`ac_intro_demo_move.c_inc:96`), board shop name (`m_notice.c:528`), villager talk, raffle NPC.

## "Not registered yet" marker on Nook's shelves (2026-10-12, code only)
- Shop goods live in the shop block's FG layer: layer 0 (floor) and layer 1 (shelves), iterated per tile by
  `aSG_DrawGoodsPicture` (`ac_shop_goods.c:478`). Tile world pos: `mFI_BkandUtNum2CenterWpos` + BG height
  (`aSG_DrawGoods` `:420-437`). [U] whether furniture in the shop is also stored in that FG layer (drawn by the
  furniture system, not ac_shop_goods).
- Registered check: `mSP_CollectCheck(item)` (`m_shop.c:219`), same id conversion as registration.
- 2D marker: `Game_play_Projection_Trans(play, &world, &screen)` (`m_lib.h:133`) + our overlay text with
  `CHAR_SYMBOL_STAR` (185, `m_font.h:199`; heart 43, note 47 also exist). Draws over everything (no occlusion);
  skip when behind the camera. Shop scenes: SHOP0, CONVENI, SUPER, DEPART, DEPART_2 (`ac_shop_level.c:224`).
- 3D alternative: draw a quad/model per tile inside `aSG_DrawGoods` (decomp hook, needs a texture/display list).

---
_Migrated from the legacy notes repository (research/items_and_shop.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
