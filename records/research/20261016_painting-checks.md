# Painting checks (Museumsanity paintings)

Research 2026-10-16, code reading only (nothing built or run). Line numbers are the main repo at `6535ebc8`.
Ids already reserved: item `0x10100 + 0x40 + idx` ("Museum: X"), find `0x30140 + idx`, donate `0x30040 + idx`
(`PC_AP_MUSEUM_SLOT(1, idx)`, `pc/include/pc_ap_museumsanity.h:21-25`).

## The 15 paintings
- Furniture ids `0x12AC..0x12E4` step 4 (`FTR_SUM_ART01..FTR_SUM_ART15`, furniture index 171-185,
  `include/m_name_table.h:1055-1069`), same order as `museum_data.py:33` and `mMmd_ART_NUM` 15
  (`m_museum_display.h:19`). Museum / Blathers test the range `FTR_START(ART01)..FTR_END(ART15)`
  (`m_museum_display.c:120`, `ac_npc_curator_move.c_inc:622`).
- **No forgeries in GC**: one id per painting. Two extra ids exist, `FTR_SUM_ART02/03` = `0x31D8` ("scary
  painting" duplicate) and `0x31DC` ("novel painting") (`game_items.py:2222`); they are in no shop list
  (`src/data/item/ftr_list.c`), outside the museum range, and Blathers' special case for them
  (`ac_npc_curator_move.c_inc:433`) is dead code (only reached under `aCR_IS_ART`, `:677`). Not obtainable in
  normal play as far as traced.
- Price table: all 1,960 Bells (`src/data/item/ftr_price.c`, index 171-185).

## 1. Where paintings come from (vanilla)
The paintings sit in two groups of the furniture lists (`src/data/item/ftr_list.c`):

| Group | Paintings | Lists |
|---|---|---|
| Shop (A/B/C) | Strange, Perfect (A `:42-43`); Rare, Fine (B `:152-153`); Classic, Worthy (C `:259-260`) | A/B/C = common/uncommon/rare, shuffled per town |
| "Redd" (Event list, 67 items) | Famous, Basic, Scary, Moving, Flowery, Common, Quaint, Dainty, Amazing (`:346-354`) | `ftr_listEvent` |

Sources, by group (full source table: [`research/catalog.md`](20261012_catalog.md) "Item sources"):
- **Crazy Redd's tent** (both groups, see below).
- **Nook's shop** (shop group only): daily ABC furniture slots + rare slot (`m_shop.c:861-886`), 1,960 Bells.
- Other ABC givers (shop group only): villager errand rewards (`ac_quest_talk_init.c:1199`), chat trades
  (`ac_quest_talk_normal_init.c:960`), letter replies / quality rewards (`m_npc.c:1536`, `m_quest.c:592`), dump and
  lost & found (`m_all_grow_ovl.c:3182-3194`), tree shakes (`bg_item_common.c_inc:1060`); RARE-only: tree
  presents / balloons (`m_private.c:607`), grab bags (`m_tag_ovl.c:5168`).
- Event-list givers (Redd group): furniture tree with the goods-luck fortune, 50% Event (`bg_item_common.c_inc:1064`);
  bulletin board treasure, 1/3 Event (`m_notice.c:357-364`); fishing tourney prize, unowned Lottery/Event
  (`m_shop.c:2310`, `m_fishrecord.c:424`); Wisp, prefers uncollected from A/B/C/Event/Lottery
  (`ac_ev_ghost_talk.c_inc:260-264`); island AGB code 0xFEA3 (`m_shop.c:2360`, island closed in AP).
- **Catalog orders**: Event-list furniture has a catalog price (`m_catalog_ovl.c:346-353`), so once a painting is
  registered it can be re-ordered from Nook. Only re-obtaining, never a first one.
- Passwords: Event-list furniture counts as a priced, valid item (`m_mail_password_check.c:1000-1007`); not traced
  further (Catalogsanity already makes pool-item passwords invalid).
- No painting-specific events, letters or Nook gifts found.

### Crazy Redd (code)
- One of 6 rotating "special events" (`m_event.c:369`: Nook sale, Gracie, Redd, Wendell, Saharah, Katrina), never
  the same type twice in a row. Next one starts `max(2, 1 + x % (7 - field rank))` days after the roll
  (`m_event.c:999-1006`): 2-7 days in a rank-0 town, always 2 in a perfect town. Rolled again after each one ends.
- Redd: start day 18:00 to next day 17:00 (`m_event.c:1040-1047`, end hour `:867`;
  schedule rows `m_event_schedule.c_inc:7-8`). Not on Jul 4; forced on Sale Day (Fri after 4th Thu of Nov,
  `m_event.c:1015-1020`). Flyer (`HANDBILL_BROKER`) arrives between the roll and the visit.
- Stock = 3 furniture, picked at roll time (`set_special_event_save` `ac_event_manager.c:591`, called `:4715`;
  `init_sp_broker` `:452-523`). Each slot: Event list with 50-70% (50 + goods power, clamped), else the A/B/C list
  chosen by goods power (`:490-519`). Owned items aren't avoided (`uncollected_only` FALSE).
- Price: list price x 4 (`aEBR2_PRICE_MULT`, `include/ac_ev_broker2.h:12`) = 7,840 per painting.
- Buying: `aEBR2_sell_after` (`ac_ev_broker2_move.c_inc:433-470`): money check, free pocket slot,
  `mPr_SetPossessionItem` (`:453`), then the tent tile is cleared. No per-player limit; after the third sale he
  closes early (`:461-464`).
- Vanilla odds (estimate from the above, not measured): per slot ~ 0.6 x 9/67 ~ 8% Event painting + ~1% A/B/C
  painting, so ~0.27 paintings per visit, often repeats. Redd is ~1 in 5 special events, i.e. one visit every
  ~15 (perfect town) to ~25 (rank 0) game days. **Unbiased, 15 paintings from Redd is not reachable in reasonable
  time.**
- Catalogsanity: Redd's A/B/C slots go through the picker with source NONE (`m_shop.c:531`, `pc_ap_logic.c:634`),
  so he never sells unregistered pool items; his Event slots are untouched (themed lists are skipped, `:640`).

## 2. Check options
**A. "Buy X" (Redd only).** Hook in `aEBR2_sell_after` after `:453`: `pc_ap_bought(item)` -> find check. Shop-group
paintings bought from Nook wouldn't count (would need a second hook in Nook's sale) -> name mismatch.

