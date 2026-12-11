# TODO

Current open work, decisions, built-but-unseen tests and parked ideas, migrated from the legacy
`plan.md`. Completed work is listed in [history.md](history.md); factual detail lives in [research/](research/).

- **Now:** 0.7.0, the GameCube / Dolphin version (0.6.0 released 2026-11-19).
- **Compat:** 0.5.0 is the last breaking version; 0.5.0+ yamls, seeds and saves keep working, saves stay loadable in
  vanilla/upstream (comments at `SLOT_DATA_VERSION` in `world.py` and `PC_AP_STATE_VERSION`; tests:
  [reference](../docs/reference.md) "Versions"). 1.0 may break 0.5.x (list at the end).
- Past plans: [v5](reports/20261031_v5-compatibility-and-features.md), [v6](reports/20261119_v6-sdl3-vulkan-and-bugfixes.md); the pre-cleanup plan with the full 0.7.0 log and
  finished sections: [snapshot 2026-11-20](reports/20261120_plan-snapshot-before-gc-cleanup.md). Release notes: [CHANGELOG](../docs/CHANGELOG.md).

## 0.7.0: GameCube / Dolphin
Branch `0.7.0`. Detail, decisions and stage logs: [gamecube_port](research/20261119_gamecube-port.md).

State (2026-11-20): phases 1-3, stage 7 (GC pause menu, Save / Date & Time, Settings) and gameplay batch 1 built;
`scripts/gc/gc_ap_e2e.py` PASS in Dolphin 2603a. Outer-repo changes since the user's last commit are uncommitted
(user reviews the batch). User playtest running: [checklist](research/20261120_gamecube-playtest.md).

Next:
- User retest: aplite GC client, disconnect from the server with the Checks tab open: no crash, tab refills on reconnect (fixed 2026-11-21).
- User retest on a fresh ISO (Dolphin / Wii): GC stereo no longer left/right swapped (rspsim interleave order fixed
  2026-11-29, [port_bugs](../docs/port_bugs.md)); also covers the earlier cicada report. PC: check a
  left/right sound once (PC code path unchanged, expected fine).
- User retest: banded dragonfly turns back at 10 units instead of escaping (Easier Critter Catch, 2026-11-29).
- User retest: pause Save in a new town (fixed 2026-11-20, needs a fresh patch / release build).
- User retest (2026-12-04): pause Date & Time / Save over the game's open Start menu. GC passes the Dolphin harness
  (`gc_pause_inv_check.py`); PC Esc over the open pockets not run yet.
- User retest on a fresh patch: AP beach shell / tree item pickup sends the check (fixed 2026-11-20 via
  `GAME_ENHANCEMENTS || AP_HOOKS`), and the shared QoL (bells to wallet, d-pad tools / menus / text, net/rod tree
  shaking, donation picker, indoor mail delete).
- Dolphin RC out to testers (2026-11-21): fix their reports first, before Nintendont / Swiss work (user may try
  a boot test meanwhile). User's own Dolphin test passed (drag select, fades, PC enhancements).
