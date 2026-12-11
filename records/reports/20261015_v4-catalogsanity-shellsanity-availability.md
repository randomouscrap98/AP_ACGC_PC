# v4 (0.4.x): breaking option cleanup and new gates

_Report date: 2026-10-15 through 2026-10-16. Covers the work log for this release line._

## Summary

0.4 was the breaking option revision: Fossil/Fish/Bug Availability were split out, Shellsanity became a per-month check option, favor pools replaced the old favorsanity toggle, Settings > AP arrived, and a large set of QoL features and fixes landed. It also introduced the compatibility/version rules that later releases build on.

## Design and implementation notes

_Migrated from the legacy `archive/v4_plan.md` and kept as the detailed decision record for this release; links and paths were adapted. The original file is also preserved in the private migration backup._

ARCHIVED 2026-10-16 after the 0.4 release: still-open items (TODOs, not-yet-seen in-game tests) moved to
[`plan.md`](../todo.md) "Open from 0.4". Not edited after moving.

Work after the 0.3.0 release (was the b0.3.1 branch; became 0.4.0 on 2026-10-15 because of breaking option changes).
Open items from 0.3 (TODOs, known limitations, in-game test pass): [`v3_plan.md`](20261014_v3-museumsanity-expansion.md). Parked ideas (NES, gates, PAL,
DeathLink): [`plan.md`](../todo.md). Research: `research/`.

## Features
- **Catalogsanity: start with 0 pools** (decided 2026-10-14, BUILT 2026-10-14, not run in game). Research: [`research/catalog_zero_start.md`](../research/20261014_catalog-zero-start.md).
  Replaces "Pool 1 is open at start" (v3_plan.md, Catalogsanity): no pool open at start, N x Progressive Catalog Pool, pool k (1-based)
  needs k. No option (players can use start_inventory). Decisions (user 2026-10-14):
  1. OptionError when catalog checks are the only checks (else an empty sphere 1 -> FillError).
  2. Nook with 0 pools open keeps filtering unowned pool items; empty slots possible in huge catalogs (accepted).
  3. Catalog pause page stays visible, "Locked" until the first item.
  4. [`research/spheres_defaults.md`](../research/20261015_spheres-defaults.md) rerun 2026-10-15 (current defaults): sphere 1 always 8 (3 favors, 3 shells, 2 loan), depth avg 17.
- **Coconuts Wash Up** BUILT 2026-10-14 (U): QoL option (DefaultOnToggle, offline too), module `pc_ap_shells`
  (hook at the end of `mFI_GetShell`): town shell -> coconut at 3% (`PC_AP_SHELLS_COCONUT_PERCENT`). Research
  [`research/coconuts.md`](../research/20261014_coconuts.md).
- **Shellsanity** BUILT 2026-10-14 (U). Research [`research/shellsanity.md`](../research/20261014_shellsanity.md), [`research/coconuts.md`](../research/20261014_coconuts.md) (shells persist,
  beach refills on load only under Timesanity). Decisions (user 2026-10-14): Shellsanity = checks per month 0-20
  (0 = off, default; under Favorsanity, no own group, changed from toggle + count); Shellsanity Item Chance 1-100 (15%); per month only (not per slot): the current month's item, at most
  its unsent checks on the beach; locations "Beach: <Month> k" (0x50000 + m*0x100 + k), logic = the month
  (Timesanity); pickup sends the next unsent of the item's month, no own toast (AP's item toast), never in the
  pockets; AP logo 16x16 CI4 (`tools/ap_logo`, "cut 100"); counts as a shell (beach cap, position offset);
  forced off offline. Built: module `pc_ap_shellsanity`, facade `pc_ap_shell_item` / `pc_ap_beach_pickup`; hooks
  mNT_get_itemTableNo, mFI_GetShell + shell count, bIT_IS_SHELL offsets, 4 bg_item draw tables
  (`pc_ap_beach_draw.c_inc`, static assert), pickup (m_player_main_pickup), lost and found (2). Name "AP Shell <Mon>"
  (hook in m_item_name.c, 2026-10-14); town ranking/Wisp checked, unaffected.

- **Fish Availability (fish passes)** (designed 2026-10-15, BUILT 2026-10-15 as below, not run in game). Research: [`research/fish_passes.md`](../research/20261014_fish-passes.md) (areas,
  sizes, tourney, sim: 5 passes = depth +2.6, biggest sphere -8 at the 0.4 defaults). Decisions (user 2026-10-15):
  1. Items (progression), named like the fossil series: "Small River Fish" (shadow XXS), "Medium River Fish"
     (XS + S), "Large River Fish" (M and up), "Pond Fish" (ponds + the river lake's own fish: Brook Trout, Giant
     Catfish, Giant Snakehead), "Sea Fish". Waterfall and river mouth count as river. Fish per item: 7/10/13/6/5
     (Killifish: Small River or Pond). A fish's checks need any item of its areas (+ rod with Tools in Pool).
  2. Option "Fish Availability" dropdown in the Museumsanity group: All / Progressive (default Progressive), like
     Fossil Availability; only with fish checks, else All (and offline). "Critter Spawns" renamed "Critter Odds"
     (still bugs + fish together; yaml key critter_spawns -> critter_odds), consistent with Fossil Odds.
  3. Locked fish: row keeps its weight, spawn area set invalid -> that roll spawns nothing (vanilla odds for the
     rest). Island (its rows are tagged SEA) and the whale/offing extra left alone.
  4. Tourney: no special case; basses need Medium/Large River Fish, so it can't be entered until then.
  Shapes (built as written): fish -> item from the game's own tables via `tools/museum_dump/dump_museum.py`
  (areas + `gyoei_type[]` sizes; adds a pass index per fish to museum_data.py and pc_ap_critter_data.c, `--check`
  keeps both in sync), so no hand copy. Client: `fish_availability` in pc_ap_museumsanity, locked rows marked in
  `pc_ap_museumsanity_fish_spawns` after the odds; facade skips it on the island. Tracker: none planned.
  5. Fish pause page (user 2026-10-15), only with Fish Availability Progressive: sections per item in order Small /
     Medium / Large River, Pond, Sea. Header line = another list row (no list renderer change), outdented to the
     star column, light blue, "= Name =". Locked item: one row "(Locked)" under its header, no fish. No fish of
     that item this month: no section. Fish with several items listed under each. "x / y caught" = all fish of
     the month, locked ones included, each counted once. Bugs page and Fish without passes unchanged.

- **Bug Availability (bug passes)** (planned + BUILT 2026-10-15 as below, not run in game). Research: [`research/bug_passes.md`](../research/20261015_bug-passes.md). Same shape
  as Fish Availability. Decided (user 2026-10-15): split by where bugs live, 5 items, on by default.
  1. Items (progression), ids 0x10050 + p, one pass per bug (no "any of" like Killifish):
     "Tree Bugs" (8): Brown/Evening/Robust/Walker Cicada, Bagworm, Spider, Purple Butterfly, Bee.
     "Beetles" (8): Drone, Dynastid, Giant, Jewel, Longhorn, Mountain Beetle, Flat/Saw Stag Beetle.
     "Flower Bugs" (7): Common/Tiger/Yellow Butterfly, Ladybug, Spotted Ladybug, Mantis, Snail.
     "Ground Bugs" (10): Cricket, Bell/Pine Cricket, Grasshopper, Long/Migratory Locust, Mole Cricket, Pill Bug,
       Ant, Cockroach.
     "Flying Bugs" (7): Common/Red/Banded/Darner Dragonfly, Mosquito, Firefly, Pond Skater.
     A bug's find/donate checks need its item (+ net with Tools in Pool).
  2. Option "Bug Availability" (Museumsanity group): All / Progressive, default Progressive; only with bug checks,
     else All (and offline). Critter Odds unchanged (bugs + fish).
  3. Locked bug: row keeps its weight, spawn_area = aSOI_SPAWN_AREA_NOTHING (roll spawns nothing, vanilla odds for
     the rest). Runs with every Critter Odds (today the hook returns early on Vanilla). Dynamic boost skips locked
     bugs (as fish). Island untouched (mFI_CheckInIsland, as fish).
  4. Bee: no new bee trees while Tree Bugs is locked (early return in mAGrw_SetHoneycombTree, decomp hook).
  5. Bugs pause page: sections per item like the Fish page (header rows, "(Locked)", same counting).
  Shapes (built): species -> pass set by hand in `tools/museum_dump/dump_museum.py` (BUG_PASS_OF_TYPE, by
  aINS_INSECT_TYPE_*), generated into museum_data.py BUG_PASSES and pc_ap_critter_data.c `pc_ap_bug_pass[]`.
  Client: `bug_availability` in pc_ap_museumsanity (+ slot_data key, missing = All), `pc_ap_museumsanity_bug_lock`
  + `_bug_unwant_locked` mirroring the fish pair, `pc_ap_bug_pass_open`; facade `pc_ap_insect_spawns` restructured
  like `pc_ap_fish_spawns`; critter menu generalised from fish passes to "passes of the category". apworld: items,
  rules, slot_data, option doc; check_spheres + a yaml with it off; changelog. Tracker: none.
  Depth sim: +1.5 spheres, biggest sphere -7 (research doc). User wants it regardless.