**B. "Obtain X" (any source).** No decomp hook: in `pc_ap_tick`, for the 15 paintings, `mSP_CollectCheck(item)`
(catalog bit of the current player) -> send find check, the same way Catalogsanity sends open-pool items
(`pc_ap_logic.c:970-976`). The catalog bit is set by every way into the pockets ([`research/catalog.md`](20261012_catalog.md)
"Registration"). Covers Redd, Nook, Wisp, trees, tourney, passwords. Per current player (like Catalogsanity).

**Biasing Redd** (needed for either):
- Stock: one-line hook at the end of `init_sp_broker` (before `aEvMgr_actor_regist_broker_handbill`, `:521`):
  replace k of the 3 slots with random paintings whose check is unsent (all 15 or only the Redd group). Saved in
  `event.broker.items` so it's done once per visit. Keeps Redd's shop-group paintings out of Catalogsanity's way
  if it only uses the Event group (or decide pools, below).
- Frequency (optional): in the type loop (`m_event.c:990-1062`) prefer BROKER_SALE while paintings are unsent
  (e.g. every other special event). Same place [`research/event_items.md`](20261015_event-items.md) plans visitor blocking.
- Reachability with k = 1 painting per visit: 15 visits x ~15-25 days = 225-375 game days (guess). With all 3 slots
  = 5 visits. Date jumps (Normalized Time Travel / pause Date page) re-roll the window, so game days aren't
  real days: the flyer shows the date, the player jumps there. Bells: 15 x 7,840 = 117,600 at Redd (guess at the
  economy: fine mid game, heavy early).
- Nook could also be biased (shop group) through the catalog picker, but that only matters if the shop group
  isn't Catalogsanity's.

