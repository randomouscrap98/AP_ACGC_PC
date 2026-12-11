# Time and dates: slots, weekdays, penalties, date jumps

Split out of the old `apworld.md` (2026-10-08). **Line numbers** (`file.c:123`) refer to the main repo at
commit **`9920d6f`** unless a section says otherwise; re-check against current code before relying on them.
Reference AP source: `ignore/Archipelago` (tag 0.6.7).

## Q2: Do fish and bugs fall cleanly into 3-4 time-of-day slots?

Yes. Source: spawn tables in `src/actor/ac_set_ovl_gyoei.c` (fish) and `ac_set_ovl_insect.c` (bugs),
town tables only (island and fishing-tourney tables ignored). Parsed with a throwaway script
(union of hours over all months; per-month hour differences are tiny: butterflies/locusts lose
one afternoon hour in some months).

**Game clocks.** Fish: 4 slots via `time_no` (`include/ac_set_ovl_gyoei.h:26`): 21-3, 4-8, 9-15,
16-20, and the tables use the *same* list for 4-8 and 16-20, so fish really have 3: day, twilight,
night. Bugs: 6 terms (`include/ac_set_ovl_insect.h:70`): 23-3, 4-7, 8-15, 16, 17-18, 19-22.
Bug and fish boundaries differ by an hour here and there, so no split is perfectly clean.

**Proposed 4 slots = the fish clock:** Morning 4-8, Day 9-15, Evening 16-20, Night 21-3.
All fish fit exactly. Bugs spill over by 1 hour at most (8am, 4pm), except a few 2-3 hour
overlaps that are fine to count. Rule "a species is in a slot if it spawns there for >= 2 hours":

| Slots | Species |
|---|---|
| any time (time irrelevant) | 7 bugs (pill bug, mole cricket, bagworm, cockroach, spider, snail, drone beetle), 22 fish (incl. SALMON2) |
| Day | 5 fish (bluegill, pale chub, popeyed goldfish, guppy, giant snakehead); 16 bugs (jewel beetle, robust/walker cicada, butterflies, dragonflies, ladybugs, mantis, ...) |
| Day + Evening | long/migratory locust, pond skater, red dragonfly (3h in Evening) |
| Day + Night | piranha |
| Morning + Evening | 4 fish (arowana, cherry salmon, large char, rainbow trout), evening cicada |
| Morning + Evening + Night | 8 fish (koi, dace, catfish, eel, ...), 3 crickets, 4 stag/dynastid beetles (2h Evening) |
| Morning + Night | giant beetle |
| Evening + Night | firefly (19-20 + night), mosquito (17-22) |

**3 slots also works:** Day 9-15, Twilight (4-8 + 16-20, not contiguous), Night 21-3. This is
literally how the fish tables are built. Bugs lose nothing important by merging Morning/Evening.

Not in the tables (special spawns, check later): coelacanth (rain, sea, not 9-15;
`ac_set_ovl_gyoei.c:1942`), ant, bee. Spirit isn't a museum bug. SALMON2 is a variant entry.
Museum set = 38 table bugs + ant + bee; 39 table fish + coelacanth.

Open design question: what a time item *does* in game (gate spawns in locked slots? block play?).
That decides whether 1-hour spills matter at all.

**No native "new day" moment exists** (verified): mid-session midnight only re-rolls weather and the daily
event flag (`mTM_check_renew_time` callers: `m_kankyo_weather.c_inc:472/492`, `m_event.c:310`, `ac_weather.c:681`).
Growth (fossils, money rock, weeds, turnip spoil, dump) uses a **6am** day boundary but only runs on a town scene
load (`m_all_grow_ovl.c:3122`). Shop stock, visitors, first mail delivery etc. only run at game start (continue).

**Verified so far:**
- The game already has a software clock. `mTM_time()` (`src/game/m_time.c:450`) reads the real RTC
  only if `time.rtc_enabled && !time.rtc_crashed`; otherwise it advances the stored `rtc_time` by
  `time.add_sec` per frame (the debug timestep mode). With `add_sec = 0` the clock should stand still
  (not tested). Setting the time = writing `Common time.rtc_time` (plus `now_sec`, clock-hand angles,
  weekday; `mTM_time` recomputes these each frame).
