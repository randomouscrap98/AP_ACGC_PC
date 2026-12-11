# Apworld design decisions (v1/v2, done; superseded parts marked)

Split out of the old `apworld.md` (2026-10-08). **Line numbers** (`file.c:123`) refer to the main repo at
commit **`9920d6f`** unless a section says otherwise; re-check against current code before relying on them.
Reference AP source: `ignore/Archipelago` (tag 0.6.7).

## Idea 1 (Q3): Replace real time with player-set month + time slot (pause menu)

**Status (2026-10-01): current leaning.** Time does not move on its own; months and 4 time blocks are progression items, chosen by the player (Q8 covers what changing the date involves).
**Plan (2026-10-05):** see "Timesanity plan" right below; it supersedes the open questions here. Implementation stages: ``archive/v2_plan.md``.

### Timesanity plan (2026-10-05)

**Decided (user):**
- Option `timesanity` (off = real clock as now). On: 12 month items + 4 time-slot items in the pool.
  Start with one random month + one random slot (or a user-set one).
- Slots = Q2's fish clock: Morning 4-8, Day 9-15, Evening 16-20, Night 21-3.
- Start options: two Choice options, `starting_month` (12 months) and `starting_time` (4 slots), both
  `default = "random"` (AP supports this, e.g. alttp/cv64). The starting items are precollected.
  Initial frozen clock: day 1 of the starting month, first hour of the starting slot (Morning 4, Day 9,
  Evening 16, Night 21).
- Start year is fixed per seed (slot_data `start_year`; the player may still change the year in the Date & Time menu, user 2026-10-05, see archive/v2_plan.md item 5): the real clock's year when the seed is generated (PC `mTM_MAX_YEAR` is 2100, so no clamp issue).
  It decides weekdays (Q4) and whether Feb 29 exists.
- Player picks any day in an owned month, and any hour inside an owned slot (not a slot as such).
  The date entry opens on the current frozen date/hour; month and hour selectors skip locked values.
  Night (21-3) wraps: the hour selector does not change the date.
- **Date & Time menu always available (user, 2026-10-05):** without timesanity it sets any date/hour and the real
  clock keeps running from there (`lbRTC_SetTime` already works that way); same one-day rule and reload. Guess, not
  tested: the cheat check stays quiet because the reload saves right after setting the date (`save_check.time`).
- Time never advances (timesanity on). Set from a PC pause-menu entry, **only while outdoors in the own town**.
  Blocked during the Nook job. Events are NOT blocked: the change is a save-and-continue, which the game
  already allows during events; cutscenes/talks are excluded by `mPlib_able_submenu_type1`.
- Holiday mail duplicates (jumping back and forth) are accepted for now. Some may carry gifts (guess,
  not checked) = minor farming.
- Changing the date (either direction, any distance) counts as exactly ONE day passing.
- Date change must not route through the title screen or the continue talk (a random villager, not Rover):
  save, then shortcut straight to "town set up, player walks out of the house". Changing it may be frequent.


**Superseded (2026-10-05):** the plan now hooks only `lbRTC_GetHardTime` (constant while frozen), see ``archive/v2_plan.md`` stage 2.
**Frozen clock (old proposal, guess, untested):** one hook in `lbRTC_GetGameTime` (`lb_rtc.c:149`): with timesanity
on, return `Save time_delta` as the absolute time instead of `hard time + time_delta`. Then:
- the clock stands still, every caller (`mTM_time`, `mTD_rtc_set`, StartInitFrom, travel) sees it;
- `lbRTC_SetTime` (`:243`) needs the same tweak (`time_delta = ticks(new)`), and the menu just calls it;
- the frozen clock lives in the save (`time_delta`), no sidecar. `save_check.time` also ends up equal to it
  (written from `rtc_time` on every save, `m_flashrom.c:223`), so the "clock went back" cheat check can't fire.
- `travel_hard_time` (`lbRTC_HardTime`) still uses the real clock; travel is out of scope anyway.
- Old saves: ignored (no save compatibility until release).

**One-day semantics:** before saving, set the new date, then rewrite every "last" timestamp to new date - 1 day,
00:00 (the Q8 list: `last_grow_time`, `all_grow_renew_time`, goki times, `post_office.delivery_time`,
`bridge.build_date`, `event_save_common.last_date` (plain clamp; dupes accepted), `good_field.renew_time`, radio card,
`fishRecord[].time`, `saved_auto_nwrite_time`, optionally `kabu_price_schedule.update_time`). 00:00 matters:
growth's 6am boundary would otherwise skip growth when the new hour is before 6. Also fixes all backward-jump issues.
Hour-only change (same date): set live, no reload (guess; lighting/shop hours untested).

