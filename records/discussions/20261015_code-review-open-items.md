# Code review 2026-10-15 (b0.3.1 @ c092dec, version 0.4.0)

Scope: all `pc/src/pc_ap_*`, every `TARGET_PC` AP hook in `src/`, the DLL (`apclient/`), the apworld,
and the PC-port files we keep touching (`pc_m_card`, `pc_pause_menu`, `pc_settings_menu`, `pc_dirs`,
`pc_menu_*`, `pc_spantext`, `pc_text_draw`, `pc_main`). Facade, modules and hooks reviewed by me; DLL,
apworld and the port files by three subagents, with their main claims re-checked by me (noted per item).
Nothing here is fixed yet: numbered for going through together.

State when reviewed: full `ignore/claude/tests/run.sh` passes (C tests, sync check, 27 sphere yamls, UT regen,
AP general suite), `ap_rig.sh` passes, clean `--clean` build is warning-free.

Labels: **[verified]** = reproduced or traced in code by me; **[read]** = from reading only, not run;
**[guess]** = plausible, unconfirmed.

---

## Status (2026-10-15, end of session 4)
- Fixed: A1-A8, A9.1-3, A9.7, B1, B3. Left (decided): A9.4-6, B2. All A/B done.
- Outer repo: everything committed by the user except B3 (pc_ap_critter_menu.c label), uncommitted at the end.
- Open, next: C1-C10 (cleanups; C4's A8 half is done: the commit step is shared, the 4 duplicated path builds
  remain), D (confirm "leave").
- How we've worked through it: one item at a time, I recommend, user decides, then fix + test + mark FIXED here,
  CHANGELOG for player-facing ones, history entry, commit ignore/.

## A. Bugs

### A1. apworld: valid-looking options give a FillError instead of an OptionError [verified] -- FIXED 2026-10-15
Fixed: generic start-reachability check at the end of `set_rules` (replaced the catalog-only one);
`check_spheres.py` `NO_START_CHECKS` holds the three option sets that must raise it.

`world.py:339-348`. The only "is anything reachable at the start" guard is the catalog-only case. Two
repros (scratch yamls, `ignore/claude/tests/apworld/run.sh`, 3 seeds each, all FillError):
- Loansanity off, Favor Pools 0, Shellsanity 0, Catalogsanity on, Museumsanity on, Tools in Pool on,
  Starting Tool none: every museum check needs a tool, catalog needs a pool item -> empty sphere 1.
- Timesanity on, Starting Time morning, Shops Always Open off, Favor Pools 0, Shellsanity 0, museum off,
  Catalogsanity on: every loan/catalog check needs shop hours.

Fix: one generic check after `set_rules` (state from precollected items; `OptionError` if no own location
is reachable), replacing the catalog-only special case. Add both yamls to `apworld/yamls/` as
expected-OptionError cases.

### A2. DLL: an exception while parsing slot_data leaves the client stuck on "CONNECTED" [read] -- FIXED 2026-10-15
Fixed: try/catch around `ap_slotdata_fill` before CONNECTED/connect_once are set; failure = SLOTREFUSED
"Bad slot_data (client/apworld mismatch?)", exception text in the AP log, slot_data reset. Failure path not run.

`ap_archipelago.cpp:283` -> `ap_slotdata_fill`. `json::value(key, def)` throws if the key exists with
another type (e.g. after an apworld type change). apclientpp catches it in `onmessage`
(`apclient.hpp:1672`) and only prints it (stdout = NUL without `--verbose`). By then `state = CONNECTED`
and `connect_once` are set, but `roomplayer` never gets set: overlay says CONNECTED, Start stays blocked
forever, nothing in the AP log. Offline mode already wraps the same call in try/catch.
Fix: try/catch around the fill, set a refuse reason ("bad slot_data: ..."), log it. Optional: fill
slot_data only on the first connect (fixed per seed, the room check guarantees the same seed).

### A3. DLL: a seed change is detected only after queued checks went to the new room [verified in apclientpp] -- FIXED 2026-10-15
Fixed: seed compared in the room_info handler, no `ConnectSlot` on a mismatch (team/player check stays in
slot_connected). Rig phase 3 covers it (fails with the check disabled).