- Playtest feedback.
- Outdoor furniture on GC: later, not dropped (feasibility + open questions: [outdoor_furniture](research/20261024_outdoor-furniture.md#gamecube-feasibility-2026-11-22-claude-sizes-measured-rest-not-measured)). Warn testers: a PC save with placed furniture loses the list on GC.
- Packaging (patcher built 2026-11-20, [Shipping the patch](research/20261119_gamecube-port.md)): user reviews the GC / Wii
  section in `docs/setup_en.md` (Linux ptrace tip unverified); Swiss with the trimmed ISO. (Release runs, launcher
  GUI and Dolphin 2606a done by the user, 2026-11-23.)

Not seen on GC: client "Lost the game in Dolphin" line (in-game reset); no fishing trash / easier critters / short shop talk / bite sound (code-only, [verified rest](research/20261119_gamecube-port.md)); hook sites beyond the e2e (credit, Start gate);
a real favor; card swap at the title; free-block refusal; overlay "newer save" line (`gc_ap_card_newer`); real
hardware. Linux native build not rebuilt since the GC header changes (low risk).

Only if needed (memory tight or a vanilla difference shows): dt option B (`DT_FRAMES`, ~440 sites;
[dt on GC](research/20261119_gamecube-port.md)); halve the 82 KB `pc_text_draw` pool on GC. Non-matching unit baseline:
[gamecube_unit_baseline.txt](research/assets/gamecube_unit_baseline.txt) (rerun `tools/gc/unit_diff.py` when touching shared code).

Dolphin: the user plays flatpak 2606a; sandbox tests used apk 2603a until 2026-11-26, now Arch `dolphin-emu` (check its version). Say which Dolphin each result came from.

- slot_data parser (one C parser on PC + GC; one-pass lookup 2026-11-23): GC parse 0.8 ms typical / 2.7 ms largest
  in Dolphin, jsmn is now 74% of it. Optional, small gains: sorted key table, index-keyed fill. User retest on a
  fresh GC patch: client + game connect (mailbox v4), Start unlocks.

## Priority: players keep asking (2026-11-27)
- Traps + DeathLink ([traps](research/20261127_traps.md)): built and tested PC (Wine `trap_run.py`, `deathlink_run.py`) and GC
  (Dolphin `gc_ap_e2e_deathlink.py`). Left: user test on a re-patched GC ISO (mailbox v7 + matching `gc_client.py`;
  also checks the GC weather fix: rain after a Date & Time change); watch for the one unexplained Face/Color
  re-toast after a restart + Resetti; `trap_color_end` (10 min scene) not run; apworld pytest not in run.sh.
  Unseen in game (2026-11-30): Color tint during the house-exit fade (`pc_ap_traps_view_tick`), second Color Trap
  ends on real colours, Pitfall only on diggable ground. Hit sound 0x136 user-heard. Idea if asked: keep the
  Color Trap hues across loads (sidecar; re-rolled per load now). Face trap keeps the held tool (rc4 hotfix):
  Blanca's face edit during the trap not run (m_card.c hook, `scripts/gc/gc_face_tool_check.py` covers the reload).
- Ideas from the 2026-11-28 structure talk (not started): one table for simple slot_data options (field + 1 row
  instead of 3-4 edits); shared test scenarios for the DLL rig and the GC client checks (same cases, both sides).
- Optional cleanup (only if more GC reload bugs show up): GC reload saves after leaving the town, like PC (card-save
  arena in the title scene); today the `m_time.c` guard covers it ([GC reload renewals](research/20261128_gc-reload-renewal.md)).
- Holiday checks: [holidays](research/20260930_holidays.md) (event table, what each holiday gives).

## Player reports (open)
- Map divination: show the town ball (players 2026-11-24): `Common_Get(ball_pos)`, one ball per town, PC + GC in
  `pc_map_divination.c`. Open: bubble row vs marker on its acre, wording, row order. [map_divination_ball](research/20261124_map-divination-ball.md).
- Rerun the GC stuck-weather replay (the soak used the wrong pause combo until 2026-11-27).
- GC rc3 crash "between the two saving sounds" on time travel: not looked at yet beyond pi's notes (likely the
  pause Date & Time reload: town save sound, then the load's).
- Stuck inputs at boot (2026-11-07): all pads drift, worst at boot. Suspects: all pads combined (0.5.3), deadzone,
  menu repeat. Ask platform / pads; SDL3 may have changed it.
- Favors sending on connect after the first few (2026-11-14): likely the collect bug fixed 2026-11-17. Ask to retry
  on 0.6.0; maybe a "Favor banked" toast.
- Memory to 99% (2 players, NVIDIA, borderless / fullscreen; [Memory report](research/20261103_render-backend.md)): ask them
  to try Vulkan.
- OBS GL capture shows a small box (Windows + NVIDIA): Vulkan works. If GL still breaks on a scaled display: try
  `SDL_HINT_WINDOWS_DPI_AWARENESS` = `permonitorv2`.
- Crash crossing an acre border in rain with the umbrella (2026-10-12): needs a crash_*.txt. Weak lead:
  `aTUMB_actor_draw` derefs `parent` unchecked.
- Linux -O2 flying actors / indoor leaf: open, bisect paused ([linux_flying_actors](research/20261014_linux-flying-actors.md)).
- Borderless acres: bugs / fish pop in next to the player; measure spawn rate before a smaller filter
  ([borderless_bug_popin](research/20261015_borderless-bug-popin.md)).
- GC: Bugs / Fish page acre score / town rating (bottom corners) cut off (user, 2026-11-29).
- Collected checks (another player's release / `!collect`): check that Radiosanity and the other newer checks
  (Shellsanity, Treesanity, beach hints, favors, ...) show as done in game (radio grid logo, AP beach / tree items,
  pages), so players don't do them for nothing (user, 2026-11-29). Catalogsanity already syncs.
- Tools from Nook without Tools in Pool: Cranny lockout (net 3,000 / rod 8,000 Bells). Fix only if asked (skip the
  lockout when Tools in Pool is off).

## Open decisions / small TODOs
- Go mode tab (built 2026-11-27 by pi, [go_mode](research/20261127_go-mode.md)): user test in game; GC not run. "Done!" after a
  restart: DLL / GC client read `_read_client_status_<team>_<slot>` on connect (2026-11-27, not run vs a server).
- Player docs: review notes on the user's `docs/game_info_en.md` / `setup_en.md` rewrite, not applied (Shellsanity
  default wording, museum wording, dropped facts, Fruit Filler, trailing spaces; list in the
  [snapshot](reports/20261120_plan-snapshot-before-gc-cleanup.md) "Open decisions / TODOs from 0.5").
- Letter wording: one pattern for all letters ("sent you" vs "found your"); sender names in other letters.
- Stereo take-out dupe (user found 2026-11-28): seed songs can't be taken out of the stereo
  (`pc_ap_radio_keep_in_player`, 2 AP_HOOKS conditions in `m_tag_ovl.c mTG_music_takeout_proc`); user test.
- Tracker "Waiting on save..." removed (no box before a save); user test on the title.
- Unread mail delete (built 2026-11-27, `m_tag_ovl.c` GAME_ENHANCEMENTS, [unread_mail](research/20261127_unread-mail.md)): user test
  single Throw Away on unread / indoors, X-mark unread, present letters refused, post office saved letters.
- Wii check: several quick tree/beach pickups each send their own check (GC lost-check fix; user saw sends faster, multi-pickup not explicitly confirmed); "AP Hint" name in game.
- Per-feature apworld split: 19 decisions never reviewed with the user ([v5 plan](reports/20261031_v5-compatibility-and-features.md) "Per-feature apworld").
- Render scale default: Auto, or Window for filtering-off players? Keep `--dump-frames` / `--fixed-clock` / `--jitter-clock`?
- Settings seeding confusing: toast / log line when a json value differs from the save's, or json wins offline.
- Menu text as ASCII (review C6) and the other open items of [review 2026-10-15](discussions/20261015_code-review-open-items.md), one at a time.
- Villager yaml keys: accept names without the personality via an alias subclass ([villager_yaml_keys](research/20261015_villager-yaml-keys.md)).
- Overlay: always-on vs title/pause option, toasts capped by count ([overlay_options](research/20261008_overlay-options.md)).
- Options page layout (layout only; Claude's pick 1-3): Letters group; Tools group; Spawns group; maybe a Logic group
  for Shops Always Open / Turnips Never Spoil; hide Painting Checks until paintings exist.
- Bug list floor on the island (offline only): exclude?
- Start with one random bug + fish item? Tracker bugs/fish "open" presentation.
- Global Storage page up / down: on hold (GC pads report L/R as trigger axes).
- Outdoor furniture: wanted later: furniture on furniture, room-dependent unique-code pieces. Undecided: count for the
  set goals, rectangle collision, umbrella while grabbing ([outdoor_furniture](research/20261024_outdoor-furniture.md)).
- Easier critters: sea fish often face sideways along the shore (not looked into).
- Easier critters: banded dragonfly (half speed done 2026-11-29): it leaves 12 units from its acre centre regardless of
  the player; if half speed isn't enough (user testing it): turn back toward the centre at 6 units instead, small random angle.
- Refactor on a third fg-item hint: shared visible-unit walk (`bIT_pc_next_unit`).
- AP text client review leftovers: `AP_UI_KEYS[]` order-coupled to the enum; `imgui_internal.h` in `ap_ui_cmdline.cpp`.
- Older review findings: `ApLogEntry` has no level; `gnu_printf` on mingw; overlay status line not clipped,
  SLOTREFUSED needs a restart, `pc_ap_overlay_toggle()` unused; apworld constant `fossil_seasons`; `ap_getconfig`
  exposed; bad offline json gives the generic box; some offline keys have no "random".
- Small ideas: prefill train name editors from slot_data; island villager option; real wss server test; empty
  Catalogsanity "everything else" bucket seed.
- Notes repo move (2026-11-19): user force-pushes the rewritten notes history if not done, deletes the `ignore/`
  leftovers (convo dumps, `probe/`, `stash/`, screenshots, `oldconvos/`, the bundle); decide moving `tools/item_gen/`
  to the outer repo. Not rerun since: the other `tests/ui_shot/*_run.py`.

## Built, not seen in game
One line per area; details in the [snapshot](reports/20261120_plan-snapshot-before-gc-cleanup.md) and the version plans.
- 0.7 rc5: Arachnophobia (2026-12-04): Apr-Sep trees never hide a spider (town + island), Bugs page has no spider row,
  tracker bug totals 2 lower (both modes); GC same build.
- 0.7 rc5: River Bridge (2026-12-04): no Tortimer before the item; after it he comes from the next load / day,
  refusal = one spot upstream next day, accept = built next day; Joan (Sun) and K.K. (Sat) still come; GC same build.
- 0.7 rc5: Instant text doesn't skip Resetti while Resetti traps / a DeathLink Resetti weight are on (assumes his
  talk window has him as the speaker actor).
- 0.7: Letter Paper `random_per_letter` (Town Generation): a random stationery on every AP letter (PC + GC; seeds
  unchanged, default stays one paper per seed).
- SDL3 port: [sdl3_migration](research/20261104_sdl3-migration.md) "Not verified"; GL 3.3 error box and ROM check box on real Windows.
- Vulkan: NES, big texture pack with preload, Integer bars, vsync toggle, validation layer with the UI open, Windows,
  iGPU numbers.
- 0.6 gameplay: tree bugs (Christmas lights / fruit trees); outdoor house model in / out of buildings; push refused
  across acres; easier critters on tulips / acre edges; Timesanity 4 PM / 8 AM bug bands; rebound A / B in menus;
  favor red " +N" live; birthday quest text with instant text; windsocks after a jump out of May 1-5; Fossils page
  colours / locked rows; fish last-row rounding.
- 0.5: Treesanity shake animation / trees switching back; Catalogsanity collect sync filling the catalog; Nook
  renovation upgrade under Timesanity; Fruit Filler mailbox-full retry; Instruments goal; Catalogsanity pool clamp;
  Mayflash fix (player); version refusal messages; Redd / raffle / Wisp never offering blocked set pieces; balloons +
  train on the separate timer; full storage / refused items; outdoor furniture unseen list (research doc);
  less mail behaviour; AP text client on real Windows / HiDPI / IME / huge multiworlds / native Linux.
- 0.4: tourney needs the river items; instant fossil message; renovation and move-out countdowns across jumps;
  signboard short talk; tracker open count; grab bags still sell out; Museumsanity without the goal; save plumbing
  (card B town trip); train passengers probably never appear (guess).
- 0.3: Museumsanity details, catch checks, odds modes, Tools in Pool, weather rules, QoL toggles, villager pool / town
  day / shirt, Date & Time reload details, crash report sections, BUGFIXES OOB fixes, store upgrades, goal letter
  retries, Catalogsanity stock / sources / Wisp / passwords, native Linux on real hardware, no-audio fallback.
  Probably mostly seen in play by now; see [v3 plan](reports/20261014_v3-museumsanity-expansion.md).

Known limitations (left unless they bite): favors with igloo / joint-event villagers; forecast doesn't know event
days; normalized fish only roughly equal; Blathers says "on display" before the item is received; year always free in
Date & Time; offline on a Timesanity save jumps to the real date.

## Ideas (not started)
- Research sweep 2026-10-15/16, each doc ends with "Open decisions": [store tiers](research/20261015_store-tiers.md),
  [Museum Pass](research/20261015_museum-pass.md), [event items](research/20261015_event-items.md), [friendship](research/20261015_friendship.md),
  [DeathLink](research/20261015_deathlink.md), [island](research/20261015_island.md), [fossils as AP items](research/20261016_fossil-ap-items.md),
  [chess goal](research/20261016_chess-goal.md), [cosmetics](research/20261016_cosmetic-randomization.md),
  [painting checks](research/20261016_painting-checks.md) (ids reserved).
- More logic gates (few items gating big groups; progression now ~48%): store tiers (top pick), Museum Pass, catalog
  pools by category, weekday items.
- NES games as items with checks inside (first slice decided: SMB, Zelda, Donkey Kong, Balloon Fight; 5 open
  decisions): [nes_checks](research/20261014_nes-checks.md).
- More interesting items: villagers, visitors, K.K. songs, island access as one unlock ([event_items](research/20261015_event-items.md)).
- PAL languages, either disc alone: [other_roms](research/20261014_other-roms.md), [pal_boot](research/20261016_pal-boot.md),
  [pal_text](research/20261016_pal-text.md), [pal_port_text](research/20261016_pal-port-text.md).
- General "out of logic" option: [out_of_logic](research/20261020_out-of-logic.md). Logic breaking (players asked): not designed.
- Fish locations through the pass table (moving fish to new water needs injected rows).
- Radiosanity: receive + home listen -> check -> stereo logo clears seen by the user 2026-11-27 (GC). Not seen:
  villager house with Aircheck, K.K. not giving subset songs, < 2 s play not sending.
- Beach hints: [beach_hints](research/20261123_beach-hints.md). PC + GC built; user-tested on Wii 2026-11-24 (spawn, pickup, server hint, letter). Left: refusal with full letters / disconnected, option off.
- HRA goals ([hra](research/20261014_hra.md)); more goals ([goal_ideas](research/20261020_goal-ideas.md)); Froggy Chair goal rework (chair as an AP item, better text).
- Glowsanity ([museum](research/20261008_museum.md) "Option B'"); island design; favorsanity batches, passwords,
  Ring Link ([ap_framework](research/20261008_ap-framework.md)).
- QoL: no raffle tickets; villagers don't wander far (`mNpcW_GetAloneBlock`); easier town generation; smaller churn
  clods ([hidden_critter_hints](research/20261015_hidden-critter-hints.md)); plant vision follow-ups ([sapling_death](research/20261020_sapling-death.md)).
- Help tab in the AP text client ([help_tab_facts](research/20261024_help-tab-facts.md)).
- Remote co-op (player suggestion): not designed.
- Generic GC AP loader for other games' clients (idea, [generic_gc_loader](research/20261122_generic-gc-loader.md)).
- Real hardware: Nintendont fork "Animal Crossing AP" (stock Nintendont boots the patched ISO, user 2026-11-21);
  design + milestones in [nintendont_fork](research/20261121_nintendont-fork.md); rules in
  [wii_kernel_networking](research/20261121_wii-kernel-networking.md). Milestones 1-5 work on the user's Wii (client connected
  90 s, remote quit). First real play session works (2026-11-22: connected, menus, checks). Open: a stuck-client reconnect test (poll),
  longer play (saves, NES card space), `ping` the Wii (44 ms = Wi-Fi power save?), the guest-Wi-Fi PC<->Wii ARP
  oddity; discovery can't cross subnets (`/wii IP` needed on the user's network; a client hint
  "Wii on another network? /wii <address>" waits for tester feedback).