- `rtc_crashed` also has other meanings: the title logo sets it on a bad clock
  (`src/actor/ac_animal_logo_misc.c:63`), and `m_card.c` / `m_select.c` / `lb_rtc.c` check both flags.
  So a separate PC-side flag may be safer than repurposing it.
- Daily renewal is date-based: `mTM_renewal_renew_time()` (`m_time.c:276`) fires when the date
  differs from `Save renew_time`. **A frozen date means no daily resets at all.**

**To research (unverified guesses):**
- Daily things that need a new day: new fossils, money rock, shop stock, turnip prices (`Kabu_manager` on day change),
  villager chat/requests, mail, the Nook HRA talk. So we still need a way to advance the *day*
  (e.g. on sleep/save, or when the player changes slot past night).
- Big forward jumps (month changes) look like a long absence: weeds, roaches, villagers moving out,
  bed hair (compare against `last_grow_time` / interval checks). Backward jumps: does GC AC punish time travel?
- Date-bound events (holidays, fireworks, tourneys, bug-off, birthdays) triggering or being skipped.
- Season visuals (snow, trees, grass) are probably set at scene init (`mTM_set_season`), so month
  changes may need a scene reload.
- Bug/fish term transitions (`aSOI_TERM_TRANSITION_MAX_DAYS 5`, fish `next_term` logic) assume gradual dates.
- Save/load: `pc_m_card.c:1182` reads the real clock on load.

**Species spanning several months/slots.** Fine for AP logic: location access rules are plain Python
(`add_rule(loc, lambda state: state.has_any(months, player) and state.has_any(slots, player))`).
Checking months and slots independently is safe because a species' hours barely change by month
(only butterflies/locusts, by one hour; see Q2).

**Catch: fish tables are per half-month** (`r_month/s_month/p_month[12][2]`, days 1-15 / 16-end,
`pc_ap_newgame.c:101` shows the split). Fish only in one half of a month:
jellyfish (late Aug only), salmon (late Sep only), sea bass (early Aug, late Sep), and arowana,
crawfish, eel, piranha, sweetfish, SALMON2 (early Sep only). So the set date's *day* matters:
either month items unlock both halves and the menu lets you pick the half, or rules use
half-months. Bug tables are per month only.

## Q4: What happens on specific weekdays (not calendar dates)?

Sources: `src/game/m_event_schedule.c_inc` (event table, `mEv_SCHEDULE_EVERY_WEEKDAY` /
`mEv_SCHEDULE_NTH_WEEKDAY`), plus a grep for `lbRTC_<weekday>` / `.weekday` in `src/`.

**Every week:**
- Joan (turnips), Sun 6-11 (`:12`); turnip prices per weekday (`m_kabu_manager.c:205`), turnips spoil
  at the next Sunday (`m_all_grow_ovl.c:326`).
- K.K. Slider, Sat 20-23 (`:13`).
- Dump cleared on Mon and Thu (`m_all_grow_ovl.c:2549`, `clean_week`).
- Not weekday-specific: `MASK_NPC` ("go home NPC" / Blanca, `:20-26`) runs daily; only its hours
  change on Sat (ends 18, before K.K.) and Sun (starts 13, after Joan).

**Every week, but only in one month:**
- Fishing tourney: every Sun in June and November, 6-17 (`:64`, `:111`).
- Summer camper: June weekends, Sat 9 -> Sun 14 (`:59`).

**Nth weekday of a month (once a year):** Mother's Day (2nd Sun May), Graduation (2nd Fri June),
Father's Day (3rd Sun June), Labor Day (1st Mon Sep), Explorer's Day (2nd Mon Oct),
Mayor's Day (Tue after 1st Mon Nov), Harvest Festival (4th Thu Nov) + Sale Day (Fri after).

**Cosmetic:** weekday name in messages (`mMsg_CopyWeek`), calendar/clock display.

Not checked: NPCs that visit once per week on a *random* day (Saharah, Wendell, Gracie, Katrina,
Redd, ...) are scheduled elsewhere (`m_event.c` special NPC logic), not by weekday constants.

**Conclusion:** weekdays are a poor unlock axis; almost nothing depends on them outside K.K.,
Joan and the dump. The weekday-bound events that matter are really month-bound (tourneys, camper, holidays).

## Q5: Holidays (dates, unique items, hooks)

