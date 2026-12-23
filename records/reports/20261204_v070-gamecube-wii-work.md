# 0.7.0 work: GameCube, Wii, traps and new checks

_Report date: 2026-11-19 through 2026-12-04. Covers the work log for this release line._

## Summary

The 0.7.0 line brought the AP build to GameCube/Dolphin and Wii (Nintendont fork), added Traps/DeathLink, Radiosanity, Beach Hints, Go mode, unread-mail deletion, Instant Goal Release, River Bridge, Arachnophobia and the shared C slot_data parser. This report covers the work through 0.7.0-rc4; the release is still in progress, with open items in `../todo.md`.

## Detailed work log

This is the migrated chronological work log for the period. It preserves the original session entries; facts that became standalone research are listed in `../history.md`.


### 2026-11-19: GameCube / Dolphin feasibility (discussion only)

- Outside request: apply our AP changes to the real decomp for Dolphin / Nintendont / modded GC. Measured 322 AP/feature
  hook calls in 89 `src/` files, ~7.9k lines of `pc_ap_*`. Proposed the split other AP GC games use (patched DOL/REL +
  RAM mailbox + Python client via Dolphin memory API, client inside the apworld). User wants the same apworld/yamls
  and an ISO patch as an extra download if it ever happens. Write-up: research/gamecube_port.md; plan.md links it.
  No code, no tests run (user exiting).


### 2026-11-19: notes repo moved to ignore/claude, ignore/ = reproducible only

- User: make the notes repo the whole wiki in `ignore/claude/`; `ignore/` keeps only reproducible data.
- Cleanup: untracked junk (old convo dumps, `probe/`, `stash/`, `fog_probe.txt`, root screenshots, `claude_start.sh`,
  `buildrun.sh`, `apquest_test.yaml`); files stay on disk in `ignore/`. Kept: 2 referenced images -> `media/`,
  `longflags.h` + `just_after_parttime.tar.gz` -> `archive/`, `item_gen/` -> `tools/`, `treesanity_short.yaml` -> `tests/apworld/yamls/`.
- History rewritten (user OK): filter-branch dropped the junk from every commit, gc: `.git` 13.8 MB -> 4.4 MB. Backup
  `ignore/ignore_repo_backup_2026-11-19.bundle`. The repo has a remote (`origin`, git.shsbs.xyz): needs the user's force-push.
- Move: `.git` + tracked files into `ignore/claude/`, `docs/` flattened to the root (repo = mkdocs docs_dir), root
  scripts -> `scripts/`, folder READMEs/NOTEs -> `index.md`; new index pages for scripts/, tests/, tools/, media/.
  `ignore/mkdocs.yml` = one `INHERIT: claude/scripts/mkdocs.yml` line (mkdocs refuses a config inside docs_dir;
  `restore.sh` makes it). `wiki_links.py check` now covers the whole repo.
- All generated output moved to `ignore/out/<repo path>` (wine prefix, venvs, game_out*, test out/, msgcache, roms,
  crash cache, pkl, glslang); every script/test/tool repathed (IGN = ignore/, outputs `$IGN/out/...`, chroot
  `/build/ignore/claude/...` + `/build/ignore/out/...`). Outer repo comments + generated headers repathed
  (`ignore/claude/...`; uncommitted, user commits), CLAUDE.local.md + memory updated.
- Found by ui_shot: its C step had no SDL include since 2026-11-14 (`pc_ap_ui_render.h` includes SDL3); fixed.
- Tests: run.sh full (44 files + sync + apworld spheres/UT/compat/AP general) OK, shaders/check.sh OK, ap_config.sh
  0 failed, ui_shot/run.sh OK (40 shots), ap_rig.sh 0 failed, mkdocs --strict clean. Not run: render/texpack/game
  harnesses (`*_run.py`), nes, run_ut_real.