`ap_archipelago.cpp:267`. Checks sent while disconnected sit in apclientpp's `_checkQueue`; on Connected
it flushes the queue (`apclient.hpp:1500`) *before* calling our slot_connected handler (`:1528`), where we
compare the seed. Rare (server restarted with a new seed under the same slot name while you play), but
then old-seed checks land in the new room. Fix: compare `RoomInfo` seed in the room_info handler (apclientpp
sets `_seed` there) and don't call `ConnectSlot` on a mismatch. Also makes the `g_ap_room_changed` guards in
the items/print handlers unnecessary.

### A4. DLL: Shellsanity defaults to ON when the key is missing [read] -- FIXED 2026-10-15
Fixed: default 0; comment now says offline-relevant keys follow the apworld, AP-only ones default off.

`ap_slotdata.cpp:181`: `slot_data.value("shellsanity", 3)`. Every other AP-only option defaults to off
("missing key = safe", v4_plan). An older seed without the key would wash up AP shells and send locations
the server doesn't have. Fix: default 0. (Same file: the comment "Defaults match the apworld's option
defaults" is only true for some keys; reword.)

### A5. apworld: Small Bell Credit can be worth 0 Bells [verified] -- FIXED 2026-10-15
Fixed (user's design): create_items drops the largest tier while an estimated Small credit is under 100
(`bell_credit_tiers`, `filler_tiers` for get_filler_item_name); amounts round to 100 only at 100+, else exact
(min 1); Filler Bells Percent min 1. Sphere checks: no credit worth 0, no dropped tier placed (yamls
filler_low, filler_min_many).

`world.py:557` rounds each tier to 100. Measured: default options + Filler Bells 5% -> Small 0, Modest 100,
Large 400; Shellsanity 20 + 100 favors + Filler 10% -> Small 0. Client then applies 0 (no toast, nothing).
Fix: `max(BELLS_ROUND, ...)` per tier when the percent is above 0.

### A6. apworld: empty player name possible [verified in code] -- FIXED 2026-10-15
Worse than cosmetic: `mPr_CheckCmpPlayerName` is FALSE for an all-space name, so `pc_ap_accepting` (owner ID
vs player ID) never passes. Fixed: apworld `DEFAULT_PLAYER_NAME = "-"` (user's pick; CHAR_DASH 45 in the
font), client falls back to "-" too when the converted name is blank (`pc_ap_newgame_identity`).

`world.py:262`: `clamp_name(player_name) or clamp_name(slot name)`. A slot name with no printable ASCII
(e.g. Japanese) gives `""`; the client only falls back when the key is missing, so the character's name
is blank. Town name and letter sender have defaults; player name doesn't. Fix: `or DEFAULT_PLAYER_NAME`.

### A7. Pause menu can probably crash in boot scenes [guess, same cause as an earlier fix] -- FIXED 2026-10-15
Fixed: shared `pc_menu_set_font_matrix` (pc_menu_util) for overlay + pause menu, no CPU stack. Correction:
trademark does have a stack (`m_trademark.c:327`); the window is first/second_game and between scenes. Not run.

`pc_pause_menu.c:374` calls `mFont_SetMatrix` -> `Matrix_push()`, the call our overlay avoids because the
CPU matrix stack is NULL during boot (`apo_set_font_matrix`, CLAUDE.local.md gotcha).
`pc_pause_menu_toggle` only blocks the title menu and NES, so Esc on the Nintendo logo may open it. Upstream
code. Test: Esc on the logo. Fix: move `apo_set_font_matrix` into `pc_menu_util` and use it in both.

### A8. Sidecar backups can pair with the wrong GCI backup [read] -- FIXED 2026-10-15
Fixed: rotation moved to `pc_dirs.c` (`pc_save_rotate_backups`, `PC_SAVE_MAX_BACKUPS` in pc_dirs.h) with
`pc_save_commit(tmp, path, side_tmp, side_path)`; the GCI writer writes the sidecar temp first (fail = whole
save fails, nothing rotated), then commits both. Tested in test_pc_dirs (rotation, both failure paths; removing
the sidecar restore fails 3 checks). Not built for Linux, not run in game.

`pc_m_card.c:426-449`. Normal path is right. Two rare paths aren't:
- tmp -> main rename fails: recovery moves GCI `.bak1` back to main, but the sidecar chain was never
  rotated, so GCI `.bakN` now pairs with sidecar `.bak(N-1)`.
- `pc_ap_save` fails after its rotation: main sidecar missing -> next load = zeroed AP state (credits
  re-applied, `letter_pending`/`mailed`/`done` lost).
Fix: one "commit home save" step that rotates both, then writes both, and undoes both on failure (see C4).

### A9. Smaller ones
- FIXED 2026-10-15 (load_config returns 1 for empty offline). **DLL `offline=` with an empty value** connects to host "" instead of the "malformed config" box
  (`ap_archipelago.cpp:153`, then `offline[0]` check at `:259`) [read].
- FIXED 2026-10-15 (`pc_ap_load(NULL)` when no GCI loaded; `pc_ap_state_read` NULL guard). **Stale sidecar on a new town**: `mCD_LoadLand` loads the main sidecar even when no GCI loaded
  (`pc_m_card.c:897-905`). Only bites if someone deletes the GCI but not `ap_state.ini`. Fix:
  `pc_ap_load(NULL)` when nothing loaded [read].
- FIXED 2026-10-15 (`main_find`: main_update keeps the selected item, Quit "No" returns to Quit). **Pause cursor jumps**: `main_sel` is an index into the rebuilt `main_items`, so Catalog/Shells
  appearing while paused (title, before connect) moves the cursor; "No" on Quit resets it to Resume
  (`pc_pause_menu.c:69`, `:203`) [read].
- LEAVE 2026-10-15 (by design: the AP tab uses that line for help; no AP setting needs a restart). **AP tab hides the restart banner** (`pc_settings_menu.c:1001` returns before it) [verified in code].
- LEAVE 2026-10-15 (the line only helps find the folder; 32 chars is enough). **Session ID line vs folder**: overlay prints `%.32s` of the seed, the folder uses the full sanitized
  seed (offline seeds only) [read].
- LEAVE 2026-10-15 (known mismatch, kept on purpose: in-game value only affects the player's own save). **Settings > AP lets New Item Chance go to 1-4%** (`PC_AP_SET_PERCENT_MIN` 1) while the apworld range
  is 5-100. Harmless; either clamp per setting or accept [verified in code].
- FIXED 2026-10-15 (comment reworded: rolls must be replaced from slot_data). **apworld Universal Tracker comment** "rolls still happen so self.random advances the same way"
  (`world.py:194`) is false for `random_tool` and a restored `town_day`; harmless today because every
  later random result is overwritten from slot_data, but it will silently break a future roll [read].

### Checked, no bug found (the QoL update)
No functional bug found in: No Weeds (clear_grass is reset at the end of each renewal, so turning it off
works), Turnips Never Spoil + the stashed spoil decision, No Falling Stalks (roll scaled into A+B, types
A/B/C order checked), Easier Critter Catch hooks, Skip HRA Talk, Coconuts, cockroaches, Villagers
Stay/Awake, settings init/load/clamp/step/push, `pc_ap_settings_open` ordering vs `pc_ap_init`,
normalized time travel (`shift_force_remove`/`shift_renewal`/`shift_memories`, saved-event flag read
from `event_save_data` is kept in sync by `mEv_EventON/OFF`), Shellsanity cap (shells are written one by
one, so the on-beach count is current), beach pickup with full pockets (exchange suppressed),
fish lock, the reload state machine, the instant-fossil delayed send.

---

## B. Design questions (not bugs, want your call)

### B1. Fish Availability x dynamic odds: rivers get emptier as you progress -- FIXED 2026-10-15
Fixed (b): `pc_ap_museumsanity_fish_unwant_locked` clears wanted for a species with no open row in the list
(town only), before the odds. Mixed species (one open row) keep the boost on all rows. Test in test_fish_passes.
Decision 3 keeps a locked row's weight (that roll spawns nothing). With Critter Odds Dynamic, locked fish
are still "wanted" (unsent checks) so they keep the x4 share, while caught open fish drop to x1. Late in a
pass, most of a river's weight sits on locked rows -> mostly empty rolls. Options: (a) leave it,
(b) treat locked fish as not wanted for the boost (one line in `pc_ap_fish_spawns`). I'd do (b). [read,
not measured]

### B2. Favors under Timesanity have no time rule (from the apworld agent) [guess] -- LEAVE 2026-10-15
Research: [`research/villager_sleep.md`](../research/20261015_villager-sleep.md). Best hour of any one slot has 4-6 of 6 personalities awake; in-game toggle exists.
With only Morning or Night owned and Villagers Never Sleep off, few villagers may be awake for favors.
Worth checking against the sleep schedules before deciding if logic needs it.

### B3. Fish page "x / y caught" counts donated too -- FIXED 2026-10-15 (label "x / y found", both critter pages)
Status counts any "has it" source, label says caught. Rename to "x / y" or "found"?

---

## C. Maintainability / design

Ordered by value for effort. Each says whether I think it's worth it.

### C1. Settings > AP has two writers for the same module fields (worth it, small) -- LEAVE 2026-10-17 (init gives a valid default, push is the explicit override; DLL untouched)
Modules' `_init` copy `normalized`, `critter_odds`, `fossil_odds`, `new_item_chance`, `chance` from
slot_data, then `pc_ap_settings_push` overwrites them right after. Drop them from the module inits so the
push is the only writer (the field comments already say "Settings > AP"). Tests that set them through
init would set them directly instead.

### C2. Split the Date & Time reload out of the facade (worth it, small)
`pc_ap_logic.c` is 1133 lines; ~45 of the ~100 public functions are one-line forwarders, which is the
agreed pattern and fine. The one chunk that is its own thing is the request + reload state machine
(`pc_ap_request`, `pc_ap_reload`, `pc_ap_request_tick`, `pc_ap_time_reload_*`, ~200 lines). It only needs
`pc_ap_time_set_date` and the overlay. A `pc_ap_reload.{h,c}` module with its own struct (in `g_ap`) makes
the facade read as "hooks + tick". Also: the comments at `pc_ap_logic.c:75-90` are shuffled (the
"All AP game state" comment sits above the reload enum, the reload comment above `pc_ap_request`).
Not worth it: splitting `pc_ap_logic.h` per area, or dropping `g_ap` for per-module statics.

### C3. One "slot_data range check" place (worth it, small) -- FIXED 2026-10-17 (read_int / read_bool in ap_slotdata.cpp; newgame sentinel checks kept; test_ap_slotdata)
DLL uses `% n` for some keys (negative stays negative, out of range maps to some other valid value),
clamps others, leaves some unchecked (`starting_shirt`, `train_station`, `favorsanity`, goal counts); the
exe re-checks a few (`pc_ap_newgame.c:52-64`). Suggest `read_int(json, key, def, min, max)` (out of range
-> default + log) in `ap_slotdata.cpp`, then drop the exe-side re-checks.

### C4. Home save plumbing in pc_m_card.c -- FIXED 2026-10-17 (pc_save_write_home / _card_b, explicit with_ap_state instead of the strcmp; card B buffer sizes kept: scanned path can be long)
Four copies of "build gci path + tmp path + `pc_save_write_gci_to`" (`:825`, `:859`, `:931`, `:1128`),
and the sidecar save is triggered by `strcmp(gci_path, l_card_b_gci_path)` inside the generic writer. A
`pc_save_write_home()` that writes the GCI and then the sidecar (rotating both together) removes the
strcmp and is the natural place to fix A8. ~40 lines. Mixed buffer sizes (`PC_PATHSIZE + 256 + 8`) can
all be `PC_PATHSIZE`.

### C5. Pause menu page table (worth it only if more pages are coming)
Adding a page touches the page enum, item enum, `main_update`, `main_label`, `main_disabled`,
`main_activate` (+ its toast), the input if-chain and the draw if-chain. Four pages were added that way.
A static table `{label, visible(), enabled(), refuse_toast, enter(), input(), draw()}` would make a new
page one row; storing the selection as an item id fixes the cursor jump (A9). ~150-line rewrite. Skip
if the page list is final.

### C6. pc_menu_draw_* should take ASCII (worth it, small) -- OPEN, user really wants to return to it (2026-10-17)
Re-checked 2026-10-17: medium, not small (~90 menu draw/width calls). Decisions: game-text callers (item/critter/ftr
names, `pc_menu_draw_star`) call `pc_text_draw` directly (Claude's pick, no `_raw` variant); a converting
`pc_menu_text_width` for ASCII widths (ftr "widest", critter rating); settings/pause text with / + ; # * [ then
renders correctly (visible change: check in game). Postponed until after the 0.4.1 seed test.
Callers must remember `pc_menu_fixtext` before `pc_menu_draw_*` (the AP pages do; settings/pause don't,
hence the help-text comment "no '/', '+', ';'"). Converting inside `pc_menu_draw_*` (local buffer) removes
~15 fixtext calls and that whole class of mistake. Keep `pc_text_draw` as the raw game-charset call for
item names and symbols.

### C7. apworld: count / name / build each feature once (worth it, medium)
`generate_early` counts per feature, `create_regions` names locations per feature, `create_items` builds
items per feature (with hand-made counts like `len(LOANS)-1`). Build `self.location_names` and
`self.pool_item_names` once in `generate_early`; the other two iterate them; the count check becomes a
length compare. Pairs well with A1's generic reachability check.

### C8. apworld: ~2,300 game items registered as AP items (worth asking) -- LEAVE 2026-10-17 (user: keep the full item list)
`items.py` puts every game item in `item_name_to_id`; only the 3 tools are ever created. It bloats the
datapackage and makes hints/start_inventory accept things like "DUMMY" or furniture (receiving one does
nothing in game). Catalog location names need the game names, the item table doesn't: split
`GAME_ITEM_NAMES` (for names) from the AP item table (tools + AP items). Changes item ids? No, ids stay;
only unused ones disappear. Needs a check that UT/old seeds don't reference them.

### C9. Smaller cleanups
Done 2026-10-17: dead comments (pc_ap_overlay.h, pc_card.c, pc_m_card.c defines), star glyph
(`pc_menu_draw_star`), museum id arrays (`pc_ap_museum_sent`), m_all_grow_ovl.c adjacent TARGET_PC blocks merged.
Also 2026-10-17: month names (`pc_ap_month_names` in pc_ap_timesanity.h, header-only), DLL getters return const
(DLL fills through `ap_slotdata_writable`). Already done by the apworld split: dead apworld code, shop-hours tuple.
Open: DLL unused exports / one export macro / items+senders struct, UT block (kept per feature on purpose),
option-range copies, name groups, item-name trim, pc_ap_shells, 320x240 (2 left),
pc_card_dir_set_root (used by test_pc_dirs only).
- DLL: return `const` pointers from `ap_getconfig/ap_getconnectstate/ap_getslotdata` (exe only reads);
  move `ap_slotdata_fill` (C++/json) out of the exe-facing header; `ap_slotdata_init` and `ap_log_get`
  are exported but unused by the exe; items + senders as one vector of structs; one export macro
  (`AP_API` vs `AP_LOG_API`).
- apworld: the shop-hours slot tuple appears 6 times as string literals (`world.py:432` ...) -> a
  constant + one helper; Universal Tracker overrides are spread over 7 `if ut ...` blocks -> one block at
  the end of `generate_early`; dead `AP_ITEM_NAME_TO_ID`/`SEASONS`/catalog `x\d+` branch;
  `LOAN_CHECKS_MAX`/`BEACH_PER_MONTH_MAX` copy option ranges (derive them); no item/location name groups
  ("Fish Passes", "Fossil Series", "Months", "Beach", ...) for hints.
- Month names are written out 5 times (time menu, critter menu, shell menu, shellsanity "Jan", overlay
  letters); item-name "copy + trim trailing spaces" twice (critter/catalog menus); star glyph
  `char star[2]` three times. One helper each in `pc_ap_strings` / `pc_menu_util`.
- `pc_ap_shells.c` (11 lines + header + test) could live in `pc_ap_qol` (it is a QoL toggle). Optional.
- `pc_ap_museumsanity_checked` and `pc_ap_museum_unsent` build the same id arrays; one helper.
- Screen size 320x240 defined three times (`_SPAN_WIDTH`, `_APO_WIDTH/_HEIGHT`, `SCREEN_WIDTH_F`).
- `pc_ap_overlay.h` has leftover chatter ("We MIGHT need this", commented-out include);
  `pc_dirs.c` `pc_card_dir_set_root` is dead; commented-out upstream defines in `pc_card.c:81`,
  `pc_m_card.c:51-58`.
- Two adjacent `#ifdef TARGET_PC` blocks around lost-and-found / dump in `m_all_grow_ovl.c:3158` could be one.

### C10. Test gaps
- `pc_ap_settings_open` / `pc_ap_settings_apply` (facade: file in the save root, slot_data first, file
  wins, push into modules) have no test; only the module (`pc_ap_settings.c`) does. One logic test: open
  with no file -> file written with slot_data values; edit file -> reopen -> values + module fields follow.
- `pc_ap_request_tick` refusal path (gate fails -> toast, request dropped) only indirectly.

---

## D. Not worth changing
- The facade forwarding style itself (C2 note).
- Settings menu AP tab structure (`ITEM_AP_FIRST + PC_AP_SET_*` is a clean hook). At most move the odds
  names / "Normalized" label and help strings next to the setting definitions.
- `g_ap_checks` in the DLL duplicates apclientpp's bookkeeping, but it covers sends made on a dead socket
  that isn't closed yet; keep it, just say so in the comment at `ap_archipelago.cpp:293`.
- Per-frame costs (museum sync, catalog checks, tracker) look small; not measured.