See [`holidays.md`](20260930_holidays.md). Key finding: ~25 holidays share one hook, Tortimer's gift
(`mSC_trophy_set`, permanent per-player bit), so "Tortimer: <holiday>" checks are cheap.
Tool: `ignore/claude/tools/event_schedule/event_schedule.py`. Weekly visitors (Redd, Saharah, Katrina,
Gulliver, Wendell, ...) use random save-stored dates (`mEv_SCHEDULE_SAVE_MONTH` rows), not weekdays.

**Months as holiday gates.** Month items would gate holiday checks cleanly (each holiday is in one
month; Harvest Moon moves between Sep/Oct, Kamakura spans Jan-Feb). But holidays need an exact
day and hour, so this only works with a player-controlled date (Idea 1, with day/hour picked
inside unlocked months, or a "jump to holiday" menu entry). With real time, a month gate could
leave a check a year away, so real time + month items don't mix.

## Q6: Can we disable backward time-travel penalties?

Mostly yes; the explicit penalties are few and each has one decision point (verified in code,
not tested). Note `lbRTC_IsOverTime(a, b) == lbRTC_LESS` means b < a.

| Penalty | Trigger | Where | Effect |
|---|---|---|---|
| `cheated_flag` | now < last save time at game start; or clock changed in the set-time menu | `ac_npc_p_sel2_talk.c_inc:1217`, `m_timeIn_ovl.c:109` | skips catch-up birthday/Xmas/Valentine mail once (`ac_event_manager.c:4565`), no birthday demo that day (`ac_npc_p_sel2_talk.c_inc:460`); cleared after (`:4618`) |
| `npc_force_go_home` | same as above, or set-time moved the clock back (`ac_npc_p_sel2_talk.c_inc:141`) | same | `mGH_animal_return_init()` (`ac_event_manager.c:4614`, `m_event.c:2926`): cancels a pending ex-villager return visit (guess from `Anmret_c return_animal`) |
| Turnips spoil | date < last save date | `mAGrw_ZuruSpoilKabu` (`m_all_grow_ovl.c:3037`) | spoils turnips in town, island and pockets |
| Forced regrow | now < `last_grow_time` | `m_all_grow_ovl.c:3098` -> `mAGrw_GROW_FIRST_FORCE` | growth runs with `past_days` -1/0 plus fossil/money rock/dig spot placement (effect of -1 not checked) |
| Turnip prices reset | > 1 week before the price schedule | `m_kabu_manager.c:240` | new price schedule |

Options: skip the flag writes / spoil call under a PC option (small decomp hooks), or, with
Idea 1 (our own clock), keep `save_check.time` / `last_grow_time` consistent when the player
changes month so the game never sees "backwards". Not checked: quest/errand deadlines, visitor
dates (`event_save_data.special.scheduled`, `ac_quest_talk_normal_init.c:1463`), shop sale windows
(`m_shop.c:1787`), villager memory timestamps (`m_npc.c:450`).

## Q8: What breaks when the date jumps by weeks/months (Idea 1 / month items)?

Subagent research, key claims spot-checked (growth cap, weed formula, turnip Sunday rule, greetings).
Nothing tested in game. Answers part of the Idea 1 "To research" list.

### Forward jump (looks like a long absence)

| Effect | Trigger | Where | Severity | Note |
|---|---|---|---|---|
| Weeds | `(days + 1) * 5` weeds, **no cap** (~155 at 30 days, ~605 at 120), only limited by free tiles; lowers town rank | `mAGrw_GetGrassMax` (`m_all_grow_ovl.c:2747`) | high | already off with `no_weeds` |
| Turnips spoil | grow passes the first Sunday after the last grow (any jump crossing a Sunday) | `mAGrw_CheckSpoilKabuTime` (`:319`), `mAGrw_SpoilAllPossession` (`:2512`, called `:3148`) | medium-high | ground (town + island), all pockets, all house floors, gyroid storage |
| Cockroaches | > 6 days since `homes[].goki.time`; gap - 6, cap 10 per house + island cottage | `mCkRh_DecideNowGokiFamilyCount` (`m_cockroach.c:187`) | medium | already off with `no_cockroaches` |
| Villager moves out | full town, 10+ days | Q7 | high | needs the Q7 hook |
| Quests expire | errand/delivery/contest past its limit (max 28 days) | `mQst_CheckLimitOver` (`m_quest.c:147`) | low | friendship effect of a late turn-in not checked |
| Ex-villager visit dropped | 60+ days | `mGH_check_delete` (`m_event.c:2920`) | low | |
| Mask cat reset | > ±7 days | `mMC_check_delete` (`m_event.c:2998`) | low | |
| "Long time no see" greeting | 14+ / 60+ days since that villager's `last_speak_time` | `ac_quest_talk_greeting.c:148` | cosmetic | no friendship penalty: greeting msgs (1501-1860, msg_dump) only carry `SET_DEMO_ORDER_NPC0` (animation), no friendship order; date also only quoted in text + tie-break for memory overwrite/best friend. Normalized time travel shifts every memory's date like the move-out countdown (days since that talk + 1), so a jump never triggers it; real in-game gaps still do (2026-10-15, user changed their mind from 2026-10-14) |
| Stalk market reroll | > 1 week from schedule | `m_kabu_manager.c:239` | none | |