- **Hidden Bug Hints, bee trees (built 2026-10-15, U)**: `bIT_pc_bee_hint_draw` (bg_item_common.c_inc, after the drop
  draws) draws HONEYCOMB at each drawn bee tree's draw matrix + (-37.5, 65, -17.5): vanilla's left drop spot (x, y)
  but z behind the leaves (user: leaves are see-through, don't want it on top). Always drawn, full size. Tune z in game.

## In-game test pass (built + unit tested, NOT run in game)
- **User 0.4 seed run, 2026-10-15** (seen working): Catalogsanity 0 pools shows Locked; tracker Fossils + Favors
  sent / open / total; Bugs/Fish page sections + town rating text; AP shell logo all seasons, pickup (check + toast,
  nothing in pockets), per-month + beach shell caps, lost and found never took one (full seed), name bubble;
  coconuts wash up (planting not tried); Skip HRA Talk (letter + scoring, no Nook speech); pause Save; AP tab edits.
  Found:
  - Tracker Bugs/Fish lines are only sent / total: open count with Bug/Fish Availability. DONE (U) 2026-10-15:
    `pc_ap_museumsanity_critter_available` (fish open if any of its passes is), unit tested. User: counted 10
    ground bugs with Timesanity allowing 3 -> now also needs an owned month x slot (pc_ap_*_data, as the pause
    pages; weather + logic special cases ignored). Display only, logic/UT never read it.
  - Train passes through town (confirmed). No train visitors seen; note: the HRA gate (m_train_control.c:271, mEv_CheckArbeit) is just the passing train
    (mTRC_norm_init), not visitors; Redd is a tent event, not train. Train passengers = other-town villagers
    (memory card), probably never in the port (guess, unchecked). Pill bugs + mole crickets not found yet (in season).
  - Buried spots before any fossil item: all gyroids when dug (confirmed), so no fossils buried before the first item.
  Later (user, working): Hidden Bug Hints clods for pill bug + mole cricket (after the ground-y fix, 75 frames);
  Short Shop Talk follow-up without the item name.
  Also working (user): Easier Critter Catch fish (hook window); bagworm/spider tree wiggles; Ground Bugs spawn after the item; Easier Critter Catch hint
  fits the AP tab; drag-marking ready sound. Tracker bugs "open" = time table only (Ant counted though its owned
  time is too short to matter is how user read it; fine for now, user unsure how to present it).
  Request: Short Shop Talk for tools too. DONE (U): tool + signboard tutorials (next 5-8, 0xa -> plain buy line).
  Also working: title menu sooner + 200 ms fade, no input during the fade (user: "feels perfect").
  Also working: half-speed bees; Easier Critter Catch (bugs + fish not spooked); bee tree hives. Hive sits a
  little high but matches where it drops from, keep; smaller: scale 0.01 -> 0.007 -> 0.008 (80%, user), z -17.5 -> 0 -> 7.5 (top fruit z; vanilla drop z is +17.5) in bIT_pc_bee_hint_draw (U).
  Later the same day (working): drag marking; Shells page counts + "(Locked)"; Fish/Bugs "(Locked)" lines; rating
  text clear of "..." (a full non-scrolling list ends one row above the "..." slot, pc_menu_list.c:71, so also clear).
  Requests:
  - Drag marking: play a short sound when the 30-frame hold arms dragging (one not already used in that menu).
    DONE (U) 2026-10-15: NA_SE_PAGE_OKURI (0x00B, dialogue page turn; user picked it in the new --sound-test),
    once per hold in mTG_move_base.
  - Short Shop Talk: Nook says "It's a <item>" twice for shirts (opening + the "don't try it on" path). Follow-up
    should just be "The price is <price> Bells. Would you like it?"; same for the other try-on/show items, on both
    paths (after trying on / showing, and after declining). DONE (U) 2026-10-15: one-shot flag
    `pc_ap_qol_set_shop_follow_up` at the swap (ac_npc_shop_common.c), 4249 patch cuts "That's <item>." once.
  - Hidden Bug Hints: pill bug clod works but "far too slow", want at least 2x (ac_ins_dango.c aIDG_pc_hint,
    `% 150`; same period in ac_ins_kera.c for mole crickets, maybe faster too, none seen yet). Trees: keep as is.
    Cleanup: aIDG_pc_hint's comment says "mole cricket" (it's the pill bug).
    User: clods pop too rarely; at least 2x as often so it's obvious walking past. DONE (U): 75 frames both;
    mole cricket clod was underground (y = 0), now at ground y (research/hidden_critter_hints.md); comment fixed.
    Request: small sparkle on the money rock (MONEY_ROCK_A..E fg items) as part of the hints. DONE (U)
    2026-10-15: bIT_pc_money_rock_hint in bg_item_common_move, MAKE_HEM_KIRA every 60 frames within 10 tiles.
  - No bugs or fish seen at all (no bug/fish items yet: expected, all pass items are in the pool, world.py:394).
    Still untested: spawns after receiving one. Maybe (user undecided): start with one random bug + fish item so
    the town isn't empty early.
- 2026-10-15 session 2: bee tree hive (behind the leaves, all tree kinds, gone after shake); borderless fish not
  within 5 tiles; Easier Critter Catch: running past fish doesn't scare them, net/axe/shovel and bobber still do; town rating texts on Bugs/Fish pages (bottom corners, y 229, scale 0.5: clear of the list's "..."?).
- Shellsanity: logo on the beach (all 4 bg_item variants: normal, cherry, winter, xmas) and in the hand, pickup
  animation + check sent + AP toast, nothing in the pockets, per-month cap, beach shell cap counts them, lost and
  found never takes them, name bubble ("unknown"?).
- 2026-10-14 session: Shells pause page (layout, counts, star); list pages moved up 8 px, main pause menu
  17 px rows + 10 px up (clear of status/seed lines with all entries); shaded beach logo (cut 128); pause "Save"
  (reload, start outside the house, "Game saved" toast, houses intact, no Resetti); Catalogsanity with 0 pools
  (nothing sent / no new Nook pool items until the first Progressive Catalog Pool, page shows Locked).
- 2026-10-14 session 2: tracker Fossils/Bugs/Fish lines = sent checks / category checks; No Fishing Trash (no can/
  boot/tire, sea fish too); Easier Critter Catch (+60 frame hook window, bugs notice you at 0.5x, instant scares
  intact); Skip HRA Talk (no Nook speech day 2, HRA welcome letter + scoring start, train visitors come);
  Shellsanity Item Chance default 15%.