- Follow-up (user): the outer repo pointed at private notes. Generators of committed code moved to the outer repo
  `pc/tools/ap/` (dump_museum, gen_catalog_data, dump_villagers + dump_msg, gen_sound_names, gen_ap_logo,
  gen_plant_marks, gen_all.sh; msg cache now `build/msgcache/`). Version rules now live only in code (`world.py`
  SLOT_DATA_VERSION, `pc_ap_state.h`); reference.md "Versions" keeps only our test machinery and points there.
  Research/test pointers in outer comments replaced by the inline fact or dropped. Found: dump_villagers read
  `npc_name_str_table.bin` from forest_1st.arc (it's in forest_2nd; a warm cache hid it), fixed. Outer: 19 modified
  + `pc/tools/ap/` new, uncommitted. Tests: gen_all --check 8 ok, run.sh subset + sync OK, build warning-free.
- Wrapup tests (after both rounds): run.sh full (C tests + sync + apworld spheres/UT/compat/AP general) OK,
  ap_config.sh 0 failed, ap_rig.sh 0 failed (3 phases), run_ut_real.sh 0 failed. Earlier this session: shaders/check.sh,
  ui_shot/run.sh OK. Also repathed the local wrapup skill (`.claude/skills/wrapup/SKILL.md`, not tracked anywhere),
  memory, CLAUDE.local.md (version rules -> code comments). Leftovers + not-run harnesses in plan.md.


#### 2026-11-19: notes layout vs the new global docs rules (review only)

- Checked the notes against the new global CLAUDE.md docs rules (ignore/claude repo, wiki, docs-hub). Already compliant:
  every folder has an index, root index links plan/history/folders, `mkdocs build --strict` and `wiki_links.py check` clean.
  `claude_historical.md` kept as the history file name (no link churn).
- docs-hub: only overlap is the Windows VM (`winvm/`, tooling.md vs ArchipelagoLite `research/windows-vm.md`); kept ours,
  no pointer added (user: fine as is). Loose files outside the repo in `ignore/` (item3_cutoff md, fog_probe.txt, probe/,
  stash/, oldconvos/) left alone, user's call.
- Wrapup tests: run.sh full OK (206 apworld tests, 0 yaml / UT regen failures), ap_config.sh 0 failed, ap_rig.sh 0 failed,
  run_ut_real.sh 0 failed. No code changes.


### 2026-11-19: 0.6.0 test status from the user

- User-tested (Linux, own GPU): Vulkan MSAA / resize / Precompile / AP text client work; tracker goal section flawless;
  favor done while disconnected banks and sends; tracker Shells / Catalog / Trees lines good. Removed from the plan
  checklist; still open there: Vulkan NES + texture packs (+ Integer / vsync / validation, Windows, iGPU).
- RC feedback: rc1 used for several full seeds, no reports; one Windows + NVIDIA full seed "all worked". No blockers.


### 2026-11-19: 0.6.0 final release prep (outer 15f56efe)

- All suites pass: run.sh full (C tests, 206 apworld, yamls x seeds 0 errors, compat), ap_config 0 failed, ap_rig 0
  failed, run_ut_real 0 failed. Clean full chroot build, no warnings.
- Harnesses after the notes move: ui_shot/run.sh OK (Checks %); game_run.py OK when run alone (first run all black:
  ran alongside render_check/texpack, shared Xvfb/Wine); render_check vulkan = known DIFFs only (msaa4 1.03% / 0.85%,
  map 260 px, title/museum/flower_bugs max 2); texpack_check PASS (GL, Vulkan, preload 1/2, cache).
- nes/run.sh fixed (broken since SDL3, not the move): SDL3 include path, no glad, pc_gpu_* + g_pc_render_w/h stubs
  in nes_harness.c. SMB warps movie plays to the end.
- freeze.sh 0.6.0: fixtures committed (1 MB). No bump: slot_data_version 5 = 0.5.5, sidecar already 4 (favor desync).
- CHANGELOG: "0.6.0" header + compat line (0.5.x seeds/slot_data; saves upgrade, then refused by older clients:
  `version > PC_AP_STATE_VERSION` check present since 0.5.5). Left for user: merge to master, tag, generate_release.sh.
- User released 0.6.0 (tag `v0.6.0` -> 15f56efe on master, final). Verified via the GitHub API: tag commit = tested
  commit, assets byte-identical to local `release/`, exe/linux binary only carry "0.6.0" (the "rc1" hits are the NES
  vrc1 mapper), apworld `world_version` 0.6.0. No local `v0.5.5` tag (v0.5.0-0.5.4 present): user to check GitHub.
- Changelog since rc1 reviewed with the user; old 0.4-era `crash_decode.py` path left as is.
- Wrapup: plan.md reorganised: 0.6.0 release sections -> `archive/v6_plan.md`; top = "Release 0.7.0: GameCube / Dolphin
  version" (next session; start from research/gamecube_port.md); still-open 0.6 items under "Open from 0.6".
  tooling.md: run game harnesses alone (black-shot false pass). Suites re-run on 15f56efe: run.sh, ap_config,
  ap_rig, run_ut_real all 0 failed.


### 2026-11-19: 0.7.0 start

- Branch 0.7.0; `world_version` bumped to 0.7.0 in `apworld/animal_crossing/archipelago.json` (CMake reads it; `slot_data_version` stays 5 until a key/id change). GameCube/Dolphin discussion started (research/gamecube_port.md).


### 2026-11-19: 0.7.0 GC probe, steps 1 + 5 (autonomous session)

- ROM: main.dol + foresta.rel from the CISO match config hashes; extracted to `orig/GAFE01_00` (gitignored). decomp
  tools download fine; `--build-dir` broken upstream (hardcoded assets include), build in `build/GAFE01_00`.
- Finding: fork `src/` fails MWCC in 88 units (71 already on upstream snapshot 5fb5dee9); 29 after nullptr/stdbool.
  Original-object fallback (`scripts/gc/gc_configure.py`) links static.dol only with whole jaudio/JSystem/Famicom
  libs; foresta needs `powf` (upstream dt code) and GRAPH grew, so fallback is unsafe. Needs user OK for decomp edits.
- Dolphin apk 2603a + DME work in the sandbox: shm shim (62.5 MB /dev/shm < 64.25 MB arena), DME patch for the shim
  path, Dolphin launched as child (ptrace_scope 1). Flatpak install refused by the permission classifier.
- No outer-repo changes (only gitignored `orig/`, `build/GAFE01_00`, `build.ninja`, `include/compiler/`).


#### 2026-11-19: GC probe plan agreed

- Real decomp = ACreTeam/ac-decomp (cloned `ignore/out/ac-decomp`); `tools/gc/strip_pc.py` (TARGET_PC unifdef).
  Fork vs port base (~7030f2ee): 517 files differ for MWCC (dt ~187, upstream-port ~163, ours ~167).
- User decisions: keep testing on Dolphin 2603a; decomp edits / redesigns allowed for all of 0.7.0 (plan first);
  dt constant 1.0 on GC (vanilla); no ac-decomp update yet; build NES/JSystem/audio from source. Decision 2
  (in-place C89 vs #ifdef/#else ac-decomp copy for big upstream rewrites) not understood: explain again.
  Phase 1/2 written into plan.md.
- Wrapup tests: run.sh full OK (206 apworld), ap_config 0 failed, ap_rig 0 failed, run_ut_real 0 failed. No outer code changes.
- Decision 2 settled: (a) shared C89 rewrite in place everywhere, big upstream files included.


### 2026-11-19: 0.7.0 phase 1 built (autonomous session)

- GC build of our tree from source (`configure.py --non-matching`, NonMatching units now built too) boots to the
  title demo in sandbox Dolphin 2603a, 5 min stable at 60 frames/s. Changes: nullptr / stdbool / PC_DIAG headers
  (`pc_diag.h` -> `include/`), dt forced 1.0 per frame on GC (measured real-time dt spikes first), `DTCONV_*` identity
  on GC + `DTCONV_FRAMES` for 18 direct powf calls, C89 rewrites in ~20 units, ks_nes_core brace bug, emu64 `.sbss2`.
- foresta.rel +59 KB loaded vs vanilla. 361 units non-matching (baseline file in research/).
- PC regression: warning-free full build, unit tests OK, render_check identical except the version text.
- New tools: scripts/gc/gc_disc_build.sh, gc_boot_check.py, tools/gc/unit_diff.py; Dolphin frame dumps via Vulkan
  headless + PyAV (tooling.md). Outer repo changes uncommitted for the user's review.
- Same session: pad input via Dolphin's Pipe device (`scripts/gc/gc_pad.py`); the GC build ran the vanilla intro
  (K.K., train, blank names) to the new town's station (media/2026-11-19_gc_build_intro_to_town.png).
- Heap check (scripts/gc/gc_heap_check.py): zelda_arena free in a new town 2.86 MB (vanilla 2.95 MB); the REL growth
  comes out of the play arena.
- Outer changes committed by the user as 11fb74b5 ("huge refactor for mwcc build"). dt options A-D discussed: keep A
  (dt fixed 1.0), B (constant-1 macro on GC) approved as a fallback if needed (plan.md).
- Wrapup tests: run.sh full OK, ap_config 0 failed, ap_rig 0 failed, run_ut_real 0 failed. Next: phase 2 in a fresh
  session, starting with a research + decisions pass (mailbox layout, GC backend behind ap_archipelago.h, client shipping).


### 2026-11-19 (later): GC phase 2 (mailbox + client probe) DONE

- Decisions (user): throwaway GC probe module (phase 3 swaps in the real modules, one codebase), Favor 1 + Small Bell
  Credit, slot_data space only, client scans MEM1 for the magic, PC fixture save for tests. Real hardware not ruled out
  (any RAM bridge can move the mailbox).
- PC fixture GCI loads on the GC build (`scripts/gc/gc_save_boot.py`): harness tests skip the intro.
- Built: `AP_HOOKS` define (PC + GC non-matching), 3 hook sites moved; `gc/` (mailbox header, backend of
  `ap_archipelago.h`, probe); `apworld/animal_crossing/gc_client.py`; `configure.py` links gc/ units into foresta.rel.
- `scripts/gc/gc_ap_e2e.py` PASS: item lowers the loan, Favor 1 reaches the server and back. Memory: -36,608 bytes of
  arena (mailbox 35 KB). PC build warning-free, unit tests OK (`-DAP_HOOKS` added to run.sh flags), GC unit list +2
  (hook files). Detail: research/gamecube_port.md "phase 2".
- Wrapup tests: run.sh full OK, ap_config 0 failed, ap_rig 0 failed, run_ut_real 0 failed. Next: phase 3 in a fresh
  session, starting with a research + decisions pass (plan.md "Phase 3").


### 2026-11-19 (later): GC phase 3 designed, stages 1-3 built (autonomous session)

- Decisions (user): card storage = ini text in its own memory card file; GC overlay = status line + toasts + mini
  tracker; Settings = trimmed page (Gameplay + AP tabs) in the GC pause menu if memory allows; player names in the
  mailbox; no offline mode on GC (a "deluxe" GC version exists); GC pause menu = PC one minus Quit (AP pages,
  Storage, Date & Time, Settings, Save if not ridiculous), opened with B+Z; no ImGui client on GC.
- Research (research/gamecube_port.md "phase 3 research"): MWCC 3.0a5 takes `-lang=c99` (1.3.2 / 2.6 don't), so
  the shared C99 `pc_ap_*` code builds unchanged for GC; GC card flow (NES save as the model, hook next to
  `mCD_create_famicom_file`); core AP >= 0.6.1 ships dolphin-memory-engine.
- Built: `pc_ap_platform.h` (PC `pc_ap_platform_pc.c` / GC `gc/gc_ap_platform.c`); `pc_ap_state.c` split (file I/O
  in `pc_ap_state_file.c`; GC `gc/gc_ap_state_card.c` = RAM image + card file "DobutsunomoriP_AP", 1 block);
  facade + 25 logic/overlay units linked into foresta.rel (configure.py `AP_GC_UNITS`, 3.0a5, `AP_GC_UNIT`);
  probe deleted; full backend (names, toasts, hash set of checked locations, status/host/slot lines); mailbox v2;
  `apworld/animal_crossing/gc_slotdata.py` (ctypes mirror of ap_slotdata, fill = ap_slotdata_fill) + client v2;
  hooks: graph.c frame + overlay (AP_HOOKS), m_card.c card load/save, title Start gate; 6 decomp statics opened
  for AP_HOOKS.
- Verified: GC build warning-free (new code); PC full build warning-free, unit tests all OK; new tests
  test_gc_slotdata (346 slot_data jsons: Python bytes = DLL bytes) + test_gc_mailbox (header offsets); every
  ap_slotdata offset in the mirror = MWCC's (scripts/gc/gc_offsets.py); gc_ap_e2e.py PASS twice (slot_data in,
  Start gate, fixture town, credit amount from slot_data off the loan); overlay draws on GC (status, version, toast).
- Not verified: the card file write/read (needs a save in game), real checks sent from the game on GC.
- Later same session: stage 6 (launcher component, requirements.txt, DME ImportError message); stage 4 tooling
  (tools/gc/hook_sites.py, hook_blocks.py: 166 pure / 22 mixed TARGET_PC hook blocks), not converted yet.
  scripts/gc/gc_offsets.py (struct offsets as MWCC 3.0a5 / 1.3.2 see them; both agree on common_data/Private_c).
  Full PC test suite OK after the overlay test stub fix. Session ended on token limit.


### 2026-11-19/20: GC phase 3 stage 4 (autonomous session)

- All pc_ap_* hook sites in src/ on AP_HOOKS (166 pure blocks via hook_blocks.py --convert, 22 mixed by hand, helper
  blocks, C89 fixes for MWCC 1.3.2, beach draw type on GC); units pc_ap_newgame/villagers/beach_logo added; GC title
  Start calls pc_ap_villagers_apply; Short Shop Talk moved. Only the PC title menu stays PC-only.
- Measured: title zelda_arena free -41,728 vs stages 1-3. GC e2e PASS, PC build warning-free, tests OK, unit
  baseline 385 (new = hook sites).
- gc_ap_e2e.py --save: in-game save at the house gyroid writes the AP card file, a second boot reads it (credit not
  paid twice); negative check with the file deleted fails as expected. New scripts/gc/gc_errors.sh.
- Outer repo changes uncommitted (user reviews): src/ hook sites, include/m_player_lib.h, configure.py,
  pc/include/pc_ap_beach_draw.c_inc.


### 2026-11-20: GC phase 3 stage 5 (title card check)

- User decisions: refuse a plain card town; check before Start. Built async (one card step per frame, no stall)
  instead of the blocking read proposed first; refusal reasons on the status line; card in/out re-checks; new-town
  free-block check; static 40 KB card work area (-44,736 title arena).
- gc_ap_e2e.py: harness-written AP file for the fixture, CARD=plain/other/empty modes, --save now needs the game's
  write (a false pass found). All PASS; PC build warning-free, tests OK. Outer repo uncommitted (gc/, pc/ facade +
  platform, ac_animal_logo.c title condition).


### 2026-11-20: GC heap peaks per scene (stage 7 paused for it)

- Stage 7 (GC pause menu) research + decisions (plan.md stage 7 block); paused to answer "is GC memory tight?".
- New harness scripts/gc/gc_heap_watch.py: DME poll of zelda_arena per scene, Resetti flag cleared, player position,
  walk-to, town map from Save fg, house door tables patched so the door leads to any scene. sheet() clears old shots.
- Result (research/gamecube_heap_peaks.md, user's late AP save, Dolphin 2603a): >= 2.47 MB free in every scene
  measured (house main floor / basement lowest); our build costs a constant ~389 KB vs vanilla. Not measured: NES.
- Decided (user): no cut list; 7a+7b+7c to be implemented without a shapes review (overnight timers), Overlay tab on
  PC and GC, GC global settings in the mailbox stored by the client.


### 2026-11-20: GC stage 7a: pause menu core on GC

- NES heap row added (1.20 MB free on our build in the famicom state, lowest point); heap write-up done.
- GC pause menu: pc_pause_menu.c + AP pages in the REL, GC pad adapter gc_ap_pause_pads (B+Z, padmgr hook),
  decomp guards TARGET_PC -> AP_HOOKS (graph.c draw, m_play.c freeze, famicom_emu.c NES flag,
  m_field_assessment.c l_good_block_num). Menu costs 46,688 bytes of play heap.
- Found: the harness pad mapped the analog triggers, resting half pressed = game read L + R held (blocked the
  resume drain); gc_pad.py no longer maps them.
- Verified in Dolphin (screens: open, AP list, Fish page, back out, walk again); e2e PASS; PC build + tests OK.


### 2026-11-20: GC stage 7b (partial): Save / Date & Time on GC

- GC save steps in play frames before the fade (new reload step SAVING, pc_ap_reload_prepare / _fade /
  _save_tick, pc_ap_plat_save_in_play: PC 0 = unchanged synchronous path, GC 1). Verified in Dolphin: pause Save
  writes the town and the AP card file (applied= present).
- Blocked: after the save the reload hangs in pc_ap_time_reload_main on GC (mCD_LoadLand outside a play scene,
  probably). Fixed on the way: ac_animal_logo_misc.c NULL play guard TARGET_PC -> AP_HOOKS (wrote through NULL).
  Options written in plan.md (recommend: GC Save = save and keep playing; Date & Time = save + back to title).
- Harness: gc_heap_watch.py "exec" step (running game state).


### 2026-11-20: GC stage 7b done: Save / Date & Time reload on GC

- Reload hang: graph thread deadlocked in arena_lock (zelda_malloc from mCD_LoadLand in the trademark state, arena
  bzeroed by play_cleanup). Fix pc_ap_plat_reload_arena: GC temporary zelda_arena from the trademark THA around the load.
- Date lost: the town reacted to the date jump (Cherry Blossom Festival scene) during the save frames, rebuilding
  zelda_arena under the card write (invalid frees, save failed). Fix pc_ap_play_hold at the start of Game_play_move
  (pause + GC save step, world held). m_play.c hook now calls it.
- New tools: scripts/gc/gc_gdb.py (Dolphin GDB stub client, thread backtraces), gc_reload_debug.py, `rtc` step.
- Verified in Dolphin (Save, Date April 4 -> 5, both in one session); e2e PASS; PC build + tests OK.


### 2026-11-20: GC stage 7c: Settings on GC + Overlay tab

- pc_settings_menu.c shared (PC-only rows / bindings / restart behind TARGET_PC); GC tabs Gameplay (6) / Overlay /
  AP; new Overlay tab on PC too (status / tracker always, toast time / count, AP text client moved from Video).
- GC global settings: mailbox v3 gset section + generations; gc_client.py stores them in a JSON in the AP user dir.
- Verified in Dolphin (apply, store, restore on next boot) and PC screenshot; tests + e2e OK. Stage 7 complete.


### 2026-11-20: GC gameplay batch 1 (for playtesters)

- User wants playtesters on GC; asked why the remaining gameplay options weren't on GC: hooks still on TARGET_PC,
  Resetti in PC-only pc_m_card.c. User picked batch 1 (Resetti, instant text, bite sound, less mail), OK'd a
  Resetti hook in m_card.c; outdoor furniture out of scope for now (not dropped).
- Built: guards moved to AP_HOOKS (m_mark_room hook moved for C89), m_card.c mCD_SetResetInfo hook, gset +4
  (mailbox, gc_ap_port.c, gc_client.py), GC Gameplay tab 10 rows.
- Verified: Resetti both ways in Dolphin (new scripts/gc/gc_resetti_check.py), tab screenshot, e2e PASS, builds
  warning-free, tests OK. Outer repo uncommitted (user reviews).
- Same day: user starts an extended GC playtest; answered readiness (client works in harness, never run from the
  launcher GUI or against flatpak 2606a; global settings JSON verified once). Checklist written:
  research/gamecube_playtest.md. Wrapup without tests (user).


### 2026-11-20: GC disc patcher

- User asked how to distribute the GC build. Decided: release-fixed bsdiff4 deltas of main.dol + foresta.rel.szs
  inside the apworld (shipped on GitHub Releases as before), USA rev 0 only, input ISO/CISO (RVZ: convert in Dolphin),
  output a full but packed ISO (28 MB, not 1.4 GB).
- Built: apworld/animal_crossing/gc_patch.py (patch / make CLI, launcher TOOL "Animal Crossing GameCube Patcher"),
  .gitignore for data/gc/, generate_release.sh GC build + make step. Verified: CISO + ISO input identical output,
  file contents, zipped-package load, component registration, boots to title in Dolphin 2603a.
- Same day: full-disc sha1 check (boot area + every file, mismatches named) and read-back verify of the written ISO
  (user asked; aimed at "patched and it doesn't boot" reports). Each failure case tested.
- Same day: plan.md cleanup (user: "giant block of text"). 698 -> 146 lines: 0.7.0 section reduced to state / next /
  unseen, finished sections dropped, version-grouped "open from 0.x" lists merged by kind, ideas as one-line links.
  Verbatim pre-cleanup copy: archive/plan_2026-11-20.md. Rule going forward: done work leaves plan.md (history keeps it).
- Same day: MWCC warning census (176, all decomp; research/gamecube_port.md). GC overlay cut off at the edges: cause =
  the game's own VI panning (598x464 of 640x480), not Dolphin. User chose padding over full-frame (keep vanilla look):
  GC overlay edge gap 13 / 7 units (`pc_ap_overlay.c`), PC unchanged. GC e2e PASS + frame dump checked, PC build clean.
- 2026-11-20: GC pause Save crash on a brand-new town (user, Dolphin 2606a): reproduced in the sandbox with an empty
  card. Cause: player select keeps calling `mCD_InitGameStart_bg` after its success (`strum_timer -1 <= 0`), the cut-off
  run leaves stale card work-area pointers in `l_memMgr`; the town's bg_winter_item actor lands there; the Save mounts
  the card into them, the trashed draw list runs away and the matrices overrun into the graph thread's stack; the
  crash handler restarts at once. Notes: research/gamecube_port.md "New-town Save crash"; repro
  scripts/gc/gc_newtown_save.py; Dolphin logging / no-breakpoint workarounds in tooling.md. Fix proposed, not applied.
- Same day: new-town Save crash fixed (user go): `ac_npc_p_sel_schedule.c_inc` calls the game start only while
  `strum_timer == 0.0f` (AP_HOOKS; vanilla line in #else, matching build unchanged). gc_newtown_save.py PASS, e2e PASS,
  GC warnings 176, PC build + unit tests OK. User needs a fresh patch to retest.
- Same day: user saw "build log ... starting over" + full MWCC rebuilds: my ninja 1.9 (log v5) and the user's newer
  ninja shared the repo's `.ninja_log`. Now Claude builds GC in `~/ac_gc_build` (`scripts/gc/gc_build.sh`, `GC_TREE`),
  harnesses repointed; outputs byte-identical, no-op rebuild 2 s. User gets one last full rebuild.
- Same day: GC client logs Dolphin status changes once (`set_dolphin_status`: waiting / found, waiting for the game /
  connected / lost Dolphin / lost the game), no traceback when Dolphin closes mid-read. Sandbox test: start, close,
  restart Dolphin = one line each; e2e PASS. Game-reset ("lost the game") case not run.
- Wrapup 2026-11-20: tests/run.sh (206 apworld tests + C tests) OK, ap_config.sh OK, ap_rig.sh OK, run_ut_real.sh OK.
  Save timing measured (sandbox): ~13 s card write (vanilla mCD_SaveHome_bg: main, backup, others ~4 s each) + ~11 s
  reload; user fine with it (no trimming). Outer repo uncommitted: ac_npc_p_sel_schedule.c_inc, gc_client.py.
- 2026-11-20: GC pause menu trigger reworked during the user's playtest: B+Z -> Z -> Start (outside game menus) ->
  final: Z held + Start, or Z while the inventory is open (`g_pc_pause_inv_open` from `pc_ap_play_hold`, GC only);
  Start closes from any page (Settings: like B), drain keeps Start from the game. Built, not run in Dolphin.
- 2026-11-20: GC client Items / Checks tabs (research/gamecube_client_tabs.md): `gc_client_lists.py` (rows),
  `gc_client_aplite.py` (aplite's `ctx.aplite_tabs()` hook, verified in its source), `gc_client_kvui.py` (make_gui,
  flat list). tests/gc/client_tabs_check.py ALL OK; kvui untested (no kivy on musl).
- 2026-11-20: GC game enhancements (context lost mid-task, resumed from the diff): new define `GAME_ENHANCEMENTS`
  (PC CMake + GC configure.py) for the gameplay QoL sites in src/ that were `PC_ENHANCEMENTS`: bells to wallet,
  d-pad tools / menus / text, net/rod tree shaking, donation picker, indoor mail delete. C-stick camera, widescreen
  culling, PC title menu stay `PC_ENHANCEMENTS` (user: leave C-stick out). Fixes GC AP shell / tree item pickup:
  `pc_ap_ground_pickup` sat inside the `PC_ENHANCEMENTS` block, so GC put them in the pockets with no check; now
  under `GAME_ENHANCEMENTS || AP_HOOKS`. GC warnings 176, PC clean, unit tests + gc_ap_e2e PASS; the pickup itself
  not run in Dolphin.
- Wrapup 2026-11-20 (2): tests/run.sh (206 apworld + C) OK, ap_config.sh OK, ap_rig.sh OK, run_ut_real.sh OK,
  gc_ap_e2e PASS (dolphin_setup.sh rerun after a sandbox reset). Answered: GC client has no fixed port (CommonClient
  /connect; Dolphin via memory). Outer repo uncommitted: the GAME_ENHANCEMENTS diff (+ earlier GC files).
- 2026-11-21: user: GC music plays through scene fades (title Start, new-town villager). Found an upstream PC port bug
  in shared jaudio: `sub_sys.c` 16-bit command queue on GC's u8 positions drops the rest of a frame's commands at every
  wrap (+ 65k-iteration loop). User go: GC gets vanilla queue, vanilla `Nap_CheckSpecChange`, no cpubuf underrun
  printf (all `#ifndef TARGET_PC`). New probe `scripts/gc/gc_bgm_fade_check.py`: title wait ends at timer 56 on
  vanilla, old and fixed (= music fade timing matches vanilla in the sandbox, no audio backend); queue wraps vanilla
  662 / old 561 / fixed 628. So the fix is real but the user's symptom wasn't reproduced; new-town p_sel path not
  probed. dolphin_setup.sh rerun (sandbox reset). GC + PC build clean.
- 2026-11-21: GC favor failed on accept (flower contest, then "already got the videotape back"): strict quest expiry
  was TARGET_PC only -> `TARGET_PC || AP_HOOKS` (m_quest.c:179). Drag marking in m_tag_ovl.c -> GAME_ENHANCEMENTS.
  GC + PC build clean, gc_ap_e2e PASS; favor itself not run on GC. Sweep of TARGET_PC gameplay blocks (two agents)
  -> research/gamecube_target_pc_sweep.md: Treesanity tree drawing, hints, renovation, house order, shop fruit slot
  missing on GC; BUGFIXES not defined on GC. Awaiting user go.
- 2026-11-21 (user go: everything but map divination / plant vision): GC gets the AP call sites (`TARGET_PC ||
  AP_HOOKS`: tree AP draw, bee / item / catalog / bug hints, shop fruit slot, house order, renovation, store leaflet),
  crash guards (`TARGET_PC || BUGFIXES`), and `-d BUGFIXES` (cflags_foresta + cflags_static; m_field_info.c mixed
  declaration fixed). GC warnings 174, PC clean, tests/run.sh OK, gc_ap_e2e PASS, gc_bgm_fade_check PASS,
  gc_newtown_save PASS after harness fixes (osShutdownStart looked up via nm; pause = Z+START). Sweep / review:
  research/gamecube_target_pc_sweep.md. Not run on GC: trees, hints, renovation, NES visuals.
- 2026-11-21: fixed three bugs inside BUGFIXES branches (PC + GC): decal circle init cleared 1 of 3 entries
  (m_collision_bg_column.c_inc), Jingle same-acre check block_x vs bz (ac_ev_santa_move.c_inc), str_x_table missing
  terminator (m_mail_check_ovl.c). Builds clean, tests/run.sh OK.
- 2026-11-21: GC gameplay batch 2 (user go): map divination + plant vision on GC (units, GAME_ENHANCEMENTS hooks,
  gsets 15/16, Gameplay tab rows). Heap measured: 154,688 B first, 143,360 of it plant vision's whole-field fade
  tables -> 16x16 wrapping grid (user go; PC too), final 14,496 B. Dolphin shots OK (research/gamecube_port.md),
  e2e PASS, PC clean, tests OK. Harnesses: static addresses via gc_boot_check.static_sym (heap watch / check had a
  stale malloc_arena address).
- Wrapup 2026-11-21: tests/run.sh OK, ap_config.sh OK, ap_rig.sh OK, run_ut_real.sh OK. Memory gc-guard-choice
  added (guard by meaning; static_sym for harness addresses). Plan: fresh-patch retest list. CLAUDE.local.md:
  BUGFIXES now on GC too. Outer repo uncommitted: jaudio sub_sys/cpubuf, m_quest, m_tag_ovl, AP call sites,
  crash guards, BUGFIXES (configure.py, m_field_info.c), BUGFIXES-branch fixes, map divination / plant vision GC
  wiring (configure.py, m_map_ovl.c, bg_item*, gc/, gc_client.py, pc_settings_menu.c, pc_planting.c fade grid,
  pc_map_divination.c rounding).
- 2026-11-21: GC client (aplite) crashed after a server disconnect: reset_server_state sets ctx.slot = None but keeps
  checked/missing_locations, so the Checks tab's lookup_in_slot asserted. Guard in gc_client_lists.py check_groups +
  item_rows (slot None -> empty list; shared with the Kivy client). Smoke-tested with a fake ctx.
- Wrapup 2026-11-21 (aplite fix): test suites skipped (user: not needed). Wiki check + mkdocs strict clean. Changelog
  insert went wrong once (sed appended to every line), restored from the previous commit and redone. Outer repo
  uncommitted: gc_client_lists.py.


### 2026-11-21: real hardware direction (discussion)

- Talked through real-hardware targets for the GC build (Dolphin only so far). User: Wii homebrew is the likely
  direction (Wii-mode build with a libogc SDK layer, Wi-Fi to a relay PC first). Written up in
  research/gamecube_port.md "Wii homebrew"; plan.md Ideas links it. Step 0 stays the Nintendont / Swiss boot test.
- Same day: user idea adopted as preferred: a Nintendont fork whose kernel syncs the mailbox over TCP to a relay PC
  (same ISO as Dolphin, no SDK port). Nintendont's BBA emulation shows the kernel can network during gameplay. New
  real-hardware item: PPC cache flush/invalidate around the mailbox. Full Wii build kept as fallback.
- Wrapup 2026-11-21 (real-hardware discussion): notes only, no code changes; test suites skipped (user: not needed).
  Wiki check + mkdocs strict clean.


### 2026-11-21: GC user test + apworld size

- User tested the GC build in Dolphin: works, incl. held-X drag select, sound fades and the other PC enhancements.
- Apworld 3.98 MB: 3.87 MB is `data/gc/foresta.rel.szs.bsdiff4` (main.dol diff 21 KB, Python ~60 KB). Likely cause
  (unmeasured): Yaz0 stream shifts, so bsdiff vs vanilla .szs ~ whole file; diffing the decompressed rel would
  shrink it. User: leave as is.
- User released a GC Dolphin RC for testers. Priority: fix tester reports before Nintendont work; user may try a boot
  test meanwhile. plan.md: dropped the done retest list, added the RC line.
- Stock Nintendont boots the patched ISO (user). Nintendont fork researched + designed (research/nintendont_fork.md):
  in-repo `nintendont/`, combined IP/status + ISO picker screen, per-seed card via loader handshake, kernel TCP RAM
  server, hardcoded settings, wait forever. Not started.
- Nintendont milestone 1: `nintendont/` (pinned SHA + COPYING + FORK.md), `Dockerfile.nintendont` (old devkitPro from
  Leseratte's archive, sha256-pinned), `build_nintendont.sh` (out of tree, serial), `build_podman.sh --nintendont`;
  Claude: scripts/nin_build.sh (debroot + zip shim). Clean build OK, 5 upstream warnings. User's podman path not run yet.
- Nintendont milestone 2 (built, untested on hardware): "Animal Crossing AP" branding, updater + Settings menu off,
  own `/acap_cfg.bin`, `ApFixedSettings`, autoboot when the saved ISO exists (hold B = picker). Details in
  research/nintendont_fork.md.
- User tested milestone 2 on a real Wii: works. Hold-B autoboot window to be replaced by a wait-screen button in milestone 3.
- Nintendont milestone 3 built (not run on hardware): start screen `ap_wait.c` (IP, client status, picker on A,
  waits for both), TCP 38290 text handshake `CARD <name>`, per-seed card `/saves/<name>.raw` via CheatPath in loader +
  kernel. tools/wii_card.py for testing. Same 5 upstream warnings.
- User: Nintendont start screen, their icon (title_text.py output) and bright background work on the Wii. Two follow-ups in plan.md.
- Wrapup 2026-11-21 (Nintendont milestones 1-3): tests skipped (user). Memory nintendont-fork added; CHANGELOG 0.7.0
  Wii loader entry; CLAUDE.local.md layout line for `nintendont/`. Wiki check + mkdocs strict clean. NOT verified:
  milestone 3 handshake / per-seed card on hardware (start screen itself seen by the user).
- 2026-11-21: Nintendont start screen gray text 0x666666 -> 0x2A2A2A (`ap_wait.c`, built). Icon gap item dropped (user
  uses Claude's title.png). Next agreed: client side first (one client, `gc_client.py` Wii backend + CARD handshake),
  then kernel server; Wii discovery via UDP under discussion.
- 2026-11-21: Nintendont milestone 4a (built, not on a Wii): UDP discovery on 38290 in `ap_wait.c` (`ACAP?` ->
  `ACAP 1 <game> <card>`), `apworld/animal_crossing/gc_wii.py` + `wii_task`/`wii_step`/`/wii` in gc_client.py (one
  client; names the card once the slot is known). Test tests/gc/wii_check.py (fake Wii) passes. Start screen text now
  says the client finds the Wii by itself. Next: 4b kernel server.
- 2026-11-21: Screen margin (user: CRT overscan cut the overlay; photo in ignore/). Settings > Overlay 0-10% (PC
  settings.ini `screen_margin`, GC gset 17 / gc_client GSET_NAMES append), overlay edges via `pc_ap_overlay_edge_x/_y`,
  yellow corner marks while the row is selected. User decisions: setting not automatic; menus never float: main + AP
  list either centred or at fixed `LIST_SHIFTED_CX` 110, only when `pc_ap_overlay_tracker_box` would overlap them,
  decided per list visit; full-screen pages untouched. Verified in Wine with tracker_run.py `--margin 0/10` (shift
  forced once by a reverted temp edit). PC + GC builds clean; tests ok; wii_check added to run.sh. Not on a CRT yet.
- 2026-11-21: Full-page scale with the screen margin (user: fixes the rating corners and the edge-hugging list rows
  at once): `pc_menu_set_page_scale` in pc_menu_util (applied in pc_text_draw, pc_menu_fill_rect, pc_menu_dim_box;
  exact passthrough at 1), set around pause subpages and all Settings pages; corner marks unscaled. Margin 0 =
  pixel-identical to outer HEAD (render_check compare pause/title/town vs a reference built from a reverse-patched
  copy; chroot_build.sh now honours CB_REPO). At 10% the Town Rating sits over the game's clock HUD (under the dim).
  generate_release.sh: Wii zip with apps/AnimalCrossingAP/ (+ COPYING.txt) and a nintendont source zip; packaging
  lines tested here on nin_build output, the podman part only runs on the host.
- 2026-11-21: generate_release.sh moved to the outer repo root (user commits it): needs `ARCHIPELAGO=<checkout>`
  (Python: ARCHIPELAGO_PYTHON, else its .venv, else python3; links worlds/animal_crossing if missing); no ignore/
  or ap_env.sh use. Our call: `ARCHIPELAGO=ignore/Archipelago ./generate_release.sh [rcN]` (reference.md).
  Apworld step checked in the sandbox; builds are host-only (podman).
- 2026-11-21: Venvs split (user): generate_release.sh defaults ARCHIPELAGO to ignore/Archipelago, offers to clone
  `AP_VERSION` 0.6.7 (shallow) if missing, and owns `.venv-release` in the clone (uv 3.13 + ModuleUpdate -y +
  typing_extensions re-pin). Claude's ap_env.sh venvs moved to ignore/out/claude_venv/{glibc,musl} (+ python/ for
  uv's base on musl); old .venv-musl* in the clone deleted; the clone's old `.venv` is unused now (user may delete).
  Bump AP_VERSION in the script when moving to a new Archipelago.
- 2026-11-21: nintendont/ line endings: disk copies rewritten from the index (144 files; user-approved git checkout)
  so `git add` stops warning; 6 root-gitignored upstream binaries (Windows .exe tools, prebuilt loader.dol,
  HID_Test.dol) deleted after a tracked-files-only build proved them unused; FORK.md says so.
- 2026-11-21: Nintendont 4b + 5 built: kernel ap_server.c (net bring-up, TCP 38291, P/F/R/W/L, 4 KB log ring ->
  /acap_kernel.log from the main loop), game mailbox via uncached mirror (+ cached slot_data / items copies),
  gc_client game_sync_task (Dolphin or Wii, worker thread), wii_check fake kernel, tools wiiload.py / wii_ram.py.
  Dolphin e2e PASS; wii_check OK; kernel + GC builds clean. User decisions: port 38291, uncached if it works, log
  buffered with a read command, Claude gets Wii access over the network.
- 2026-11-21: Wii network bring-up with the user. Guest 2.4 GHz network only accepts the Wii with the full legacy
  set (b rates, WMM off, ...). Router reaches the Wii (ARP + ping), the PC on the same guest network doesn't (ARP
  FAILED, even a static ARP entry times out): unexplained. Loader bug found: libogc net_accept returns -EINVAL for a
  NULL address (checked in libogc.a's disassembly), so ap_wait.c never accepted the handshake (milestone 3 bug);
  fixed with a sockaddr buffer, rebuilt.
- 2026-11-21: Wii hardware: wiiload works (Claude -> HBC), start screen discovery + handshake OK after the accept
  fix. Kernel: kd open -10 made the first server give up (fixed: IP first, startup steps optional); then it
  listened/accepted but hung on the first receive (buffers in kernel memory); moved all IPC buffers to soHeap.
- 2026-11-22: Wii kernel server debugging (many wiiload rounds): flush/invalidate on every IOS call; replies in one
  send (two small sends = ~2 s per request); listen retries; start screen serves the last kernel log (`LOG`) and
  takes `EXIT` (tools/wii_card.py --log / --exit); loader no longer net_deinit()s before boot (IOS58 is reloaded
  before the start screen, so the game's IOS is the start screen's). Root cause found for the garbage socket
  parameters / freeze: ApServerInit passed the stack's start to thread_create (IOS wants the top) -> the thread
  overwrote kernel data below it; now do_thread_create with the top. Hardware result pending.
- 2026-11-22: Wii kernel server WORKS on hardware: stack-top fix, no invalidate after IOS calls, aligned partial
  recv/send, priority 0x70; GC client stayed connected 90 s to the game on the Wii (local AP server, e2e seed),
  overlay CONNECTED on the TV (user). Remote quit `Q` (kernel flag -> PADReadGC Home exit) returns to the HBC in
  10 s: rounds now run unattended. Client: NintendontRAM lock, 10 s timeout, mailbox address hint, loss reason in
  the status line.
- 2026-11-22: Cleanup + polish: dropped the sock.c-handle experiment (SOCKGetSockFd); start screen lingers after
  every reply (ApFinishClient) and waits ~0.5 s before booting, so the client gets "OK" (was a reset). Unattended
  round verified 3x (wiiload -> card -> client 90 s connected -> quit -> HBC). wii_check covers Q + address hint.


### 2026-11-22: wrapup (Nintendont milestones 4a-5, screen margin, release script)

- Session summary (details in the 2026-11-21/22 entries above): Wii discovery + card handshake, kernel RAM server
  working on the user's Wii (client connected, remote quit), uncached mailbox + cached slot_data/items copies,
  screen margin + full-page scale, generate_release.sh at the outer repo root with its own .venv-release,
  Claude's venvs moved to ignore/out/claude_venv, nintendont/ line endings + dropped unused upstream binaries.
- Docs: research/wii_kernel_networking.md (rules), research/nintendont_fork.md (story), scripts/wii/ (rounds).
- Tests at wrapup: run.sh full PASS (0 failed, apworld 206 OK), ap_config.sh PASS, ap_rig.sh PASS,
  run_ut_real.sh PASS, gc_ap_e2e (Dolphin) PASS.
- NOT verified: a real AP play session on the Wii (user's seed, client-driven card handshake, items/checks in game);
  screen margin / page scale on a CRT; generate_release.sh end to end (podman, first .venv-release); the guest
  Wi-Fi PC<->Wii ARP failure (worked around through the router).


### 2026-11-22: Wii link review + fixes

- Review of kernel server / start screen / client / game link: [wii_link_review](../research/20261122_wii-link-review.md).
  User Q&A, then all fixes (user go):
  - Kernel `ap_server.c`: `W` invalidates before writing (stale ARM cache lines reverted game words on flush);
    `so_poll` between requests (newcomer replaces the client, 30 s quiet drops it; blocking fallback if poll
    fails); network/listen retries endless; re-listen after 5 failed accepts; stale comments fixed.
  - `sock.c`: SOCKAlarm thread gets its stack top (upstream bug, `// AP:`).
  - Client: one header read + one tick/state write per idle sync (13 -> 2 round trips), texts only on change,
    send ring only when non-empty, restart detection via `gset_client_gen`, LocationChecks once per id, Wii
    request timeout 10 -> 5 s (F gets 30 s). Game: client-alive window 5 -> 10 s.
- Tests: wii_check (+ sync test: 2 requests, restart, vanished mailbox), gc_ap_e2e PASS, test_gc_mailbox /
  test_gc_slotdata OK; kernel + GC builds warning-free. Not on hardware yet.
- 2026-11-22: `/wiilog on|off` (opt-in, user: window + file): `WiiLogWatch` in gc_client fetches the kernel log
  ('L') every 30 s over the game connection (a separate watcher would replace the client), new lines via
  `gc_wii.log_tail` (ring overlap; gap marker on no overlap), plus a link timing line; to the window and
  `animal_crossing_gc_wii.log`. wii_check covers log_tail, collect, emit, /wiilog and game_sync_task wiring.
- 2026-11-22: sync pacing 0.1 s -> 1 s (`SYNC_SECONDS`, user): server events already wake the loop, so only
  game -> server news (checks, goal, settings Apply) waits up to 1 s; bursts > 64 checks take a second per 64.
- 2026-11-22: connection tab replaces `/wiilog` and the kvui server-bar label (user decisions: tab named after
  the system, coloured per system; status changes in main log + tab; kernel lines + timing always, tab + file).
  New `gc_link.py` (GameLink), `gc_client_lists.link_title/link_info`, aplite `LinkPane` (renames its tab via
  TabbedContent), kvui `LinkTab` (renames the tab's label widget). Client calls `Utils.init_logging` now (log
  file); connection lines to the file via `FileLog`. Waiting text "Looking for game on Dolphin or Wii".
  Detail: [gamecube_client_tabs](../research/20261120_gamecube-client-tabs.md). tabs_venv recreated (stale python link).
- 2026-11-22: FIRST REAL WII PLAY SESSION (user): aplite client + latest kernel/client, `/wii 192.168.3.185`
  (broadcast discovery can't cross from the LAN to the guest subnet), connected, status good, menus work, checks
  sent. Wii link review fixes thereby running on hardware (poll replace-client path itself not exercised yet).
- 2026-11-22: GC client looks for the AP game on every bridge that answers (Dolphin first, lazily; the Wii only
  asked when Dolphin lacks it), so Dolphin running another game no longer hides the Wii (`find_game` in
  game_sync_task; wii_check: hooked Dolphin without mailbox + fake Wii -> Wii). Loader header: console type moved to
  the Firmware line ("Animal Crossing AP (Nintendont 6.510)" ran into "Home: Exit", user photo on the CRT).
  Client hint "/wii <address>" for split networks: waiting for user feedback.
- 2026-11-22: `docs/setup_en.md` "GameCube Version (Dolphin or Wii)" (user: short, main points + frustration
  points): patcher, client (Start blocked until connected, Game tab), settings kept by the client, Dolphin card per
  seed (refusal reasons), Linux ptrace_scope tip (unverified), Wii zip + games folder + start screen + per-seed
  card, `/wii <address>` for split networks.


### 2026-11-22: wrapup (Wii link review, connection tab, first Wii play session, setup docs)

- Session summary (details in the 2026-11-22 entries above): Wii link review + fixes (kernel W invalidate, poll /
  newest client wins, endless retries, sock.c stack top; client 2-request sync, restart via gset_client_gen, 5 s
  timeout, 1 s pacing; game 10 s window), connection tab (gc_link.py, replaces /wiilog; client log file via
  init_logging + FileLog), client finds the game on any bridge, loader header fix, setup docs GC/Wii section,
  generic GC loader idea + prior art (Nintendont-AP ap-bridge PoC, wii-ra-adapter).
- First real AP play session on the Wii (user): connected, menus, checks.
- Tests at wrapup: run.sh (full, incl. apworld + AP general) 0 failed; ap_config 0 failed; ap_rig 0 failed; real
  UT 0 failed. Also this session: wii_check, client_tabs_check, gc_ap_e2e PASS; kernel + GC builds warning-free.
- NOT verified: poll replace-client path on hardware (kill + restart client), kvui connection tab (no kivy here),
  new loader header on the TV, Linux ptrace_scope tip in the setup docs, saves / NES card space on the Wii.
- Outer repo: all of it committed by the user (up to 866c8304 "cleaning up everything, docs").


### 2026-11-22: outdoor furniture on GC, memory check

- Question only, no code. Memory fits (models already in the REL; our state ~100 KB measured vs >= 1.20 MB free).
  Open: GC storage of the list, POLY_OPA display list fill in town, draw time. Written up in
  [outdoor_furniture](../research/20261024_outdoor-furniture.md) (GameCube feasibility); user: not starting yet.
- Wrapup: tests skipped (user).


### 2026-11-22: texture pack preload crash (0.7.0-rc2 user report)

- Linux, Vulkan, preload on: segfault in a shared lib ~9 s in, during `pc_platform_init`; preload off fixed it.
  Real pack (ACHD V25, 1.2 GB) preloads fine on RADV dGPU/iGPU (+57 MB VmSize); lavapipe runs out of 32-bit address
  space. Likely the user's driver keeps texture memory in-process. Detail: [texture_pack_test](../research/20261114_texture-pack-test.md).
- Done (user chose 1 + 3): Textures help line ("Preload can crash big packs on some drivers") + README note;
  crash report: `pc_crash_init_info` (os + modules) before `pc_platform_init`, new `pc_crash_init_gpu_info` after.
  Win + Linux builds warning-free; Linux `--crash-test` report lists the driver libs. Early-crash path not forced.
- Not done: preload size cap (option 2). User's GPU still unknown.


### 2026-11-22: Music / Sound effects volume (user request)

- Settings > Audio "Music" + "Sound effects" (0-100, step 10, live; settings.ini `music_volume` / `effects_volume`).
  PC only (`PC_ENHANCEMENTS`), NES on Master only (user decisions 1-4).
- Hook: one decomp spot, `Nas_MainCtrl` in `src/static/jaudio_NES/internal/effect.c` (applied_fade_volume x
  `pc_audio_group_volume`, `pc/include/pc_audio_volume.h`, in pc_audio.c); groups 1/3 = music (BGM0/BGM1), 0/2/4 =
  effects (SE incl. ambience, furniture instruments + gyroids, animalese). sqrt factor because jaudio squares
  the volume.
- Verified: SDL disk audio driver on the native build (title boot, RMS per second): music 0 leaves only the logo
  voice, effects 0 only the music, music 50 = exactly half amplitude. Not heard in town (ambience, animalese, K.K.).
  Win + Linux builds warning-free.


### 2026-11-22: Shuffle Hourly Music (player request)

- User decisions: per seed (Town Generation, not changeable in game), 1:1 permutation of the 24 hour themes, PC +
  GC, only the hourly town music (a broader music option may come later).
- apworld: `shuffle_hourly_music` Toggle; slot_data `hourly_music` = world.random permutation of 1-24 (song per
  hour 0-23), [] when off; SLOT_DATA_VERSION 5 -> 6 (0.7.0's bump), upgrade step "6" adds `hourly_music: []`.
- Client: `ap_slotdata.hourly_music[AP_HOUR_NUM]` (after starting_villagers; GC mirror gc_slotdata.py too), only a
  full permutation kept, else all 0. New `pc_ap_music.c` (PC_SOURCES + configure.py AP_GC_UNITS), hook under
  AP_HOOKS in `mBGMFieldNorm_bgm_num_get`. Weather variants follow the song id (Sou_BgmTenkiConv), no extra code.
- Offline json `hourly_music: []` + readme lines; docs/game_info_en.md cosmetic options; CLAUDE.local.md.
- Tests: test_ap_slotdata (keep / reject cases), compat dump line, GC slotdata cases (valid / repeat / short) +
  offset, check_spheres yaml hourly_music + slot_data check. run.sh slotdata set 0 failed (GC mirror 349/349),
  apworld run (hourly_music + default yamls, UT, compat) 0 failed. Same seed same list, other seed differs.
  Win / Linux / GC builds clean (GC MWCC warnings all pre-existing files). gdb on the native town scene: hook
  called (hour 12, song 13), returns the slot_data entry when set. Not heard in game; not run on GC/Dolphin.


### 2026-11-22: wrapup

- Plan: single slot_data parser cleanup (GC client forwards raw JSON, one shared C parser) marked HIGH PRIORITY
  (user: maintainable without AI); memory design-preferences got the rule.
- tooling.md: SDL disk audio recipe, real texture pack location, gdb on the stripped native build.
- Tests at wrapup: run.sh full (C tests, sync, apworld spheres / UT / compat, AP general 206) 0 failed;
  ap_config 0 failed; ap_rig 0 failed; real UT 0 failed. Wiki check + mkdocs --strict clean.
- NOT verified in game: Music / Sound effects sliders in town (ambience, animalese, K.K.), Shuffle Hourly Music
  heard in town / on GC Dolphin, Textures help line on screen, early-crash report path.
- Outer repo: all of it committed by the user (73dcf479 crash/preload, 5604332f audio sliders, 6636509c hourly music).


### 2026-11-23: shared C slot_data parser, stage 1 (pi)

- First pi-run brief kept in `ignore/pi-briefs/` (user reads briefs to tune prompts); token tracking started in
  `pi ledger` (private) (first task: break-even or better).
- Decision (user): GC upgrades old slot_data in Python (already does, `gc_slotdata.py`), PC in C++; the shared C
  parser only sees current JSON. Shared file lives in `pc/src/`.
- pi built `pc/src/pc_ap_slotdata_parse.c` (+ `.h`, jsmn v1.1.0 in `pc/lib/jsmn/`, sha verified against upstream,
  licence copied) and `tests/test_pc_ap_slotdata_parse.cpp`: byte-identical structs vs `ap_slotdata_fill` over 349
  fixtures + 7 hand cases (raw and upgraded). 1077 tokens max (9.8 KB), 2048-token static array (32 KB), no
  parent links (O(n^2) scans; measure on GC). Deviations only on input the apworld never sends (non-string names:
  default instead of a C++ throw; >INT_MAX never wraps into range; bad escapes -> U+FFFD).
- Claude review: build warning-free, run.sh slotdata set 0 failed. Not yet called anywhere, not in `AP_GC_UNITS`
  (no MWCC compile yet). Next: stage 2 (PC uses it, GC client forwards raw JSON, drop the Python mirror).


### 2026-11-23: shared C slot_data parser, stage 2 (pi)

- PC: `pc_ap_slotdata_parse.c` built into the DLL (out of `PC_SOURCES`, so clangd no longer indexes it, like the
  other apclient sources); `ap_slotdata_fill` = dump + parse wrapper; old read_* / fill body gone; upgrades stay C++.
- GC: mailbox v4, `slotdata` = 16 KB JSON text + `slotdata_len` (offset checks gone); game copies once and parses;
  client upgrades in Python + compact dumps, refuses newer / too large; `gc_slotdata.py` deleted. +61 KB GC bss
  (mailbox +12 KB, cached copy 16 KB, tokens 32 KB). MWCC 3.0a5 took the parser unchanged.
- Tests: `test_gc_slotdata.cpp` deleted; `test_pc_ap_slotdata_parse` now asserts hand cases + Python upgrade path ==
  C++ upgrade path (same json, same struct bytes) over all fixtures (`tests/gc/slot_data_py.py` writes the Python
  half); check_slotdata.py = mailbox header only; check_apworld_sync reads the C parser's tables.
- Claude review: chroot build 0 warnings, run.sh full 0 failed; pi's gc_build + gc_ap_e2e PASS (Dolphin 2603a).
- GC timing (Dolphin timebase, pi): parse 6.5 ms typical, 12.3 ms catalog_max, JSMN_PARENT_LINKS -13% at best; cause
  = per-key rescans of the top-level object. Native i686 96-200 us. Open, optional: one-pass lookup.
- Wrongly typed name strings now default instead of refusing the seed (apworld never sends them).


#### 2026-11-23: wrapup

- Tests skipped at wrapup (user). Last runs this session: chroot build 0 warnings, run.sh full 0 failed (after
  stage 2); GC build + gc_ap_e2e PASS by pi only.
- Next: user updates the pi tooling; then the one-pass parser lookup (plan.md) as a pi brief.
- NOT verified: GC on a fresh patch with the user's Dolphin 2606a / Wii (mailbox v4); parse timing on hardware.


### 2026-11-23: slot_data parser one-pass key lookup (pi)

- Brief `ignore/pi-briefs/2026-11-23_slotdata_onepass.md`, report `ignore/pi-report_slotdata_onepass.md`.
- `pc_ap_slotdata_parse.c`: 71-key table of the top-level keys the fill reads, one walk fills `sd_top_value[]`
  (284 B bss); `sd_obj_get(d, 0, key)` = table read; unlisted keys fall back to the scan; nested `bell_credits` scans.
- GC Dolphin parse: typical 6502 -> 812 us, catalog_max 12252 -> 2658 us, 16 KB 6519 -> 1199 us. Native i686
  99/199/104 -> 17/60/20 us. Remaining: jsmn_parse 57-74%, so < 1 ms needs a faster tokenizer (not worth it now).
- Claude review found one deviation: a key ending in `\u0000` matched under the old strcmp but not under the new
  length compare; fixed (strlen of the decoded name), case added to pi's differential harness
  (`ignore/pi-slotdata_onepass/diff_cases.py`: 407 documents, old vs new parser, 0 differ).
- Test `test_pc_ap_slotdata_parse.cpp` gained pi's escaped / duplicate / near-miss key cases + table checks (3500 checks).
- Claude reran after the fix: chroot build 0 warnings, run.sh full 0 failed, gc_build OK. gc_ap_e2e PASS by pi
  only (before the one-line fix).


#### 2026-11-23: wrapup (one-pass parser)

- Tests: run.sh full 0 failed (after the NUL-key fix), ap_config 0 failed, ap_rig 0 failed, real UT 0 failed.
- NOT verified: gc_ap_e2e after the one-line fix (pi's PASS predates it); GC timing on hardware; mailbox v4 on the
  user's Dolphin 2606a / Wii. Outer repo: stage 2 + one-pass parser uncommitted (user's).


### 2026-11-23: GC e2e after the NUL-key fix; GC gameplay options to pi

- gc_build + disc build + `gc_ap_e2e.py` PASS (Claude, Dolphin 2603a) on the one-pass parser with the NUL-key fix.
- User: release runs / launcher GUI / Dolphin 2606a already done many times; dropped from plan.
- pi brief `ignore/pi-briefs/2026-11-23_gc_gameplay_options.md`: verify the 9 Gameplay options on GC (verify only).
- pi result (gameplay options on GC): 5 verified on vs off (no cockroaches, hidden item / bug hints, instant text,
  less mail), 4 code-only (fishing trash, easier critters, short shop talk, bite sound), none broken. Claude checked
  the hive screenshots + logs, moved the harness to `scripts/gc/gameplay/` (output `ignore/out/gc/gameplay`),
  reran the plumbing test from there (PASS). Detail: research/gamecube_port.md.
- `scripts/procs.sh`: self-excluding pgrep replacement (pgrep -f wait loop matched itself earlier).


### 2026-11-23: beach hints designed; item research (pi)

- Decisions in research/beach_hints.md (yaml option default off, 10% of own locations, LocationScouts
  create_as_hint=2, uniform random unchecked/unhinted own locations, AP letter into pocket letters (yaml, default on),
  refusal when disconnected / letters full, client picks the location, sidecar counter, GC mailbox v5).
- pi: no bottle in the game; envelope `obj_letterT` recommended (draw slot 90 is NULL today), fortune card / scroll /
  stationery as alternatives; user may draw an own texture instead.
- Beach hint look built (user picked the scroll + AP icon, direct colour): `pc/res/ap_scroll.png` -> gen_ap_logo.py ->
  `pc_ap_hint_logo.c`, id 0x2545, own draw type in the 4 bg_item tables, render scene `ground_items` (vanilla
  scroll, AP shell, AP scroll). PC chroot build + GC build clean; screenshot in media/. Outer repo changes uncommitted (user's).
- Beach hints stage 1 (pi, Claude review): options Beach Hint Percentage (10) / Beach Hint Gives Letter (on), DLL
  `ap_hint_location`, `pc_ap_beach_hint.c` + facade (`PC_AP_BEACH_HINT` PC define), refusal hook (NA_SE_41C), letter
  with font-width cuts, sidecar v5 `[beach_hint]`. Review fixes: slot_data stays v6 (beach keys ride the 0.7.0 step),
  player name keeps "'s" when cut. Verified: chroot build 0 warnings, run.sh full 0 failed, new tests 40 + 9,
  gc_build OK, letter_hint render, ap_hint_rig PASS (moved into tests/). Not seen in game.
- ignore/ cleanup: blocked by Claude Code's rm safety check; user: leave it.
- `scripts/chroot_build.sh`: plain bind falls back to `--rbind` (pi's bwrap has read-only sub-mounts; plain bind = EINVAL in a user namespace, reproduced with a nested unshare). pi needs no wrapper copy any more.
- Beach hints stage 2 (pi, Claude review): GC via mailbox v5 + gc_client.py, facade split into PC/GC backends
  (`AP_BEACH_HINT`). Review fixes: uniform PC pick, client no longer stuck on a lost scout (+ test). Verified: chroot
  build 0 warnings, run.sh full 0 failed (incl. test_gc_beach_hint 23, check_client_hints), ap_hint_rig PASS,
  gc_build OK, gc_ap_e2e PASS, gc_ap_e2e_beach PASS (Dolphin 2603a). Note fixed: hint item id is 0x2542.


#### 2026-11-23: wrapup (beach hints)

- Tests: run.sh full 0 failed, ap_config 0 failed, ap_rig 0 failed, real UT 0 failed (after both beach hint stages
  and the review fixes). Wiki: wiki_links + mkdocs --strict clean. CLAUDE.local.md: beach hints entry + offline list.
- NOT verified in game: scroll washing up on the beach, B pickup + refusal sound (disconnected / letters full),
  letter on PC, option off, real Wii, user's Dolphin 2606a. Outer repo: stage 2 uncommitted (user's).
- Open from this session: `PC_AP_BEACH_HINT` -> `AP_BEACH_HINT` define remains (unit test has no backend stubs).


### 2026-11-23: GC patcher on the command line

- User asked whether the patcher component takes args (like aplite.sh passes to clients): it didn't (`run_gc_patcher`
  dropped them). Official pattern for file-less tools = Install APWorld (path arg, else dialog); per-seed patch clients
  use file_identifier, not applicable (one disc per version). Decision: args = CLI `<in> [out.iso]`, no verb (`make`
  stays standalone-only), no args = GUI; called directly, not via `launch`, so exit code/output reach the shell.
- `gc_patch.run_cli` + `__init__.run_gc_patcher`. Tested via Launcher.py: missing file, non-USA disc (with and without
  out), bad arg count -> message + exit 1. NOT tested: a successful patch (no vanilla USA disc in the sandbox).


### 2026-11-23: `/wii_iso` disc image upload (pi)

- Decisions (user): `/wii_iso <path>`; file on the boot device `/games/ACAP_UPLOAD/game.iso`, overwritten, no
  cleanup; size check only (hash maybe later); boots once, never saved as default. Detail: research/nintendont_fork.md.
- pi implemented loader + client + staged test/tool. My review fix: pre-upload game captured at upload time
  (`ApKeepSavedGame`), so an A-picked game survives an upload. nin_build clean (no new warnings), wii_check OK.
- NOT verified: real Wii (transfer, speed, FatFS write, boot of the uploaded image, /acap_cfg.bin unchanged).


### 2026-11-24: `/wii_iso` first hardware run fixes

- User test: "Lost the Wii" during upload, one connection reset, then 26.6 MB sent and "ERR cannot rename".
  Measured: Wii answers UDP during upload but up to 0.73 s late; client's 0.5 s window -> false "lost".
- Fixes (approved 1-3 + rename fix as found bug): discovery window 2 s + lost after 3 rounds + no wii_step during
  upload; messages reworded ("this time only; your saved game stays the default"), reset -> "reason on the Wii's
  screen"; stall 30 -> 60 s; no .tmp/rename (direct game.iso), FRESULT in file ERRs. nin_build clean, wii_check OK.
- Clarified to user: disc image is one saved path (not per seed); the memory card is per seed.


### 2026-11-24: `/wii_iso` works on the Wii

- Wording: client says "Sending X MB to the Wii at IP. Game starts after upload." (user).
- Drove the Wii myself (EXIT -> HBC -> wiiload -> uploads). Every upload failed at the end with FR_DISK_ERR, even
  100 KB: `disk_ioctl` had no CTRL_SYNC, so f_close/f_rename always failed. Fixed in diskio.c; 100 KB and the full
  26.6 MB patched ISO then OK. 0.11 MB/s, card writes 16.8 s of 249 s: network-bound (cause guessed, see research).
- Wii left on the start screen with the uploaded game chosen, no card yet.


#### 2026-11-24: wrapup (patcher CLI + /wii_iso)

- Tests: run.sh full 0 failed (incl. wii_check), ap_config 0 failed, ap_rig 0 failed, real UT 0 failed. Wiki:
  wiki_links + mkdocs --strict clean.
- NOT verified: patcher CLI successful patch (no vanilla USA disc here); uploaded image booting with a card;
  /acap_cfg.bin unchanged after an upload; beach hints in game (user hasn't tested). Outer repo: 4 files uncommitted
  (gc_client.py, gc_wii.py, ap_wait.c, diskio.c), the user's to commit.


### 2026-11-24: GC lost check on quick tree pickups

- User (Wii): picked up 3 AP pears quickly, only Pear 1 + Pear 2 were sent. Cause: `gc/gc_ap_backend.c`
  `ap_location_checked` only knew the server's checked list (the DLL also counts its own sends, `g_ap_checks`), so
  the second pickup before confirmation got Pear 1 again and the ring dedup dropped it. One-shot senders (trees,
  beach) lost it for good; repeating ones (museum) didn't care.
- Fix: game-side sent set (`gc_ap_sent_set`, cleared only at boot, like the DLL), consulted by
  `ap_location_checked`; it replaces the ring scan. Full ring = not marked. Test `tests/test_gc_backend_send.c`
  (includes the backend with stubs). GC build clean. Not run on the Wii yet.
- Slowness (3-5 s per send): user's link timing on Wii = sync median 230-430 ms, worst up to 1.9 s, ~23 syncs/30 s.
  Not changed yet; see the reply / plan.


### 2026-11-24: Wii link latency: batched syncs, 0.5 s pause

- Measured on the user's Wii (read-only probe `scripts/wii/wii_latency.py`, client closed): ~175 ms per request,
  pipelined batches of 2/4/8 all ~380 ms; RST round trip ~90 ms. Detail + estimate in
  [research/wii_link_latency.md](../research/20261124_wii-link-latency.md).
- gc_client: sync = header read + one pipelined batch (`Mailbox.begin/end`, `NintendontRAM.batch`); ring read +
  send_tail last in the batch, ids sent after it returns; goal StatusUpdate after the checks; on a failed batch the
  text cache and toasts are redone. SYNC_SECONDS 1.0 -> 0.5 (user OK'd after the Wi-Fi load estimate).
- Tests: wii_check batch cases (order, >4 KB split, refusal), run.sh gc suite 0 failed, gc_ap_e2e_beach PASS (Dolphin,
  fallback path). NOT verified: on the Wii (user to test with their game), a game-sent check through the batch in e2e.


#### 2026-11-24: AP Scroll -> AP Hint, wrapup

- User on Wii: sends "a lot faster" with the batched client; beach hints + letter work (full letter slots not tried).
- Item name "AP Scroll" -> "AP Hint" (user): `pc_ap_logic.c` name string (PC + GC), option docstrings, comments
  (incl. a comment in `src/game/m_name_table.c`), changelog / notes / e2e script. Id + graphic unchanged. PC + GC builds
  clean; beach hint / logic tests pass.
- Plan: player request "random letter background on every AP send"; Wii check of the lost-check fix + new name.
- Wrapup tests: run.sh full 0 failed, ap_config 0 failed, ap_rig 0 failed, real UT 0 failed. Wiki: wiki_links +
  mkdocs --strict clean.
- Outer repo: user committed it all (7d44d338 batch + lost check, b4308b09 AP Hint).


### 2026-11-26: sandbox moved to Arch

- User switched Claude's container from Alpine to Arch (`ignore/claude.sh`, `agent-podman --big --pacman`).
- `ap_env.sh` detected the sandbox by `/etc/alpine-release` (would have used the user's venv/output/port 38281 on Arch):
  now `/run/.containerenv`, venv `ignore/out/claude_venv/sandbox` (gc scripts + hint rig paths updated).
- `tests/shaders/check.sh` uses the system glslang when present. claude.sh: dropped `dolphin` (KDE file manager),
  added wine, xorg-server-xvfb, dolphin-emu, vulkan-swrast, vulkan-tools, xdotool. Chroot build verified on Arch, warning-free.
- Kept: debroot chroot (pinned mingw + /opt SDL3/OpenSSL), linroot, Dolphin shm shim (still a podman /dev/shm limit, untested).


### 2026-11-26

- New Arch container checked: chroot build, unit tests (all pass), strict wiki build, pi-run all work.
- Radiosanity designed (user): toggle (off), song count 1-55 (55, random subset), aircheck out-of-logic toggle (off;
  villager-house plays send checks even for unreceived songs). Songs = items into `music_box`; check = song plays 2 s
  on a stereo at home; logic = song item only (house starts with a stereo, catalog re-order). Music goal % (85).
  Pause "Other goals" entry with tabs Furniture Set / Chess Set / Radio. PC + GC, delegated to pi in 3 parts.
- Radiosanity built by pi (3 parts). Store logic = `timesanity.shop_open_rule` (what the user wanted). GC needed no
  extra code (shared modules + AP_HOOKS). 4 decomp hooks: ac_my_room.c, ac_my_room_move.c_inc, ac_npc_totakeke.c,
  ac_npc_totakeke_talk.c_inc. Claude fixed tests: stubs in 4 C tests, Radio rule in check_spheres.py. slot_data v7.


### 2026-11-26 (late): pi batch, instant goal release, GC weather

- pi: Instant Goal Release option (`instant_goal_release`, slot_data v8, drops K.K. rule from logic, no K.K. letter); user committed 543e91a7.
- pi: GC weather stuck after pause Date & Time reload. Cause: GC card save spans play frames, mTM_time writes the new date into renew_time, so the load skips the day's weather roll. Fix: reload flag + AP_HOOKS check in mEnv_DecideWeather_NormalGameStart. Uncommitted in the outer tree, user said leave it.
- pi: GC freeze/crash research hung on Dolphin, killed. Moved to plan.md for next session, followed by a big code review.


### 2026-11-27: Letter Paper random_per_letter

- User request (plan): random stationery on every AP letter/send. New `LetterPaper` choice
  `option_random_per_letter = -1` ("Random Per Letter") in Town Generation. Not called `random`: AP reserves the exact
  string for "roll one for the seed".
- Default stays `random` (one paper for the seed). `from_text` is overridden so AP's `random` only rolls 0-63 and never
  picks the per-letter value; compat fixtures unchanged (check_compat all 0.5.0-0.6.0 yamls pass).
- C: `letter_paper` parses -1..63 (`pc_ap_slotdata_parse.c`); `pc_ap_mail_build` uses `(int)(fqrand() * 64)` when
  paper < 0 (same file for PC and GC). Test `test_pc_ap_mail` random paper cases (30/30); slotdata parse 4120/4120,
  sync check sees C -1..63. General suite 206 OK; sphere check on a random_per_letter yaml 1 seed 0 errors.
- Docs/changelog done; also `docs/game_info_en.md` one line. Old in-progress 0.7.0 clients warn/fall back to airmail
  on -1 (expected). Not seen in game yet; plan line added.
- Outer repo: 7 files uncommitted for user review (options.py, slotdata parse, mail.c/.h, ap_slotdata.h, docs, plus
  the existing uncommitted weather fix/out/ from 2026-11-26).


### 2026-11-27: code review since the Wii link review + fixes; GC acre freeze investigation

- Review of 866c8304..6e021c92 (mostly pi: parser, beach hints, radiosanity, instant goal, weather, /wii_iso):
  [code review 2026-11-27](../research/20261127_code-review-2026-11-27.md).
- Acre freeze: the game runs on an 8 KB graph thread stack on GC; static tool `tools/gc/stack_depth.py`, then a
  Dolphin watermark (stacks are 0xFD-filled): peak 3416 / 8192 B, acre crossings don't raise it. Ruled out; still
  unreproduced (2 players, Dolphin + Wii, maybe snow). pi's soak moved to `scripts/gc/gc_acre_soak.py`;
  `dolphin_run.py` works with Arch's Qt dolphin-emu (run under xvfb-run).
- Fixed (user: all bugs + consistency): K.K. stale "AP item" line, beach hint second pickup / count, GC sent set
  cleared on a new client, slot_data back to 7 (rc3 shipped 6; radiosanity + instant goal one step), stale texts,
  parser style, dead ftr draw. Decomp: `ac_npc_totakeke_talk.c_inc` hook reordered (AP_HOOKS only).
- CHANGELOG: instant goal, weather fix, these fixes. Tests: PC build warning-free, GC build, run.sh 0 failed,
  gc_ap_e2e PASS. Outer repo uncommitted (user's).
- Round 2 (user): radio logic moved into pc_ap_radiosanity.c (+ test), hint name function, listened list cached by
  checked generation, instant goal sent once per session; radio sync cache dropped (reload case). Tests: PC build
  warning-free, GC build, run.sh 0 failed, gc_ap_e2e PASS.
- GC diagnostics log (user: "as much logging as we can" for their full-seed Dolphin test; in rc4 for everyone):
  mailbox v6 diag section (state snapshot, event ring, watchdog alarm, crash record via wrapped OS error handlers,
  self-test), `gc/gc_ap_diag.c`, client `gc_diag.py` (FROZEN / CRASH / STUCK? + 2 min history), `tools/gc/diag_addr.py`,
  `scripts/gc/gc_diag_check.py` (12/12 in Dolphin 2609), player docs in `docs/setup_en.md`. Cost measured ~1 us/frame.
  AP `OSReport` calls -> `APLOG_*`. Found: Dolphin turns byte stores to the uncached mirror into word writes; the
  pause menu input hold never ends while a pad reads a held bit (reproduced with the C-stick; fix proposed, not
  made); soak harnesses used the wrong pause combo (B+Z, is Z+Start). Correction: GC crashes restart at once.
  [gc_diagnostics](../research/20261127_gc-diagnostics.md).
- Pause menu input hold fix (user: go, then wrap up without testing): per-button hold on GC (`gc_ap_pause_pads`,
  `gc_ap_pause_held`) and PC (`padmgr.c`); diag `hold` = hidden buttons, client note instead of STUCK?. Not built,
  not tested (plan.md lists the checks).


#### Later session: GC client fix, todo intake, acre freeze fixed

- GC client crash `reads.pop(0)` IndexError (user, Dolphin, AP fruit pickup): the new diag reads were
  queued before `sync_batched`, whose `get_gsettings()` (`Mailbox.read`) flushed the batch and dropped them (the
  `assert` is stripped in the frozen AP build). Diag reads now queued after `sync_batched`, popped from the end;
  `Mailbox.read` raises instead of asserting. GC client checks pass; not re-run in Dolphin.
- GC acre-transition freeze (user's Dolphin savestate + diag log; likely the rc3 softlock reports):
  `SHRINE_ACTOR` (upstream delta-time `texture_frame`) is 0x2E4 vs GC's 0x2E0 structure slots, corrupting the next
  structure's `part` -> actor list cycle. Fix (user OK'd decomp change): `ac_structure.c` 0x300 slot union on all
  builds + compile-time size checks. GC + PC build clean, GC e2e PASS; freeze itself not reproduced on demand.
  New: `tools/gc/state_actor_walk.py` (Dolphin 2606 savestate = LZ4 block at 0x40). [gc_acre_freeze](../research/20261127_gc-acre-freeze.md).
- Plan intake (all in plan.md): radiosanity music player marks + doubled "K.K. K.K." names (cause `radiosanity.py:28`);
  map divination town ball (research by another AI found in `ignore/oracle/`, copied to research/map_divination_ball.md);
  Priority section for traps + holiday checks; item_name_groups for "any" hints (server `!hint <group>` verified in
  MultiServer.py); Go mode goals tab (decided: rename Other goals, do-now first, Saturday night, PC + GC); L/R tabs;
  two-column radio list + AP logo proposal (parked with open questions, next session with the pi jobs).
- Wrap-up tests: run.sh (C + apworld + AP general), ap_config, ap_rig, run_ut_real: all 0 failed.


### 2026-11-27 (evening): pi batch, traps design, stereo test scene

- Verified the pause input-hold fix: PC build warning-free, GC build, run.sh 0 failed, `gc_diag_check.py` 11/11 in
  Arch dolphin-emu (player walks with the C-stick held after closing the pause menu).
- pi (reviewed, ledger rows): song items renamed "Song: <name>" + apworld item group "Museum Items" (`!hint Museum
  Items`; no version bump); L / R switch tabs on tabbed pages, PC + GC (review fix: pad L / R bindings instead of
  fixed LB / RB, test fixture fixed, 11 checks); two-column Radio tab + AP logo on owned, unlistened songs in the
  house stereo grid (one AP_HOOKS line in `m_music_ovl.c`).
- New `--render-test stereo` scene (`--radio-owned` / `--radio-ap` song lists, parser + test subset in
  `pc_ap_radiosanity.c`, `tests/render/stereo_shot.py`). It found 2 bugs in pi's logo pass: nested
  `OPEN_POLY_OPA_DISP` overwrote the menu's display list (no window, icons with the logo texture) -> glue takes /
  returns the caller's Gfx*; texcoords 1024 on a 16x16 texture -> 512. User saw both in game; logo looks a bit uneven
  on GC (16x16 hand-pixelled art at ~1:1, left as is).
- User: listening clears the logo (GC); radiosanity listen test brief dropped.
- Traps designed with the user ([traps](../research/20261127_traps.md)): OptionCounter weights (equal default), trap % capped at
  75% of free filler, DeathLink = AP's option + own weight map, bee sting sends; traps: bees near the player, gyroid
  face (clears on a reload after 10 min play), Resetti next load, pitfalls (1-5 in the 5x5), weeds (2-3 days),
  cockroaches, foliage colour (10 min). Dropped: mirroring (GC too hard), weather, Bell loss, item drops. pi brief
  for the mechanics queued.
- Queue: Go mode research (running), unread mail research (never discard letters with presents), trap research.


### 2026-11-28: research batch, Go mode, unread mail, traps stages 1-2, stereo dupe

- pi research (reviewed, copied to research/): [go_mode](../research/20261127_go-mode.md), [unread_mail](../research/20261127_unread-mail.md),
  [trap_mechanics](../research/20261127_trap-mechanics.md) (bees can't be outrun, 5 weeds/day, decoy face = gyroid face, pitfall
  stand-trigger), GC palette probe (Dolphin 2609: RAM palette writes show next frame, emu64 clears its TLUT cache per
  frame; trees use `mFM_pal_area[8]`). Probe scripts copied to `scripts/gc/gc_palette_*.py`.
- Go mode (pi build + Claude rework): "Other goals" -> "Goals" in every AP seed, first tab a checklist (user: totals,
  not "do now"; all white, "N goals left", centred block). `pc_ap_go_mode.c` + `_data.c`, test 41/41. Chess count fix.
  "Done!" after a restart: DLL + GC client read `_read_client_status_<team>_<slot>` (30 = goal) on connect (not run vs a
  server). Built a patched test ISO for the user (`ignore/out/gc/user_iso/`, gc_patch.py make + patch).
- Unread mail (Claude, user OK'd decomp): `m_tag_ovl.c` GAME_ENHANCEMENTS: single Throw Away on unread / indoors,
  X-mark unread, present letters never (`mTG_MAIL_MARK_KEEP`), post office saved-letter present hole closed. Not run.
- Tracker: "Waiting on save..." removed (no box before a save loads); overlay test updated.
- Traps (design with the user, then pi): weeds 25, bees 3-4 tiles + shock, decoy flag, Accumulate Resetti option (on),
  player tile allowed for pitfalls, Color Trap = random hue per palette group, 10 min play timers, skip pre-town backlog,
  Trap Percent 0-80, no slot_data bump (rc4 unpublished). Stage 1 apworld (pi) done; Claude added UT-only
  `trap_counts` + `tests/apworld/yamls/traps.yaml`. Stage 2 client (pi) crashed at 256 turns (request > 50 MB) with no
  report; partial code in the tree, unreviewed; its test moved in (155/155), `test_pc_ap_logic.c` stubs the trap calls.
- Stereo take-out dupe (user found): seed songs re-synced every frame after being taken out -> `pc_ap_radio_keep_in_player`
  + 2 AP_HOOKS conditions in `mTG_music_takeout_proc`. Not run in game.
- Docs: render-test scene guide `tests/render/scenes.md` (+ `tests/render/index.md`); memory
  pi-testing-split (user: pi builds + unit tests, Claude does in-game / Dolphin checks, fix-ups after).
- Wrap-up tests: run.sh 0 failed, ap_config 0 failed, ap_rig 0 failed, real UT 0 failed; PC build warning-free, GC builds.


### 2026-11-28 (later): traps client review

- pi testing rule refined (memory pi-testing-split): pi runs only reproducible scene/harness commands named in the
  brief, stops after 2 failures; otherwise compile + simple tests and Claude does the runtime check or builds the scene.
- Reviewed pi's stage 2 trap client (`pc_ap_traps.c`). Fixed: `pc_ap_traps_next` resume shortcut skipped the 3rd+ trap
  in a frame (now a plain scan from 0, test added); colour trap palette list had 13 slots for 14 palettes (wrote past
  3 static arrays every apply) -> fixed 14-slot table; colour hues not in the sidecar -> new hues when a sidecar
  colour trap resumes after a restart (was invisible). Cleanup: `pc_tr_resetti_*` -> `pc_ap_trap_resetti_*`, declared
  only in `pc_ap_logic.h` (m_card.c includes it on GC now), unused params, hue alpha branch.
- Birthday + Resetti trap: user decided the trap's Resetti is postponed to the next load (as the game postpones), not
  cleared; documented in pc_ap_traps.h, research/traps.md, the Accumulate Resetti option text.
- PC build warning-free, GC builds, test_pc_ap_traps 167/167, test_pc_ap_logic 578/578; render scenes trap_bee /
  pitfall / weeds / face / color / roach look right.
- Trap harness `tests/ui_shot/trap_run.py` (server console `/send` pushes traps, no seed traps needed): face, colour,
  bee held while paused then stung, pitfall+weed+cockroach in one frame, Resetti at the pause Save reload, restart with
  face back + new colour hues. Found + fixed: a new town's first session has no reset code, so the trap now arms it.
  One unexplained Face/Color re-toast after a restart, not reproduced (plan.md).
- User tested: X-marking unread letters + Throw All Away works. Decided: radio items "Radio: <song>", checks
  "Aircheck: <song>" (were Song: / Radio:); pause "Goals" = Go mode only, new "Other" above it (Furniture Set, Chess
  Set, Radio, Shells, Trees tabs; Shells/Trees leave the AP list). Brief to pi: `ignore/pi-briefs/2026-11-28_radio_names_other_page.md`.
- pi did the radio renames + "Other" page; review removed the shell/tree standalone draw/input functions (tests only),
  moved `test_pc_ap_other_menu.c` in (56/56). Harness `tests/ui_shot/other_run.py` (seed `tests/ap/players_other/`):
  AP list Bugs, Fish, Fossils, Other, Goals, Back; tabs Furniture Set, Chess Set, Radio, Shells, Trees, wrap; Goals =
  Go mode only. PC warning-free, GC builds.
- DeathLink PC (pi, stage 3): DLL ConnectUpdate tag, `ap_send_death` / `ap_pop_death` (echo filtered by time), GC
  backend no-ops; sting hook `m_player_main_stung_bee.c_inc:78` -> `pc_ap_on_bee_sting`; received deaths -> toast +
  weighted trap, queue 3 (memory), the DeathLink bee's sting not sent (frame flag, 1 min). Review fix: only
  `pc_ap_traps_death_tick` runs before `pc_ap_tick`'s gate (pi had moved the whole trap tick, so trap upkeep ran on
  the title). Harness `tests/ui_shot/deathlink_run.py` (listener client on the slot, tag DeathLink): title toast,
  death bee stung + not sent, Bee Trap item sting sent. Tests 1234/1234 + 578/578, PC warning-free, GC builds.
- DeathLink GC (pi, stage 4, mailbox v7): review OK; tests moved in (`test_gc_death.c`, `gc/check_client_death.py`,
  header checks). Dolphin e2e `scripts/gc/gc_ap_e2e_deathlink.py` (listener client on the slot): first run sent the
  cause as "a": `ap_send_death` snprintf'd into the uncached mailbox (byte stores = 32-bit writes in Dolphin) ->
  word copy; then PASS. Gotcha added to CLAUDE.local.md. `gc_venv` (musl) is dead since the Arch move: use gc_venv2.
- GC weather "always sunny" (user report + diag log): GC reload's in-play save stored the new day as renewed, so no
  daily renewals at load; intro skip's HRAWAIT never cleared -> mEv_CheckRealArbeit -> rain turned clear. Fix (user
  OK, a decomp guard): `mTM_renewal_renew_time` skips while the reload saves (`pc_ap_time_reload_saving`); weather-only
  hook removed. Dolphin: guard off daily 0, on daily 1. User asked why not save after leaving the town like PC:
  explained (GC card save needs the play arena); kept the guard, rework noted in plan. research/gc_reload_renewal.md.
- Facade split experiment (user idea: pi picks the split from a short brief): core `pc_ap_logic.c` 646 lines, 18
  `pc_ap_logic_<feature>.c`, `pc_ap_logic_internal.h` (`g_ap` + 12 cross-file helpers); public header reordered
  into feature sections. Verified a pure move (202 functions identical), PC/GC build, suite green. Awaiting the
  user's keep / discard.
- Wrap-up tests: run.sh 0 failed (incl. yamls, UT regen), ap_config 0 failed, ap_rig 0 failed, real UT 0 failed.
  The user kept the facade split (committed it as "cleanup giant logic file"); module rules (memory, reference.md,
  CLAUDE.local.md) now describe core + per-feature facade files + private header. Not verified on real hardware:
  GC weather fix, GC DeathLink, traps on GC.


### 2026-11-29: GC stereo swap

- User: all GC sounds left/right swapped in Dolphin 2606; vanilla ISO correct (same disc id GAFE01, so the AP card
  loads in vanilla). Cause: our rspsim.c (NonMatching, PC-port copy) calls `Jac_Resample16(pInL, pInR, ...)`
  unguarded; upstream's now-Matching rspsim passes (pInR, pInL), which GC's `Jac_imixcopy` expects. Fix (user OK,
  decomp guard): TARGET_PC keeps L,R, GC vanilla R,L. PC + GC build OK. Logged in port_bugs.md; user retest pending.
- Wrap-up tests: run.sh 0 failed, ap_config 0 failed, ap_rig 0 failed, real UT 0 failed; wiki check + mkdocs strict
  clean. CLAUDE.local.md port-fixes line + research/gamecube_port.md (vanilla A/B via shared GAFE01 card) updated.
  NOT verified: GC stereo by ear (user, fresh ISO, Dolphin / Wii).


### 2026-11-29: banded dragonfly speed, build caches to ignore/out

- Easier Critter Catch: banded dragonfly fly speed x0.5 (4-6 -> 2-3; `pc_ap_qol_banded_dragonfly_speed_scale`, 1
  AP_HOOKS line in `aITB_move_spd_set`). Finding: it has no player spook at all (no avoid / patience); it escapes
  12 units from its acre centre or after 4 wall/ground frames. Turn-back proposal in plan.md. PC + GC build OK, not run in game.
- Build caches moved from ~ to ignore/out (`ac_build32`, `ac_gc_build`, plus defaults for `ac_nin_out`, `ac_build_linux`,
  `ac_render_ref`) in every script/harness (`IGN_OUT` in the Python harnesses). Why: user says the container home is fuse-overlayfs
  (slow); ~/ac_gc_build had been wiped and its cold rebuild took ~8 min (my 10 min tool timeout hit). After the move: one
  full GC recompile (absolute path changed, ~6 min), then no-op 2 s, header touch 16 s; PC stayed incremental (4 s).
- CLAUDE.local.md: build output path -> ignore/out/ac_build32; fork list: banded dragonfly 0.5x under easier critters.
- User tests just the half speed first; turn-back only if that's not enough. ~/ap_output stays in ~ (user).
- Wrap-up tests (on the moved build dir): run.sh 0 failed, ap_config 0 failed, ap_rig 0 failed, real UT 0 failed;
  wiki check + mkdocs strict clean. NOT verified: banded dragonfly speed in game (user).


### 2026-11-29: banded dragonfly turn-back

- User: no banded dragonflies seen (dynamic, Aug 1 PM), only one in the topmost acres, also before the speed change.
  Cause (code reading + arithmetic, not probed): `aITB_oniyanma_fly` flies straight, turns only at walls, escapes at
  12 units from its acre centre; insects move while culled; spawned on acre entry, gone in ~1.6 s (vanilla speed)
  from the centre, less from the Nov 14 edge rows. Top acres: north border wall bounces it back.
- Fix (Easier Critter Catch, `pc_ap_qol_banded_dragonfly_turn_back`): flying outward past 10 units from the centre
  it turns toward the centre +-45 deg instead of escaping; 4-wall-hit escape kept. PC + GC build clean.
  NOT verified in game (user).


### 2026-11-29: user full-seed Dolphin run

- User finished a full seed in Dolphin, all goals and sanities on: smooth, all new features worked. Confirms the GC
  acre freeze fix (shrine structure slot, research/gc_acre_freeze.md) and the per-button pause input hold fix in the
  field; rc3 "softlock" entries dropped from plan.md. Banded dragonfly turn-back not part of it (still untested).


#### Wrap-up tests

- run.sh 0 failed (206 apworld tests, yamls, UT regen), ap_config 0 failed, ap_rig 0 failed, real UT 0 failed;
  wiki check + mkdocs strict clean. PC + GC builds warning-free.


### 2026-11-29: red trap names in toasts

- User: trap toasts show the trap name in red (`AP_CTRL_RED` in `pc_ap_trap_toast` / `pc_ap_trap_death_toast`);
  short form "Bee Trap!" all red, longer ones only the name. test_pc_ap_traps expectations updated; PC + GC builds
  clean. Not seen in game.
- Answered: no 0.7.0 compat freeze yet (freezes are per release, not per rc; rc3 shipped slot_data 6, now 7).
  Traps can be tested on any seed via the server console `/send <slot> <Trap name>` (client doesn't gate on the
  trap option; traps received before the town exists are skipped).
- User: Pitfall Trap buried pitfalls on stone (house / station plazas). `pc_ap_trap_unit_diggable` checked only
  `mCoBG_GetHoleNumber` (a slot index, set on non-dig ground too); added the shovel's `mCoBG_CheckHole` (ground
  attribute: grass / soil / sand, `mFI_GetDigStatus`). PC + GC builds clean, trap test passes. Not run in game.
- User asked what a repeat timed trap does: face / colour timers reset to 10 min (no stacking). Found + fixed (user
  ok): a second Color Trap while one ran cleared `s_pal_shown`, so `pc_ap_trap_color_apply` snapshotted the tinted
  palettes as vanilla and the end "restored" the first tint. `pc_ap_trap_apply_color` now restores first when
  `color_frames > 0`. New `test_color_twice` (bg dummy palette; fails without the fix), `mFI_CheckFieldData` stub
  switchable; old unused-variable warning in the test removed. PC + GC builds clean. Not run in game.
- Trap hit sound (user: id 0x136 picked in --sound-test, Resetti/Cockroach sound on arrival too): `PC_AP_TRAP_SE`,
  `pc_ap_trap_sound` in `pc_ap_traps_tick` after each applied item / death trap, not Bee, once per tick
  (`sAdo_SysTrgStart`, PC + GC). `test_sound` (stubbed in_game + SE counter). Builds clean. Not heard in game.


### 2026-11-30: rc4 changelog

- User releasing 0.7.0-rc4: CHANGELOG 0.7.0 section rewritten as one total (grouped: GC / Wii, new options, menus +
  gameplay, PC, fixes) plus "Since rc3". Superseded steps folded (Song: -> Radio:, Other goals -> Goals / Other),
  fixes to features new in 0.7.0 dropped. rc3 boundary: rc3 shipped slot_data 6 = before Radiosanity (11-26), so
  "since rc3" = changelog lines added after 8f11885. No copy of the rc3 GitHub notes exists locally (no gh here).
- Color trap tint after leaving a house clicked in only when the player could move: the repaint used `town_out`
  (`pc_ap_time_change_allowed`, ends in `mPlib_able_submenu_type1`). New `pc_ap_own_town_outdoors` (FG scene, in
  game, not island / foreigner) gates the running trap's repaint; new traps keep the strict safe point. Test case in
  `test_color_twice`. PC + GC builds clean (GC's m_play.c Shift JIS warning is old, shown because the header change
  recompiled it); run.sh 0 failed. Not seen in game.
- User: still green until control. Cause: `pc_ap_tick` returns at its `pc_ap_in_game` gate (demo = door cutscene,
  wipes), so `pc_ap_traps_tick` never ran during the exit; `pc_ap_own_town_outdoors` also used `pc_ap_in_game`
  (the stub hid both). Now `pc_ap_traps_view_tick` (repaint only) runs in `pc_ap_tick` before the gate, and the
  outdoors check uses `pc_ap_accepting`. The m_play.c hook runs every frame except pause / reload save. Test
  updated (view tick repaints, in-game tick doesn't). PC + GC clean. Lesson: stubbed gates hide call-site gates.
- Colour trap hues are re-rolled on every load (not saved in the sidecar), by design so far.


#### Wrap-up tests (2026-11-30)

- run.sh first run: test_pc_ap_logic didn't build (no `pc_ap_traps_view_tick` stub; I had only run test_pc_ap_traps
  after that change). Stub added; then run.sh 0 failed (yamls, UT regen, all C tests), ap_config 0 failed, ap_rig 0
  failed, real UT 0 failed. Wiki check + mkdocs strict clean. PC + GC builds warning-free (GC's old m_play.c
  Shift JIS note aside).
- Docs: plan.md traps item lists the unseen in-game checks; research/traps.md has today's trap changes;
  CLAUDE.local.md traps line updated; memory unit-tests: full run.sh + caller-gate lesson.
- Outer repo uncommitted (user's): pc_ap_traps.c/.h, pc_ap_logic.c/.h, pc_ap_logic_time.c, plus the user's own edits.


### 2026-12-01: GC held tool lost on Date & Time (rc4 user report)

- Cause: Gyroid Face trap re-sets `player_decoy_flag` each play frame; the GC reload passes player select, where
  the decomp's `mCD_InitGameStart_bg_write_bk` treats the flag as "out travelling" and sets equipment = EMPTY_NO
  (PC's own `mCD_InitGameStart_bg` doesn't, so PC was immune). User's seed had 8 face traps.
- Repro + fix check: `scripts/gc/gc_face_tool_check.py` (user save, net in hand, /send Gyroid Face Trap, pause Save):
  rc4 code TOOL LOST, without the trap kept; after the fix kept and the face comes back after the load.
- Fix A (user-chosen): `pc_ap_traps_tick` doesn't set the flag during a reload or in player select scenes.
  Not covered: Blanca's face edit (`ac_npc_mask_cat2_move.c_inc`, InitGameStart start_cond 4) in town while
  the trap runs could still empty the hand (unverified). e2e seed regenerated (old one predated trap items).
- Fix B too (user: "just do it"): `m_card.c` `mCD_InitGameStart_bg_write_bk` keeps the held item when
  `pc_ap_trap_face_active()` (AP_HOOKS; new in pc_ap_logic_traps.c), covering Blanca's start_cond 4 path. Checked
  with fix A disabled (tool kept), then both on (kept). PC + GC build.
- User released the fix as an rc4 hotfix (release binaries replaced). Wrapup: test_pc_ap_traps needed a
  `pc_ap_reload_step` stub; then run.sh 0 failed, ap_config, ap_rig, real UT all pass; wiki + mkdocs strict clean.
  CLAUDE.local.md traps line, plan (Blanca path unrun), CHANGELOG "(rc4 hotfix)" updated.


### 2026-12-02: traps during K.K.'s performance

- User (rc4): traps apply during cutscenes, e.g. K.K.'s performance. Cause: the show is the negative title demo
  `mEv_TITLEDEMO_STAFFROLL` (-9), not an `mDemo`; `pc_ap_accepting` used `mEv_IsTitleDemo()` (`> NONE`) which
  misses it, so `pc_ap_in_game` stayed true and the trap queue drained.
- Fix: `pc_ap_in_game` requires `mEv_CheckTitleDemo() == mEv_TITLEDEMO_NONE` too (`pc_ap_logic.c`; header
  comment updated). `pc_ap_accepting` left alone: `pc_ap_kk_song_started` sends the K.K. goal at that same roll.
- Test: `test_pc_ap_logic` gate case now checks the staff-roll value blocks. PC build warning-free. Test exe
  builds; could not run under Wine (not installed in this sandbox), so run.sh reported exit 127.
  `research/traps.md` + CLAUDE.local.md traps line updated. Outer repo uncommitted (user's).


#### 2026-12-02: arapaima caught in late June (player report)

- Report: arapaima catchable June 29; wiki + in-game tracker say July-September. Dynamic Critter Odds, Fish
  Availability Progressive with only Large River Fish.
- Cause: vanilla half-month term changeover (`aSOG_gyoei_chk_term_info`, +5 days) puts July's arapaima row
  (`r_m7_t0` / `r_m7_t2`, not the day table `r_m7_t1`) in the June 26-30 river list. Dynamic odds normalizes the
  already-merged list per species, erasing the next-term 1/6 .. 5/6 discount, then x6 wanted; the Large River pass
  leaves the row open (without it `fish_lock` would spawn nothing). Progressive itself is not the cause.
- Throwaway simulation (June 29 night river, only Large River received): ~10% of rolls / ~12% of successful
  spawns with no Large River checks sent; ~25% / ~46% when all other Large River fish are checked. Vanilla in the
  same window is <= 0.83% of table weight. Tracker/wiki are month-granular (`museum_data.FISH`), so they don't
  show the changeover.
- No code change. New [research/fish_term_changeover.md](../research/20261202_fish-term-changeover.md), linked from the
  research index and `fish_last_row_rounding.md`.


### 2026-12-04: pause Save / Date & Time over the game's Start menu

- User: the GC pause combo leaves the game's Start menu (inventory) open, so `pc_ap_time_change_allowed` failed
  (`mPlib_able_submenu_type1` and `submenu WAIT`) and Date & Time / Save were greyed even outdoors in the own town.
  Wanted them usable, with the Start menu closed first. Narrow fix (user go): Storage, title and interiors untouched.
- Gate split: `pc_ap_in_game_mode(play, start_menu_open)`; new `pc_ap_time_change_allowed_over_start_menu` = the same
  own-town/outdoors gate when the submenu is PLAY + INVENTORY (skips only the "menu can open" bits). Pause rows use
  strict OR over-start (`time_change_ready`).
- Acting: Save / Date & Time queue as before, then `pc_ap_request_close_start_menu`. `pc_ap_play_hold` closes the
  Start menu through its normal B transition (`move_chg_base_proc`) once the hand is clear; a held item/mail gets a
  synthetic B first (safe: the menu stays open until it returns). `pc_ap_request_tick` holds the request up to 300
  frames while the close animates, then drops it with the existing toast.
- Not seen in game. PC + GC builds warning-free. `test_pc_ap_logic` gate case added but could not run under Wine
  (not installed here; run.sh exit 127). Files: `pc_ap_logic.c`/`.h`, `pc_ap_logic_internal.h`, `pc_ap_logic_time.c`,
  `pc_pause_menu.c`, `tests/test_pc_ap_logic.c`.


#### Review + fixes (Claude, same day)

- User didn't trust the change; reviewed. Two bugs fixed: (1) the over-start gate took any inventory mode, incl.
  full-pockets exchange (its B runs `mTG_exchange_proc`, skipped by the direct close = stuck player risk) and mailbox:
  now `pc_ap_start_menu_open` requires `menu_info[INVENTORY].data0 == mSM_IV_OPEN_NORMAL`; (2)
  `pc_ap_request_close_start_menu` closed the Start menu even with no request (Date & Time left unchanged): now only
  with a pending request.
- Close simplified: press B for the player every frame (`play_hold` runs before `mSM_submenu_ctrl` in the same frame)
  until the menu closes; the game's own path returns a held item, closes a tag, plays the sound. `m_hand_ovl.h` dropped,
  `m_submenu_ovl.h` included. Unit test updated (overlay + exchange refusal), 584/584.
- Dolphin e2e, new `scripts/gc/gc_pause_inv_check.py`, all PASS: save (Start menu
  closes, reload), held (grabbed pocket item put back, pockets identical after the reload), time (page opens, Change
  without a change leaves the Start menu open), hour (live +1, menu closed), exchange (real full-pockets Swap menu: gate
  0, Save queues nothing). Harness traps: the full-pockets pickup asks "Swap / Drop it" first (A); the start spot faces
  the house (walk south first).
- `gc_offsets.gc_values` fixed: it read the start of `.data` (a header's month names came first) and lacked the build's
  `GAME_ENHANCEMENTS` / `BUGFIXES` / `AP_BEACH_HINT` (shifted `pc_ap` fields by 16). Now reads at the `gc_values`
  symbol with the build's defines.

- Wrapup tests (2026-12-04): run.sh full (C tests 584/584 in test_pc_ap_logic, sync, apworld incl. AP general + compat),
  ap_config.sh, ap_rig.sh, run_ut_real.sh: all 0 failed. Not run: PC Esc over the open pockets (plan.md retest line).


### 2026-12-04: Arachnophobia option (player request)

- New yaml option Arachnophobia (Toggle, off), listed after Turnips Never Spoil, slot_data via quality_of_life.py,
  offline json key `arachnophobia`. slot_data v7 -> v8 (rc4 shipped 7; upgrade step "8" adds `arachnophobia: 0`).
- apworld: `museumsanity.setup` skips the spider (no Catch/Donate spider, no "Museum: spider"; Museum goal count
  follows). Bug Availability keeps "Tree Bugs" (the other tree bugs remain).
- Client: `pc_ap_museumsanity_critter_exists` / `_bug_open(m, s, island)`; `bug_lock` / `bug_unwant_locked` take
  `island` and now always run (passes town only, spider everywhere; unwant matters because a missing location reads
  as unsent = wanted = dynamic x6 boost onto a "nothing" row). Counts (`_checked`, `_critter_available`) skip it;
  Bugs page hides the row (`pc_ap_critter_exists` facade). GC shares all of it (same C + parser).
- Decided (user): hide the row; shirt + spider furniture untouched; name "Arachnophobia".
- Tests: test_pc_ap_museumsanity (arachnophobia block), test_pc_ap_critter_menu (row hidden), field lists in
  test_pc_ap_slotdata_parse / test_compat_slotdata, apworld yaml arachnophobia.yaml + check_spheres spider checks.
  Full run.sh 0 failed; PC + GC builds warning-free. Not run in game (U).
- Wrapup tests (2026-12-04, Arachnophobia): run.sh full (C, sync, apworld spheres / UT / compat / AP general),
  ap_config.sh, ap_rig.sh, run_ut_real.sh: all 0 failed. Confirmed the spider tree placement goes through the
  ON_TREE spawn rows (`pc_ap_insect_spawns` in `ac_set_ovl_insect.c`), so the row lock covers it. In-game check in plan.md.


### 2026-12-04: Resetti traps block Instant text; game info doc refresh (user request)

- Instant text (`mMsg_Check_CancelOrder`, `m_msg_cursol.c_inc`) skips its own A/B fill when `pc_msg_instant_blocked`
  (`m_msg.c`): speaker `client_actor_p->npc_id` is a Resetti/Don name (aRSD_first_set_init's list + MAJIN5) and
  `pc_ap_trap_resetti_on()`. Vanilla cancelable skips untouched.
- "Resetti traps on" = `trap_counts[Resetti] > 0` (slot_data key that was UT-only, now parsed into `ap_slotdata`,
  missing = 0, zeroed offline) or `death_link && death_link_trap_weights[Resetti] > 0`; `pc_ap_traps.resetti_on`.
  No apworld / slot_data version change. GC gets it through the same parser.
- Tests: test_pc_ap_traps test_resetti (resetti_on cases). run.sh traps/slotdata/compat/logic 0 failed; PC + GC
  builds warning-free. Not run in game (U): assumes Resetti's talk window has him as client_actor_p.
- docs/game_info_en.md: added Treesanity, Beach hints, Fossil Loans, Starting Tool, Global Storage, Skip HRA Talk,
  Arachnophobia, newer Gameplay settings; pause menu bullet rewritten (Fossils / Other tabs / Goals / Storage);
  Resetti Trap note.


### 2026-12-04: River Bridge item (player request; pi-built, Claude-reviewed)

- Option River Bridge (DefaultOnToggle, after Fruit Filler), item "River Bridge" 0x10007 useful, first filler slot
  (`river_bridge.py`, last in FEATURES). slot_data key `river_bridge` added to the unreleased v8 step (user: no v9).
- Game: `pc_ap_bridge_mode()` (`pc_ap_logic_bridge.c`): 0 vanilla, 1 option on without item = Tortimer never
  offers, 2 item = daily offer (no weekday / full-town rule, not on Gulliver's day, not while `bridge.pending`),
  spot walks upstream per offer day. Hook in `m_event.c` init_weekly_event (AP_HOOKS). Offline forced off.
- Decided (user): one bridge only (multi-bridge = own FG writes + footstep sound global, see research/river_bridge.md);
  item = daily Tortimer so the player picks the spot; highest priority = first filler slot.
- Review: Sat/Sun offers safe (K.K./Joan go by weekly_event.type); mode 0 equals vanilla (flag never Tortimer's
  before the roll). Claude added tests: test_bridge_mode (test_pc_ap_logic), river_bridge + trap_counts parse
  cases, compat dump line, check_apworld_sync DEFAULT_DIFFS entry. run.sh full 0 failed; PC + GC builds clean. (U)
- Also: CLAUDE.local.md Build & test now tells pi not to run the game unless the brief names the command.
- Wrapup tests (2026-12-04, Resetti / River Bridge): run.sh full (C, sync, apworld spheres / UT / compat / AP
  general), ap_config.sh, ap_rig.sh, run_ut_real.sh: all 0 failed. In-game checks for both in plan.md.


## 2026-12-17: 0.7.0 final release prep (freeze before merge)

- CHANGELOG header `## 0.7.0 (rc4)` -> `## 0.7.0` (final format as 0.6.0).
- All suites on the final commit (`0.7.0` @ 2a99267d + changelog header): `tests/run.sh` full 0 failed
  (206 apworld tests OK), `tests/ap_config.sh` 0 failed, `tests/ap_rig.sh` 0 failed,
  `tests/apworld/run_ut_real.sh` 0 failed.
- `tests/compat/freeze.sh 0.7.0`: fixtures frozen (1.1 MB, slot_data_version 8, sidecar version=5);
  `test_compat_slotdata` + `test_pc_ap_logic` pass against them. Left for user (host): commit
  CHANGELOG + fixtures, merge `--ff-only` to master, tag `v0.7.0`, `./generate_release.sh`,
  GitHub release with the 5 assets. (Dec 14 `release/` zips predate marquee/widescreen commits: stale.)
- Released 2026-12-17 (evening): tag `v0.7.0` (annotated) -> `a8a4c8a9` on master; GitHub release
  "Animal Crossing AP 0.7.0" published with the 5 assets, sha256 all byte-identical to the local
  rebuild (`release/` 19:37-19:40, after the freeze commit). Verified via the GitHub API.

## Sources

- `docs/CHANGELOG.md` for the player-facing release notes.

- `records/research/` for the detailed game/AP research behind these changes.


---
_Compiled from the legacy notes repository during the 2026-12-11 migration. Session text preserved; links adapted._