**Harmless / capped:** tree growth, flowers, snowmen use `past_days`, capped at 6 (`mAGrw_MAX_PAST_DAYS` 5,
`mAGrw_get_pastDays` `:302`), so 120 days = 6 days. Fossils, money rock, shine spot re-placed once (no
pile-up). Mail delivers once (no backlog). Dump cleared after 7+ days. Perfect-town streak gains the gap
(`m_field_assessment.c:43`). One new villager per day at most. No friendship decay over time.
No bed-hair mechanic found on GC.

**Hook ideas:**
- Minimal: skip turnip spoiling (`spoil_kabu` at `:3137` or the call at `:3148`); weeds/roaches are covered by QoL.
- General (guess, untested): when the player changes the date, move the "last" timestamps to the day before
  the new date (`all_grow_renew_time`, `homes[].goki.time`, `island.cottage.goki.time`, optionally
  `kabu_price_schedule.update_time`, villager `last_speak_time`, quest limits). Must run before
  `mSDI_StartInitAfter` / the `mCkRh_*` calls. `lbRTC_Add_DD` only handles about a month at a time
  (comment `m_event.c:2932`), so shift in steps of <= 20 days.

### Changing the date mid-session (pause menu)

Spot-checked: season callers, renewal check, `mEv_run` day compare, growth in `mFM_FieldInit`.

- **How to set it:** `lbRTC_SetTime()` (`lb_rtc.c:243`), like the native clock menu (`m_timeIn_ovl.c:98`):
  writes `Save time_delta` with the RTC on, `rtc_time` with it off. Poking `rtc_time` only sticks in
  software-clock mode (`mTM_time` overwrites it every frame otherwise). The native path also sets
  `cheated_flag` / `npc_force_go_home`; decide on purpose whether to copy that.
- **Already handled every frame:** `mTM_renewal_renew_time()` runs in `mTM_time` (`m_time.c:523`) and compares
  full y/m/d, so any date change sets all renew flags (weather re-roll by `aWeather_ChangeWeatherTime0`,
  `ac_weather.c:664`; daily flags). Fish/bug tables follow the new month immediately (insect tables rebuilt on
  month change `ac_set_ovl_insect.c:1097`, fish term recomputed per spawn `ac_set_ovl_gyoei.c:2109`); term
  transitions handle jumps both ways (only cosmetic quirk: Jan -> Dec skips one blend).
- **Day-of-month-only checks (stale on e.g. Mar 5 -> Jul 5):** `Kabu_manager()` (`m_time.c:513`) and the event
  schedule `mEv_run` (`m_event.c:2042`, `event->day != day`; also drives the event manager's holiday mail
  check). Fix: call `Kabu_manager()`, set `event->day = 99`, or reload the scene.
- **Season is cached at scene load only:** `mTM_set_season` (`m_play.c:422`, `m_start_data_init.c:560`, boat demo
  `m_field_make.c:1751`). Ground textures, monthly palettes, tree model set (cherry/winter/xmas, `m_scene.c:462`)
  and buildings are built from it; walking between acres doesn't refresh. Effects (footsteps, snow dust,
  snowman) read the cached value live. Calling only `mTM_set_season()` would mix seasons.
  Fix: force a scene change (door in/out is enough), or the boat-demo way (`mFM_returnSeason()` +
  `mBI_change_bg_item()`, `ac_boat_demo_move.c_inc:92`; buildings stay stale).