- Fossil Availability + Fossil Odds (2026-10-14, decided with the user; replaced Fossil Spawns). Availability:
  all / season_locked / progressive (default). Progressive: 8 progression items "<Series> Fossils" (ids 0x10030+,
  museum.py FOSSIL_SERIES), only with fossil checks; a fossil's find/donate checks need its item (+ shovel via
  Tools in Pool, no extra rule); without fossil checks (incl. offline) the client uses all.
  2026-10-15: singles too ("Single Fossils", 0x10037; vanilla 4x weight kept); before any series item nothing is
  buried (mMsm_DepositFossil hook, appraisal mail still sent). The 0xFEA6 random fossil (m_shop.c:2386) skips
  availability (pre-existing, left as is).
  Odds: vanilla (game's coin flip singles/parts = weights 4/1, m_shop.c:2005) / normalized / dynamic (default).
  The client always picks (no more game-pick shortcut). Tracker "Fossils: sent / open / total" (checks) with
  progressive. Not run in game: digging only open fossils, mail appraisal, tracker line, vanilla odds via our pick.
- Favor pools (2026-10-14, decided with the user): Favorsanity option replaced by Favor Pools (0-100, default 5,
  0 = off) x Favors per Pool (1-100, default 3), product <= 100. Pools - 1 progression "Progressive Favor Pool"
  (0x10006); Favor n needs (n - 1) // per of them. Banked: favors past the open pools still count (sidecar `done`),
  the tick's Favor 1..done resend sends them once a pool opens. slot_data: favorsanity = total, favors_per_pool
  (missing = one pool, all open). Tracker "Favors: sent / open / total". Not run in game: banked send on pool open.
- Normalized Time Travel + Nook's renovation (2026-10-14): a pending renovation's days left go down by one per date
  change (backward jump no longer restarts the 2-day countdown). Not run in game: the user's save (Dec 8 closed ->
  Nov 8) should upgrade on the next date change; renovation due on entering town.
- Fish Availability (2026-10-15): locked fish don't spawn (river by size, lake + ponds, sea), the rest at vanilla
  odds; tourney without the river items; island fish untouched; Fish page sections, "(Locked)" lines, Killifish in
  both its sections, "x / y caught" for the whole month; Critter Odds renamed (yaml/offline json key critter_odds).
- Coconuts Wash Up: coconuts on the town beach, planting one on the beach row grows a palm.
- 2026-10-15 session 2 (user saw in game: Settings > AP tab, settings page 12 px up, rounded boxes, toast gaps;
  NOT yet): villagers no "long time no see" after a date jump (memory dates shifted; real in-game gaps still count);
  move-out countdown across a month+ gap (day-at-a-time shift); instant fossil check sent with the "You got" message,
  not at dig start (leftover sent by the next dig); toast fade in 0.1 s / out 0.5 s + slide up (seen only in Xvfb
  frames); centered Fish page section lines; hand-drawn AP shell texture on the beach; AP tab edits taking effect live
  (odds, chances, Time travel) and surviving a reconnect (server values ignored once ap_settings.ini exists); new
  loan defaults 15k/45k/30k/60k/80k, Filler Bells 70%.
- 2026-10-15 session 5: Short Shop Talk QoL (off): furniture offer without the "steal" page, clothes/carpet/wall
  try-on and show offers trimmed + follow-up = plain price offer (try-on waits for the outfit change?), ticket given
  / mailed silently with "<price> Bells it is!", "Well, no matter!" on no; twins unchanged. Drag marking: X press,
  hold 30 frames, move = same mark state on each slot (selling, mail, dumping). Shells page "(Locked)" months.
