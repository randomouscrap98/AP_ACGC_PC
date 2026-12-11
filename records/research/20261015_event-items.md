# Event items: villagers, visitors, K.K. songs as AP items

Feasibility research for plan.md "More interesting items" (2026-10-15, code only, nothing tested in game).
Line numbers at commit `72029db5`. Effort figures are guesses. Related: [`villagers.md`](20261008_villagers.md) (favors, move-outs),
[`holidays.md`](20260930_holidays.md) (Tortimer hook, dates), [`time_and_dates.md`](20261008_time-and-dates.md) (visitor re-rolls on date jumps), [`catalog.md`](20261012_catalog.md) (sources).

## 1. Villagers as items

### How move-ins work now
- Only path: `mNpc_Grow` (`src/game/m_npc.c:4439`), called once per load from `mSDI_StartInitAfter`
  (`m_start_data_init.c:565`; after `mNpc_ForceRemove` at `:554`). Pause-menu Save / Date & Time reload goes through
  player select -> `mSDI_StartInitAfter` (`player_select.c:71`, `pc_ap_logic.c:875`), so a reload also runs it.
- Gate `mNpc_CheckGrow` (`m_npc.c:4224`): `now_npc_max < 15` (`ANIMAL_NUM_MAX`, `include/m_npc.h:28`), field-rank roll
  40-100% (`:4209`), >= 24 h since `last_grow_time`, player is native, **player has talked to every villager**
  (`mNpc_CheckFriendAllAnimal`). One villager per load at most.
- Pick: personality with fewest villagers (sex tie-break, `:4459-4500`), then random npc of that personality that is
  not in town, not "have appeared" (`npc_used_tbl`), grow type STARTER or MOVE_IN (`mNpc_GrowLooksNpcIdx` `:4332`).
  Writes the free `Animal_c` slot with `mNpc_SetAnimalInfoNpcIdx` (`:4413`, static), `moved_in = TRUE` (`:4430`),
  then `mNpc_SetNpcNameID`, `now_npc_max++`, `mNpc_RenewRemoveHistory` (`:4500-4504`).
- House: no boxes/moving stage. Same load, `mNpc_InitNpcData` (`:2797`, called `m_start_data_init.c:567`) lists all
  reserve plots (`DUMMY_RESERVE`/sign items in the fg data, up to 60, `:2577`) and `mNpc_SetNpcHome` (`:2740`) builds a
  house on a random plot for every animal whose `home_info` is 0xFF. No free plot = villager without a house (guess:
  never happens, vanilla reaches 15). New villager greets with the "just moved in" line (`ac_quest_talk_greeting.c:344`).
- Port code: `pc_ap_villagers.c` rewrites `npc_grow_list` (blacklist -> -1, `:30-61`); `pc_ap_villagers_pick_starters`
  (`:127`, hooked `m_npc.c:2452`) picks the 6 starters, pool first. 220 town villagers (193 STARTER + 27 MOVE_IN),
  18 islanders (`src/data/npc/grow_list.c`); apworld list `apworld/animal_crossing/villagers.py`.
- Move-out: only `mNpc_ForceRemove` (`m_npc.c:4507`; full town + 10 days since last move-in/out), already
  skippable by the Villagers Don't Leave QoL (`:4518`). Goodbye path reusable: `mNpc_GetGoodbyAnimalIdx` (`:3383`),
  `mNpc_DestroyHouse` (`:2718`), `mNpc_SetGoodbyAnimalMail` (`:3502`) (`:4543-4549`).

### Hook
- One `#ifdef TARGET_PC` line at the top of `mNpc_Grow`: if villager items are on, the port does the move-in
  (or nothing) and returns. Port side: first received-but-absent villager (in `animals[]` = derive from save),
  free slot via `mNpc_UseFreeAnimalInfo`, then the same 4 calls as `:4426-4504` (un-static `mNpc_SetAnimalInfoNpcIdx`
  / `mNpc_SetNpcNameID` per the un-static rule). House comes free from `mNpc_InitNpcData` right after.
- Random growth must be off in that mode (else random villagers fill the 9 free slots).
- Timing: next load / pause Save. Could auto-trigger the Save reload on receipt, or toast "X moves in at your next
  save". One per load like vanilla, or all pending at once (each needs a slot; house plots random).

### Edge cases
- Starters are random in game (`pc_ap_villagers.c:127`), so the apworld doesn't know who starts. A received villager
  already in town = no-op. Fix: apworld picks the 6 starters itself (pass exact list), or exclude starters by making
  them a fixed slot_data list.