- **Growth catch-up runs on every scene load into the town** (`mAGrw_RenewalFgItem` from `mFM_FieldInit`,
  `m_field_make.c:1240`), so the forward-jump table above applies right after the next door.
- **Shop stock** (incl. seasonal furniture, `mSP_SetSeasonFTR`) is only rebuilt at game start
  (`mSP_ExchangeLineUp_InGame`, `m_shop.c:1256`). Calling it after a change is a guess.
- **Island** is always summer (`m_time.c:169`).
- **Visiting another town** (`pc_m_card.c:1182`, `mCD_toNextLand`): the clock follows that save's `time_delta`.

**Suggested sequence (guess, untested):** `lbRTC_SetTime` -> backward fixes (below) -> `Kabu_manager()` ->
optionally shop line-up -> force a scene reload.

### Date-bound systems after a jump

Subagent research; post office spot-checked.

| System | Forward | Backward | Where | Severity |
|---|---|---|---|---|
| Post office | one catch-up delivery | **no mail at all** (letters, gifts, catalog orders) until the clock passes the old next-delivery time (can be months) | `mPO_delivery_proc` / `mPO_first_delivery_proc` (`m_post_office.c:456/468`) | high; fix: clamp `delivery_time` to now or set `force_mail_delivery_flag` |
| Tortimer bridge | built | stays pending until `build_date` comes again; no re-offer | `m_event.c:1528`, `ac_event_manager.c:3897` | medium; clamp `build_date` |
| Birthday/Xmas/Valentine mail | sent once if the date is in (last, now]; Xmas needs same year (Dec 20 -> Jan 5 loses it); Valentine checks day <= 21 only | nothing sent, `last_date` reset -> jumping back and forth re-sends (duplicate cards) | `mail_event_check` (`ac_event_manager.c:4550`) | low-medium; keep `last_date` = max(old, new) |
| Holidays / birthday event day / Tortimer events | skipped = lost, no catch-up | re-happen | `m_event.c` schedule | by design |
| Redd, Saharah, Katrina, Wendell, Gracie, Nook sale (`SCHEDULE_SAVE_MONTH`) | visitor lost if the window passed; new one rolled 2..(7-rank) days ahead | re-rolled | `init_special_event` (`m_event.c:879`, test `:967`), scene init only | low |
| Gulliver / K.K. / Joan / Wisp | re-rolled | re-rolled | `m_event.c:1194-1277` | low |
| Quests | expire | expire | `mQst_CheckLimitOver` | low |
| Ex-villager return | appears after 7 days, dropped at 60 | delayed | `m_event.c:2901-2939` | low |
| Nook store upgrade | applies | cancelled if before renewal - 2 days | `ac_shop_level.c:233/340` | low |
| House upgrade, HRA | `!=` on full date: any change completes / scores | same | `m_home.c:441`, `m_mark_room.c:18` | none |
| Lighthouse quest | fine | handled | `m_soncho.c:860` | none |

Plus the Q6 penalties (turnips, `cheated_flag`, forced regrow) and Q7 move-outs.

**Backward-jump fix bundle (guess, untested):** clamp `post_office.delivery_time` and bridge `build_date` to now,
keep `event_save_common.last_date` at the max, skip or keep the Q6 flags on purpose.

### Summary for month items

- Forward jumps: weeds/roaches (QoL covers), turnips (needs a hook), move-outs (needs Q7 hook), lost visitors/holidays (by design).
- Backward jumps: post office stall and bridge are real bugs; holiday mail dupes; Q6 penalties.
- Mid-session: needs a scene reload + `Kabu_manager` + event day reset; fish/bugs and weather follow on their own.
- Nothing found that permanently breaks a save; every issue has a small hook. A one-way calendar (only forward,
  wrapping the year) avoids all backward problems.

### Backward jumps: every saved date field (sweep)

Goal: allow backward date changes by skipping the penalties and clamping saved timestamps that are now in the
future. A subagent went through every saved date/time field (Save struct and everything nested in it); the
new CLAMP/PENALTY rows were spot-checked. "now" = the new date. Not tested.

**Needs handling on a backward set:**