## 3. Museum side (already generic)
`pc_ap_museumsanity*.c` treats paintings like the other categories once `painting_checks != 0`:
- Slot mapping includes art (`pc_ap_museumsanity.c:56-58`), mode from slot_data (`:30`;
  `ap_slotdata.cpp:152`, `ap_slotdata.h:113`).
- Received "Museum: X" fill `art_bit` via `pc_ap_museumsanity_sync` (`:160-191`, called `pc_ap_logic.c:983`).
- Blathers / mail donations: `mMmd_GetDisplayInfo` / `mMmd_RequestMuseumDisplay` hooks (`m_museum_display.c:99`,
  `:179`) -> `pc_ap_museum_display_info` / `pc_ap_museum_request_display` (`pc_ap_logic.c:986-1008`): takes a
  painting only while its donate check is unsent, sends it. Donator macros incl. `aCR_GetArtDonator`
  (`ac_npc_curator_move.c_inc:214`).
- Plaque with the AP sender: `ac_museum_picture.c:199`. Tracker line "Paintings" (`pc_ap_overlay.c:229`).
- Missing: a find-check sender for paintings (option A or B above) and the Redd bias. Side effect: with all four
  categories filled, the museum completion letter (`mMsm_SetCompMail`, `m_museum.c:649`) can now fire (cosmetic).

## 4. apworld logic
- `options.py:951` PaintingChecks: add find / donate / both (same bits as the others, `CHECK_FIND`/`CHECK_DONATE`).
- `museumsanity.py:23-24`: add a verb for `MUSEUM_PAINTING` ("Buy" or "Obtain"); find id is then automatically
  `0x30140 + idx`. The "needs at least one of Bug, Fish or Fossil" error (`:67`) can include paintings.
- Gates: none from tools. Redd's window covers all four Timesanity slots (18:00 day 1 -> 17:00 day 2: Ev, Ni, then
  Ni, Mn, Dy, Ev until 17), and with date control any owned month has special events -> no Timesanity rule. Nook
  paintings (option B) need a slot with an open shop (`timesanity.shop_open_rule`).
- Catalogsanity: the 6 shop-group paintings are pool items (`catalog_data.py:20`, `0x12d0..0x12e4`). With both on,
  "Obtain X" for those 6 needs their catalog pool (Nook only gives them once the pool is open), and the same pickup
  also sends "Catalog X". Simplest alternative: drop the 15 paintings from catalog pools when painting checks are on.
- Museum goal: `museum_goal_count = ceil(len(museum_item_names) * percent)` (`museumsanity.py:79`) automatically
  includes the 15 painting items once the category is on; nothing else to change. Painting items get the same
  progression/useful split.
- Offline: Museumsanity is forced off, so nothing.

## 5. Effort (guesses, not measured)
- apworld option + verb + rules + tests: small (~1-2 h).
- Option B sender (tick loop over 15 catalog bits, module function + facade + unit test): small (~50 lines).
  Option A: one decomp hook line + ~20 lines.
- Redd stock bias (one decomp hook line in `init_sp_broker`, ~40 lines in the museum module, test): small-medium.
- Redd frequency bias in the special-event loop: medium (loop has `continue` paths; see [`event_items.md`](20261015_event-items.md)).
- Catalogsanity exclusion of paintings: small (generator / pool filter), but touches pool sizes.

## Open decisions
1. Find check: "Buy X" (Redd only) or "Obtain X" (any source, catalog bit)?
2. Redd stock bias: how many of his 3 slots become unsent paintings (1, 2, all), and from all 15 or the Redd group only?
3. Make Redd come more often while paintings are unsent, or rely on date jumps?
4. Catalogsanity: keep the 6 shop-group paintings in catalog pools (then they need their pool) or remove all 15
   from the pools when painting checks are on?
5. Price: keep Redd's x4 (7,840 each) or sell biased paintings at list price?
6. Donate-only mode allowed without the bias (vanilla sources), or does every painting mode turn the bias on?

---
_Migrated from the legacy notes repository (research/painting_checks.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