**Reload shortcut (research 2026-10-05, read from code, nothing tested).** Normal chain for reference:
FG -> (house door) SCENE_PLAYERSELECT_SAVE: NPC_RESTART clears `cheated_flag`/`npc_force_go_home`
(`ac_npc_restart_talk.c_inc:129-136`), `mCD_SaveHome_bg(0)` -> FADE_TYPE_OUT_RETURN_TITLE (`m_play.c:261`)
-> trademark (`common_data_reinit` bzeroes ALL common_data incl. Save, `m_common_data.c:7`; `common_data_init`
`:24`) -> title demo (empty town) -> Start: `title_action_data_init_start_select` (`ac_animal_logo_misc.c:95`:
`mCD_LoadLand`, `mTD_rtc_reserve`, ...) -> SCENE_PLAYERSELECT_2 (p_sel2): cheat check, birthday flag
(`ac_npc_p_sel2_talk.c_inc:1208`), `mCD_InitGameStart_bg` (`pc_m_card.c:773`: `mSDI_StartDataInit` FROM,
Resetti check, writes GCI+sidecar) -> `aNPS2_setup_game_start` (`:546`): door data (house exit, birthday/Resetti/
present demos) -> FG at the house.

Proposed shortcut ("Option A"). **Superseded 2026-10-05 by ``archive/v2_plan.md`` stage 5** (trademark takeover, no new game state):
1. Pause entry (only when the town checks below pass) stores the request and unpauses. Consumed next play frame
   in `pc_ap_tick` (`m_play.c:618`), re-checked there (pause runs between frames, `m_play.c:556`).
2. FG fades out (FADE_BLACK) into a **new PC game state** instead of trademark. FG's play dt runs first and writes
   back villager/event/quest state (actor sv procs, `restore_fgdata`, `mEv_finish`); saving from inside FG
   would miss these (`Actor_info_save_actor` exists but the normal flow is cleaner).
3. PC game state init: set new date + clamp timestamps (above), clear cheated flags, `mCD_SaveHome_bg(0)`
   (**mode 0**: mode 1 leaves `reset_code` armed -> Resetti on reload, `pc_m_card.c:263-292/801`).
   Then `common_data_reinit` + `common_data_init` but with `mEv_SetTitleDemo(NONE)` (else events never renew and
   `pc_ap_accepting` stays 0), `mCD_set_aram_save_data`, `pc_ap_villagers_apply`, the
   `title_action_data_init_start_select` body (LoadLand re-reads the file just written, like a real continue),
   bail out if `decide_next_scene_no` != PLAYERSELECT_2. `scene_no = PLAYERSELECT_2`, GOTO play.
4. p_sel2 with a PC flag: skip the talk, use the stashed `player_no` (the current PC skip always takes the first
   player, `:649`), run the `aNPS2_game_start_wait` body, `aNPS2_setup_load_data` once (calling
   `mCD_InitGameStart_bg` twice double-runs mSDI), then `aNPS2_setup_game_start` (retries until the fade-in
   is done). Screen stays black or flashes the room briefly (guess).
- mSDI needs a live GAME_PLAY (`play->event`, zelda arena), which is why p_sel2 stays in the chain.
  "Option B" (straight into FG, hooking `play_init` ordering) looked fragile.
- Lost vs a real continue: `player_select_animal_no` (spares the talk villager from moving out; harmless),
  `sAdo_SetOutMode/SetVoiceMode` from Save config (call ourselves).

**"Outdoors in own town" gate:** `pc_ap_in_game` (`pc_ap_logic.c:196`) plus `Save scene_no == SCENE_FG`,
`!mFI_CheckInIsland()`, not foreigner (`mLd_PlayerManKindCheck`), `!reset_flag`, `!mEv_CheckFirstIntro()`,
and `mPlib_able_submenu_type1()` (same gate as the Start menu, `m_submenu.c:265`), plus not during the Nook job
(`mEv_CheckArbeit()`, decided).

**Resolved:** old saves don't matter (user: no save compatibility until release). Notice board auto posts
(fishing tourney etc.) are re-set by `mNtc_auto_nwrite_time_ct()` in StartInitAfter (`m_start_data_init.c:592`),
so the full reload covers them; only the `saved_auto_nwrite_time` clamp is needed.
**User direction (2026-10-01):** any date change (either direction, any length) counts as exactly one day passing
(daily renewals, house builds, etc.), never as a long absence.

