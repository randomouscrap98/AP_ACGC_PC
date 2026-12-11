# Plan snapshot before the GC cleanup (2026-11-20)

_Report date: 2026-11-20._

## Summary

This snapshot was taken before `plan.md` was reorganized around the 0.7.0 GameCube/Dolphin work. The finished 0.7.0 progress log and the then-open decisions were separated: completed work moved into the 0.7.0 report, open items into `../todo.md`, and the raw snapshot was kept only as a migration backup.

## What changed

- The top of the working plan became the 0.7.0 GameCube/Dolphin release section.
- Finished 0.6.0 work and older open sections stopped growing in the working plan.
- The detailed 0.7.0 stage log stayed available for the release report.

## Links

- [0.7.0 work report](20261204_v070-gamecube-wii-work.md)
- [Current TODO](../todo.md)

## Design and implementation notes

_Migrated from the legacy `archive/plan_2026-11-20.md` and kept as the detailed decision record for this release; links and paths were adapted. The original file is also preserved in the private migration backup._

Verbatim copy of plan.md before the 2026-11-20 cleanup (links adjusted). Done work and the 0.7.0 progress log live here; open items moved to the new [plan](../todo.md).

The one working doc ([`index.md`](../history.md)): all open work, TODOs, unseen in-game tests, decisions, ideas. Record decisions
here as they're made. **Now (2026-11-19): 0.7.0, the GameCube / Dolphin version** (0.6.0 released 2026-11-19). **0.5.0 was the last breaking version**: every
change keeps 0.5.0+ yamls, seeds and saves working, and saves loadable in vanilla/upstream (rules: the comments at
`SLOT_DATA_VERSION` in `world.py` and `PC_AP_STATE_VERSION`; our test machinery: [`reference.md`](../../docs/reference.md) "Versions"). Past versions: `archive/v<N>_plan.md`
(0.5.x: [`archive/v5_plan.md`](20261031_v5-compatibility-and-features.md), 0.6.0: [`archive/v6_plan.md`](20261119_v6-sdl3-vulkan-and-bugfixes.md)). Release notes: `ignore/claude/CHANGELOG.md`.

## Release 0.7.0: GameCube / Dolphin version (next, user 2026-11-19)
Next session starts here. 0.6.0 released 2026-11-19 (plan: [`archive/v6_plan.md`](20261119_v6-sdl3-vulkan-and-bugfixes.md)). Branch `0.7.0`,
`world_version` 0.7.0 (bumped 2026-11-19).
- Same apworld + yamls, ISO patch shipped next to the PC downloads if possible. Feasibility, shape, open decisions:
  [`research/gamecube_port.md`](../research/20261119_gamecube-port.md). Next step: the 1-2 week probe there.
- Probe agreed (user 2026-11-19, "go"): (1) vanilla matching build in-tree (`configure.py` GAFE01_00, ROM
  `build/windows32/bin/rom/Animal Crossing (USA, Canada).ciso` -> `orig/GAFE01_00`, check `build.sha1`); (2) `AP_GC`
  define + magic-tagged RAM mailbox (`"ACAP"`+version: item queue/index, sent bits, status, slot_data space);
  (3) GC backend behind the existing `ap_archipelago.h` API (one source, two targets); (4) one location + one item;
  (5) Python CommonClient + `dolphin_memory_engine`, scans MEM1 for the magic; (6) measure `foresta.rel` growth / free
  arena. Decided: MWCC, GC-only code in top-level `gc/`, client as apworld launcher component (native dep question:
  see how TWW/TP ship it), memory-card state out of the probe.
- Probe status 2026-11-19 ([`research/gamecube_port.md`](../research/20261119_gamecube-port.md) "Probe log"): ROM matches, tools
  work, sandbox Dolphin 2603a + DME works (`scripts/gc/dolphin_run.py`; user: keep testing on 2603a). Step 1 blocked:
  fork `src/` doesn't build with MWCC. User 2026-11-19: decomp edits / redesigns allowed for the whole 0.7.0 rewrite,
  but plan first. Reference: ac-decomp clone in `ignore/out/ac-decomp` (base ~7030f2ee).
- **Phase 1 (agreed 2026-11-19): BUILT 2026-11-19, boots to the title in Dolphin 2603a** (detail + change list:
  [`research/gamecube_port.md`](../research/20261119_gamecube-port.md) "phase 1"). Outer-repo changes:
  (headers, dt fixed 1.0 on GC, C89 rewrites, `configure.py` NonMatching, `pc_diag.h` moved to `include/`); user committed them as 11fb74b5.
  Steps 1-6 done; PC: warning-free, unit tests OK, render_check identical (version text aside). Open from phase 1:
  - Past the title: pad input works (`scripts/gc/gc_pad.py`, Dolphin Pipe device); the vanilla intro ran to the
    station of a new town. Not yet: walking around, saving to the memory card, a longer play session.
  - Linux native build not rebuilt (same headers as Windows; low risk).
  - dt option B (user OK 2026-11-19, only if needed, e.g. memory gets tight or a vanilla difference shows): replace
    `graph->dt_num_60fps_frames` reads with a macro (`DT_FRAMES(game)`) that is the constant 1 on GC, and make
    `graph_dt_60hz_ticks` an inline returning 1 there, so MWCC folds the dt math away. Mechanical, ~440 sites, PC
    unchanged; saves part of the +55 KB text (unmeasured). Options A-D: research/gamecube_port.md "dt on GC".
  - Baseline of non-matching units: [`research/gamecube_unit_baseline.txt`](../research/assets/gamecube_unit_baseline.txt)
    (361 units; rerun `tools/gc/unit_diff.py` and diff when touching shared code).