- 2026-10-15 session 6: Single Fossils (no fossils buried before the first fossil item, then next day; appraisal
  mail still arrives); Shellsanity Item Chance default 20%; toast gap 1 px; Bug Availability (locked bugs never
  appear, candy/trash ants too; no bee trees before Tree Bugs, then next day; island bugs untouched; Bugs page
  sections + "(Locked)"); borderless acres: no bug appears within 5 tiles when entering an acre; Hidden Bug Hints (dirt clod look over a
  mole cricket and in front of a pill bug's rock (+20 z, visible?), bagworm/spider tree wiggle, every ~150 frames within 10 tiles, toggle in the AP tab).
  `--actor-probe` on Linux when the flying actors show up (log actor_probe.txt; research/linux_flying_actors.md).

## Smaller TODOs / open user decisions
- **Settings seeding is confusing** (user 2026-10-16): slot_data / the offline json only seed
  `saves/ap_.../ap_settings.ini` on a save's first load; after that the file wins, so editing the offline json
  (e.g. short_shop_talk 0 -> 1) silently does nothing for an existing save. User tripped on it with the offline
  save. Look at it later (ideas, nothing decided: say so in offline_example_readme / the json, a toast or log
  line when a json value differs from the save's, or let the json win for offline).
- **Bee hive hint vanishes** (user 2026-10-16, z 0 / 80% build): hive showed for a few frames on a bee tree,
  then gone from a clear view; leaving the acre and coming back brought it back. Not found by reading
  (`bIT_pc_bee_hint_draw` skips culling, unit entries only change on block reload, same draw setup as the
  vanilla falling hive). Next: throwaway probe (`--verbose` or `bee_probe.txt`), once a second per bee tree:
  draw_flag, next_add_cnt, live fg item, hive pos vs player, draw reached. User reproduces, sends the log.
  User found the pattern (borderless, running toward another acre with a hive). Cause (code reading): the hints
  read draw_table bx/bz, which only they use; vanilla doesn't update them on `flags & 1` refreshes that rebuild
  the tables for a recomputed acre set (borderless). Fixed (U): pair item_table.block_info_tbl[i] with
  draw_table[_139F4[i]] (both hints, money rock too). Probe only if it still happens.
- **fg-item hint walk** (user OK 2026-10-15): `bIT_pc_bee_hint_draw` and `bIT_pc_money_rock_hint`
  (bg_item_common.c_inc) share the visible-block x unit walk. On a third fg-item hint, pull it into one
  `bIT_pc_next_unit(common, &it, &pos)` iterator; not before.
- **Code review 2026-10-15**: A1-A8 fixed; open items (A9, design calls B1-B3, cleanups C1-C10, D) in
  [`review_2026-10-15.md`](../discussions/20261015_code-review-open-items.md) (status block at the top). Go through them one at a time with the user.
- ~~Naming inconsistency~~: Critter Spawns becomes Critter Odds with Fish Availability (decided 2026-10-15).

## Changed since 0.3.0 (entries in v3_plan.md's TODO list)
- Licences (2026-10-14): glad (new `pc/lib/glad/LICENSE`) + fixNES now copied to bin/licenses. Unused fontstash,
  `pc/lib/fonts` (M+), stb_truetype.h deleted. Windows SDL2 licence: Dockerfile keeps it, build_mingw.sh copies it
  (warns until the user rebuilds the image). Linux already shipped SDL2's (checked: all licences present).
- Stale player docs (sweep 2026-10-08; `game_info_en.md` rewritten 2026-10-14): `setup_en.md` vs
  `offline_example.json` file name. [`archipelago.md`](../research/20261001_archipelago-development-notes.md) moved to `archive/` 2026-10-14. DLL fallbacks for
  offline-relevant keys now match the apworld (2026-10-14); AP-only ones stay off on purpose (missing key = safe).

## Detailed work log

This is the migrated chronological work log for the period. It preserves the original session entries; facts that became standalone research are listed in `../history.md`.


### 2026-10-15: 0.4.0, plans split, Fish Availability

- 0.3.1 -> 0.4.0 (user: breaking option changes): world_version 0.4.0; CHANGELOG section + Breaking list. Plans:
  v3_plan.md restored to its 0.3.0-release state (ignore commit f1bf659; outer release = master 4f42a60) with its
  open items; v4_plan.md = only post-0.3.0 entries; old v4_plan (NES/gates/PAL/DeathLink) -> v5_plan.md. First
  attempt renamed v3 -> v4 wholesale (wrong, corrected the same session).
- Fish passes research (research/fish_passes.md): 27 of 29 river fish are river-only; shadow sizes from
  gyoei_type[]; "POOL" = the river lake, not a pond; tourney = bass list in lake/bridge/waterfall acres, judge only
  measures basses, nothing waits on a fish. Sim (sim_fish_passes.py, now size-aware): 5 passes depth 13.2 -> 15.8,
  biggest sphere 50 -> 42; area-only passes ~+1 (noise level).
- Built Fish Availability (all / progressive default): items Small/Medium/Large River Fish, Pond Fish (ponds + lake
  fish), Sea Fish (0x10040+). dump_museum.py generates FISH_PASSES (museum_data.py) and pc_ap_fish_passes /
  pc_ap_fish_river_pass (pc_ap_critter_data.c). Client: pc_ap_museumsanity_fish_row_pass / _fish_lock (closed row
  keeps weight, spawn_area = aSOG_SPAWN_AREA_NUM -> no fish), facade skips island (mFI_CheckInIsland). Critter
  Spawns renamed Critter Odds (key critter_odds, constants AP_CRITTER_ODDS_*). Fish page: lines[] {kind, value},
  sections per pass, "(Locked)", month_species for the count.
- Found: test_pc_ap_critter_menu's JELLYFISH = 34 was Killifish (passed by coincidence); fixed to 35. No pass
  section is ever empty in town (removal path unreachable with game data).
- Verified: all unit tests, sphere yamls (+2 new), UT regen, real UT (3 yamls), AP general suite, warning-free
  build. NOT run in game: spawning, tourney, Fish page, ap_rig (not run).


#### 2026-10-15 (session 2): Settings > AP, overlay polish, defaults

- Renames: Beach Item Chance -> Shellsanity Item Chance (class, option key, slot_data key, C field). Loan defaults
  15k/45k/30k/60k/80k (options.py, ap_slotdata.cpp fallback), Filler Bells Percent 70; split per loan unchanged
  (2/3/2/4/4). Client loan_checks fallback now all 0 (apworld always sends it; offline zeroes it).
- Normalized time travel: villager memories' last_speak_time shifted like the move-out countdown (days + 1),
  incl. islander (`pc_ap_timesanity_shift_memories`); user first wanted a QoL toggle, then folded it in.
- Bug (ours, not decomp): `shift_force_remove` called `lbRTC_Sub_DD` with a big day count; Sub_DD only steps back
  one month (day wraps to e.g. 246). New `pc_ap_timesanity_sub_days` (loop of 1). Vanilla callers only pass small n.
- Settings > AP: module `pc_ap_settings` (15 settings, array by PC_AP_SET_*, keys = slot_data names), facade
  `pc_ap_settings_open` in mCD_LoadLand after the save root (`pc_save_root_file_out`, new in pc_dirs) reads or
  creates `saves/ap_.../ap_settings.ini` (not rotated), `_apply` from the menu, `pc_ap_settings_push` copies
  normalized/odds/chances into module config (exception to "own fields only", told the user). pc_ap_qol getters
  read `pc_ap_setting`. Menu: AP tab hidden until a save loads, pc_menu_list scroll (new `pc_menu_list_show`), help
  line; page moved up 12 px (bottom line was at y 229, 16 px glyphs clipped; restart banner too). apworld: QoL group
  = 11 toggles + Critter/Fossil Odds, New Item Chance, Shellsanity Item Chance ("starting value" note); Shops Always
  Open / Turnips Never Spoil ungrouped (logic); dataclass order must match groups (check_spheres.py).
- Rounded corners: `pc_menu_dim_box(..., radius, alpha)` = body + half-px strips (13 rects at r 3). Correction: I
  first said rects batch like glyphs; emu64::draw_rectangle sets GX state per rect. Title menu box (decomp file,
  PC_ENHANCEMENTS block, r 6) changed without asking first (told the user). Span pad X 3, overlay boxes 2 px from
  every screen edge (`_APO_LEFT/TOP/RIGHT/BOTTOM`), toast gap 2, toast fade 100/500 ms + slide (`pc_span_boxtext_alpha`).
- Instant fossils: check stored at dig start, sent by `pc_ap_dug_item_shown` from Player_actor_Get_scoop_demo_ct
  (one TARGET_PC line); leftover sent by the next dig. Fish page section lines centered.
- AP shell: tried gap filling + six drawn circles; user drew `pc/res/ap_shell.png`; gen_ap_logo.py now converts it
  (sand 214,196,150 = transparent).
- Incidents: a stray background `grep -R ignore/` from before /clear ran ~4 h at ~1000% CPU (killed; memory
  no-recursive-grep-rootfs). I reverted a temp patch with `git checkout` in the outer repo, losing the toast gap
  (re-added; memory temp-patch-revert). Xvfb renders need the tooling.md wine env (XDG_RUNTIME_DIR, own prefix).
- Verified: builds warning-free, all unit tests (new test_pc_ap_settings), apworld sphere checks; toasts/fade/slide
  in Xvfb frames (ignore/screenshots/). User saw in game: AP tab, rounded boxes, page shift. NOT run: see v4_plan.


#### 2026-10-15 (session 3): full code review

- Review of all AP code + touched port files (user away; subagents for DLL, apworld, port files; their
  main claims re-checked). Write-up: [`docs/review_2026-10-15.md`](../discussions/20261015_code-review-open-items.md) (A bugs, B design questions, C cleanups,
  D not worth it). Nothing fixed yet.
- Verified by running: apworld FillError (not OptionError) for two option sets with an empty sphere 1
  (scratch yamls); Small Bell Credit = 0 Bells at Filler Bells 5-10%. apclientpp flushes queued checks
  before our slot_connected seed check (read in the vendored source).
- Verified: full run.sh, ap_rig.sh, clean build warning-free.
- A1 fixed (user OK'd): `set_rules` ends with "any own location reachable from a CollectionState of the
  precollected items, else OptionError"; catalog-only guard in generate_early removed (covered).
  check_spheres.py: `check_catalog_only` -> `check_no_start_checks` over `NO_START_CHECKS` (catalog only,
  museum needs tools, morning + shops closed; the last two were FillErrors before). Full apworld suite passes.
- A2 fixed (user OK'd): slot_connected handler fills slot_data in try/catch first; on json exception ->
  ap_slotdata_init, SLOTREFUSED "Bad slot_data (client/apworld mismatch?)", APLOG_ERROR with e.what().
  Verified: build warning-free, ap_rig passes (normal path). Failure path not exercised.
- A3 fixed (user OK'd after side-effect discussion): room_info handler refuses on a seed mismatch before
  ConnectSlot (apclientpp sets `_seed` from RoomInfo before the callback, apclient.hpp:1370 / :1466).
  Rig: generates two seeds (`--seed 1/2`, `~/ap_output/rig/{1,2}`), phase 3 = connect seed 1, server down,
  queue Favor 4, server up on seed 2 -> refused "Seed changed, restart", no Favor 4 in the new server's
  log (`expect ... current`). First run failed falsely: server.log spans restarts and phase 2's goal
  release had sent Favor 4. Negative check: with the fix disabled, phase 3 fails. Rig + build pass.
- A4 fixed: DLL shellsanity missing-key default 3 -> 0 (AP-only = off), comment at ap_slotdata.cpp:132 reworded. Build + rig pass.
- A5 fixed (user's design: drop the higher tiers, not Small; min percent 1). `bell_credit_tiers(free)` in
  create_items pops the largest tier while total / (fillers x avg units of kept tiers) < 100; amounts round
  to 100 only when >= 100, else exact (min 1): measured 10% + many checks went 37,000 -> 22,940 vs target
  23,000 with that. Defaults unchanged (all three tiers, 160,700 / 161,000). check_spheres asserts amounts
  > 0 and no dropped tier placed; yamls filler_low (5%) and filler_min_many (1%, 535 locations).
- A6 fixed: blank player name is functional, not cosmetic (mPr_CheckCmpPlayerName FALSE for all-space names ->
  pc_ap_accepting never true). Default "-" (user chose it over "Player", which reads like the name got lost;
  ASCII '-' = CHAR_DASH 45, fixtext passes it) in the apworld (DEFAULT_PLAYER_NAME, PlayerName docstring) and
  in pc_ap_newgame_identity via mPr_NullCheckPlayerName. Build + full run.sh pass; fallback itself not exercised.
- A7 fixed: `apo_set_font_matrix` moved to `pc_menu_util` as `pc_menu_set_font_matrix`; pause menu uses it instead
  of mFont_SetMatrix/UnSetMatrix (nothing in menu drawing touches the CPU matrix stack, grepped). port_bugs.md
  entry. NES pause block kept (famicom_emu has no new_Matrix, likely the same crash, but its drawing/input are
  separate unknowns). CLAUDE.local.md gotcha + reference.md updated. Build + C tests pass; not run in game.
- A8 fixed: backup rotation moved from pc_m_card.c to pc_dirs.c (`pc_save_rotate_backups`, `PC_SAVE_MAX_BACKUPS`
  now in pc_dirs.h) + new `pc_save_commit(tmp, path, side_tmp, side_path)`; GCI writer writes ap_state.ini.tmp
  (via pc_ap_save) before rotating, then commits both (failed GCI rename restores both .bak1; failed side rename
  restores the side's .bak1). <sys/stat.h> now included on all platforms in pc_dirs.c. test_pc_dirs: commit
  tests (missing temp = failed rename); negative check (no side restore) fails 3. Build + full run.sh pass.
  Not built for Linux, not run in game.
- Review status block added at the top of review_2026-10-15.md (A1-A8 fixed; A9, B, C, D open).
- Wrapup: CLAUDE.local.md fork list (blank name "-", Bell Credit tiers / min 1%, pause menu boot fix), memories
  unit-tests (rig phase 3, `expect ... current`) and ap-client-project-state (review doc pointer) updated.
  Runtime by the user: A7 confirmed (Esc on boot/logo no longer crashes). NOT run in game: A8 save/load, A6 "-"
  name, A2 bad-slot_data message, A5 credit amounts in game.


### 2026-10-15 s4: review A9 (part)

- A9.1 fixed: empty `offline=` -> load_config returns 1 (malformed box), `ap_archipelago.cpp`.
- A9.2 fixed: `mCD_LoadLand` calls `pc_ap_load(NULL)` when no GCI loaded; `pc_ap_state_read(NULL)` returns NULL.
  Build warning-free + run.sh pass; neither exercised in game.
- A9.3 fixed: pause `main_update` re-finds the selected MainItem after rebuilding (`main_find`, 0 if gone);
  Quit "No" -> cursor on Quit. Build warning-free; not run in game.
- A9.4/A9.5/A9.6 left (by design / enough / known mismatch, noted at PC_AP_SET_PERCENT_MIN). A9.7 fixed: UT comment
  in generate_early reworded (self.random does not follow the real seed under UT). A9 done.
- B1 fixed (b): `pc_ap_museumsanity_fish_unwant_locked` (museumsanity module) called from `pc_ap_fish_spawns` off-island
  before the odds: species with no open row in the list isn't wanted. Test in test_fish_passes (negative check:
  call disabled -> 2 fails). Build warning-free; not run in game.
- B2 left (research/villager_sleep.md: best hour of any one Timesanity slot has 4-6 of 6 personalities awake).
  B3 fixed: critter page label "found". Build + test_pc_ap_critter_menu pass.
- Wrapup s4: review status block (A/B done, C/D open), CLAUDE.local.md Fish Availability line (boost skips locked
  fish), project-state memory. NOT run in game: A9.1 empty offline box, A9.2 stale sidecar, A9.3 cursor, B1 odds, B3 label.


### 2026-10-15 s5: actor probe, Shells locked months, Short Shop Talk, drag marking, HRA research

- Flying actors (Linux): `--actor-probe` module `pc/src/pc_actor_probe.c/.h` (PC_SOURCES), log actor_probe.txt: pos /
  draw (first draw matrix) / fix (fixed-point decode) / gpu (Mtx changed before emu64 use) / camera jumps > 40 units
  (1 tile). Hooks under TARGET_PC: Actor_draw (m_actor.c), _MtxF_to_Mtx (sys_matrix.c), guMtxF2L (pc_mtx.c),
  emu64 dl_G_MTX modelview. Kept in tree (user may keep it). Windows + Linux build clean; NOT run.
- Subagent: both builds use -msse2 -mfpmath=sse -fwrapv, no fast-math (old x87 issue f78f2e0 can't recur); diffs:
  gcc 12.2 vs 14, mingw stackrealign default, glibc libm. Saved in research/linux_flying_actors.md.
- Shells pause page: Timesanity-locked month shows "(Locked)" as its name, no count (pc_ap_shell_menu.c). First
  version put "(Locked)" in the count column; user corrected. NOT run.
- Short Shop Talk QoL (default off, Settings > AP, slot_data short_shop_talk, offline example): ac_npc_shop_common.c
  hooks (not mamedanuki: user wants to see the twins first) in aNSC_sell_answer0 (ticket cases -> next 0 = 4253) and
  aNSC_show_item_check (follow-ups -> BUY_ONE_OFFER 4249); trims in pc_ap_strings.c pc_ap_msg_short_shop_talk +
  pc_msg_cut (4249 steal page, 4237/4259 filler, 4250 -> "Well, no matter!"). Trims checked by applying the same cuts
  to ROM bytes (msg_dump). Build clean, settings test pass; NOT run. research/nook_shop_talk.md.
- Drag marking (always on): m_tag_ovl.c TARGET_PC state; mark_proc records ON/OFF + table, move_base counts X held
  frames, move_move applies the state after 30 frames (same table, hand condition, sound only on change). NOT run.
- HRA research (subagent, spot-checked): scoring by birth type + series bonuses, 70k needs a full base series
  (Redd/raffle pieces), judged on a later date only. Goals parked (v5_plan "HRA goals"); research/hra.md (also
  corrects: full mailbox score letters go to the post office, reward flag set).


### 2026-10-15 s6: Single Fossils, Bug Availability, Hidden Bug Hints, borderless pop-in, tests cleanup

- Single Fossils: 8th fossil series item ("Single Fossils", 0x10037; museum.py FOSSIL_SERIES "Single",
  FOSSIL_SERIES_OF always an item); client series 7 (PC_AP_FOSSIL_SERIES_SINGLE), vanilla 4x weight kept for singles;
  `pc_ap_fossils_spawn` + hook in mMsm_DepositFossil sets fossil_count = max (no burying, appraisal mail still sent;
  first draft returned early and skipped the result mails, caught in review). User committed it.
- Shellsanity Item Chance default 15 -> 20% (calc: P(>=3 AP of n shells) 60% at n=20/15%, n=15/20%). Toast gap 1 px.
- Bug Availability (default progressive, only with bug checks): items Tree Bugs / Beetles / Flower Bugs / Ground Bugs /
  Flying Bugs (0x10050+), one per bug, table by hand in dump_museum.py BUG_PASS_OF_TYPE -> museum_data.py BUG_PASSES +
  pc_ap_critter_data.c pc_ap_bug_pass. Lock = spawn_area NOTHING (insect picker never picks weight 0, unlike fish);
  runs with vanilla odds too; unwant locked; island untouched. Bee: mAGrw_SetHoneycombTree early return
  (pc_ap_bee_trees_allowed). Bugs page sections (critter menu generalised). Cockroach is an outdoor museum bug (Ground);
  Bee is not in the spawn tables. Depth sim: +1.5 spheres, biggest -7 (research/bug_passes.md). Tests + yamls added.
- Borderless acres pop-in: set manager fills an acre on (fake) wade start = when the player is already in it, in view;
  fix `aSOI_pc_drop_near_player` (ac_set_ovl_insect.c, borderless only, 5 units). Option 2 (fill ahead) rejected:
  despawn rule, actor block = player's acre, 9 slots (research/borderless_bug_popin.md, port_bugs.md). Open: whether
  today's borderless spawns label bugs with the old acre (block_table at spawn time), needs a probe.
- Hidden Bug Hints QoL (default on, AP tab, slot_data hidden_bug_hints): DIG_MUD 0x4000|3 clod over a mole cricket
  (aIKR_hide) and +20 z in front of a pill bug's rock (aIDG_hide); bagworm/spider tree SHAKE_SMALL (= bump wiggle, no
  sound) via un-static'd Player_actor_Set_EffectBgTree (aIMN_hide). Within 400 units, (game_frame + ut_x*7 + ut_z*13)
  % 150 == 0 (stateless, fixed beat; user fine with the rhythm). Hidden bugs = mole cricket, bagworm, spider, pill bug,
  bee. Bee hive drawing = next session (user: definitely).
- Tests: run.sh keeps going past a build failure, default FLAGS (18 .flags files removed), -fno-ipa-modref; stubs for
  short shop talk in mail/strings tests (full run had been failing to link since dc7229e); new test_pc_ap_qol /
  shell_menu / overlay, Short Shop Talk test on ROM bytes; sims deleted (git history). GCC 14 mingw -O1 miscompile
  found and reduced to 20 lines (passes -O0/-O2/-fno-ipa-modref, GCC 12 + UBSan clean): research/gcc14_modref.md.
  Earlier I called it a compiler bug before ruling out UB; user pushed back, then verified.
- Verified: all builds warning-free, full run.sh 23/23 + apworld suite. NOT run in game: everything above (lists in
  v4_plan in-game test pass, session 6 line).


### 2026-10-15 s7: bee hive hint, fish pop-in, town rating, fish run scare, changelog audit

- Bee hive hint (Hidden Bug Hints): `bIT_pc_bee_hint_draw` (bg_item_common.c_inc, called after the drop draws in
  bg_item_common_draw; all 4 seasonal bg_items) draws HONEYCOMB per drawn bee tree at its draw matrix translation +
  (-37.5, 65, -17.5) = vanilla left drop spot (fruit_set pos_part_honey_comb) but behind the leaves (user: leaves are
  see-through, no on-top). Skips units with next_add_cnt 256. Trees are 3D models, not billboards (I first agreed
  they were; corrected).
- Borderless fish pop-in: `aSOG_pc_drop_near_player` filters aSOG_gyoei_set_gyoei_data's candidate list (5 tiles),
  borderless only (mPlib_IsWadeDisabled early return; verified vanilla path unchanged for bugs and fish). All
  candidates near = no fish that entry (user fine: enter from another side).
- Fish spawn research (research/town_rating_spawns.md): size doesn't matter; giant catfish = river lake acre only,
  Jun-Aug, not 9am-4pm. I first said a town might lack the lake: wrong, town gen loops until the lake is placed.
  Town rating env rate 0.5/0.75/0.875/1.0 applies to bugs and fish.
- Town rating on Bugs/Fish pages: `pc_ap_critter_menu_rating`, "Acre Score: N" bottom left, "Town Rating: R (P%)"
  bottom right, gray scale 0.5 at y 229 (arithmetic: clear of the list's "..." 212-228, not seen). l_good_block_num
  un-static'd (m_field_assessment.c). PC_AP_CRITTER_MENU_RIGHT 306 (main.h clashes with the test's main).
- Easier Critter Catch: running no longer scares fish (`pc_ap_qol_fish_run_scare`, aGTT/aGKK_player_near); tools,
  bobber landing, hooked-fish thrash, balls, early reel stay vanilla (user's choice over halving distances).
- No Weeds default on (apworld DefaultOnToggle, slot_data missing = 1, offline_example 1).
- Mosquito low spawn / stuck in banks: vanilla, left as is (research/mosquito_underground.md, code reading only).
- Changelog audit vs all 56 branch commits: added seed-change refuse, save + AP data committed together, Text Client
  setup note + SDL2 licence; fixed "Beach Item Chance" name and "dynamic critter spawns" wording.
- Verified: builds warning-free, full run.sh + apworld seeds pass, critter menu / qol tests extended. NOT run in
  game: all of the above (v4_plan in-game list, 2026-10-15 session 2 line).


### 2026-10-15 s8: research sweep (subagents, code reading only)

- New research docs: store_tiers, museum_pass, area_access, event_items, friendship, deathlink, island,
  shop_never_sells_out, villager_yaml_keys; other_roms.md PAL follow-up (+ tools/pal_probe texdiff/texmatch/locate/
  codes/events; *.pkl caches gitignored). spheres_defaults.md rerun (sphere_report.py: "<X> Loan n" kind fix).
- Linked from v5_plan.md (sweep table at the top), v3_plan.md, v4_plan.md. Corrected v5 PAL note: no NES games
  missing on PAL. Nothing decided or built; none of it verified in game.


### 2026-10-15/16 s9: 0.4 play-test fixes, sound test, start reference sheet

- Ideas into v5_plan: fossils dug up as AP items (shell look), bell bags as useful items, cosmetic randomization,
  Nook "waiting on a permit". Defaults on: Easier Critter Catch, Turnips Never Spoil (apworld DefaultOnToggle, DLL
  fallback 1, offline_example 1; turnips changes default-seed logic: ant needs October with Timesanity).
- User's 0.4 seed test results logged in v4_plan (many items confirmed). Corrected my "train visitors come" note: the
  HRA gate (m_train_control.c:271) is only the passing train.
- Hidden Bug Hints: mole cricket clod was under the ground (hidden cricket stays at spawn y = 0, no gravity/bg check
  in aIKR_hide_init) -> clod at mCoBG_GetBgY_OnlyCenter_FromWpos2; clods every 75 frames (PC_AP_QOL_CLOD_PERIOD).
  Money rock sparkle (bIT_pc_money_rock_hint in bg_item_common_move, MAKE_HEM_KIRA every 60 frames). Bee hive now
  80%, z 7.5 (vanilla drop z +17.5; I never said "middle", corrected the user's recollection). Hive vanishing with
  borderless: hints read draw_table bx/bz, which vanilla never reads nor updates on `flags & 1` refreshes -> pair
  item_table.block_info_tbl[i] with draw_table[_139F4[i]] (found from the user's repro pattern; not run in game).
- Short Shop Talk: follow-up offer drops "That's <item>." (one-shot pc_ap_qol_set/take_shop_follow_up, 4249 patch);
  tool + signboard tutorials skipped (next 5-8, 0xa -> 0, same follow-up action).
- Tracker Bugs/Fish sent / open / total (pc_ap_museumsanity_critter_available): open = pass held + catchable in an
  owned month x slot (pc_ap_*_data, Timesanity), weather/special cases ignored. Display only.
- Drag marking: NA_SE_PAGE_OKURI once per hold at 30 frames (user picked it in the sound test).
- Easier Critter Catch: bees chase at 0.5 speed (pc_ap_qol_bee_speed_scale in aBEE_fly_move_common); sting distance
  kept on purpose (players practise swing distance); sting delay considered and dropped.
- Title menu: 1 s title_timer dropped (PC_ENHANCEMENTS), menu fades in 200 ms, no input until done (pc_menu_fade).
- `--sound-test`: PC game state like the model viewer (dlftbl 11), tabs Songs / Loops / Effects, effect status via
  Na_PcTrgStatus (trigger slots + sub-port 5) and Na_PcBooted; SE sequence starts via sAdo_SceneMode(1). Blank
  window = no viewport outside scenes (fixed with a full-screen Vp). Names generated (gen_sound_names.py).
  research/sound_test.md.
- start_ref tool -> pc/res/start_reference.png (passport faces, 16 starting shirts, airmail letter rebuilt without
  stamp/lines, game font). gcrom.py merged into gc_disc.py (user: one shared ROM library). research/start_reference.md.
- TODOs added: offline json vs ap_settings.ini confusion; bee hive probe (if the fix doesn't hold); fg-item hint walk
  helper on a third copy.
- Verified: warning-free builds, full run.sh after each C change, sound test effects via a log probe, sheets viewed.
  NOT run in game by me: everything else; user confirmed clods, shop follow-up, bees, critter catch, hives (pre-fix),
  title fade, drag sound, sound test.


### 2026-10-16: game_info_en.md example yamls

- docs/game_info_en.md "Example options": both yamls had valid keys but outdated intent (Catalogsanity/Favors/
  Shellsanity defaults on). Museum example: catalogsanity/timesanity off, favor_pools 0, bug_checks both, Shellsanity
  kept (only start-reachable check). House example: catalogsanity off, favor_pools 0, shellsanity 0.
- Found: museum-only with shellsanity 0 fails "No check can be done at the start" even with starting_tool random
  (default progressive bug/fish/fossil availability gates everything); works with all three availability = all.
  The OptionError text ("or add a Starting Tool") is misleading in that case; offered to reword, not done.
- Verified: both doc yamls generate (one seed each, --skip_output).


### 2026-10-16: docs restructure + per-feature apworld

- Docs: v3_plan / v4_plan archived (`archive/`), their open items moved into the one working doc, now [`plan.md`](../todo.md)
  (fixed name, no more renames per version). README states the doc roles. Project-state memory deleted (it
  duplicated the docs); wrapup skill no longer writes session status to memory.
- Apworld split per feature (user asked while away; decisions to review in plan.md "Per-feature apworld"): one file per
  option-named feature (setup / locations / items / precollected / classify / rules / slot_data / ITEMS / LOCATIONS),
  world.py 683 -> 305 lines, only stage calls. items.py -> game_items.py (generated) + AP items in features;
  villagers.py -> villager_data.py; museum.py / locations.py / catalog.py dissolved into features. Rule helpers in
  timesanity.py. add_rule everywhere.
- New `ignore/tests/apworld/snapshot.py` (placements, classifications, spheres, slot_data, reachability under random
  item subsets). Before/after: identical on 31 yamls x 4 seeds. check_apworld_sync.py now runs in the AP venv.
- Verified: snapshot identical, tests/apworld/run.sh green, sync check green, Generate.py run, pyflakes clean.
  NOT tested: item links, plando, the built .apworld zip.
- Wrapup: memory updated (design-preferences: self-contained features; unit-tests: sync check in AP venv + snapshot.py).
  This session's 5 ignore/ commits (4d6e4b0..4f12172) went out under the user's name with a trailer instead of the
  Claude env vars; left as is (no history rewrites), noted in the ignore-git-repo memory.


### 2026-10-16: start-reachability error text

- world.py set_rules OptionError reworded: museum checks at the start need Availability All (+ Starting Tool with
  Tools in Pool); loan checks at a Morning start need Shops Always Open. Was misleading ("add a Starting Tool")
  when progressive availability gated everything.
- Verified: tests/apworld/run.sh (206 OK, incl. UT regen + AP general suite), run_ut_real.sh 0 failed.


### 2026-10-16: research sweep 2 (subagents, code reading only)

- New docs: bell_bags, nook_permit_line, fossil_ap_items, chess_goal, cosmetic_randomization, painting_checks; rows
  added to plan.md's sweep table. Chess goal + Area access drop (covered by bug/fish passes) recorded in plan.md.
- Correction: museum.md Q10 said digs fly onto the ground; a dig goes straight to the pockets (noted inline).
- Nothing decided or built; none verified in game. Decomp hooks proposed (need approval): dig-time fossil swap
  (Get_scoop), BGM remap (audio.c), Redd stock bias (init_sp_broker).


### 2026-10-16: PAL languages research (3 subagents) + plan notes

- New docs: pal_boot.md (disc remap via one pc_load_asset hook, shipped offset tables, per-language audio tables,
  AU nearly free), pal_text.md (all 225 PAL codes map to US; PAL English converts byte-identical for 14988/16273;
  names tables align 1:1; font needs PAL atlas; grammar option d), pal_port_text.md (~250-280 own strings;
  pc_menu_fixtext drops bytes >= 128; loan-amount patches fail on PAL "19.800"). Probes in tools/pal_probe/.
- other_roms.md: header links + corrections (65 -> 225 codes, no per-item name mapping).
- plan.md: logic breaking idea (players asked).
- Nothing built; effort numbers are guesses.


#### Wrapup

- Prior-research check: bell_bags.md / cosmetic_randomization.md overlapped items_and_shop.md:100 (bag ids) and
  house_and_text.md (roof colour flow) without citing them; cross-links added. Nothing else lost.
- Commit identity slipped again: 11 ignore/ commits 58a2bd9..1773810 (3 by subagents) under the user's name, no
  rewrite. Memory ignore-git-repo + save-research updated (subagents: don't commit / cite prior research).
- Outer repo: world.py start-reachability message edit uncommitted (user's), along with the apworld split.


### 2026-10-16: options regrouping, museum items only with the goal, todos, Shop Never Sells Out

- Option groups: new "Goal" (Goal + museum/catalog goal percents), "Matters of Money" (5 loan amounts + Filler Bells
  %, they apply without Loansanity), "Favorsanity" and "Shellsanity" groups above Loansanity. Naming rule
  `<goal>_goal_<thing>` (comment in world.py).
- Favorsanity: new DefaultOnToggle `favorsanity`, Favor Pools min 1. Shellsanity: now a toggle + new
  `beach_checks_per_month` (1-20). slot_data now mirrors the options 1:1; ap_slotdata.cpp computes
  `sd->favorsanity` (pools x per, 0 off) and `sd->beach_per_month`, so pc/ code is unchanged. A first version kept
  slot_data and needed UT special cases (UT_NOT_OPTIONS + override in favor_pools.setup); replaced on user's ask.
- Museumsanity without the Museum goal: no "Museum: X" items (museumsanity.py), vanilla display/Blathers/mail
  (pc_ap_museumsanity owns_display/items, facade hooks), pc_ap_tick sends the donate check of everything on display
  (pc_ap_museumsanity_next_donated; covers disconnected/other-player donations), tracker museum line only with goal.
  sync no longer wipes vanilla donations (was the main risk).
- Todos: ap_log.h comment typos; reconnect error/disconnect logged once per outage at WARN (g_ap_outage_logged);
  pc_ap_museumsanity_slot_of fish `<`; offline json readme + setup_en.md on settings seeding (readme was wrong for
  shops_always_open/turnips_never_spoil); example yamls -> docs/example_yamls/ (linked from game_info_en.md, run by
  check_spheres/check_ut); item_gen: dropped "Bells (1000)", ROM path fixed, output == game_items.py.
- Shop Never Sells Out (QoL, off): hook in aSD_ReportGoodsSales after mSP_PlusSales (decomp, approved), grab bags
  limited, candy infinite, clothes -> naked2cloth_proc (try-on leaves the mannequin naked; research follow-up).
  Full Short Shop Talk plumbing (option, slot_data, DLL, Settings > AP "Never sells out", offline json, qol test).
- Fixed older bug: tests/run.sh is sh but sourced bash-only ap_env.sh (check_apworld_sync always failed); bash -c.
- Verified: unit tests, apworld run.sh (spheres, UT regen, AP general), warning-free build, every step.
  NOT verified: anything in game (museum without goal, shop never sells out, mannequin), ap_rig (live server).
- User committed the outer repo along the way (485c500f..552c8fc7); Shop Never Sells Out files uncommitted.


### 2026-10-16 (evening): Extra Bells, permit line, shovel bugs, Furniture/Chess Set goals

- Extra Bells: option `extra_bells` (x10k, 0-100, Matters of Money); `extra_bells.py` (bags 30k at 1/4 while >= 30k
  left, else 10k; takes filler slots before Bell Credits; too few slots = best fit, can leave no credits). Filler
  Bells Percent renamed Loan Credit Percent (`loan_credit_percent`). Client `pc_ap_money.c` (mailed counter in
  received order, "<player>\nsent you some Bells!"), mailed last in the tick. Bag ids = game items, no slot_data.
- Tool letter "<player>\nfound your\n<tool>!" built, then user stashed it (Bells verb differs); ignore/ test+changelog
  reverted (8fac877).
- Nook permit line: 4241 swapped in `pc_ap_msg_patch` when `pc_ap_house_permit_pending()` (offer conditions of
  aNSC_start_wait minus the AP gate); research draft text; sale greeting wins; no decomp edit.
- Logic fix: Mole Cricket / Pill Bug need the shovel with Tools in Pool (`tools_in_pool.SHOVEL_BUGS`; shovel
  progression when bug checks exist).
- Furniture Set / Chess Set goals (research [`research/furniture_set_goal.md`](../research/20261016_furniture-set-goal.md) via subagent, then built):
  `furniture_sets.py` (11 base series + chess, option `furniture_set` random), goal rule pieces + 2nd Progressive
  House + shop slot; Catalogsanity `eligible(excluded)` / reduced max. DLL `AP_GOAL_FURNITURE_SET/CHESS_SET`,
  `furniture_set_items`. Client `pc_ap_furniture.c` (blocked = goal piece not received, mailing, house scan all
  floors + table tops, rotation masked, basement). Blocking: `pc_ap_ftr_count_select` in m_shop.c vanilla count,
  unowned-picker loops (both TARGET_PC decomp hooks), catalogsanity kind/wisp candidate, item_allowed, Wisp gate.
  Piece ids found only in ftr_listA/B/C/Event/Lottery (scan). WorldClass default `goal_pieces = ()` (AP item-link
  test crashed without it).
- Correction: research agent + I verified chess pieces ARE catalog-orderable in vanilla (Event/Lottery lists are
  priced, m_catalog_ovl.c:345); users had said otherwise: unverified in game.
- Verified: full C suite, apworld run.sh (spheres, UT, AP general), sync checks (sets vs mMkRm_ftr_info, chess table),
  warning-free build. NOT verified: anything in game (bag/furniture letters, permit text fit, blocking, goal scan).
- Slips: test_pc_ap_mail broke from the permit change (ran only 2 test files; fixed later); 7 ignore/ commits under
  the user's name + one amend (memory updated).


## Sources

- `docs/CHANGELOG.md` for the player-facing release notes.

- `records/research/` for the detailed game/AP research behind these changes.


---
_Compiled from the legacy notes repository during the 2026-12-11 migration. Session text preserved; links adapted._

## Historical player-facing notes

_Migrated verbatim from the legacy `CHANGELOG_0.4_ordered.md`; kept here because it is an alternative, player-ordered view of this release._

# 0.4.0 changes, most important first (temporary, player perspective)

## Breaking

- 0.3 seeds and yamls don't carry over. Renamed / split options: `fossil_spawns` -> Fossil Availability + Fossil
  Odds, `favorsanity` -> Favor Pools x Favors per Pool, `critter_spawns` -> `critter_odds`.
- New defaults: Fossil / Fish / Bug Availability Progressive (8 + 5 + 5 new items), Shellsanity 3, Critter Odds
  Dynamic, loans 15k / 45k / 30k / 60k / 80k (were 10k / 30k / 20k / 40k / 50k), Filler Bells Percent 70 (was 80).

## Big new features

- Fish Availability (Progressive by default, needs Museumsanity fish checks): a fish only spawns once you have
  one of its items: Small / Medium / Large River Fish (by shadow size), Pond Fish (ponds and the river lake's own
  fish) or Sea Fish. The fishing tourney needs the river items for its basses. Fish page groups fish by item.
- Bug Availability (Progressive by default, needs Museumsanity bug checks): Tree Bugs, Beetles, Flower Bugs, Ground
  Bugs, Flying Bugs. No bee trees until Tree Bugs. Bugs page groups bugs by item. Island unchanged.
- Fossil Spawns split into Fossil Availability (All / Season Locked / Progressive, default) and Fossil Odds
  (Vanilla / Normalized / Dynamic, default). Progressive: one item per dinosaur series ("T-rex Fossils", ...) plus
  "Single Fossils"; nothing buried until you have one. Needs Fossil Checks (otherwise and offline: All).
- Shellsanity (checks per month, 0-20, default 3): AP items wash up on the town beach in place of shells (20% per
  shell by default); picking one up sends that month's check. New Shells pause page.
- Favorsanity in pools: Favor Pools (default 5) x Favors per Pool (default 3). Each Progressive Favor Pool opens
  the next pool; favors done while every open pool is full are banked and sent when the next opens.
- Settings > AP tab (once a town is loaded): change QoL options, Normalized Time Travel, Critter / Fossil Odds,
  New Item Chance and Shellsanity Item Chance in game. The yaml only sets their starting values
  (`ap_settings.ini` in the save folder wins after). Shops Always Open and Turnips Never Spoil affect logic, so
  they moved to the main options and stay fixed.
- Catalogsanity: no pool is open at the start; each Progressive Catalog Pool opens the next (put one in
  start_inventory to start with pool 1). Catalog checks can't be the only checks.

## New QoL options

- Easier Critter Catch (on by default): +1 s to press A after a bite, bugs notice you half as fast, running
  doesn't scare fish, bees chase at half speed.
- Hidden Bug Hints (on by default): dirt clods over mole crickets and pill bug rocks, bagworm/spider trees wiggle,
  hives visible in bee trees, the money rock sparkles. Only near you.
- Coconuts Wash Up (on by default): ~2% of town beach shells are coconuts.
- No Fishing Trash (on by default): no cans, boots or tires.
- Skip HRA Talk (on by default): Nook never stops you to talk about the Happy Room Academy.
- Short Shop Talk (off by default): Nook skips the sales talk, tool/signboard tutorials and raffle ticket talk.
- No Weeds, Easier Critter Catch and Turnips Never Spoil are now on by default.
- Pause menu Save (same places as Date & Time): saves and reloads, then shows "Game saved".

## Smaller gameplay changes

- Normalized Time Travel: no "long time no see" after a date jump; Nook's renovation countdown counts a jump as
  one day (going back no longer restarts it).
- Fish x Dynamic Critter Odds: fish you can't catch yet no longer get the "wanted" boost.
- Borderless acres: no bugs or fish spawn within 5 tiles of you.
- Bell Credits: with few filler Bells, Large (then Modest) credits are left out so a Small one is worth at least
  100 Bells where possible; never 0 Bells. Filler Bells Percent minimum is 1.
- Menus: hold X after marking and move to mark/unmark every slot you pass (page-turn sound when ready).
- Instant fossils: the dig check is sent when "You got" shows, not when the shovel starts.
- Offline mode: options missing from the json use the apworld defaults.

## Tracker and pause menu

- Tracker Fossils / Bugs / Fish lines: sent / open / total checks with Progressive (sent checks, not received
  items, otherwise). Favors line: sent / open / total.
- Bugs / Fish pages: acre score and town rating with spawn rate in the bottom corners; "caught" is now "found".
- Shells page: Timesanity-locked months show "(Locked)".
- Pause menu cursor stays put when Catalog/Shells appear; "No" on Quit returns to Quit Game.

## Fixes

- Player name: an empty name with a non-ASCII slot name broke every check; now "-".
- Normalized Time Travel could write an invalid move-out date into the save.
- Saves: town and `ap_state.ini` save together (with matching backups); a leftover `ap_state.ini` no longer
  carries into a new town.
- Client refuses to connect if the server has a different seed under the same slot name.
- Unreadable slot_data (e.g. mismatched apworld) shows an error instead of sitting on CONNECTED.
- Generation: item links no longer crash it; options with no possible first check give a clear error, not a
  FillError.
- Empty `offline=` in ap_config.ini shows the malformed-config error.

## Polish

- Title menu shows about a second sooner and fades in.
- Toasts fade in/out and slide up; overlay boxes have rounded corners.
- New hand-drawn AP shell texture.

## Docs

- Setup guide: use the Archipelago Text Client alongside the game for messages, chat and `!hint`.
- Game info: faces / starting shirts picture.
- Licences for glad, fixNES and SDL2 shipped in `licenses/`.
