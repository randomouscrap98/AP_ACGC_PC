# River bridge (Tortimer)

How the vanilla third river bridge works (GC decomp), for the "River Bridge" item idea (2026-12-04).

## Vanilla flow

- Offer: `mEv_EVENT_SONCHO_BRIDGE_MAKE` is picked in the weekly event roll (`m_event.c:1247-1258`): Saturday, or
  Mon-Fri when Gulliver isn't today; needs a town member (not foreigner), a full town (`now_npc_max >= ANIMAL_NUM_MAX`,
  15), `bridge.exists != TRUE`, no lighthouse quest. Shares the weekly slot with Blanca (`flag` stays unset -> Blanca
  can be picked). Each new offer day bumps `event_save_common.bridge_flags.raw` (seed / used-location counter).
- Placement: `bridge_man_start` (`ac_event_manager.c:3802`) walks the river (`river_stream`) and keeps acres with a
  reserved spot FG `RSV_BRIDGE0` / `RSV_BRIDGE1` (`bridge_stand_river`). Tortimer stands in spot index
  `(spots - 1) - locations_used`: the first offer is the last river acre with a spot; refusals walk upstream, wrap.
  Bit 7 of `bridge_flags` = last remaining spot (other refusal lines).
- Accept (`ac_ev_soncho_talk.c_inc:58-72`): `bridge.pending = TRUE`, `build_date` = tomorrow, `block_x/z` = his acre.
  Free (no Bells).
- Build: `mEv_EVENT_BRIDGE_MAKE` is scheduled all year (`m_event_schedule.c_inc:27`) but cleared unless pending, not
  existing, date not over (`m_event.c:1534`). `bridge_make_in` (`ac_event_manager.c:3892`): build date passed, or
  hour >= 6 -> replaces the RSV FG in that block with `BRIDGE_A0` / `BRIDGE_A1` (`mFI_BlockUtNumtoFGSet`), sets
  `exists`. Note it doesn't check the date equals today: with `build_date` = today it builds once the event runs at
  hour >= 6.
- Save: `bridge_s` (`m_common_data.h:63`): block_x/z, exists/pending bits, build_date. Timesanity already moves
  `build_date` on a date jump (`pc_ap_timesanity.c:291`). Backward jumps can strand a pending bridge
  ([time and dates](20261008_time-and-dates.md)).

## Spots per town (measured)

`tools/save_dump/dump_bridges.py` over 11 local town saves (fixture + user AP saves, 2026-12-04): 3-5 reserved spots
per town (3: 4 towns, 4: 6, 5: 1); about half the towns have one in the beach row (fg row 6). Tortimer's first offer is the last one in
river order, i.e. the most downstream spot (row 5-6 in most of these towns). Fixed, not random: same town = same
spot, refusals walk upstream one spot per offer day.

## More than one bridge?

Vanilla allows one: `bridge_s` holds one block and `exists` stops the offer. The bridge itself is just an FG item
(`BRIDGE_A0/1` replacing the RSV spot) drawn by `ac_bridge_a.c`, so more could be written straight into the FG.
Known issue: footstep sound uses one global `Common pluss_bridge_pos` (`audio.c:422-441`): each bridge actor
registers on ct and clears on dt, so with two bridges in loaded acres only the last one sounds wooden, and
unloading either clears it. Cosmetic, fixable port-side. Not run.

## Daily Tortimer instead (idea)

Dropping the weekday + 15-villager conditions in the `m_event.c:1247` roll would make him come every day until a
bridge exists. Side effects: Blanca (same `flag`, only when not Tortimer) can't come until then; `bridge_day` bumps
each day, so his spot walks upstream daily (player picks by refusing / waiting).

## Built: River Bridge item (2026-12-04)

Option `river_bridge` (default on), item 0x10007 (useful, first filler slot), `pc_ap_bridge_mode()` 0/1/2 in
`pc_ap_logic_bridge.c`, hook `soncho_bridge_offer_today` in `m_event.c` `init_weekly_event` (AP_HOOKS; vanilla
block kept in `#else`). Mode 2 also offers on Sat/Sun: safe because K.K. / Joan follow `weekly_event.type`, not
`flags` (`update_weekly_event`); holiday Tortimer days still clear the bridge flag (`m_event.c` ~1394). The roll runs
at load / day change, so a newly received item shows him from the next roll. Not run in game.

## Open questions


- When the event schedule is re-evaluated (load / day change only?): decides whether "set pending, build_date =
  today" builds within the session or on the next load.

---
_Migrated from the legacy notes repository (research/river_bridge.md; first committed 2026-12-04). Original content preserved; links and paths adapted to this records layout._