- **Phase 2: DONE 2026-11-19** (stages 1-6; result, shape, memory: [`research/gamecube_port.md`](../research/20261119_gamecube-port.md)
  "phase 2"; harness `scripts/gc/gc_ap_e2e.py` PASS). Outer repo (uncommitted, user reviews): `gc/`, `apworld/animal_crossing/gc_client.py`,
  `configure.py`, `pc/CMakeLists.txt`, `include/libc/stdint.h`, `include/dolphin/types.h`, 3 hook files. Not tried: a real favor
  in game, the client on the user's flatpak Dolphin. Original scope: AP hook define for GC, RAM mailbox, GC backend behind `ap_archipelago.h`, one
  location + one item with a Python client, then memory numbers -> feature subset / redesigns. Stages: (1) `AP_HOOKS`
  define (PC + GC AP build), only the probe's hook sites moved off `TARGET_PC`; (2) mailbox struct in `gc/`;
  (3) GC backend of the probe's `ap_archipelago.h` functions; (4) Python client (CommonClient + DME) in the apworld;
  (5) one location + one item end to end in Dolphin 2603a vs the local server; (6) REL / arena growth.
  Decisions (user 2026-11-19): 1. GC-only throwaway probe module (phase 3 replaces it with the real `pc_ap_*`
  modules + a storage interface, never grows it: one codebase); 2. Favor 1 + Small Bell Credit, hardcoded ids;
  3. slot_data: phase 2 reserves space + size check only, phase 3 a Python `ctypes.BigEndianStructure` mirror checked
  against sizeof/offsets the game writes; 4. client scans MEM1 for the magic (8-byte magic + version + sizeof + tail
  magic, address cached); 5. test save: the PC fixture GCI loads on the GC build (verified 2026-11-19,
  `scripts/gc/gc_save_boot.py`); fall back to scripting the intro, or a user save later. Real hardware: nothing in
  these rules it out (any RAM bridge can move the mailbox; keep the client's DME calls in one small layer).
- **Phase 3 (agreed 2026-11-19, "go"): real `pc_ap_*` modules on GC** instead of the probe (one codebase). Stages:
  (1) storage interface: modules keep their ini save/load; PC = sidecar file as now, GC = the same ini text in a
  separate memory-card file; (2) facade + logic modules linked into the REL, PC-only parts behind `TARGET_PC`, probe
  deleted, backend finished (player names, senders), GC overlay status line + toasts + the mini tracker;
  (3) slot_data: Python `ctypes.BigEndianStructure` mirror filled by the client, game writes sizeof + field offsets,
  client refuses a mismatch, unit test Python vs DLL on the same JSON; (4) hook sites `TARGET_PC` -> `AP_HOOKS` module
  by module, REL / arena measured after each (core first: items, credits, loans, favors, mail, tools, Statue goal;
  then sanities; then the GC feature subset); (5) seed/team/slot in the card file, mismatch refuses Start;
  (6) packaging: launcher component, how TWW installs dolphin-memory-engine; (7) GC pause menu.
  Disc patcher BUILT 2026-11-20 (`gc_patch.py`, launcher "Animal Crossing GameCube Patcher", deltas made by
  generate_release.sh; research/gamecube_port.md "Shipping the patch"). Open: GC section in `docs/setup_en.md`,
  Nintendont / Swiss test of the trimmed ISO, first real run of generate_release.sh with the GC step.
  Stage 7: heap measured 2026-11-20 (research/gamecube_heap_peaks.md: NES 1.20 MB free lowest, play scenes >= 2.47 MB).
  7a BUILT 2026-11-20 (outer repo uncommitted; research/gamecube_port.md "stage 7a"). Next 7b, 7c.
  7b BUILT 2026-11-20 (outer repo uncommitted; research/gamecube_port.md "stage 7b"): Save and Date & Time work
  on GC in Dolphin (reload hang = zelda_malloc on the torn-down arena in the trademark state; lost date = the
  town reacting to the jump during the save frames).
  7c BUILT 2026-11-20 (outer repo uncommitted; research/gamecube_port.md "stage 7c"): Settings on GC (Gameplay 6 /
  Overlay / AP), Overlay tab on PC too (AP text client moved there), GC global settings via mailbox v3 + client
  JSON. Stage 7 done; open: the other gameplay options on GC (below), review of the whole batch by the user.
  Extended GC playtest by the user from 2026-11-20: checklist research/gamecube_playtest.md.
  Playtest batch 1 BUILT 2026-11-20 (outer repo uncommitted; research/gamecube_port.md "gameplay batch 1"): Resetti
  (m_card.c hook), instant text, bite sound, less mail on the GC Gameplay tab. Not seen in game on GC: instant
  text, bite sound, less mail behaviour. Next for playtesters (user 2026-11-20): first check the other 6 options
  actually act on GC; batch 2 = map divination + plant vision; outdoor furniture later (out of scope for the first
  playtest, not dropped; warn testers a PC save with placed furniture loses the list on GC).
  Decisions so far:
  order 7a menu core / 7b async Save + Date & Time / 7c trimmed Settings; Gameplay tab = only the 6 options working on
  GC; fixed repeat constants; B+Z only; no cut list (heap: >= 2.47 MB free in every scene measured).
  User 2026-11-20 (night, walked away; review the whole batch afterwards, outer repo uncommitted):
  - Implement 7a + 7b + 7c without a shapes review; stop and write up on issues not easily fixed. Done per part = GC
    build no new warnings, Dolphin harness screenshot of the menu, gc_ap_e2e PASS, PC build warning-free, tests/run.sh OK.
    Decomp guard moves TARGET_PC -> AP_HOOKS (graph.c, padmgr.c, m_play.c) OK.
  - 7c: tabs Gameplay (the 6 options working on GC) + AP + new "Overlay" tab, on PC too (consistent): status always,
    tracker always, toast seconds, toast count (today hidden settings.ini keys on PC) + AP text client (moves from
    Video on PC; PC only). One file, PC tabs behind #ifdef TARGET_PC. Apply/Discard prompt same on both.
  - GC global settings (Gameplay + Overlay) live in the mailbox; the client stores them (json in Archipelago's
    user path, or a settings.Group: pick the obvious apworld place) and writes them back each connect; game marks
    them dirty on Apply, client saves. Storage design may be revisited later. AP tab = per seed (card file, as now).
  - Other gameplay options stay off the GC tab; later step (batch 1 done 2026-11-20, see above).
  Status 2026-11-19: stages 1-3 BUILT, outer changes committed by the user (history; research/gamecube_port.md "phase 3"), e2e PASS. Open in them:
  overlay "newer save" line on GC
  (gc_ap_card_newer); Date & Time / Save reload calls mCD_SaveHome_bg synchronously (PC) but it's async on GC
  (stage 7); pc_text_draw pool 82 KB bss (halve on GC if memory gets tight);
  outdoor furniture PC only (a PC save moved to GC loses its [outdoor_ftr] list on the first GC save).
  Stage 5 BUILT 2026-11-20 (outer repo uncommitted; research/gamecube_port.md "stage 5"): title card check, async.
  Stage 6 BUILT 2026-11-19 (launcher component "Animal Crossing GameCube Client", apworld requirements.txt, clear
  ImportError message; not run from the AP launcher GUI).
  Stage 4 BUILT 2026-11-19 (outer repo uncommitted, user reviews; research/gamecube_port.md "stage 4"): every
  pc_ap_* hook site on AP_HOOKS except the PC title menu; GC e2e PASS, PC tests OK. Open: GC feature subset
  (non-AP gameplay settings: Resetti, instant text, bite sound, map divination, planting, outdoor ftr) with the
  Settings page; no hook site exercised in game on GC beyond the e2e (credit, Start gate).
  Decisions (user 2026-11-19):
  1. Card storage: ini text in its own memory-card file (must not break anything: vanilla save untouched).
  2. GC overlay: status line + toasts + mini tracker (checks / goals lines).
  3. Settings: a trimmed Settings page (Gameplay + AP tabs only) in the GC pause menu, values in the card ini;
     needs `pc_settings_menu.c` split from its PC-only parts. Only if the menu's memory is OK.
  4. Player names: table in the mailbox (sender plaques, mail "from X", item/hint displays).
  5. No offline mode on GC (a "deluxe" GC version exists; don't compete).
  6. GC pause menu = the PC one minus Quit: AP pages, Storage, Date & Time, Settings (b), Save if not ridiculous.
     Opens with B+Z (second button pressed while the first is held, either order; B first may pick up / run, Z first
     indoors toggles the light: harmless). Input adapter from the game's pad state to `PC_MENU_*`. No ImGui client
     on GC (players use the PC text client).
- Dolphin: user plays the flatpak 2606a; DME failed for them outside the flatpak, so test against the flatpak
  (`flatpak --user install flathub org.DolphinEmu.dolphin-emu`, pin 2606a); apk `dolphin-emu` (2603a) only as
  fallback if bwrap won't run in the sandbox; say which Dolphin each result came from. Packages requested at restart:
  flatpak samurai build-base cmake dolphin-emu.

## Open from 0.6
### Pending bugs / small decisions
- Stuck inputs at boot (player, 2026-11-07, not investigated): "constantly holding directions akin to major stick
  drift on all controllers I have attached even brand new out the box"; "heavy on boot up and then not near as much
  after". Asks for a way to adjust a controller (deadzone / calibration?). Suspects: all pads read and combined
  (Mayflash change, 0.5.3), stick centre / deadzone, menu repeat. Platform / pads unknown: ask the player. SDL3 may
  change it either way.
- Favors "send automatically on connect" after the first 3-5 (player, 2026-11-14): likely the collect bug fixed
  2026-11-17 (highest checked id counted as favors done; history). Ask the player to retry on 0.6.0; maybe a
  "Favor banked" toast.

### Built in 0.6, not seen in game (user / testers)
- Tree bugs (2026-11-17, `BUGFIXES`): shaking a wiggling Christmas-lights tree (December) or a fruit tree drops its
  bagworm / spider.
Port (SDL3; research/sdl3_migration.md "Not verified"):
- Real audio; controllers (Mayflash 4-pad, rumble, face buttons by position, old keybindings.ini moved once);
  fullscreen / borderless / window size restore; high DPI; AP client typing + clipboard; Linux icon / desktop entry /
  Wayland; uniform blocks / ring and pc_gpu on real GPUs; texture packs (a real pack); F12; crash report `gpu` line.
- "Graphics error" box without GL 3.3 (VM-tested only); ROM check box on real Windows (long .rvz line may wrap oddly).
Vulkan (real GPU window, Windows and Linux; iGPU numbers per memory):
- User-tested 2026-11-19 on Linux (own GPU): MSAA, resize, Precompile, AP text client "etc." all work. Still unseen:
  NES, a big texture pack with preload 1 / 2; not named: Integer bars, vsync toggle, validation layer with the UI open;
  Windows; iGPU numbers.
Gameplay (0.6 changes):
- Outdoor furniture: a house model placed outdoors, in and out of a building nearby several times (and with its light
  toggled): no crash, light state kept. Push / pull refused when it would carry the player into another acre.
- Easier Critter Catch: a bug spawning on a tulip; a bug on an acre edge unit (masks checked with
  `tests/ui_shot/edge_run.py`). MWCC build of `ac_set_ovl_insect.c` not checked (macro = original expression).
- Timesanity: Evening at 4 PM spawns evening bugs, 8 AM morning bugs (unit-tested only).
- Menus with rebound A / B (pad swapped, keyboard) confirm / cancel right.
- Favor ids decoupled from favors (2026-11-17): user playing it live (sidecar upgrade + banked spend on a pool
  seen working; a favor done while disconnected banks + sends on reconnect, user 2026-11-19). Still unseen: red " +N" on a live seed
  (harness shot only: tests/ui_shot/tracker_run.py, screenshot `ignore/claude/media/2026-11-17_tracker_favor_desync.png`).
- Instant text + villager birthday quest
  shows the real month / day / sign (research/instant_text_quest_orders.md).
- Windsocks come down on a date jump out of May 1-5 (normalized TT); pause AP > Fossils page: white / gold rows after
  finding / donating, Progressive "(Locked)" series (server seed), Timesanity-locked season (harness-checked only).
- Fish last-row rounding fix (angelfish at October 9 PM with dynamic odds + Small / Large / Pond locked; unit-tested;
  [`research/fish_last_row_rounding.md`](../research/20261109_fish-last-row-rounding.md)).

## Notes repo move leftovers (2026-11-19)
- User: force-push the rewritten notes history (`git -C ignore/claude push --force origin master`) if not done yet
  (outer repo part committed: 15f56efe).
- User: delete the untracked leftovers in `ignore/` (convo dumps, `probe/`, `stash/`, screenshots, `fog_probe.txt`,
  `oldconvos/`, `ignore_repo_backup_2026-11-19.bundle`) when happy. `claude_start.sh`/`buildrun.sh` stay there.
- Decide: move `tools/item_gen/` (makes committed `game_items.py`, one-off, needs extracted `foresta.rel`) to the outer repo too?
- Run after the move (2026-11-19, OK): game_run.py, ui_shot/run.sh, render_check vulkan, texpack_check, nes/run.sh
  (fixed for SDL3 + pc_gpu). Not run yet: the other `tests/ui_shot/*_run.py`; `pal_probe` scripts write pkl files to
  their cwd. Game harnesses share Xvfb/Wine: don't run them alongside render_check (black shots).

## Later (big features, ideas, long-term "not seen" lists from shipped versions)

### Follow-ups from the 0.6.0 release
- Memory climbing to 99% (2 players, RTX 4060 + 3060, borderless / fullscreen only, 3060 fixed by vsync on; cause
  unknown; research/render_backend.md "Memory report"): the reason for the Vulkan renderer. Ask them to try Vulkan in
  0.6.0 and see if it helps; vsync default change parked.
- Tools from Nook without Tools in Pool: left as is until a player complains (user, 2026-11-14; nobody has). Logic =
  "Nook open" for net / rod / shovel, but vanilla Cranny stocks the net only after 3,000 Bells of sales and the rod
  after 8,000 (`mSP_SelectTool`, m_shop.c:953; Sales store mode caps Cranny sales). Fix if asked: skip the lockout when
  Tools in Pool is off (one TARGET_PC line).
- OBS + OpenGL fullscreen capture (1 report, Windows + NVIDIA, pre-0.6.0, 2026-11-17): capture showed only a small
  box in the corner, they had to lower the resolution to fit it; Vulkan fixed it. Cause unverified (guess: OBS's GL hook
  sizes from the window rect, the Vulkan hook from the swapchain; mismatch under Windows scaling, we only call
  system-aware `SetProcessDPIAware()`, `pc_main.c`). Asked for: GL in 0.6.0 still broken? monitors / scaling % /
  OBS source. Candidate fix if GL still breaks on a scaled display: `SDL_HINT_WINDOWS_DPI_AWARENESS` = `permonitorv2`.
  Vulkan is the workaround meanwhile.

### Second render backend: leftovers (research: [`research/render_backend.md`](../research/20261103_render-backend.md))
- Built through 2026-11-14 (render scale / MSAA, TEV variants, Precompile, AP text client, texture pack test): detail
  in the research doc and the history log; open tests are in "Open from 0.6".
- Zink test (research "Open decisions"); --time / --date hour off across DST.

## Open from 0.5 (moved from the 0.5 sections 2026-10-18; built, not seen in game unless marked)
- Treesanity (0.5.2, user-tested look / drops / pickup / names / shop fruit): not seen yet: the shake animation of an
  AP tree (may briefly show vanilla fruit), the other trees switching back to fruit once an AP drop lands. Not gated:
  Card B town visits. Detail: [`archive/v5_plan.md`](20261031_v5-compatibility-and-features.md) 0.5.2.
- Plant vision follow-up ideas (marks on planted saplings, days until fruit, acre tree count, saplings never die,
  house plots): [`research/sapling_death.md`](../research/20261020_sapling-death.md) "Follow-up ideas".
- Catalogsanity collect sync (2026-10-25, `pc_ap_catalogsanity_sync` + DLL `ap_checked_generation`): unit test +
  ap_rig (counter changes on a real release) pass; NOT seen in game: a release/collect actually filling the catalog
  page / stopping the sparkle. Side effects accepted: counts toward the Catalog goal, syncs locked pools, other town
  members' sent checks register for the current player too.
- Hidden bug hints churn clods (2026-10-25): user-tested, done. Smaller churn clods if asked (`ef_dig_mud.c` flag): [`research/hidden_critter_hints.md`](../research/20261015_hidden-critter-hints.md) "Churning dirt clods".
- AP text client: skipped from the 2026-10-20 review (user): key table order-coupled to the enum (`AP_UI_KEYS[]`,
  a switch instead); `imgui_internal.h` in `ap_ui_cmdline.cpp` (match list in front; only matters on an ImGui update).
- Fossil Loans (logic only; sphere-checked), Extra Bells default 6, drag hold 15 frames. (Hint sparkles, tree
  wiggle, purple butterfly low: seen OK 2026-10-20.)
- Butterfly orbit trap fix: user saw no stuck butterflies since (2026-10-20, counts as done; still watching).
  Probe in `src/actor/ac_ins_chou.c` (`aICH_probe*`) STAYS (user 2026-10-20: debug output matters for future bugs).
- Nook renovation under Timesanity: user saw the shop close after the fix; the upgrade itself not seen yet.
- Fruit Filler (0.5.1): letters arrive (seen 2026-10-20). Not seen: mailbox-full retry, no re-mail after reload.
- Settings > AP "Easier critters" label (new-install defaults seen OK).
- Easier Critter Catch sea fish face the beach: user 2026-10-20: none face the sea, many face the beach, but often
  sideways (along the shore). Not looked into. (Test-program fish turn while idle; kaseki fish only at spawn, still
  turn seaward on shallow bumps.)
- 0.5.3 (2026-10-22), not seen in game: Instruments goal (pieces mailed, blocked, scan), Catalogsanity pool size clamp,
  Shop upgrade default on a fresh settings.ini, Mayflash fix (needs the reporting player to confirm). Seen OK (user 2026-10-22): bite sound (nibble + tumble wave),
  Settings > Gameplay help lines fit.
- Version refusal: the "Seed needs a newer client" overlay message and the newer-sidecar refusal box.
- Furniture Set / Chess Set (user finished a seed with both goals 2026-10-20: chess pieces orderable, letters,
  presents, goal letter all OK). Not seen: Redd / raffle / Wisp never offering a blocked piece; tracker pages' live
  counts while inside the house.
- Fish/bug odds 2026-10-18: lake/waterfall 3/4 share, bug list floor 50 (unit tested only).
- Fossil Season Locked after the season table refactor (`l_season_of_month`, same values).

- AP text client (0.5.1, 2026-10-19): user ran it under Wine 2026-10-20: mouse/keyboard, copy/paste, mouse mapping
  with the scale raised all OK. Not seen: real Windows (GPU drivers), a real HiDPI screen, Settings > Video toggle
  row, IME. Ideas if asked: text selection /
  copy from the log, a pause menu entry for controller players, showing it outside the pause menu, docking.
  Parts A (log: filters Everyone/Chat/System, copy, history, !hint completion) + B (Hints/Items/Checks tabs, own chat
  colours) + fit-to-window: harness + Wine game only. Not seen: native Linux run of A/B, a live game-window resize,
  hints with entrances (ER game), big multiworlds (thousands of items/hints), symbol fonts on real hardware.

Open decisions / TODOs from 0.5:
- Player docs (user rewrote `docs/game_info_en.md` / `setup_en.md` 2026-10-20; review notes not applied yet): Shellsanity
  header "3 per month by default" vs "Off by default"; museum wording (art in the first sentence, "players collect your
  donations"); dropped info (locked critters don't spawn, Blathers only while the check is unsent, vanilla museum
  without the goal, Fossil Loans); "until receiving it" -> them; Fruit Filler "(on by default), mailed"; client hidden
  offline; trailing spaces.
- **Render scale** ([`research/render_target.md`](../research/20261017_render-target.md); feedback: Auto at 1080p soft with filtering off, exact 2x clean):
  1. "Integer" render scale: BUILT 2026-10-24 (U): largest multiple of 640x480 that fits (game's 4:3, user
     2026-10-24: purists), 1:1, bars around; under 640x480 like Auto. User-tested 2026-10-25.
  2. Default stays Auto, or Window (old look) for filtering-off players? Undecided.
  3. Keep the debug flags `--dump-frames`, `--fixed-clock`, `--jitter-clock` (bugfix branch) after the bug?
  4. F12 screenshot DONE 2026-10-24, user-tested (file, red path toast, no hitch on a fast PC; slow PCs unseen).
- **Letter wording** (user 2026-10-16): Bells/furniture say "<player>\nsent you some X!", tools "<player>\nsent your
  <tool>!"; user tried "found your" for tools, stashed it. Decide one pattern for all letters; later: sender names in
  the other letters too.
- **Per-feature apworld split** (2026-10-16): 19 decisions Claude made alone, never reviewed with the user:
  [`archive/v5_plan.md`](20261031_v5-compatibility-and-features.md) "Per-feature apworld".
- Bug list floor also applies on the island (offline only, island open there): exclude? Not asked yet.
- Hidden item hints in Nook's (user 2026-10-24): sparkle hard to see over shirts, invisible over tall furniture (stove).
  DONE, user-tested 2026-10-24 (height great, no change needed); 2026-10-25 totem poles get a ring (radius 7.5-18,
  user-tested; list `pc_ap_qol_sparkle_wide`, [`research/shop_sparkle_hidden_ftr.md`](../research/20261025_shop-sparkle-hidden-ftr.md)). Old notes: +55-70 for all goods except wallpaper/carpets (25-40). Now: fixed floor/shelf + 25-40 units, drifting down, `eEC_EFFECT_MAKE_HEM_KIRA`
  (`aSG_pc_catalog_hints`, `src/actor/ac_shop_goods.c:483`), so it starts inside tall items. Per-item height (model
  bounds?) or just a higher fixed start; larger = check if HEM_KIRA takes a scale arg or use another effect.

## Flatpak (SHELVED 2026-10-21, outer branch `flatpak`, committed by user (dfa79d97, 7e41be44); research: [`research/flatpak.md`](../research/20261021_flatpak.md))
Ship the Linux build as a self-distributed .flatpak bundle next to the .tar.gz (not Flathub).
- Done: `--data-dir DIR` (`pc_main.c`, tested in linroot), `flatpak/` (manifest packaging `release/linux32/bin`,
  launcher `animalcrossing-ap.sh`, ld.so.conf, .desktop, metainfo). Untested: never run through flatpak-builder.
- Next: user test (commands in [`research/flatpak.md`](../research/20261021_flatpak.md) "Test"); then `generate_release.sh` step
  (flatpak-builder + `build-bundle --runtime-repo=https://dl.flathub.org/repo/flathub.flatpakrepo`), readme
  (one-time Compat.i386/GL32 install, ROM in ~/.var/app/<id>/data/rom, moving saves), CHANGELOG.
- Open: app id (placeholder `io.github.haloopdy.AnimalCrossingAP`); missing-libs message is stderr only;
  later maybe bundle i386 libs ourselves (no user install, NVIDIA proprietary still needs GL32) or a
  self-hosted OSTree repo (static files + GPG; doesn't solve the extensions either).

## General "out of logic" option (user idea 2026-10-20, nothing decided)
- One option that puts every gated vanilla source back: Catalogsanity's blocked givers (passwords, hand-overs,
  non-Nook sources), foreign fruit sources ([`research/fruit_sources.md`](../research/20261020_fruit-sources.md)), and anything else gated only to keep
  checks/items honest rather than because the game would break. Those finds stay out of logic (luck, not required).
- To decide: exact list of gates it lifts and which stay. Gate sweep + classes + open decisions:
  [`research/out_of_logic.md`](../research/20261020_out-of-logic.md) (safe core: Catalogsanity source gates + Treesanity fruit; fish/bug/fossil maybe as low odds).

## Fish locations through the pass table (user idea 2026-10-18, not researched)
- `fish_passes` entries are `[fish, area]`, so a seed can already say *which* water a pass opens a fish in, and leave
  a fish out of an area (it then never spawns there). Moving a fish to water the game has no spawn row for (carp in
  the sea) would need injected rows (weights, months/hours), the per-type placement rules in
  `aSOG_gyoei_set_gyoei_data` (sea depth, waterfall, river mouth), and per-area spawn times in the logic.

## Linux -O2 flying actors / indoor leaf flies away (rain demo FIXED 2026-10-17; indoor leaf OPEN)
Rain title demo: splashes drawn as other models (float timer, index past the table; [`port_bugs.md`](../../docs/port_bugs.md); everything in
`research/flyby_rain/`). Indoor leaf not explained by it.
- Other UBSan reports: fixed 2026-10-24 except m_event.c 0xFF (harmless; [`port_bugs.md`](../../docs/port_bugs.md)). Was: LATER (user, 2026-10-17): look into the other UBSan reports (out-of-bounds reads in m_player.c, m_event.c,
  m_actor.c, null memcpy in pc_aram.c, misaligned keep structs in pc_m_card.c); list in
  [`research/flyby_rain/index.md`](../research/20261017_flyby-rain/README.md) "Other UBSan reports". Maybe the indoor leaf.
Native Linux only, gone at -O0 (so far). File bisect on branch `bugfix/o2-flyby` paused: the -O2 rate is too bursty
for 13-run verdicts. Next: a programmatic capture (valgrind / UBSan, GL-side jump probe, "I saw it" hotkey). Everything, including "resume here", temp changes to remove, and tools:
[`research/linux_flying_actors.md`](../research/20261014_linux-flying-actors.md).

## Borderless acres: bugs/fish pop in next to the player (OPEN, 2026-10-17)
The 5-tile filter ([`port_bugs.md`](../../docs/port_bugs.md) "Bugs and fish pop in...") was removed: user suspected it made bugs spawn very rarely
(guess, not measured; a 5-tile radius is ~78 of 256 units, could rule out every tree near the acre edge). Next: measure
spawn rate with/without, then a smaller radius or filling acres ahead. [`research/borderless_bug_popin.md`](../research/20261015_borderless-bug-popin.md).


## Options page layout (2026-10-16; done: Goal, Matters of Money, Favorsanity + Shellsanity toggles/groups)
Still odd, layout only (no slot_data / client changes); user: later. Claude's pick: 1-3.
1. Letter Paper / Letter Sender / Loan Letter Text sit in Town Generation: own "Letters" group (or Loan Letter Text
   -> Matters of Money, the other two -> Intro).
2. Tools in Pool + Starting Tool ungrouped (Game Options): "Tools" group (Starting Tool applies without Tools in Pool).
3. "Spawns" group: Bug/Fish/Fossil Availability (out of Museumsanity; Fossil Season Locked works without it) + Critter
   / Fossil Odds (out of QoL; per-save starting values, say so in the group comment).
4. Shops Always Open / Turnips Never Spoil would be the only Game Options left (logic-changing on purpose); maybe a
   "Logic" group.
5. Painting Checks has only "disabled": hide until paintings exist (dropping the field changes a yaml key).

## Open from 0.4 (moved from [`archive/v4_plan.md`](20261015_v4-catalogsanity-shellsanity-availability.md) 2026-10-16)
TODOs / open user decisions:
- **Settings seeding is confusing** (user 2026-10-16): documented in the offline json readme + setup_en.md
  (2026-10-16). Still possible: a toast or log line when a json value differs from the save's, or json wins offline.
- **Bee hive hint vanishes** (borderless, running toward another acre with a hive): fixed (U) by pairing
  item_table.block_info_tbl[i] with draw_table[_139F4[i]] (bee hint + money rock). Probe only if it still happens.
- **fg-item hint walk**: on a third fg-item hint, pull the visible-block unit walk shared by
  `bIT_pc_bee_hint_draw` / `bIT_pc_money_rock_hint` into one `bIT_pc_next_unit(common, &it, &pos)`; not before.
- **Menu text as ASCII (review C6; user 2026-10-17: really wants to return to it, after the 0.4.1 seed test)**:
  `pc_menu_draw_*` convert ASCII themselves; decisions + scope in [`review_2026-10-15.md`](../discussions/20261015_code-review-open-items.md) C6.
- **Code review 2026-10-15**: open items (C1-C10, D; see the status block) in [`review_2026-10-15.md`](../discussions/20261015_code-review-open-items.md). One at a
  time with the user.
- Maybe (user undecided): start with one random bug + fish item so the town isn't empty early.
- Tracker bugs/fish "open" = owned time table only (user unsure how to present it; fine for now).

In-game, built but not seen yet (detail per item in [`archive/v4_plan.md`](20261015_v4-catalogsanity-shellsanity-availability.md) "In-game test pass"):
- Fish/bug/fossil gating seen OK in play (2026-10-20). Not seen: tourney needs the river items; instant fossil
  check sent with the "You got" message.
- Favor pools: banked favors sent when a pool opens: user-tested 2026-10-25 (count went up past the max when a pool
  opened; other players' released favors muddied it a bit).
- Normalized Time Travel: pending Nook renovation counts down per date change; move-out countdown across a month+
  gap. (No "long time no see": seen OK.)
- Borderless acres: no fish / bug appears within 5 tiles on entering an acre.
- Short Shop Talk for the signboard (tools seen OK).
- Tracker bugs/fish open count needing an owned month x slot.
- Centered Fish page section lines; hand-drawn AP shell texture; new loan defaults 15k/45k/30k/60k/80k, Filler Bells 70%; Shellsanity Item Chance 20%.
- Shop Never Sells Out: stays in stock + mannequin seen OK (2026-10-20); not seen: grab bags still sell out.
- Museumsanity without the Museum goal (2026-10-16): vanilla Blathers / mail donations fill the museum, donate check
  sent on the next tick (also after donating while disconnected); no Museum tracker line.
- Pause menu AP page (2026-10-17): Resume / AP / Date & Time / Save / Settings / Quit; AP = Catalog, Bugs, Fish,
  Shells, Furniture Set, Chess Set, Back; greyed before a save; Back/cancel returns to main.
- Save plumbing refactor (review C4, 2026-10-17): normal save, Pause > Save, Date & Time reload, train to a card B
  town and back; `ap_state.ini` + `.bakN` stay paired with the GCI's.
- Linux: `--debug` when flying actors show up ([`research/linux_flying_actors.md`](../research/20261014_linux-flying-actors.md)).
- Train passengers (other-town villagers via memory card) probably never appear in the port (guess, unchecked).

## Open from 0.3 (moved from [`archive/v3_plan.md`](20261014_v3-museumsanity-expansion.md) 2026-10-16; done items dropped)
TODOs / open user decisions:
- Villager Blacklist / Starting Villagers yaml keys need the personality ("Punchy (Lazy)"), hard to write by hand.
  [`research/villager_yaml_keys.md`](../research/20261015_villager-yaml-keys.md): accepting both forms via an alias subclass works. Not decided.
- Player crash report (2026-10-12): crash ON crossing an acre border, light rain, umbrella open, borderless OFF,
  hunting a snail. No cause found; needs a crash_*.txt from a pc_crash.c build. Ask the player: borderless
  turned off in-game (`apply_borderless_acres_setting` only refreshes actors when turning it ON) or before
  starting? Weak lead: `aTUMB_actor_draw` derefs `parent` without a NULL check.
- Linux "flying actors": not reproduced; `--debug` exists, [`research/linux_flying_actors.md`](../research/20261014_linux-flying-actors.md).
- Overlay direction undecided ([`research/overlay_options.md`](../research/20261008_overlay-options.md)): always-on vs title/pause option; toasts capped by
  count not height.
- Prefill train name editors from slot_data; island villager option; real wss server test; in-game log viewer.
- Catalogsanity (user may ask): a seed where a category's "everything else" bucket is empty, to see the empty
  shop slot in game.

Known limitations (left as is unless they bite):
- Favors with igloo / joint-event villagers use their own talk (no handover); workaround = change the date.
- Weather forecast on the Date & Time page doesn't know event days or Nook's job overrides.
- Normalized fish spawns are only roughly equal (wrong-area rows aren't zeroed, vanilla redraws).
- Blathers says "it'll be on display" for a donation whose item isn't received yet.
- Year is always free in the Date & Time menu; revisit if holiday checks need predictable weekdays/Feb 29.
- Offline on a timesanity save: clock jumps from the frozen date to the real date (normalized if on). Code
  reading only.

Open review findings (re-checked 2026-10-08; ask before changing):
- `ApLogEntry` stores no level and `ap_log_get` has no min-level filter, so a log viewer can't filter (`ap_log.h:27-43`).
- `format(printf, ...)` may want `gnu_printf` on mingw; harmless until a log call uses `%zu`/`%lld` (`ap_log.h:34`).
- IDs/defaults duplicated C vs apworld: `check_apworld_sync.py` now covers all id bases/strides, choice values, and
  every `read_int`/`read_bool` key's range + missing-key default vs its option (intended differences listed in
  `DEFAULT_DIFFS`; 2026-10-24). `shops_always_open` missing-key default fixed to 0 (user 2026-10-24).
- Overlay: status line has no clipping for long host/reason; SLOTREFUSED needs a restart (no retry);
  `pc_ap_overlay_toggle()` never called.
- Museum nits: apworld sends constant `fossil_seasons` (two sync paths with the C copy) (`SEASONS` removed,
  slot_of ranges tidied 2026-10-16).
- Public header: `AP_MAXSTRING`/`ap_config`/`ap_getconfig` exposed (overlay reads host/slotname, so needs a getter
  first).
- Offline: a bad offline json shows the generic "invalid AP config" box (`pc_main.c:425-431`); gender, face, house,
  town_fruit, grass_shape have no "random" offline (missing key = 0; only starting_shirt defaults to random).

In-game, built in 0.3 but not seen (list as of 0.3.0; the 0.4 seed run may have covered some):
- Museumsanity: display sync, Blathers accept/refuse per mode, plaques, mail donations, T-rex completion line.
- Catch checks (incl. island/tourney), instant fossils beyond the basic case.
- Critter + fossil odds modes; goal on K.K. song. Loan options as NamedRange on the web page / Options Creator.
- Tools in pool: shop filter, lost & found sapling, contest block, tool letters (shovel mail verified).
- Weather: fixed per date, rain on the 13th, forecast symbols (181 may not be the lightning glyph).
- QoL: villagers never sleep / don't leave, turnips never spoil, no falling stalks, no weeds, shops always open.
- Villager blacklist + starting pool, town day, starting shirt.
- Date & Time reload details: season, shop stock, mail, no Resetti, mailbox kept, right player.
- 0.2.x leftovers: tracker months/hours/tools lines, morning-loan logic rule, run-from-exe-folder, message patch
  warnings, force_remove_date countdown fix, borderless-acres net creep / dash-turn, quest expiry under frozen
  clock, letter options, loansanity off, offline "who are you?", Set clock same-day earlier hour, Date & Time page
  without timesanity, mini tracker hidden in submenus.
- Crash report per-frame sections + error box over fullscreen (only `--crash-test` at boot run).
- BUGFIXES OOB fixes (sound slots, insect list Jul->Aug, fish water check): build-verified only.
- Nook Store Upgrades (all three modes, leaflet text, one level per renovation).
- Goal letter: once when all goals are done, retry on full mailbox, survives save/reload.
- Catalogsanity: Nook's stock (new items, rare slot, December swap, empty slot); each Catalog Source on/off; Wisp;
  invalid pool passwords; swapped favor reward (worn shirt talk) and trade offers. Froggy Chair goal; Catalog goal
  + tracker line.
- Native Linux: GLX on a real GPU, Wayland + `install-desktop-entry.sh` icon, audio (pulse/alsa), receiving AP
  items, setup_en.md package names for Arch/Fedora/Ubuntu 24.04 (t64).
- Fossil Dynamic equal odds; no-audio-device fallback (Wine only).

Ideas from 0.3 (not started):
- **Painting checks**: `painting_checks` has only "disabled". Plan: 15 art items + "Buy X" find checks (ids
  reserved: item `0x10100 + 0x40 + idx`, find `0x30140 + idx`), not counted in the museum goal until enabled.
- **Glowsanity**: never started. Research: [`research/museum.md`](../research/20261008_museum.md) "Option B'" (glowing spots, "Glow k").
- **Island design**: ideas pre-appraised fossils (GBA placeholder 0xFEA6, `m_shop.c:2325`), island fish/bugs,
  island villager (islander name -> id table; rolled in mISL_init + finaliser). See the research table.
- Favorsanity tool batches, passwords, holiday checks ([`research/holidays.md`](../research/20260930_holidays.md)), Ring Link
  ([`research/ap_framework.md`](../research/20261008_ap-framework.md)). Golden Net/Rod trophies may change with catch checks.
- External ideas: `archive/ideas/`. Original wishlist (`archive/randomizer_plan.txt`, leads in
  [`archive/archipelago_randomizer_notes.md`](../research/20261001_archipelago-randomizer-notes.md) §3): friendship levels, weather/holiday items, friendship / cost
  multipliers, more new items from villagers (`mNpc_SetPresentCloth` / `mNpc_GetRemailPresent`).
Context: sphere numbers and comparisons with OoT / FRLG in [`research/spheres_defaults.md`](../research/20261015_spheres-defaults.md) (rerun 2026-10-15: sphere 1
always 8, depth avg 17, progression 48%).

## Research sweep 2026-10-15 + 2026-10-16 (code reading only, nothing decided; each doc ends with "Open decisions")
| Idea | Doc | Headline |
|---|---|---|
| Store tiers gate | [`research/store_tiers.md`](../research/20261015_store-tiers.md) | 0 tier-exclusive pool items in vanilla: needs invented tiers per item |
| Museum Pass | [`research/museum_pass.md`](../research/20261015_museum-pass.md) | gates 0 checks at defaults (find-only modes); up to 105 with donate modes |
| Villagers / visitors / K.K. songs | [`research/event_items.md`](../research/20261015_event-items.md) | all feasible; visitors gate nothing today; K.K. item must gate the goal |
| Friendship checks | [`research/friendship.md`](../research/20261015_friendship.md) | no portraits in GC; count-based "k villagers at 30/80" |
| DeathLink | [`research/deathlink.md`](../research/20261015_deathlink.md) | apclient supports it; send on bee sting; Resetti via skipping the reset-code clear |
| Island | [`research/island.md`](../research/20261015_island.md) | no exclusive critters; passes skipped there (leak if opened); weather per load |
| PAL | [`research/other_roms.md`](../research/20261014_other-roms.md) follow-up | NES games all present; ~190 localized textures/lang; gender codes 1.4-2.5k msgs/lang |
| Villager yaml keys | [`research/villager_yaml_keys.md`](../research/20261015_villager-yaml-keys.md) | alias subclass works; names unique |
| Fossils as AP items | [`research/fossil_ap_items.md`](../research/20261016_fossil-ap-items.md) | convert at dig time (dig goes to pockets; small decomp hook); rec. A: "Dig Up X" looks AP |
| Chess goal | [`research/chess_goal.md`](../research/20261016_chess-goal.md) | 8x8 fits only basement / large main room; pieces from Nook, Redd, raffle; catalog orders |
| Cosmetics | [`research/cosmetic_randomization.md`](../research/20261016_cosmetic-randomization.md) | one BGM remap point (town hourly songs safe); SE shuffle risky; roofs/town tune cheap |
| Painting checks | [`research/painting_checks.md`](../research/20261016_painting-checks.md) | 6 in shop lists, 9 Redd-only (no fakes in GC); Redd needs a stock bias; "Obtain X" via catalog bit |

## More logic gates (discussed 2026-10-13)
Goal: more depth without pushing progression % back up (now ~48% at the defaults). Prefer few items that each
gate a big group of checks (like the tools: 1 item gates 25-80 checks) over many small gates. Efforts are guesses.

1. **Nook store tiers gate catalog items** (Claude's top pick; [`research/store_tiers.md`](../research/20261015_store-tiers.md): no vanilla tier-exclusive items, tiers would be invented). Items only sold from Nookway / Nookington's
   (vanilla shop lists) only appear once the store reaches that tier; Progressive Nook Store becomes progression
   (3 items, dozens of checks each). Needs: tier per pool item (from the shop lists), picker made tier-aware
   (it ignores tiers now), apworld rules per item. Medium.
2. **Museum Pass** ([`research/museum_pass.md`](../research/20261015_museum-pass.md): 0 checks at defaults): Blathers refuses donations without it; gates the donate checks (no effect on find-only
   modes). Hook like `pc_ap_island_closed`. Cheap-ish.
   (Able Sisters dropped: they hand out no items in the GameCube version, [`research/catalog.md`](../research/20261012_catalog.md) "Able Sisters".)
4. **Catalog pools by category** (e.g. a wallpaper/carpet pool behind its own item) instead of only sequential
   pools. apworld + pool data only, generic rather than AC-flavoured.
5. **Weekday items** (Sunday turnips, Saturday K.K., Gracie, ...): few checks hang off them today, small gain.

## NES games as items, checks inside them (user, 2026-10-14; research: [`research/nes_checks.md`](../research/20261014_nes-checks.md))
NES furniture becomes AP items (removed from every vanilla source so checks stay reachable); playing them sends
checks read from the emulator's 2 KB RAM each frame. Hook: one getter in vendored fixNES + a `pc_ap_nes` module
called after `pc_fixnes_frame`. Effort guesses: hook/module ~1 day, ~a few hours per game.
First slice DECIDED (user 2026-10-14): Super Mario Bros, Zelda, Donkey Kong, Balloon Fight.
Supporting work first (proposed): ROM dump + hashes tool, headless fixNES test harness with fm2 input.
Open decisions:
1. How many checks per game (difficulty: reach 1-2 vs beat the game).
2. All 19 NES items in the pool, or only the ones with checks (others stay vanilla / become filler-ish useful)?
3. Remove NES items from vanilla sources entirely (raffle, Redd, gifts, passwords) or only those that are items?
4. Testing: restore fm2 playback / write an input harness for TAS movies, or rely on manual runs + RAM probes.
5. ROM revisions: hash AC's ROMs first; RAM maps are for specific revisions (Zelda AP = US PRG0).

## More interesting items (brainstorm 2026-10-14, nothing decided; user wants to play a run first)
Museum items are most of the pool and feel samey; "Melee trophies" works because unlocks are events. AC-native ideas:
- Villagers / visitors / K.K. songs: [`research/event_items.md`](../research/20261015_event-items.md). Friendship checks: [`research/friendship.md`](../research/20261015_friendship.md).
- Island: [`research/island.md`](../research/20261015_island.md).
- Villagers as items (a specific villager moves in when received; blacklist/starting-pool code controls move-ins).
- NES games as items (see the NES section above).
- Island access as one big unlock (closed in AP now).
- Visitors/events as items (Crazy Redd's tent, Saharah, Wendell, Gracie, fishing tourney).
- K.K. songs as small collectibles.
Depth context (research/fish_passes.md, spheres_defaults.md): depth needs chained/stacked gates, not parallel ones.

## PAL languages (user, 2026-10-14; research: [`research/other_roms.md`](../research/20261014_other-roms.md), 2026-10-16: [`pal_boot.md`](../research/20261016_pal-boot.md), [`pal_text.md`](../research/20261016_pal-text.md), [`pal_port_text.md`](../research/20261016_pal-port-text.md))
Wanted: all five PAL languages (EN/FR/DE/ES/IT from GAFP01), plus as many PAL texture differences as doable.
Goal (user 2026-10-14): support either disc on its own (US GAFE01 or PAL GAFP01), no two-ROM setups. With PAL:
the 5 missing NES games leave the pool (WRONG, 2026-10-15: PAL famicom.arc has PAL versions in all 19 slots; other_roms.md follow-up), events stay US (PAL text has them all translated).
Approach so far: hybrid, US code/assets + PAL text (BMG -> US msg format, control-code mapping) + item-name
mapping. Open: gender/article codes (new msg-engine support vs first-option fallback), translating our AP text,
which textures differ (full diff done 2026-10-15: other_roms.md follow-up, gender-code options a/b/c there), PAL-only content (events/holidays).

## DeathLink (suggested by a player, 2026-10-14; researched 2026-10-15: [`research/deathlink.md`](../research/20261015_deathlink.md), answers 1-4; nothing decided)
- Send: getting stung by bees (shaking a tree with a hive) sends a death.
- Receive: forces a Resetti scolding on the next reload/load (as if the game was quit without saving).
Open (unresearched):
1. Does apclient support DeathLink (Bounce with the "DeathLink" tag, connect tags)? Option in the apworld.
2. Hook for "stung" (the player's sting/swollen-face state) and whether other "deaths" fit (falling in a pitfall?).
3. Receive: arm the reset flag/code so the next load shows Resetti (`reset_code`, research/midplay_save.md), and
   whether it must persist (ap_state sidecar) if the game quits before the next load. Offline: off.
4. Should a received death also do something right away (toast), or only at the next load?

## HRA goals / checks (2026-10-15, parked until more logic exists; [`research/hra.md`](../research/20261014_hra.md))
- Suggested: "HRA Model" goal (70k / 100k gift flags), maybe score-tier and series-complete checks. Blocker: full
  base series need Redd/raffle pieces; catalog pools gate shop pieces.

## Fossils dug up as AP items (user, 2026-10-15, maybe)
- When a dig spot would yield a fossil the player doesn't have yet, it becomes an AP item instead of the fossil (same
  logo texture / draw type as Shellsanity's AP shells), sending the check on pickup.


## Cosmetic randomization (user, 2026-10-15)
- More cosmetic randomization than we have now: songs (BGM), sound effects, colors (maybe UI, player, etc).



## Windows VM: iGPU passthrough (user, 2026-11-07; recipe + details: [tooling](../private/tooling.md) "Windows VM")
- Pass the Ryzen iGPU (GFX1036) to the VM; the 7900 XT stays (drives the user's display). User does host steps when
  back at the machine; Claude guides. Then: a way to see the iGPU output (virtual display + in-guest VNC, or in-guest
  screenshots). Console-session launch works (tooling.md).
- Until then the VM renders in software: llvmpipe (GL) and lavapipe (Vulkan) set up in `C:\AP_ACGC_PC` (tooling.md);
  both renderers pass an offline smoke test (2026-11-07). Baseline for Vulkan Phase 3 on real Windows.
- Not tried in the VM yet: NES, AP client against a live server (host tunnel), release zip as shipped.

## Logic breaking (user, 2026-10-16: players asked for it)
- Players want things where you can break logic: ways to get checks out of logic (sequence breaks), not only hard
  locks. Today almost every gate is hard in game (availability passes stop spawns, tools aren't sold, closed pools
  send nothing), so there's nothing to break. Not designed or researched yet.

## Remote co-op (suggested by a player, 2026-10-18)
- Two people play the same seed remotely and help each other somehow. Not designed or researched yet.

## More goals (ideas, 2026-10-20, nothing decided)
- Orchard, Gyroids, K.K. songs, Savings, all checks of one kind: [`research/goal_ideas.md`](../research/20261020_goal-ideas.md).

## Froggy Chair goal rework (user, 2026-11-05; not designed)
- Description: the goal/option text needs work (what the player has to do, where the chair comes from).
- Make it more reasonable: e.g. the Froggy Chair sent as an AP item (mailed like set pieces) instead of relying on
  vanilla sources. Ideas open.

## No raffle tickets QoL option (user, 2026-10-20; not researched)
- QoL option: Nook stops handing out raffle tickets when buying (Short shop talk already makes the ticket silent).

## Shorter Christmas tree season at Nook's (user, 2026-10-24; not designed)
- Vanilla `mSP_SetSeasonFTR` (`src/game/m_shop.c:162`): Dec 1-24 the first 2 furniture slots are the two Xmas trees,
  so Cranny / Nook 'n' Go sell no other furniture all month (Nookway 1 slot left); Dec 26-31 same with New Year items
  (`FTR_YAZ_CANDLE`, `FTR_YOS_KFLAG`). Hurts Catalogsanity. DONE, user-tested 2026-10-25: trees Dec 18-24 only
  (`#ifdef TARGET_PC` in `mSP_SetSeasonFTR`); 2026-10-25 (user): only under Timesanity (`pc_ap_time_frozen`), else
  vanilla Dec 1-24. New Year items Dec 26-31 left vanilla.

## Separate timer for things the frozen clock breaks (user, 2026-10-24; BUILT (U), 0.5.4)
- `pc_ap_clock_day_seconds/_day/_minute` (pc_ap_logic.c): real clock, or while frozen the frozen hour + play
  frames (`g_ap.play_frames`, one per pc_ap_tick), wrapping into a new "day". Hooks (TARGET_PC): beach shells
  (`mFI_CheckSetShell`, every 10 min), balloons (`m_fuusen.c`, :x3/:x8), train (`m_train_control.c`: its seconds
  macro + train_day). Sweep of rtc minute users: the rest is cosmetic (moon) or daily/hourly (Date & Time covers).
  Shells user-tested 2026-10-25 (wash up again under Timesanity); balloons and train not seen yet.

## Menu button repeat (user, 2026-10-24; BUILT, 0.5.4)
- `pc_menu_repeat.{h,c}` (+ test): fire on press, after `menu_repeat_delay` (400), then every `menu_repeat_rate`
  (70) ms; hidden settings.ini [Input] keys. Pause menu: held direction from SDL down/up events (pc_main now
  forwards KEYUP / CONTROLLERBUTTONUP while paused), fired in pause_tick (draw). Title menu + title Settings
  (`ac_animal_logo.c`, PC block): held direction from pad 0's current state; A/B keep the 10-frame debounce.
  Harness: storage list 9 rows in a 1 s hold, title Settings repeats.

## Bright flash on camera moves at dusk (user, 2026-10-24; FIXED)
- E.g. reeling in empty at the waterfall ledge at 6 PM: as the camera moves back to the player the scene flashes
  bright for a moment, like the fog vanished. Many camera moves, not just this one. User suspects reversed fog
  distances (start >= end: `default.frag:373` then draws no fog); not verified. Probe: `--debug` ->
  `logs/fog_probe.txt` (`pc_gx_fog_probe` in `pc_gx.c`: REVERSED lines + the scene fog per frame when it changes).
  (Projection changes do re-dirty the fog, `emu64.c:4556`: not stale fog.)
  2026-10-24: first log had no REVERSED lines and constant scene fog through a flash. User's video
  (`ignore/Peek 2026-10-24 20-00.mp4`, 30 fps): flash = clean 11-frame step (147-157), starts with a one-frame camera
  jump, colours move away from the fog colour (20 20 80), most at the top/far band -> looks like weaker fog, not
  lighting (guess). Theory (unverified): eye depth (`v_fog_z = -eyePos.z`) wrong for those frames. Probe extended:
  one line per frame (projection near/far, first fog, perspective draws with/without fog, fogged draws' object
  eye depth min/avg, camera eye/center). Wine-checked format. Waiting on a new log around a flash.
  CAUSE FOUND (2026-10-24, log `ignore/fog_probe.txt`): during the flash (frames 5885-5906, 21 frames) and two longer
  fishing camera spans, every 3D draw has fog off (draws fog 0, nofog ~120). Upstream PC_ENHANCEMENTS block in
  `mEnv_SetFog` (`src/game/m_kankyo.c:1885`, upstream 53b56a43 "Can control the camera outdoors as well") sets fog
  near = far = 1000 (= no fog via `gfx_set_fog_position`) whenever `camera.focus_distance != 620.0` in NORMAL/WADE.
  Meant for a C-stick-rotated camera, but the normal camera's distance also leaves 620 (fishing zoom, the move back).
  FIXED, user-tested 2026-10-24 (flash gone): tests the C-stick state (`indoor_distance_addition_idx != 1 ||
  indoor_direction_addition_idx != 1`) instead of the distance.

## Global Storage (user, 2026-10-24; BUILT (U), 0.5.4)
- 2026-10-25 (user; indoors only user-tested): Choice off / indoors_only (default) / anywhere (0 / 1 / 2; old seeds + offline missing key = off;
  no slot_data_version bump: v5 unreleased). Gate: `pc_ap_own_town_menu_allowed` shared with Date & Time, storage
  adds mode + `scene_no != SCENE_FG` unless anywhere.
- Option Global Storage (Game Options, default off; slot_data `global_storage`, slot_data_version 5, offline json
  key). Not in Settings > AP (can't be toggled in game). Description: "Get access to an additional 200 item slots.
  Available in the PC pause menu. Storage doesn't carry over with vanilla save."
- `pc_ap_storage.{h,c}` (module + `test_pc_ap_storage.c`): 200 items per player (`Common player_no`), compacted,
  newest first (user 2026-10-25, after trying newest last); sidecar `[storage] player<N>=hex,hex,...` (sidecar version 3, buffer 16 KB); saved only with the GCI
  (`pc_m_card.c` with_ap_state). Not allowed: non-normal condition (present, quest), turnips unless Turnips Never Spoil.
- Gate `pc_ap_storage_open_allowed` = the Date & Time gate without `scene_no == SCENE_FG` (own town, not island /
  foreigner / intro / Nook job / reset, `mPlib_able_submenu_type1`). Pause main list "Storage" after Save, only with
  the option; grayed when the gate fails. 2026-10-25: moved above Save (user).
- Page `pc_ap_storage_menu.{h,c}`: pockets left (15, "-" = empty, gray = not storable), storage right, 10 rows each
  with "..." markers; up/down cursor (wraps), left/right side, A move, B back; message line for full / can't store.
- Harness `tests/ui_shot/storage_run.py` (offline, two runs, sidecar seeded): page, take, scroll, put back seen.
  User-tested 2026-10-25: indoors + outdoors, kept after save/reload, newest first; a put moves the storage cursor to it (list scrolls to the top).
  Not seen: a full storage, a present / quest item / turnips refused. Several players: later (user; not an AP case). Held directions repeat (pc_menu_repeat). Page up / down: wanted, on hold (user 2026-10-31: GC pads report L/R as
  trigger axes, needs thought).

## Outdoor furniture (user, 2026-10-24/25; BUILT (U), 0.5.4; research + full history: [`research/outdoor_furniture.md`](../research/20261024_outdoor-furniture.md))
Item-menu "Place" in the own town: model facing the player, indoor pop/shrink + sounds, columns, B pickup, A grab
(standing/walking, empty hands), tap = switch (saved); 1x1/1x2/2x2 (paper placeholders), plain + skeleton + 114
allow-listed unique-code pieces. Kill switch `PC_OUTDOOR_FTR`. Wine-harness tested only (`tests/ui_shot/ftr_run.py`).
- User-tested 2026-10-25: daytime look (plain pieces), pop / clean-up / silent leaf sounds; gyroid save with pieces
  placed since the last save. Placed pieces keep villagers out.
- 2026-10-25 (user found: during the leaf fall nothing blocked, player / villagers walked in and ended on top):
  DONE, user-tested 2026-10-25 (nobody walks in during the fall): the anchor's RSV_NO blocks while its piece is landing (`pc_outdoor_ftr_blocks`, column hook), and
  Place skips units with a villager within 37 (column 19 + NPC BG radius 18) of the centre (`pc_outdoor_ftr_npc_near`).
- Nook's renovation (`aSL_GroundClean`, ac_shop_level.c: the new footprint's units go to RSV_NO, FTR / ITEM1 to
  the Lost & Found, 20 max, oldest dropped): before, placeholders reached the L&F as stationery, and an anchor in
  the footprint left the piece "intact" forever (RSV_NO, prune skips it) = invisible blockers. BUILT (U) 2026-10-25:
  `pc_outdoor_ftr_ground_cleared` per cleared unit forgets the piece + empties its placeholders first; anchor
  outside = plain leaf, inside = furniture to the L&F. User declined refusing Place in the future footprint.
- NOT seen by the user: unique-code pieces (lamps etc.); their piece sounds and switch sounds; big
  pieces at cliffs / rivers / acre borders; villagers walking into a 2x2; a normal save from the house (prune before
  the .gci copy); loading in vanilla (leaf + papers); villager in front while grabbing (talk + hold at once?).
- Moving (user go 2026-10-25; rules: [`research/outdoor_furniture.md`](../research/20261024_outdoor-furniture.md) "Push / pull / rotate"). Decisions: copy the
  room's input (strain, one turn per flick, bubu); grab walks to the edge middle (aMR_SetNicePos); targets = Place's
  rules; pull needs a walkable unit behind; move sound = plush carpet's floor sound (FLOOR_NPC000; sAdo_FloorTrgStart
  may be muted outdoors by sou_scene_mode, unverified: play by id if so); 1x2 turns like a lever around the end
  nearest the player (user: as indoors).
  - Stage A rotate: BUILT, Wine-harness seen (`ftr_run.py --turn`: 1x2 left + right, player lets go after).
    `pc_outdoor_ftr_turn` / `_turn_units` / `_turn_step`, hold_begin snaps (nice_pos), decomp: hold switch 4/5,
    rotate-state exit branch. Not seen: 2x2, blocked bubu in game. User: unique-code pieces (tiki torch, vanity
    mirror, regal lamp) lost their own draw for ~1 frame on a turn (rig freed, re-made next update): FIXED (U), the
    rig is set up again inside the turn.
  - Rotate user-tested 2026-10-25 (1x2, sounds, animations; 2x2 not found yet).
  - Stage B push: BUILT, Wine-harness seen (`ftr_run.py --push`: strain, slides, repeats, stops at a fence).
    `pc_outdoor_ftr_push` / `_relocate` (shared with the turn) / `_push_curve` (furniture_push.c keys), judge 9 / 2,
    hold switch 2 / 9 / 1. Floor sound: outdoors sou_scene_mode is 1, so sAdo_FloorTrgStart(FLOOR_NPC000) plays
    (earlier "muted" guess was wrong). User: slid way too fast -> FIXED (U): the room's keyframes run at speed 0.5
    (`cKF_SkeletonInfo_R_init_standard_stop`, c_keyframe.c:370), ~48 frames, not 1.0 as the research said.
  - Push user-tested 2026-10-25 (after the speed fix: "perfect").
  - Stage C pull: BUILT, Wine-harness seen (`ftr_run.py --pull`: repeated pulls on open ground; with the house step
    behind, the puff). `pc_outdoor_ftr_slide` (push + pull), `_walkable` (unit behind: placeable, same height, no
    column via mCoBG_Wpos2BgUtCenterHeight_AddColumn, not a hole / structure / reserved / non-item FG, no villager),
    `_pull_target`; hold switch 3 / 10. While pulled the piece doesn't block (its new units include the player's).
  - Pull user-tested 2026-10-25 (shapes, backing into different things). 2x2 turn / push / pull user-tested.
  - Cleanup pass DONE 2026-10-25 (no behaviour change; turn / push / pull harness re-run): `_strain_step` (push +
    pull judge), `_bubu`, `_bounds`, one direction table (`pc_outdoor_ftr_direct_step`, stick helpers on it),
    `pc_outdoor_ftr_strain` pairs in s_hold, judge doc as a code list, test `t_stick`.
- Sitting (user 2026-10-25, chairs / stools / sofas incl. toilet; no beds): BUILT, Wine-harness seen (`ftr_run.py
  --sit`: walks into a froggy chair's front, sits, stands). `pc_outdoor_ftr_sit_check` in update (aMR_SitDownFurniture:
  facing + stick within 15 deg of the edge normal, within 20.5 of the edge and along it, 15 frames, not holding)
  -> mPlib_request_main_sitdown_type1 with the furniture number (vanilla sit / stand sounds: toilet flush on stand).
  `pc_outdoor_ftr_can_sit`: stools any side, chairs / sofas from the front. No decomp change.
  User-tested 2026-10-25: red sofa (sound + sitting), toilet (sounds). Stools not found yet.
- Open, wanted later:
  furniture on furniture (second layer, sidecar only); room-dependent unique-code pieces (~88 files, one at a time).
- Undecided: count outdoor pieces for the Furniture Set / Chess Set goals (`pc_ap_furniture.c` scans house only);
  exact rectangle collision (move-bg) instead of round columns; allow umbrella / balloon / pinwheel when grabbing;
  Tortimer / lovely phone / tanabata messages on switch (skipped). Declined: 1x2 rotation retry, island / other towns.

## Furniture in wardrobes / dressers / closets (user, 2026-10-24; SHELVED for Pause menu Storage)
- Allow furniture in storage furniture: [`research/furniture_in_storage.md`](../research/20261024_furniture-in-storage.md) (gate, save layout, slot-0 / table-top
  layer clash, options A = slots 2-3 only, B = all 3 + no table-top spawn over storage). User leaned to B; but B breaks the save in other builds (vanilla / upstream), A doesn't.

## Quick Apply in Settings (user, 2026-10-24; DONE)
- Back with unapplied changes: Apply / Discard / Keep editing (Apply default; `pc_menu_draw_three_choice`).
  User-tested 2026-10-24: all three paths work.

## Runtime timer (user, 2026-10-25; DONE, user-tested)
- Pause menu "Runtime h:mm:ss" box above the version, bottom right (`pc_ap_draw_session`); `pc_ap_session_seconds`
  = SDL_GetTicks since the first play frame after launch (pause included, not reset by loading another save).
  Wall clock, not `play_frames` (frame-rate dependent with the frame limiter; the frozen-clock timer has that
  issue too: unmeasured guess, not looked into).

## Less Mail (user, 2026-10-25; BUILT (U), 0.5.4)
- Settings > Gameplay "Less mail" (off): skips Mom without present, HRA hints, Nook rare ad + new store leaflet,
  event leaflets (sale day, Crazy Redd's; added 2026-10-25), foreign-town villager letter. Hooks + list: [`research/less_mail.md`](../research/20261025_less-mail.md). Unit tests don't cover the hooks (decomp).

## Villagers don't wander far QoL (user, 2026-10-24; maybe, not designed)
- User couldn't find a villager who wasn't home. Vanilla: up to a third of villagers walk to the wishing well, another
  villager's acre, or a random empty acre (incl. train-track row and beach row) (`m_npc_walk.c`, `mNpcW_GetAloneBlock`).
  Idea: setting that keeps walkers near home (e.g. force `mNpcW_GOAL_MY_HOME`, or drop `GOAL_ALONE`).

## Easier town generation (user, 2026-10-24; maybe, not researched)
- New-town gen mode that makes the layout easier, e.g. Nook's, the post office etc. close together / near the player's house.

## Help tab in the text client (user, 2026-10-19; maybe, not designed)
- A "Help" tab in the AP text client listing hidden facts that matter for completion. Example from the user's run:
  ladybugs only spawn on grown pansies/cosmos, never on tulips, and not in rain (`ac_set_ovl_insect.c:1928`).
  Snails: same flowers, only in rain (thunderstorm = heavy rain, counts). Flower bugs ignore the outer 2 tiles of
  each acre and flowers with something buried under them (`aSOI_ins_field_fg_check_get`).
  Other candidates: per-bug/fish spawn conditions, fossil/shell rules, which items gate what. Verify each fact in code.
  Fact list (code-verified 2026-10-24): [`research/help_tab_facts.md`](../research/20261024_help-tab-facts.md). Found there: Timesanity stops the 10-minute
  beach shell refill (frozen minute 0 latches `mFI_SetShell`); only load refills.

## 1.0: allowed to break compat with 0.5.x (user, 2026-10-22; nothing decided)
- 1.0 may be a breaking release against earlier ones, to clean up things kept only for backwards compatibility that
  confuse players. Known so far:
  - The "Deprecated" option group (No Cockroaches, No Fishing Trash, Easier Critter Catch, Hidden Bug/Item Hints,
    Short Shop Talk): game settings since 0.5.3, the yaml options are ignored. Remove the options (their slot_data
    keys, DLL fields and `ap_settings.ini` keys are already gone in 0.5.3).
  - Add more here as they come up (old slot_data upgrade steps, `UT_ONLY_KEYS`, etc. if 1.0 drops 0.5.x seeds).

## Dropped ideas
- **Area access** (blocked acres / water, Beach Pass; dropped 2026-10-16, user): the bug and fish passes already
  cover it. Building passes (e.g. Museum Pass) are separate and still open. Research kept: [`research/area_access.md`](../research/20261015_area-access.md).
- **AP items in Nook's shop** (dropped 2026-10-13, user). Research kept: [`research/items_and_shop.md`](../research/20261008_items-and-shop.md) Q13.