- `/wii_iso` (works on the Wii 2026-11-24): user check that the uploaded image then boots with a card and that
  `/acap_cfg.bin` keeps the old game; optional: why 0.11 MB/s (network-bound; compare HBC wiiload speed), hash later.
- GC patcher CLI (`"Animal Crossing GameCube Patcher" <disc> [out.iso]`): a successful patch from the launcher not run yet.
- Screen margin / full-page scale: check on the user's CRT (Town Rating sits over the clock HUD at 10%).
- generate_release.sh (user: later): warn when the clone isn't at `AP_VERSION`; rebuild `.venv-release` when the
  version changes (store it in `.setup_done`). First real run (podman, first venv) still to do.
- External ideas: `archive/ideas/`; original wishlist `archive/randomizer_plan.txt`.
- Shelved: Flatpak bundle (outer branch `flatpak`, [flatpak](research/20261021_flatpak.md)); furniture in wardrobes
  ([furniture_in_storage](research/20261024_furniture-in-storage.md)).
- Tooling: Windows VM iGPU passthrough (user does host steps; the private tooling notes, "Windows VM"); Zink test;
  `--time` / `--date` hour off across DST.

## 1.0: allowed to break 0.5.x
- Remove the "Deprecated" option group (No Cockroaches, No Fishing Trash, Easier Critter Catch, Hidden Bug/Item Hints,
  Short Shop Talk); their slot_data keys are already gone.
- Old slot_data upgrade steps, `UT_ONLY_KEYS`, if 1.0 drops 0.5.x seeds.

## Dropped ideas
- Area access (blocked acres / water): the passes cover it ([area_access](research/20261015_area-access.md)).
- AP items in Nook's shop ([items_and_shop](research/20261008_items-and-shop.md) Q13).

## Legacy code migration pending

`ignore/claude` still owns the runnable code around these records: `scripts/`, `tools/`, `tests/` and
`trials/`. They were deliberately not copied into `records/` because they are code, not notes. A later step
should move them to the outer repo (`scripts/`, `tools/`, `tests/`) or, for sandbox-only scripts, to
`records/private/`. Until then, code and test paths in migrated documents refer to the legacy notes repository.

See the [migration report](reports/20261211_legacy-notes-migration.md) for the inventory and remaining work.