| Field | Definition | Deciding reader | Problem | Fix |
|---|---|---|---|---|
| `post_office.delivery_time` | `m_post_office.h:45` | `m_post_office.c:456/468` | no mail until the old time comes again | clamp to now |
| `save_check.time` | `m_flashrom.h:37` | `ac_npc_p_sel2_talk.c_inc:1217` (penalty flags); `mPO_first_work` (`m_post_office.c:517`, forced delivery on load only if now >= saved) | penalty + mail | skip penalty, clamp to now |
| `bridge.build_date` | `m_common_data.h:71` | `m_event.c:1528`, `ac_event_manager.c:3897` | bridge stuck pending | clamp to today |
| `event_save_common.last_date` | `m_event.h:624` | `mail_event_check` (`ac_event_manager.c:4550`) | holiday mail re-sent | keep max(old, new) |
| `all_grow_renew_time`, `last_grow_time` | `m_common_data.h:106/119` | `m_all_grow_ovl.c:3037/3098` | forced regrow, turnip spoil | skip penalty, clamp to now |
| `kabu_price_schedule.update_time` | `m_kabu_manager.h:28` | `m_kabu_manager.c:239` | price schedule rerolled if > 1 week off | optional |
| `saved_auto_nwrite_time` | `m_common_data.h:172` | `mNtc_decide_nwrite_data` (`m_notice.c:609-664`, only posts newer than saved) | auto board posts / fishing-tourney notices stop | clamp to now; mid-session also reset Common `auto_nwrite_time` and re-run `mNtc_auto_nwrite_time_ct()` (`m_notice.c:564`, guess) |
| `good_field.renew_time` | `m_field_assessment.h:46` | `m_field_assessment.c:42-53` | now < saved resets the perfect-town streak to 0 | clamp to now |
| `private.radiocard.last_date` | `m_private.h:255` | `mSC_Radio_time_check` (`m_soncho.c:390`), `:509` | morning aerobics takes the stamp card (`DELETE_OLD_CARD`) | clamp to now - 1 day (guess: keeps today stampable) |
| `fishRecord[].time` | `m_fishrecord.h:16` | `mFR_delete_after_record` in `mFR_fishmail` (`m_fishrecord.c:17/491`) | tourney records dated after the new date are deleted -> prize mail lost for good | clamp to now (then sent on the next town load) |

**Fishing tourney prize timing:** `mFR_fishmail` runs from `mNtc_set_auto_nwrite_data` (`m_notice.c:790`) on every
scene load into town (`m_play.c:495`) and mails every player record with `time <= now`. So the window for losing
it is short (weigh in, then go back in time before the next town load), but our date change forces a reload,
which deletes it first. Clamping avoids that. (Guess from reading: the mail may be sent on the first town load
after the weigh-in rather than the next day; not traced into `mEv_fishRecord_local`.)

**Nook store upgrade (`shop.renewal_time`) is not lost:** going back before renewal - 2 days only cancels the
scheduled upgrade (`ac_shop_level.c:340`); the store level is still below the earned level, so
`aSL_JudgeRenewShop` (`:280`) schedules it again for 2 days after the new date (skipped near a Nook sale, the
lottery day at month end, or the day after Thanksgiving).

**Low, accept as is:** `return_animal.renew_time` (return delayed), `valentines_day_date` (cancelled, mail lost),
`private.calendar.year/month` (`m_calendar.c:186`: marks of the months in between cleared, cosmetic).

**Harmless** (`!=`/`==`, absolute difference, display only, re-rolls, or never read): goki times, quest limits,
event dates + `event_year`, special event / bargain / broker times, Gulliver/K.K./Joan/Wisp dates, `ghost_day`,
`bridge_day`, `white_day_date` (unused), event save areas, Wisp `renew_time`, `shop.exchange_time`,
upgrade order date, `hra_mark_time`, villager `last_speak_time`, `force_remove_date`, `renew_time`, lighthouse,
notice board post times, villager mail receive times / letter dates, `remail.date`, mushroom, treasure times,
snowman date, rainbow date, `town_day`, `travel_hard_time`, needlework visitor, sunburn, fortune, birthday,
`celebrated_birthday_year`, mom's mail, e-card date, lotto expiry month, mask cat, `island.renew_time` (GBA only),
insect/fish terms. `time_delta` is the clock itself (written by `lbRTC_SetTime`).

**Verdict:** backward jumps look doable: 10 fields to clamp or skip, all in plain save data, plus the Q6 penalty
decision points. Uncertain: radio card target, notice re-run mid-session, calendar clearing within the same
month (cosmetic).

---
_Migrated from the legacy notes repository (research/time_and_dates.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