- Town full (15): 6 start + 9 items fill it. Options: cap villager items at 9; or evict (goodbye path above, lowest
  memories, never a received one); or bank until a slot frees (never, with Villagers Don't Leave).
- Received villager force-removed later (Don't Leave off) = item lost. Protect received villagers in the eviction
  pick, or force Don't Leave on.
- Blacklisted villagers must not be items; island villagers can't be (GROW_ISLANDER).
- Summer campers / mask NPCs pick from not-in-town villagers (`mNpc_DecideMaskNpc_summercamp` `:4556`); harmless.
- Offline: no items, so forced off (vanilla growth).

### Checks it could gate
- Generic favors already count any villager ([`villagers.md`](20261008_villagers.md) Q9); more villagers = more errand/delivery variety, but no
  logic dependency.
- Chained option (depth): villager items replace / add to Progressive Favor Pool: each villager in town opens its own
  favor batch (reuses favorsanity capacity, `pc_ap_favorsanity.c`). Gives real item -> checks chains.
- Per-villager checks ("X: first favor", "X: letter reply"): needs the quest client's npc id at the reward hook
  `aQMgr_actor_talk_fin_quest_reward` (`ac_quest_talk_init.c:2018`, client in `regist`; guess, not traced) and the
  letter hook `mQst_SendRemail` (`m_quest.c:618`). No villager pictures in GC (no item found). Villager-specific gifts:
  10% of favor furniture is the villager's own house furniture ([`villagers.md`](20261008_villagers.md)), random.
- Effort: medium (~1-2 days guess): hook + module + apworld item list (220 names) + starter handling + tracker.

## 2. Visitors / events as items

### Scheduling
All rows come from `event_schedule_data` (`m_event_schedule.c_inc`), copied per row each day in
`update_schedule_today` (`m_event.c:1737`): `update_soncho_event`, `update_sports_fair`, `update_event_rumor`,
`update_special_event`, `update_weekly_event` (`:1772-1776`), each zeroing `sched->date[]` to drop the row. There is
already a `TARGET_PC` hook in that loop (`pc_fix_schedule_endian`, `:1767`).

**Special events** (one at a time): `init_special_event` (`m_event.c:886`), run on day renewal (`:1948`) and when the
previous one ends (`mEv_make_new_special_event` `:2669`, from the `*_stop` procs `ac_event_manager.c:2251-2513`).
Type = `special_event_types[seed % 6]` (`:369`: SHOP_SALE, DESIGNER, BROKER_SALE, ARTIST, CARPET_PEDDLER, GYPSY), never
the same as the last one; start 2..(7-field rank) days ahead (`:999-1006`). Rejections inside the loop: Nook sale on a
month's last day / Jan 1-3 / during renovation; Redd on Jul 4; Katrina on Dec 31 (`:1025-1058`). Sale Day (Fri after
4th Thu Nov) inside the window forces Redd (`:1015-1020`). Row filter: `update_special_event` (`:1075`).
Date jumps re-roll the window ([`time_and_dates.md:221`](20261008_time-and-dates.md)).

**Weekly** (`init_weekly_event` `:1184`): Sunday = Joan, Saturday = K.K. (type in `weekly_event.type`), Mon-Fri = one
Gulliver day per week (`:1222-1243`); bridge (Tortimer) and Blanca share `weekly_event.flags` (`:1246-1268`); Wisp has
its own `ghost_day` (`:1270-1284`). Row filter: `update_weekly_event` (`:1501`).

| Visitor | Event id / actor | When | Gives (file:line) | Needs |
|---|---|---|---|---|
| Crazy Redd | BROKER_SALE (+HANDBILL_BROKER leaflet); `ac_ev_broker*`, tent `ac_br_shop` | special; 18:00 day 1 -> 17:00 day 2 (`m_event.c:1040`, `:867`) | 3 furniture: each 50-70% Event list, else A/B/C by goods luck (`ac_event_manager.c:451-520`); sells x mult price (`ac_ev_broker2_move.c_inc:442`) | bells |
| Saharah | CARPET_PEDDLER; `ac_ev_carpetPeddler` | special; 6:00 -> 5:00 | Event-list carpet (`ac_ev_carpetPeddler.c_inc:197`), price 3000 doubling per use (`:188-191`, `ac_ev_carpetPeddler.h:15`), takes your carpet in trade (`:165`) | bells, a carpet |
| Wendell | ARTIST; `ac_ev_artist` | special; 6:00 -> 5:00 | Event-list wallpaper for food, skips given ones (`ac_ev_artist_move.c_inc:159-161`) | a food item |
| Gracie | DESIGNER; `ac_ev_designer` | special; 6:00 -> 5:00 | clothes: Event list, or COMMON (`ac_ev_designer_talk.c_inc:121-145`); fashion check reads your shirt (`:242`) | outfit |
| Katrina | GYPSY; `ac_ev_gypsy` | special; 21:00 -> 20:00 | fortune = `destiny` (luck kinds `ac_ev_gypsy_move.c_inc:68-73`) | bells (guess) |
| Nook sale | SHOP_SALE | special | Nook bargain day | - (keep vanilla) |
| Gulliver | DOZAEMON; `ac_ev_dozaemon` | weekly, 1 weekday, 6-22 | JONASON-list furniture into pockets (`ac_ev_dozaemon_move.c_inc:32-37`) | free pocket |
| Joan | KABU_PEDDLER; `ac_ev_kabuPeddler` | every Sun 6-11 | turnips for bells (`ac_ev_kabuPeddler_move.c_inc:88-96`); Nook buys them (Kabu prices) | bells |
| K.K. Slider | KK_SLIDER; `ac_npc_totakeke` | every Sat 20-23, fixed block A-3 (`ac_event_manager.c:2522-2535`) | aircheck (section 3) | - |
| Wisp | GHOST; `ac_ev_ghost` | `ghost_day`, 0-3 | uncollected item / gyroid ([`catalog.md`](20261012_catalog.md)) | - (Catalog Source "Wisp" exists) |
| Fishing tourney | FISHING_TOURNEY_1/2 (+ SONCHO_ / RUMOR_ / TALK_ rows) | every Sun Jun / Nov 6-17 | Tortimer trophy ([`holidays.md`](20260930_holidays.md)), Chip prize mail on a new record (`m_fishrecord.c:424`) | rod |
| Pascal | - | not in the GC game (no actor/name) | - | - |

### Hooks
- Block any scheduled row: one `#ifdef TARGET_PC` after `update_weekly_event` (`m_event.c:1776`):
  `if (!pc_ap_event_allowed(sched_p->type)) sched_p->date[0].raw = sched_p->date[1].raw = 0;`. Covers K.K., Joan,
  Gulliver, tourneys (block the SONCHO_/RUMOR_/TALK_ rows of the tourney too), special visitors and their leaflets.
- Special visitors: also skip blocked types in the `init_special_event` loop (`:990-1062`), else a blocked roll just
  wastes the window (2-7 days with nobody). The skip must come after the Sale Day force (`:1015-1020`), and needs a
  fallback: the loop `continue`s forever if no allowed type differs from the last one (e.g. only Nook sale allowed and
  it was last, or it's a rejected sale day). Simple fallback: after N tries keep the blocked type and let the row
  filter hide it.
- Effort: blocking alone is small (2 hooks + items). Each visitor's check needs its own hook (give sites above).

### Checks it could gate
- New per-visitor checks: "Redd: purchase", "Saharah: carpet", "Wendell: wallpaper", "Gracie: gift", "Katrina:
  fortune", "Gulliver: souvenir", "Joan: buy turnips", "Tourney: trophy/prize". 1-3 each (repeatable visitors allow
  N-per-visitor). None gates existing checks: catalog pools are A/B/C only and visitors aren't Catalog Sources
  (`pc_ap_catalogsanity.c:106`; Redd's A/B/C draws go through the picker with source NONE, `m_shop.c:531`). A visitor
  item could also *add* a Catalog Source ("Redd").
- Depth: parallel by default (item -> its 1-3 checks). Becomes chained with Timesanity (visitor needs month + slot)
  or with prerequisites (Wendell needs food; tourney needs rod; Gracie/Saharah need bells).
- Re-roll exploit: date jumps re-roll the special window ([`time_and_dates.md:221`](20261008_time-and-dates.md)), so a player can jump until the
  wanted visitor shows; fine for logic, mostly a tedium question.

### K.K. and our goal send (special cases)
- Goal is sent only from `aNTT_roll1_init` (`ac_mikanbox_clip.c_inc:150-158`, `pc_ap_kk_song_started`
  `pc_ap_logic.c:411`). Blocking K.K. blocks the goal: K.K. as an item must be required by the goal rule (or K.K. stays
  un-itemized).
- The goal fires for any performance, including an unknown request (song 55-57, no aircheck,
  `ac_npc_totakeke_talk.c_inc:149-153`), since roll1 runs the same.
- Unverified: whether a Saturday-night holiday (Halloween Oct 31 18-24, New Year's Eve 23-24, Fireworks, Meteor
  Shower, Harvest Moon) can suppress K.K. at A-3; `staffroll_in` returns early while `event_title_flags != 0`
  (`ac_event_manager.c:2554`). Worth a game test before itemizing anything that touches Saturday nights.
- Timesanity: K.K. 20-23 needs Evening (16-20, only the 20:00 hour) or Night slot plus a month with a Saturday; already
  true today.

## 3. K.K. songs as collectibles

### How songs are given
- Talk to K.K.: choice 0 "anything" -> `search_merody` random from songs 0-51 not yet in
  `Now_Private->aircheck_collect_bitfield` (reset when all 52 given; `ac_mikanbox_clip.c_inc:325-384`), re-rolled up to
  3 times against the last song (`ac_npc_totakeke_talk.c_inc:72-76`).
- Choice 1 "request": letter editor `mLE_TYPE_REQUEST`; exact padded name compare against the 55 aircheck names
  (`m_ledit_ovl.c:122-140`); no match -> `ITM_MINIDISK_END` (decomp @BUG comment) -> K.K. plays a random song 55-57,
  **no aircheck** (`ac_npc_totakeke_talk.c_inc:149-153`). Matches 52-54 (K.K. Song, I Love You, Two Days Ago) are
  request-only secrets, different text (`:156`), still give the aircheck.
- Give: `aTTN_give_merody` (`ac_npc_totakeke_talk.c_inc:27`): pockets full -> no aircheck; else item
  `ITM_MINIDISK_START + song` (0x2A00, `m_name_table.h:2642`; 55 songs `MINIDISK_NUM`), sets per-player
  `aNTT_FLAG_AIRCHECK_RECEIVED` in K.K.'s event save area (one aircheck per player per K.K. night; area freed when the
  event ends, `m_event.c:2378-2410`), marks K.K.'s set (`check_merody`, songs < 52 only).
- Catalog bit: `music_collected_bitfield` set when the aircheck enters pockets (`m_private.c:592`). Music is never
  orderable (price 0, [`catalog.md:18`](20261012_catalog.md), `:204`).
- Other sources: island (closed in AP; `l_mnpc_island_md_table` `m_npc.c:6654`, AGB random `0xFEA7` `m_shop.c:2389`),
  grab-bag present MINIDISK35 ([`catalog.md:58`](20261012_catalog.md)). So in AP practice: K.K. only.
- apworld: song names/ids already in the full item table (`items.py:1879-1935`, id == game item, 0x2A00-0x2A36); not in
  catalog pools (`catalog_data.py` has none, by design).

### Check shape
- "K.K. Song k" (k = 1..N): count distinct songs received from K.K.; hook `aTTN_give_merody` after the give, or derive
  from save (`music_collected_bitfield` popcount, though grab bag MINIDISK35 also sets it). One per Saturday night per
  player, so N small (option 0-20 guess). Player-directed: requests pick any song, so no RNG.
- Per-song locations ("K.K.: <name>", 55) = 55 Saturdays; too long unless optional/low default.
- Songs as items (filler): mail the aircheck like tools are mailed (`pc_ap_logic.c:490`, `pc_ap_mail_send`), item id
  = game id. Doesn't gate anything (music only plays in the house). Could replace some Bell filler.
- Depth: "Song k" checks are behind Saturday + Evening/Night (Timesanity) and K.K. (if itemized): chained 2-3 deep.
- Effort: small (one hook or save-derived counter, apworld locations, tracker line).

## Comparison

| Idea | Effort (guess) | Checks gated | Depth gain |
|---|---|---|---|
| Villagers as items | medium (1-2 days): grow hook, starters handling, apworld 220 items | only with new villager-tied checks (per-villager favors or villager = favor batch) | real chains if villagers open favor batches; none otherwise |
| Visitors as items | small to block (2 hooks), + one hook per visitor check | 1-3 new checks per visitor; nothing existing (pools are A/B/C) | parallel, unless combined with Timesanity/prereqs; K.K. item would gate the goal |
| K.K. songs | small | "K.K. Song k" (N checks), optional per-song | Saturday + slot (+ K.K. item) chain; songs-as-items add none (filler) |

## Open decisions
1. Villagers: who picks the 6 starters (apworld, so items never duplicate them) vs runtime pool pick + no-op dupes.
2. Villagers: town-full policy: cap at 9 items, evict (never received ones), or bank.
3. Villagers: give them checks (favor batch per villager, or "X: first favor") or keep them cosmetic/filler.
4. Villagers: move-in timing: next load only, auto Save-reload on receipt, or one per load.
5. Villagers: force Villagers Don't Leave on with villager items, or protect received villagers in the eviction pick.
6. Visitors: which ones are items (Redd/Saharah/Wendell/Gracie/Katrina/Gulliver/Joan/tourney); keep Nook sale and
   K.K. vanilla? (K.K. as item must then be in the goal rule.)
7. Visitors: blocked special-event roll: re-roll to an allowed type (needs loop fallback) or leave the window empty.
8. Visitors: check count per visitor (1 vs N repeatable), and whether a visitor item also adds a Catalog Source.
9. Songs: "K.K. Song k" counter vs per-song names; N default; count by hook or from `music_collected_bitfield`.
10. Songs as filler items: worth replacing some Bell filler?
11. Test in game: K.K. on a Saturday holiday night (Halloween / NYE) before tying more to K.K.

---
_Migrated from the legacy notes repository (research/event_items.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