Idea: time never passes on its own; the player picks month and time slot from the ones they
have received. Month and slot items become progression gates (spheres).

### Favorsanity (N favors) in AP logic

- Mechanism: the apworld makes N locations "Favor 1".."Favor N"; AP fills them (any player's items). In game a
  new save counter counts completed favors; the k-th completion (reward hook above) sends location k. So "a
  table of items handed out in order" is just the normal AP location model; AP builds the table, not us.
- Own items arrive through the normal received-items path (don't also hand them in the hook, or they come
  twice); other players' items only need a message. Keeping/suppressing the vanilla reward is a choice.
  (Design idea, not checked.)
- Locations without access rules are reachable from the start (sphere 0). Valid logic, but AP doesn't know
  effort: a progression item on Favor 50 means ~50 favors of grinding first.
- Usual mitigations: (1) rules that scale with the count (e.g. 1-10 free, 11-20 need rod or net, higher need
  months); more unlocked kinds = favors come faster, so it matches the game; (2) mark high counts
  `LocationProgressType.EXCLUDED` (filler only); (3) both. Leaning: (3), thresholds TBD.
- Order matters once rules or exclusions differ per location: sending a random k instead of the next one would
  break the "after N favors you have Favor 1..N" assumption, so a progression item could sit in the last one
  sent (worst case all N favors). With no rules at all, in-order and random are the same.
- Per-kind checks ("first fish contest") would be separate locations with their own gates (rod, net, months).

## Museum: journal checks, MacGuffins, donations

(Moved out of Q9. Fossil-specific options are in Q10.)

### Journal checks + museum MacGuffins (user direction)

- Checks: catching a fish/bug (journal entry) sends a location. Items: museum entries are MacGuffins other
  players send us; goal = museum completion %. 40 fish + 40 bugs (`aGYO_TYPE_NUM`, `aINS_INSECT_TYPE_NUM`).
  Fossils, if both a check and a MacGuffin, cancel out.
- Count: 80 journal locations vs 80 MacGuffins + ~20 months/slots/tools (estimate) = ~100 progression, so
  ~20 more items than locations -> needs more checks (favorsanity >= ~20, other one-offs), fewer required
  MacGuffins (extras as non-progression), or start inventory.
- Sphere 0 is the tighter limit either way: few journal entries reachable at the start; free favors (batch 1)
  give the early locations.

### Donation checks (option, off by default)

Donating a species sends a second location (+80, +fossils
if those are in). Same logic rule as its journal check (the catch is the only requirement; museum open from the
start). Hook: `mMmd_RequestMuseumDisplay` (`m_museum_display.c:165`) returns TRUE only for a first donation;
covers Blathers (`ac_npc_curator_move.c_inc:865`) and donating by mail (`m_museum.c:195`). One donation per
species town-wide (4-bit donator per species, `mMmd_info_c`), so a second player can't send it again.
**Catch:** if received MacGuffins were written into the real museum flags, that species could no longer be
donated (`ALREADY_DONATED`) and the check would be lost. So MacGuffins need their own save field (or the
donation check must not depend on the vanilla flag).

### Tools: decided direction (user, 2026-10-01)

- No unbreakable axe, no hard "never lose a tool" guarantees. Instead Nook sells every tool the player has
  **received from AP** (re-buy if lost/broken). Doable: in `mSP_SelectTool` (`m_shop.c:913`) build `table` from
  received tools only and cap `tool_num` at that count (the loop re-rolls until it finds a non-duplicate, so
  `tool_num` > unlocked tools would loop forever). Keep or drop the Cranny sales lockout (probably drop for
  received tools). The lineup is rebuilt per day, so a tool received mid-day shows up the next day unless we
  rebuild (`mSP_ExchangeLineUp_InGame`, `:1256`).
- Golden rod/net (needs the rod/net to catch everything) and golden shovel (needs a shovel to bury) are gated by
  the base tool already; leave them.
- Golden axe is NOT gated by an axe: the well spirit only needs 15 perfect-town days (`ac_shrine_move.c_inc:179`,
  given `ac_npc_hem.c_inc:140`, no axe check seen). Still needs a hook or a rule (e.g. make it a check).
- Still needed: lost & found table, password filter.

### Decisions (user, 2026-10-01)
- Goal = statue built (no statue item; the statue order at `:1650` is the goal trigger).
- Build timing: fine, since every date change counts as one day passing (Idea 1 direction), so
  `mHm_CheckRehouseOrder` sees a new date. (Still needs to run on a date change, not only at session start.)

## v1 design (user, 2026-10-01; updated same day): house + loans + favors, Bells filler

First playable version: no time changes, no months, no museum. Real-time clock as in vanilla (time travel via
the continue villager's "other things" menu, which still works with the skip).

### Items
- `Progressive House` x4, progression, in order Medium -> Basement -> Large -> Upper (Q14).
- Bells filler (tiers below): everything else. Goes into an invisible AP account (below).

### Goal
`goal` option (multi-select `OptionSet`, all chosen goals required; empty rejected). v1 has only `Statue`:
statue ordered after the upper loan is paid (`ac_npc_shop_common.c:1650`). Needs House x4.

### Locations
- **Loan checks.** Loans k = 0..4: starting, medium, basement, large, upper (amounts are options).
  - `total_loan_checks` T (5-200, default 15) is split over the 5 loans: 1 each, the remaining T-5 by each
    loan's share of the total debt, largest remainder so the sum is exactly T.
    Defaults (starting / medium / basement / large / upper = 17,400 / 98,000 / 49,800 / 198,000 / 298,000):
    1 / 2 / 2 / 4 / 6 (computed).
  - **All checks of loan k are sent at once when loan k is paid off.** (Several locations from one event is
    normal in AP; logic is the same for all of them. Items arrive in bursts instead of a drip.)
  - Detected from the save: loan index k from the house stage, payoff = `inventory.loan == 0` with
    `size_info.renew == FALSE` (see archive/v1_plan.md). No repay-screen hook.
- **Favors 1..F** (F = `favorsanity`, 0-100, default 20), sent in order (Q9).

### Logic
- Loan 0 checks and all favors: sphere 0.
- Loan k checks (k >= 1): `Progressive House` x k.
- Goal: `Progressive House` x4 (+ paying the upper loan, which needs nothing more).

### Options (in the apworld, `options.py`)
- Game Options: `goal`, `favorsanity`.
- "Loan Goal" group: `starting_loan` 17,400, `medium_loan` 98,000 (vanilla 148,000), `large_loan` 198,000
  (vanilla 398,000), `basement_loan` 49,800, `upper_loan` 298,000 (vanilla 798,000) (each 1,000-9,999,999),
  `total_loan_checks`, `filler_bells_percent` (0-200, default 50: total filler Bells as % of total debt).
- Non-vanilla amounts need Nook's text patched (Q17).

### Location IDs
Fixed id block per loan, sized for the max (`total_loan_checks` 200 minus the other 4 loans' minimum = 196), so
ids don't depend on options.

### Filler Bells: tiered items (like Final Fantasy Tactics' money items)
AP items carry no amount, so 3 filler items, e.g. `Some Bells` / `More Bells` / `Lots of Bells`. Amounts
computed by the apworld (pool totals ~`filler_bells_percent` of the total debt, fixed ratio between tiers,
e.g. 1:3:10, plus tier weights), sent in slot_data; the client looks them up. Other players see the tier name.
Open: tier ratio and weights; rounding (e.g. to 100).

### AP Bells account
- AP Bells go into an invisible account and are paid into the current loan, **but never below 100**: the
  account pays `min(balance, loan - 100)`. The player always pays the last 100 at the post office, so the
  payoff (and its checks) happens when they choose, with Pelly's payoff scene. No duplicate payoff logic
  needed either way (payoff is read from the save).
- No loan (between an upgrade order and Nook naming the next loan): hold. After the upper loan is paid: pay
  the balance (and later Bells) out to savings, which open by themselves then (`ac_npc_post_girl.c:62`).
- **Don't store the balance.** `received` = sum of Bells items in the server's item list (resent in full on
  every connect); store only `applied`. `balance = received - applied`.
- `applied` must be saved **together with the game state** (sidecar written right after a successful game
  save). Written at other times it goes out of sync: quit without saving after an AP payment -> the save has
  the old loan but `applied` says the Bells were spent -> lost (or the reverse after a failed sidecar write).

### Pause screen
AP progress in the pause overlay: houses received, current loan (and checks it releases), favors, account
balance, goal.

Work list and hook details: ``archive/v1_plan.md``.

---
_Migrated from the legacy notes repository (archive/apworld_design.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._

_Code, test and tool paths mentioned above still live in the legacy notes repository; see the migration report for the pending code move._
