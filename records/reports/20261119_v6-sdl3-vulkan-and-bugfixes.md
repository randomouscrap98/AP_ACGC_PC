# v6 (0.6.0): SDL3, Vulkan and gameplay fixes

_Report date: 2026-11-01 through 2026-11-19. Covers the work log for this release line._

## Summary

0.6.0 moved the port to SDL3 and added the Vulkan/SDL_GPU backend work, alongside a large batch of gameplay, QoL and stability fixes. It also completed the release/compatibility test machinery and shipped 0.6.0-rc1 and the final 0.6.0 build.

## Design and implementation notes

_Migrated from the legacy `archive/v6_plan.md` and kept as the detailed decision record for this release; links and paths were adapted. The original file is also preserved in the private migration backup._

ARCHIVED 2026-11-19 at the 0.6.0 release (tag `v0.6.0` = outer 15f56efe): still-open items (pending bugs, not-yet-seen
in-game tests) stay in [`plan.md`](../todo.md) "Open from 0.6". Not edited after moving. Player-facing summary:
`../CHANGELOG.md` 0.6.0; how it went: `../claude_historical.md` 2026-11-04 to 2026-11-19.

## Release 0.6.0 (released 2026-11-19)
### Blockers (before an RC)
1. Decide: Vulkan ships as an in-development option (help line "Vulkan is still in development", default OpenGL)?
   Claude: yes, as is.
2. One real-hardware pass of the SDL3 build (user; Windows sound + visuals seen 2026-11-05): checklist "Port" below.

### Release candidate
- 0.6.0-rc1 released (user, 2026-11-15; tag `0.6.0-rc1` on b0.6.0, GitHub pre-release). Waiting on tester reports;
  fixes go on b0.6.0, rc2 only if something blocking comes back, else the final steps below.
- RC feedback (user, 2026-11-19): several people played full seeds on rc1, nothing reported back; one Windows + NVIDIA
  player said a full seed "all worked". No blockers. 9 commits since rc1 (favor desync, menu keybinds, tracker /
  completion colours, bugs in non-plain trees, repo move) only seen by the user, not testers.
- RC = the full release build of b0.6.0, "rc1" on the tag and in the shown version (0.6.0-rc1); `world_version`
  stays 0.6.0, so RC seeds and saves keep working in the final. Shared with testers, then the final from the same
  branch once nothing blocking comes back.
- RC build: `ignore/claude/scripts/generate_release.sh rc1` (game shows v0.6.0-rc1, zips named so); final: no argument.
- Freeze (`freeze.sh`) only on the final commit, so RC fixes can still change slot_data before it.

### Final release steps (each release; reminders in memory)
**Status 2026-11-19 (on outer 15f56efe):** 1 and 2 done (all suites pass; 0.6.0 frozen, no bump: slot_data 5 as
0.5.5, sidecar already 4); CHANGELOG header set. Left: user merges b0.6.0 -> master, tags `v0.6.0` there, runs
`generate_release.sh`. Any code change before the tag = re-run suites + `freeze.sh 0.6.0 --force`.
1. All suites on the final commit (unit, apworld general, all yamls x seeds, compat, ap_config, ap_rig, real UT).
2. `ignore/claude/tests/compat/freeze.sh 0.6.0`, commit the fixtures in ignore/; slot_data / sidecar bump per
   [`reference.md`](../../docs/reference.md) "Versions" if freeze shows a change against 0.5.5.
3. CHANGELOG "0.6.0 (in progress)" -> date; user merges to master, tags, runs `ignore/claude/scripts/generate_release.sh` (now drops
   stale SDL2 files from the zip / tarball, 2026-11-14).

## Detailed work log

This is the migrated chronological work log for the period. It preserves the original session entries; facts that became standalone research are listed in `../history.md`.


### 2026-11-03: memory report + second render backend research

- Player report: Win11 system memory to 99% while playing, game itself small in Task Manager, freed on exit. GL
  object audit found no leak on our side (create/delete balanced, caches bounded); asked for Task Manager numbers.
- Measured platform floor: exe/DLL import nothing Win8+, SDL2 Vista, real floor GL 3.3.
- User intends a second render backend (raw Vulkan vs SDL3 + SDL_GPU undecided); Zink as cheap test.
  [`research/render_backend.md`](../research/20261103_render-backend.md), plan.md section.
- SDL_GPU checked against SDL 3.2.26 header: viable (mid-frame copies, formats OK); render API prep plan saved in
  the same doc.
- DLL: ap_start_offline(json_text) exported (file read moved into ap_start via ap_read_file), for config-less
  starts (--render-test / --generate-save next). ap_config.sh +7 checks, all pass.
- world_version 0.6.0 (branch b0.6.0). Render test step 1: --render-test <scene> [frame] (pc_render_test.c): frame
  clock, audio made per frame (producer thread was the second wall-clock source), offline built-in json; title
  pixel-identical over two runs (frames 600, 2400). tests/render/render_check.py.
- Render test step 2: --generate-save / --render-save, title autostart + P_SEL talk skip hooks, player 0 via the reload
  path, save via the pause-menu Save path (live-scene save loses houses). Fixture tests/render/fixture_save. Start
  time fixed (was 1 h off from DST/mktime).
- Renamed: pc_render_test.c/h -> pc_automated.c/h (pc_automated_*; set -> set_scene), g_pc_automated; set_root removed
  (pc_card_dir_force_root only).
- Render test step 3: --render-list (scene list only in pc_automated.c), render_check set-ref/compare (Pillow),
  14 scenes (time/weather/msaa/scale variants, house, nook, museum, pause, map, inventory) all repeat; window image
  captured before swap; pc_ticks_ms for toasts/Runtime. Tests: stubs for pc_ticks_ms / pc_automated_*.
- Letter scene (15th): pc_ap_mail_build split out of pc_ap_mail_send; board overlay opened directly.
- Phase 0 done: frame/run counts (fans, lines, points, EFB copies) + ms/frame, render_check stats; no fans/lines/
  points in any scene, EFB copy only when a menu opens. Reference refreshed (15 scenes, all identical).
- render_check: one Xvfb per worker per command (was one per run, 1.5 s each), -j N parallel runs (default 4) with a
  Wine prefix per worker (shared prefix + different DISPLAYs = BadWindow); compare 15 scenes: 190 s -> 153 s (-j 1)
  -> ~90 s (-j 4; 1.6x, ms/frame 3.9 -> 8.9 under load; LP_NUM_THREADS 3/6 no help).
- Phase 1 step 1 (Vulkan-ready GLSL): LOC/SAMPLER macros in the shaders, tests/shaders/check.sh (glslang from apk),
  compare identical.
- Phase 1 step 3 (pipeline key): PCGXPipelineKey + pc_gx_pipeline_key, GL state from it, compare identical;
  18-39 distinct pipelines per run (render_check stats).


#### 2026-11-03: wrapup (render backend Phase 0 + Phase 1 steps 1, 3)

- Port (uncommitted in the outer repo, user commits): pc_automated.c/h (automated runs: --render-test,
  --render-save, --generate-save, --render-list; scene table, door/menu actions, counters log), pc_os.c (frame
  clock, pc_ticks_ms), pc_audio.c (frame-driven mode), pc_dirs.c (force_root, set_root removed), pc_screenshot.c
  (pc_screenshot_write), pc_gx.c (frame/run counts, PCGXPipelineKey), pc_ap_mail.c (pc_ap_mail_build), shaders
  (LOC/SAMPLER macros), hooks in ac_animal_logo.c + ac_npc_p_sel*.c; apclient ap_start_offline(json_text);
  world_version 0.6.0. The user's "counters" commit (9086a087) included my [TMP] shutdown printfs; the removal is
  in their working tree.
- Verified: render_check compare 15/15 identical after every step; shaders/check.sh all ok; tests: run.sh (0 test
  files / yamls / UT regens failed, compat 0.5.0-0.5.5), ap_config.sh, ap_rig.sh, run_ut_real.sh all pass.
- NOT verified: anything on Windows/real GPUs (all under Wine + llvmpipe); normal play after the hooks (only
  automated runs exercised them); glslang check of runtime-specialized shader variants; the player's memory
  report (waiting on their Task Manager numbers; asked: GPU desktop/laptop, driver, overlays).
- Next: Phase 1 step 2 (uniform block, GL 3.3 via glUniformBlockBinding), then 5, 6 (plan.md).


#### 2026-11-03: render backend Phase 1 step 2 (uniform blocks)

- Shaders: GXVertex / GXFragment / GXConfig std140 blocks (BLOCK(n) macro; GXConfig behind PC_SPECIALIZED, which
  the specializer defines instead of stripping uniform lines). pc_gx.c: C block mirrors + boot layout check, uniform
  ring (1 MB, unsynchronized map, bind range, orphan on wrap + rewrite bound blocks), unchanged blocks skipped;
  PCGXUloc / seq stale tracking removed. tests/shaders/check.sh strict (no -R).
- Decisions (user): ring now (plain uploads were 2.5x slower on llvmpipe); compare accepts off-by-1 pixels
  ("close": max 1, <= 0.1% of pixels).
- Uber scenes added (title/town/house/inventory_uber in pc_automated.c), so compare covers the fallback shader;
  reference reset to the step 2 build (19 scenes).
- Verified: compare 15/15 (7 identical, 8 close), ms/frame equal to the ref; --uber-shader vs ref close/identical;
  shader check ok; build warning-free. NOT verified: real GPUs / Windows; normal play.


#### 2026-11-03: render backend Phase 1 step 6a (pc_gpu) + NES scene

- NES render scene (goto_emu_game from the town; Clu Clu Land title, repeats exactly).
- pc_gpu.h / pc_gpu_gl.c: textures, draw_texture, read_pixels, set_draw_target, device info, init; texture
  cache, texture pack, fixNES, screenshot, crash, AP UI glue, pc_main moved onto it. Step 6 split: 6b (GX core)
  later. Sampler state stays per texture (user).
- Verified: compare 20/20 identical, unit tests pass, build warning-free. NOT verified: texture packs, F12
  screenshots, crash report text, real GPUs.


#### 2026-11-04: SDL2 -> SDL3 (3.4.20)

- Decisions (user): SDL3 before Phase 1 steps 5 / 6b; pin 3.4.20; os.c direct edit (SDL_Mutex); positional face
  buttons (SDL3 way); SDL3's default video driver order (Wayland, then X11).
- Dockerfiles / build scripts / CMake on SDL3; code migrated (SDL rename scripts + hand rewrites: audio stream,
  gamepads, window/fullscreen, events, text input); tests and tooling notes updated; CHANGELOG 0.6.0 section.
- Verified: Windows + Linux builds warning-free, compare 20/20 identical, unit tests, Wine + Linux boots to the
  title. NOT verified: see research/sdl3_migration.md "Not verified" (real audio, controllers, fullscreen, DPI,
  Wayland, image rebuild).


#### 2026-11-04: wrapup (render backend Phase 1 steps 2 / 6a, NES + uber scenes, SDL3 migration)

- Big refactor over 2026-11-03/04, all in the user's working tree (they commit). Port files touched:
  - shaders: `pc/shaders/default.{vert,frag}` (std140 blocks, BLOCK macro, PC_SPECIALIZED).
  - GX core: `pc_gx.c` (block mirrors, layout check, uniform ring, uloc / stale-seq tracking removed),
    `pc_gx_tev.c` (bindings by name, specializer via #define), `pc_gx_internal.h`.
  - New `pc/include/pc_gpu.h`, `pc/src/pc_gpu_gl.c` (+ PC_SOURCES); callers `pc_gx_texture.c`,
    `pc_texture_pack.c` (+ header), `pc_nes_fixnes.c`, `pc_screenshot.c` (+ header), `pc_crash.c`, `pc_ap_ui.c`,
    `pc_main.c`.
  - Harness: `pc_automated.c` (nes scene via goto_emu_game, 4 uber scenes via .uber).
  - SDL3: Dockerfile, Dockerfile.linux, build_mingw.sh, build_linux.sh, pc/CMakeLists.txt, ~27 pc/ files,
    `src/static/jaudio_NES/internal/os.c` (approved one-word decomp edit).
- ignore/: render_check.py ("close" tolerance), shaders/check.sh (strict), tests/run.sh + two test stubs (SDL3),
  chroot_build.sh (SDL3_DIR), tooling.md (Wine prefix rule, EGL hint), research docs (render_backend.md "Where
  things stand" code map, sdl3_migration.md), plan.md (rewritten render entry + pre-release SDL2.dll reminder),
  CHANGELOG 0.6.0 section. Memory: render-backend.md, upload-build-worklink.md (SDL3.dll). CLAUDE.local.md: SDL3
  line in "How this fork differs", Linux build line.
- Corrections made along the way: "SDL3 needs Windows 7" was wrong (XP+); "other programs' loose uniforms" in
  step 6 was wrong (none exist); my first ring version had a wrap bug (fixed before reporting).
- Tests at wrapup (final code, rebuilt images): run.sh 0 failed (incl. apworld + AP general), ap_config.sh 0 failed,
  ap_rig.sh 0 failed, run_ut_real.sh 0 failed; render compare 20/20 identical vs the SDL2 reference; Windows +
  Linux clean builds warning-free; Wine and native Linux boots reach the title.
- NOT verified: anything on real GPUs / real Windows; SDL3 runtime list (research/sdl3_migration.md); texture
  packs; F12 screenshots; crash report GPU line.


#### 2026-11-04: pre-rewrite fixes (tracker lines, Instant text quest strings, furniture acre push)

- Tracker (`pc_ap_overlay.c`): new Shells line (found / owned-month checks, all without Timesanity / total); Catalog
  now registered / open-pool items / all items (new `pc_ap_catalogsanity_items`, facade `pc_ap_catalog_items_open`
  / `_total`), goal moved to "Catalog Goal: x / y"; Trees sent / owned-fruit checks / total. Buffer 512 -> 768.
- Birthday "iiii" (player screenshot `ignore/20261103_174941.jpg`, reporter used Instant text): the glyphs are
  CHAR 0 (`¡`), item strings never set. Instant text (ours) filled the page in one frame, past the quest order that
  sets them (manager runs it next frame; actors before mMsg_Main). Fix in `m_msg.c` (`pc_msg_instant_paused`,
  `pc_msg_quest_order_pending`), `m_msg_cursol.c_inc`, `m_msg_normal.c_inc`, `m_msg_main.c_inc`, all TARGET_PC:
  the fill pauses at a quest order, resumes by itself once no QUEST order value is pending. 1517/17500 messages
  have quest orders, hence auto-resume. Research: research/instant_text_quest_orders.md. Temp probe in the overlay
  (string loader) added + removed.
- Outdoor furniture push/pull across an acre left the new acre half loaded: only walk/run/dash/turn_dash/
  ready_walk_net/push_snowball run Player_actor_Set_ScrollDemo_forWade, so block_table stays stale (borderless
  nearby-spawn quadrant then misfires). Chosen fix (user: the easy one): `pc_outdoor_ftr_slide` refuses when the
  player's end position is in another acre. Alternative (wade check from push/pull/hold) rejected: decomp edits,
  scroll demo mid-push.
- Tests: overlay + outdoor_ftr test stubs updated, new test_acre_border; run.sh 0 failed (incl. apworld + AP
  general), ap_config.sh 0, ap_rig.sh 0, run_ut_real.sh 0. NOT verified in game: all three changes.


### 2026-11-04 (memory report follow-up, windsocks)

- Memory report (RTC 4060, 32 GB): hasn't recurred since the player left borderless; weak signal, noted in
  research/render_backend.md. Nothing in our code differs per frame between window modes.
- Windsocks (player report, thought Timesanity): Normalized Time Travel rewrites all_grow_renew_time to new - 1 day
  1 s, and mAGrw_CheckCarpTime removes windsocks only when that last-growth date is May 1-5 and today isn't, so only
  a jump to May 6 removed them. Fix: pc_ap_timesanity_windsocks_end + mAGrw_ClearAllCarp (un-static under
  TARGET_PC) in pc_ap_timesanity_normalize. Only date-window transition check in m_all_grow_ovl.c (flower time
  etc. use today). Tests: test_windsocks + stubs; timesanity/logic/time_menu pass; build warning-free.
  NOT verified in game.


### 2026-11-04 (Fossils pause page)

- Player request: fossil tracker page. User decisions: Bugs/Fish look (star + name, gray/white/gold, light blue
  "= <Series> Fossils =" headers, "(Locked)" per closed series), no right column, empty bottom corners, always
  grouped by series; Season Locked = "< Season >" + left/right (current season first, Timesanity-locked season
  "Locked", per-season "x / n found"), else title "Fossils" and x / 25.
- Code: `pc_ap_fossil_menu.{c,h}` (PC_SOURCES), pause menu MAIN_FOSSILS / PAGE_FOSSILS after Fish (always shown);
  facade pc_ap_fossil_status/seasons_on/season/season_of_month/series/series_open; module
  pc_ap_museumsanity_fossil_series_open (fossil_open now uses it), _fossil_group (seed series, game groups when
  missing), _season_of_month. Status = pc_ap_museumsanity_critter_status with journal 0 (no checks: on display).
- Tests: test_fossil_page (museumsanity), run.sh museumsanity + logic pass; build warning-free. Harness
  tests/ui_shot/fossil_run.py (offline, all + season locked): layouts, scrolling, season switching look right.
  NOT verified: white/gold rows (nothing found in a new town), Progressive "(Locked)" (needs a server seed),
  Timesanity-locked season. Then: season title shows its months "< Autumn (Sep Oct Nov) >" (user idea); harness
  --season run checked.
- Wrapup tests: run.sh (full, incl. apworld + AP general + compat) 0 failed, ap_config.sh 0, ap_rig.sh 0,
  run_ut_real.sh 0. Memory: pause-ap-list-full (AP list has no room for another entry; remind user).


### 2026-11-05 (Nintendo face button positions)

- User testing SDL3: positional face buttons put A at the bottom (Xbox spot); user wanted the Nintendo spot on every
  pad ("this is a Nintendo game"). Defaults now A = EAST, B = SOUTH, X = NORTH, Y = WEST (`pc_keybindings.c`);
  pause/PC menus confirm EAST, cancel SOUTH (`pc_pause_menu.c`); Settings shows face buttons as Bottom / Right /
  Left / Top. keybindings.ini gets `Version = 2`; a file without it whose four face binds are the old defaults
  (a/b/x/y) is moved once, custom binds kept, then re-saved.
- Tests: new test_pc_keybindings (20/20); build warning-free. NOT verified in game.


### 2026-11-05 (render backend Phase 1 step 5)

- User: SDL3 build's sound and visuals look fine (Wayland + AP client not tested yet).
- Step 5 vertices: vertex ring (`pc_gx_upload_vertices`, PC_GX_VBO_RING_VERTS, g_gx.vbo_head), draws by index
  (glDrawArrays first / glDrawElementsBaseVertex). Render compare 20/20 identical, ms/frame unchanged; build
  warning-free.
- Step 5 textures: no GL code; upload contract in pc_gpu.h (data copied before return, valid for later draws,
  backends may stage; never re-upload a texture used earlier in the frame). Reason: GL queue = extra memcpy only;
  SDL_GPU staging needs 6b's per-pass draw recording anyway.


### 2026-11-05 (SDL_GPU probe, container GPU access)

- Recommended doing 6b with Phase 3 (API written against SDL_GPU, not GL-only); next = probe + Phase 3 step 1 proposal.
- Probe tools/gpu_probe/gpu_probe.c: lavapipe in linroot (mesa-vulkan-drivers:i386 libvulkan1:i386, added to
  linroot_setup.sh) -> SDL_GPU "vulkan" device, window claim, clear + present OK on Xvfb. Alpine sandbox had no
  Vulkan / no /dev/dri.
- User changed claude_start.sh: vulkan-loader, mesa-vulkan-swrast, mesa-vulkan-ati, --device=/dev/dri,
  --group-add=keep-groups (podman exec can't add devices; needs the run call + container restart). Not probed yet.
- Probed after the container restart: /dev/dri present (renderD128/129 world-rw, amdgpu 1002:744C + 1002:13C0),
  Alpine has libvulkan + lvp + radv (x86_64). linroot: lavapipe probe still OK on Xvfb. radv in linroot needs /sys
  bound into the chroot (chroot_build.sh doesn't; tested with a scratch copy) -> device created on the real GPU, but
  no present: Xvfb has no DRI3, SDL offscreen driver lacks VK_EXT_headless_surface. Real-GPU runs = offscreen render +
  download only. Wine/Vulkan not probed yet.
- chroot_build.sh binds /sys (radv device enumeration via libdrm); default mingw rootfs still OK.
- Phase 3 decisions (user): Vulkan only; restart switch with prompt (title: Restart now / Later; pause: next
  launch); glslang at build time; uber shader only. Wine probe: lavapipe Vulkan + present OK, D3D12 unsupported.
- Phase 3 step 1 built: renderer switch (settings.ini / --renderer / Settings > Video), pc_gpu_sdl.c clear+present,
  GL skipped on Vulkan, GL fallback, relaunch. GL render compare 20/20 identical (reference rebuilt from HEAD via
  git archive); Vulkan run reaches town under Wine+lavapipe. Menu UI + relaunch untested.
- Step 2 decisions (user): record + replay, white textures first, pc_gx_sdl.c. Step 2a: uber shader SPIR-V at
  build time (glslangValidator in both images), SDL_GPU descriptor sets in the VULKAN macros; GL compare 20/20.


#### Wrapup 2026-11-05

- Tests: run.sh (C + sync + apworld incl. AP general, 206 py tests OK), ap_config.sh, ap_rig.sh, run_ut_real.sh: all pass.
- GL render compare 20/20 identical after step 1 and after 2a. Vulkan: Wine+lavapipe and linroot+lavapipe
  (validation layer clean) reach the town, black screen. User (Wine, real GPU): window + audio OK, black; relaunch
  returns the shell prompt at restart (new process), left as is.
- NOT verified: Settings Renderer row / restart page in a harness, real Windows drivers (user has none; players).
- tooling.md: rebuilding ~/ac_render_ref from HEAD via git archive; pkill -f pitfall.


### 2026-11-06: notes as an mkdocs wiki

- User added wiki rules to the global CLAUDE.md (folders = hierarchy, folder index.md, relative links, `mkdocs build --strict`).
- `docs/README.md`, `archive/ideas/README.md`, `research/flyby_rain/README.md` -> `index.md`; new `research/index.md`
  (grouped, one-line hooks) and `archive/index.md`; root index links everything; title added to `archive/archipelago.md`.
- `tools/wiki_links.py convert` turned 344 backtick `.md` mentions into relative links (old paths resolved by unique
  basename; outer-repo / apworld docs left as code); `check` lists pages missing from their folder's index.
- `mkdocs.yml` (docs_dir: docs, site/ gitignored, material theme) + `mkdocs_hooks.py` (blank line before lists, 2->4
  space nesting, Python-Markdown needs both). Strict build clean. Material for MkDocs EOL May 2027 (successor Zensical).
- CLAUDE.local.md "Docs", wrapup skill (wiki check step), memory pointers updated. Not eyeballed in a browser.
- Removed `claude_md_wiki_addition.md` (applied to the global CLAUDE.md by the user, plus `--strict`).
- Wrapup: run.sh, ap_config.sh, ap_rig.sh, run_ut_real.sh all pass; wiki check + strict build clean.


### 2026-11-06: lenient random options in the apworld

- Report: `favor_pools: random` + `favors_per_pool: random` failed generation (product > 100). User chose leniency
  over restrictions: re-roll the random side to fit.
- AP keeps no "was random" flag on Range (`Options.py` from_text), so `options.py` `RandomFlagRange` overrides
  `from_text` to set `rolled_random` for any `random...` text (weighted dicts arrive as numbers = explicit).
- `favor_pools.py` setup: random per-pool re-rolled in 1..100 // pools (both random: per-pool), else random pools;
  two explicit numbers still error. User committed this part (512d5cc9).
- `catalogsanity.py`: same re-roll for catalog_pools / catalog_pool_size vs eligible items, written back to the
  options (check_spheres compares against them); explicit values keep "lower the pool size".
- `goal.py`: `goal: random` (OptionSet `random_str`, built in) drops goals whose Loansanity / Museumsanity /
  Catalogsanity is off; empty -> one possible goal. Museumsanity-without-categories and the checks-count fallback
  errors left as errors (not goal-related / no single option to blame).
- Test yamls favor_random_{both,per,pools}, catalog_random_both, goal_random (needs 100 favors for Museum goal
  items without loans); CHANGELOG lines. catalogsanity.py / goal.py / options.py uncommitted in the outer repo.
- Wrapup: run.sh (C + sync + apworld incl. AP general 206 OK), ap_config.sh, ap_rig.sh, run_ut_real.sh all pass.


### 2026-11-06: Vulkan renderer Phase 3 step 2b (untextured geometry)

- New `pc/src/pc_gx_sdl.c`: frame recording + replay on SDL_GPU (copy pass, offscreen render pass, blit), pipeline
  cache from PCGXPipelineKey, white textures, readback for render tests / F12. pc_gx.c block filling shared
  (`pc_gx_update_blocks`); GL output unchanged (render compare 20/20 identical).
- `render_check.py vulkan`: same build, GL vs `--renderer vulkan`. All 20 scenes draw correct white geometry.
- linroot's Debian 12 lavapipe (32-bit, in-process) exhausts the address space by JIT-compiling continuously;
  bisected away from our blit / cycling / uniform pushes; Wine's newer lavapipe flat. Detail in
  research/render_backend.md "Phase 3 step 2b BUILT".
- CHANGELOG Renderer line: draws shapes with white textures now. User can't test on Windows until a helper is found.- Same day: automated Vulkan runs go headless when the window claim fails; with SDL's offscreen video driver the
  linroot build renders on the user's real AMD GPU (radv). Memory flat over 40k frames, so the leak was old
  lavapipe's. User offered a real window system in the container; not needed for render tests.


#### Wrapup 2026-11-06

- Tests: run.sh (C + sync + apworld incl. AP general, 206 py tests OK), ap_config.sh, ap_rig.sh, run_ut_real.sh: all pass.
- GL render compare 20/20 identical vs HEAD; Vulkan 20/20 scenes render (Wine lavapipe), radv dGPU + iGPU title identical.
- NOT verified: Windows drivers (user has none yet), F12 by hand on Vulkan, title radv vs lavapipe 4.75% diff unexplained.
- CLAUDE.local.md renderer line + render-backend memory updated; new memory igpu-perf-check.


### 2026-11-06: Vulkan renderer Phase 3 step 3 (real textures)

- pc_gpu texture calls on SDL_GPU (`pc_gpu_sdl.c`): handle table, staged uploads flushed before the render pass
  (early flush past 32 MB), deferred releases, 18 shared samplers, BC formats via SDL format query, 565 -> RGBA8.
- `pc_gx_bind_textures` shared by both backends; pc_gx_sdl.c GL-style units, per-draw texture snapshot.
- Vulkan vs GL (Wine lavapipe): 10 scenes close, 3 near (max 2); remaining diffs are EFB copies, render scale /
  MSAA, NES (not built). GL 20/20 identical. radv validation clean; eviction stress shows no leak (radv flat).
- Found: SDL offscreen video driver changes the automated run's game state (explains radv vs lavapipe title diff).
- Detail: research/render_backend.md "Phase 3 step 3 BUILT". Code uncommitted in the outer repo.


### 2026-11-06: Vulkan EFB copies

- User chose a shader copy (alpha 1 like GL's RGB8) over a blit, general (rectangle + sampler) for later reuse.
- copy.vert/frag SPIR-V, copy = draw-list entry that splits the render pass, capture table on PCGpuTexture.
- Menus (inventory, letter, map) now match GL; remaining Vulkan diffs: render scale / MSAA, NES. radv validation clean.
- Detail: research/render_backend.md "EFB copies BUILT". Code uncommitted in the outer repo.
- Same day: CMake install() also installs bin/shaders/*.spv (copy.* sources excluded); checked with cmake --install.


### 2026-11-06: Vulkan NES

- pc_gpu_draw_texture on Vulkan via the copy shader (DRAW_TEXTURE list entry). Found + fixed an upstream bug:
  famicom_draw() drew a white quad over NES games, hidden on GL by leaked program state (decomp #ifndef approved
  by the user; port_bugs.md). Vulkan nes identical to GL; GL unchanged.


### 2026-11-06 (while the user was away): measurements + a correction

- Pipeline cost on radv: 10-13 pipelines per scene, 2 shader compiles (~25 ms) both at boot, so no in-play
  hitches. Uber shader GPU cost: iGPU town GL specialized 0.75 ms/frame vs GL uber 4.93 vs Vulkan 4.29: TEV
  variants matter for weak GPUs. SDL_GPU has no specialization constants; upstream's 139-key shader seed could
  feed build-time SPIR-V variants. Options in research/render_backend.md "Pipeline cost measured".
- Correction: the "offscreen video driver changes the game state" finding was wrong (misread image); it's
  hardware vs software rounding ("Hardware vs software rounding").


#### Wrapup 2026-11-06 (session 2)

- Tests: run.sh (C + sync + apworld 206 OK), ap_config.sh, ap_rig.sh, run_ut_real.sh: all pass.
- Renderer verified in the sandbox only (Wine lavapipe, radv headless). NOT verified: Windows drivers, F12 by hand
  on Vulkan, texture packs on Vulkan, Vulkan on real displays.
- plan.md render entry rewritten as the exact reminder list for next session.


### 2026-11-07: Windows VM (future)

- User is setting up a Windows 10 LTSC VM with VNC for Claude to test real Windows (not ready yet). Plan
  discussed: pass the 7900 XT through (vfio-pci), host keeps the iGPU; watch the RDNA3 reset bug; VNC needs a
  dummy plug / virtual display + in-guest VNC server. Notes in Claude's memory until a tooling.md recipe exists.
- Later 2026-11-07: VM ready (no passthrough). SSH + VNC access verified, `C:\AP_ACGC_PC` created, first look
  only (no GPU driver, no audio, nobody logged in). Recipe + findings in [tooling](../private/tooling.md) "Windows VM".


### 2026-11-07: first real-Windows runs in the VM

- Logged in at the VM console over VNC (password noted in tooling.md), made the desktop VNC-friendly (solid
  background, no transparency/animations; `fast_desktop.ps1`).
- Fresh 0.6.0 build in `C:\AP_ACGC_PC\game` without `ap_config.ini`. Without a GL driver (GDI GL 1.1): crash in
  `pc_gx_init` (null GL 3.3 pointer; `gladLoadGL` result not checked for 3.3). Crash handler box + report worked.
  Fixed (approved): GL >= 3.3 required, startup failures show a box (`pc_platform_gpu_failed` in pc_main.c; with
  Vulkan chosen it says neither could start). Verified in the VM both ways; llvmpipe still runs. Changelog + port_bugs.
- Mesa llvmpipe (mmozeiko/build-mesa 26.2.6 x86) next to the exe: title screen at 59.7 fps, bad-config line, Start
  blocked, no audio device without hang. Running a downloaded 7zr.exe was blocked by auto mode; user unpacked with 7-Zip.
- Declined to install a KMS activation script (licence circumvention).
- Vulkan in the VM: LunarG runtime's 32-bit `vulkan-1.dll` next to the exe (no install) + lavapipe via
  `VK_DRIVER_FILES` (`run_vk.cmd`): title renders at 59.9 fps, modules confirm lavapipe, no GL. `settings.ini`
  template renderer comment reworded (Vulkan falls back to OpenGL; no "in development").
- Offline smoke test on real Windows (VM): Vulkan (lavapipe) and OpenGL (llvmpipe) both play a new town: talk, walk,
  inventory, F12, pause menu, pause Save; GL vs Vulkan F12 match apart from moving things. NES not tried. Baseline
  before Vulkan Phase 3. Screenshots kept on the VM (`C:\AP_ACGC_PC\game\screenshots`).
- Outer commits by the user: 727ee7e8 (GL 3.3 error box), 748cf851 (settings.ini renderer comment).
- Wrapup tests: run.sh (C + sync + apworld incl. AP general, 206 py tests), ap_config.sh, ap_rig.sh, run_ut_real.sh all pass.
- NOT verified: NES on Windows, AP client vs a live server from the VM, the release zip as shipped; anything on a
  real GPU (passthrough pending).


### 2026-11-09: angelfish never spawns (fish last row rounding)

- Report: October nights, Museumsanity fish Both (no Museum goal), Medium River open, Small/Large/Pond locked,
  dynamic odds: many crucian carp / small bass / goby, never an angelfish, ~half the rolls empty.
- Ruled out by reading code: pass tables (angelfish XS -> Medium; sizes XXS/XS/S..., Small = XXS), slot_data
  parse, "wanted" (only checked locations, received donation items and the Museum goal don't matter), lock, term
  table choice (term0 = today), other hooks.
- Cause: `aSOG_gyoei_get_idx_sub` checks `now_weight < 0 -> break` before testing the row; our scaled weights round
  in float32 (game `-msse2 -mfpmath=sse`), final -1.9e-05 -> the last row (angelfish in `r_m10_t2`) never spawns.
  Their state: angelfish 0% / empty 83% (should be 33% / 50%). Evening/morning table (`r_m10_t0`) happens to land
  >= 0 (dynamic 23%): told the user to have them fish 4-9 PM / 4-9 AM until the fix ships.
- Fix (user OK'd x100): `pc_ap_museumsanity_fish_round` (rows x100, whole numbers, min 1 if > 0), last step of the
  normalized/dynamic branch of `pc_ap_fish_spawns`; header `PC_AP_FISH_WEIGHT_SCALE`. Vanilla odds untouched (user
  asked: vanilla only loses a changeover-day sliver of the appended table's last row; measured over all river
  tables).
- Tests: new `test_pc_ap_fish_odds.c` (+ `.flags` SSE; x87 hid the bug), `test_fish_round` in museumsanity
  (670/670). Game builds warning-free (single core, fake nproc). Research: `research/fish_last_row_rounding.md`.
- Corrections during the session: I first said angelfish spawns 9 AM-4 PM and never 4-9 AM (misread table names;
  it's 4 PM-9 AM), and that angelfish shares bitterling/goldfish's shadow (they're XXS, angelfish XS).
- Wrapup WITHOUT the test suites (user: not enough CPU). Only the two touched tests ran. NOT seen in game.
- Outer repo: uncommitted changes in pc/src/pc_ap_museumsanity.c, pc/include/pc_ap_museumsanity.h, pc/src/pc_ap_logic.c.


### 2026-11-14: flower bugs on tulips (Easier Critter Catch)

- Bug report (favors sending on connect): read as favor banking (pc_ap_favorsanity.c, resend in the connect tick);
  user not fully convinced, left open. No change.
- Tulips: vanilla insect spawn excludes tulips (range ends at COSMOS2). New render scene `flower_bugs` (kept, user)
  showed ladybug/mantis/snail sit fine on tulips. Hook in `aSOI_ins_decide_insect` (TARGET_PC) widens the three
  flower rows to TULIP2 under Easier Critter Catch (`pc_ap_qol_flower_bugs_on_tulips`). Research:
  [easier_critters.md](../research/20261014_easier-critters.md). Built warning-free; actual tulip spawns not seen in game.
- Same day: bugs in acre edges with Easier Critter Catch (user design: entry side closed, rest >= 4 units from the
  player; only sides facing town acres, no probe). `aSOI_UT_ALLOWED` macro over the 6 vanilla checks,
  `pc_ap_qol_insect_unit_mask` + unit test, masks checked in game with new `tests/ui_shot/edge_run.py`
  (offline, walks acres). Detail in [easier_critters.md](../research/20261014_easier-critters.md). Tulip change committed by
  the user (5c8ca34b); edge change uncommitted.
- Wrapup tests: run.sh full had 1 failure, test_pc_ap_logic (5 checks): stale fish weight expectations from the
  2026-11-09 angelfish fix (x100 whole numbers; that wrapup skipped the suites). Fixed the test (user: fix now):
  171 / 29 / island 100, 603/603. Everything else passed: C tests, sync, apworld (all yamls, UT regen, compat
  0.5.0-0.5.5), ap_config, ap_rig, real UT.


### 2026-11-14: outdoor furniture crash (user report, 0.5.5)

- Report: access violation in `fFTR_MorphHousePalette` <- `aMR_pc_ActorMove` <- `pc_outdoor_ftr_update`, on the
  frame of Nook's -> town. Cause: `s_rigs` survive scene changes, but the house-model vtables `zelda_malloc` `pal_p`
  in ct and the play arena is re-made each scene, so move/dt used a freed pointer. Fix (user ok'd the decomp hook):
  `pc_outdoor_ftr_scene_end()` clears the rigs (no dt) from `play_cleanup` before `zelda_CleanupArena`
  (`#ifdef TARGET_PC`). Built warning-free; not run in game.
- Audit of all 114 allow-listed vtable furniture: only the 10 house models zelda_malloc (pal_p); effects (gong,
  barbecue, stew) are fire-and-forget; `s_pieces`/`s_byes`/`s_hold` hold no pointers. No other instance.
- Wrapup tests all passed: run.sh full (C tests, sync, apworld), ap_config, ap_rig, real UT.


### 2026-11-14: ROM check messages + Easier critters help line

- `pc_disc.c`: `find_disc_image` now tries every .ciso/.iso/.gcm in `.`, `orig`, `rom` (was: first one, then
  give up); accepts only game id GAFE01; .rvz/.wia/.gcz/.nkit.iso noted as unsupported with a convert hint.
  Reasons collected per file (`pc_disc_error()`), shown in the "Missing ROM" box (`pc_main.c`). `gcm_verify`
  checks the read result. Wine test: junk .iso + fake GAFP01 .gcm + .rvz -> three reason lines; junk .iso next
  to the real .ciso -> skipped, boots. Logged in [port_bugs.md](../../docs/port_bugs.md).
- Settings help line for Easier critters: "Easier fish, calmer bugs, more bug spots" (old text said "bugs flee",
  and was cut off). Wine screenshot: fits, narrower than the Shop upgrade line.
- Built warning-free. Outer repo changes uncommitted (user commits).


### 2026-11-14: Vulkan render scale / MSAA (user go: decisions a/b/c as proposed; TEV variants = build-time SPIR-V)

- Built per research/render_backend.md "Render scale / MSAA on Vulkan BUILT": target made at begin_frame with GL's
  size function + fallbacks, MSAA resolve at every pass end, sample count in the pipeline key, Integer present,
  read_pixels scales to the window for render tests. New scenes inventory_msaa4, town_integer; render_check
  `RC_WINDOW`. Settings Renderer help "Vulkan is still in development" (was "draws nothing yet").
- Wine compare: scale/integer close, MSAA scenes DIFF only on edges (lavapipe vs llvmpipe), rest unchanged.
  radv + validation: 0 messages. Built warning-free (Windows + Linux).


### 2026-11-14: TEV variants on Vulkan (build-time SPIR-V)

- pc/tools/gen_tev_variants.py + CMake rule -> shaders/tev_variants.bin (139 seed keys); const block split into
  pc_gx_tev_source.c, drift test test_pc_gx_tev_source + run.sh compare; pc_gx_sdl.c loads and uses them.
  Dockerfiles: python3-minimal (user rebuilds images). Settings text: Vulkan "falls back to OpenGL" everywhere.
- iGPU town 4.27 -> 0.73 ms/frame (= GL); Wine compare unchanged; Windows VM lavapipe smoke test OK (MSAA 4, map,
  F12). Detail: research/render_backend.md "TEV variants on Vulkan BUILT".


### 2026-11-14: Precompile shaders setting (both renderers) + Vulkan pipeline seed

- User rebuilt + exported both images (python3 in); clean builds make tev_variants.bin.
- Settings "Precompile" (default on): GL boot precompile gated; Vulkan records pipelines to vulkan_pipelines.bin and
  precompiles seed (pc_vk_pipeline_seed.h, 59 from all render scenes, gen_vk_pipeline_seed.py) + file per sample
  count. iGPU cold: +0.64 s startup, no compiles in play. Detail: research/render_backend.md.


### 2026-11-14: AP text client on Vulkan (renderer-free DLL UI)

- Decided (user): one generic interface for both renderers; callers pull a DLL-owned `ap_ui_draw_data` from
  `ap_ui_frame`; user signed off on the layer change (DLL UI makes no graphics calls).
- DLL: ImGui GL backend removed (vendored files deleted), texture requests -> tex ops. Game: pc_ap_ui_gl.c,
  pc_ap_ui_sdl.c + shaders/ap_ui.*, Vulkan gate removed. ui_shot harness on SDL3 + `--ref` mode: 18/18 shots
  pixel-identical to the old backend; real game on GL and Vulkan (Wine) works incl. scale change. game_run.py
  `--vulkan`. Detail: research/render_backend.md "AP text client on Vulkan BUILT".


### 2026-11-14: crash report GPU line on Vulkan, release script SDL2 leftovers

- Crash reports: `gpu` line (was `gl`) with SDL_GPU device name / driver on Vulkan (`pc_gpu_sdl_device_info`);
  verified with --crash-test on both renderers (Wine).
- generate_release.sh: `stage_bin` drops SDL2.dll + licenses/SDL2-LICENSE.txt from the staged bin, fails on any other
  SDL2 file (tested on a fake bin).


### 2026-11-14: reproducible texture pack test

- ignore/tests/texpack (texpack_gen.py, names.txt, texpack_check.py) + render_check run() setup/keep hooks: generated
  pack in every DDS layout, GL vs Vulkan close, preload 1/2 + cache identical. Found: Vulkan never preloaded; one-call
  fix in pc_main.c (user: keep). Visible textures found per texture (temp MISS log, removed). Detail:
  research/texture_pack_test.md.


### 2026-11-14: Timesanity bug bands lined up with the slots (player report)

- Player caught day bugs at 4 PM (Evening). Game bands 8-15 / 16 / 17-18 vs slots; logic needs 2 hours, so 8 AM and
  4 PM were out-of-logic day-bug hours. User: change both. Hook in aSOI_hour_to_term (decomp, approved) ->
  pc_ap_insect_hour; property test in test_pc_ap_timesanity. Detail: research/bug_passes.md "Edge hours".


### 2026-11-14: plan restructured around the 0.6.0 release

- plan.md: "Release 0.6.0" section on top (blockers, RC proposal, final steps, pending bugs, one test checklist that
  absorbed the scattered 0.6 "not seen" items, player reports, render backend leftovers); "After 0.6.0" marks the rest.
  0.5.5 + Window size sections moved to archive/v5_plan.md.


### 2026-11-14: wrapup

- All suites pass: run.sh (C tests + sync + apworld incl. AP general 206 OK, 0 yamls / UT regens failed),
  ap_config, ap_rig, real UT.
- Decisions: RC label wanted in the version, but `world_version` can't carry it (AP's `tuplize_version` takes ints
  only); display-only label (CMake var + generate_release arg) offered, user: later. Nook tool lockout stays until a
  player complains; memory-climbing players to try Vulkan after 0.6.0.
- Not verified in game: Timesanity bug edge hours (offline render tests force Timesanity off), Vulkan text client /
  preload on real GPUs (plan.md "Release 0.6.0" checklist).


### 2026-11-15: RC version label

- `generate_release.sh [suffix]` -> `PC_VERSION_SUFFIX` env -> build_mingw/linux.sh always pass
  `-DPC_VERSION_SUFFIX` (empty resets the cache) -> CMake `PC_AP_VERSION_FULL` ("0.6.0-rc1"): overlay version,
  crash report, `[PC]` startup line, zip/tarball names. Seed matching keeps `PC_AP_VERSION`. Text client: no version
  (user: overlay is enough). Built with and without suffix (strings checked), warning-free.
- Player docs: SDL2.dll leftover is harmless (exe imports SDL3.dll only; objdump), changelog softened to "can be
  deleted"; button positions need no docs (setup/FAQ never covered controls). setup_en.md: new "Graphics: OpenGL or
  Vulkan" section (switch, fallback, settings.ini / --renderer, Linux 32-bit Vulkan packages, names unverified).
  docs/FAQ.md = upstream's (only the Linux answer is ours), unlinked; user: leave it. Plan blocker 1 dropped.
- Full suite before 0.6.0-rc1: run.sh failed only test_pc_ap_overlay (didn't build: PC_AP_VERSION_FULL missing in the
  test after the suffix change); test now defines 9.9.9-rc1 and checks the shown text carries it while seed matching
  stays plain; passes. apworld (yamls x seeds, compat, AP general), ap_config, ap_rig, real UT: all pass.
- User released 0.6.0-rc1 (tag on b0.6.0, GitHub pre-release, built with `generate_release.sh rc1`).
- Wrapup: all suites re-run on the rc1 state: run.sh (C, yamls x seeds, compat, AP general), ap_config, ap_rig, real UT
  pass; wiki check + mkdocs strict clean. NOT verified: generate_release.sh suffix path end to end (user ran it for
  rc1), Linux Vulkan package names in setup_en.md.


### 2026-11-15: permit wait vs store upgrade (research only)

- Player claimed the store doesn't upgrade while Nook says "waiting on the building permit". Code read: no link (the
  permit line and offer gate are talk-only; the renovation judge never reads loan/house state). Notes in
  [research/nook_permit_line.md](../research/20261016_nook-permit-line.md). No code change; not verified in game; ask the player for a save if it comes back.


### 2026-11-17: tracker goal section, shared progress colors, menus follow keybindings

- Tracker (`pc_ap_overlay.c`): checks on top, goals below (`apo_append_goals`, only goals the seed has): Loan Goal
  (was Loans Paid, Statue; Loans Paid stays on top without it), Museum Goal, Catalog Goal, new Froggy Chair 0/1,
  Furniture Set / Chess Set placed/needed (+ red X without basement). Gold (`AP_CTRL_GOLD` "\x07", =`PC_COL_DONE`)
  only on goal lines (`apo_goal_line`), when `pc_ap_goal_done(bit)` says so. User went back and forth: gold on any
  complete line, then goals-only (final) since the bottom lists all goals.
- `pc_ap_goals_done` split into `pc_ap_goal_done(bit)` (same logic); `pc_ap_furniture_progress` +
  `pc_ap_ftr_goal_progress` (pieces capped per need).
- Spantext: `PC_SPAN_GAPLINE` (1.5 lines) and `PC_SPAN_RULELINE` (same + a rule in the current color, text width,
  `PC_SPAN_RULE_THICK` font pixels = scale units); `pc_menu_fill_rect`. My mistake first: the gap moved only 0.5 lines
  (overlap), and the rule was 1 unit (= 2 font pixels at scale 0.5) across the padded box; both corrected.
- `PC_COL_MISSING/HAVE/DONE` + `PC_RGBA` moved to `pc_menu_util.h`; Critter / Fossil / Ftr / Shell / Tree pages use them.
- Menus ignored keybindings (upstream a9e9d384; port_bugs.md): new `pc_menu_input.c` (bindings first, then fixed
  keys; no fixed face buttons). Trigger-bound A/B not handled in menus (rare).
- Tests: new test_pc_spantext, test_pc_menu_input; overlay goal cases; furniture progress. Wrapup: run.sh (C, yamls,
  UT regen, AP general), ap_config, ap_rig, real UT all pass. NOT seen in game: tracker sections / rule / gold,
  menu rebinding.


### 2026-11-17: pill bug clods, favor ids decoupled from favor count

- Pill bug hint clods 12 units in front of the rock center (was 20, the rock's front edge): `aIDG_PC_HINT_FRONT` in `ac_ins_dango.c`.
- Bug (user's live seed, slot HalooCritter): KojaChronicles' goal auto-collected Favor 11 from our world (seen in their
  ReceivedItems batch, `tools/ap_peek/ap_peek.py` read-only); `pc_ap_favorsanity_done` = highest checked id = 11 while
  only 1-8 were sent, so the tracker read 10 / 10 / 15, the next favor banked (#12) and the tick sent the gaps 9 + 10.
- Decided (user): desync ids from favors. A favor sends the lowest unchecked "Favor n" in the open pools; none (or not
  connected) = `banked`, spent by the tick. Tracker = checked favor ids (any source, uncapped) / open / total.
  Sidecar v4: `[favors] banked` + `sent` (ids this save sent, resent each session = favors saved while disconnected);
  old `done` worked out once connected: banked = done - favors 1..done the server has (kept as `done` until then).
  Unsaved quit after a sent favor: redoing it sends another id (player ahead, accepted).
- Tracker: red " +N" after the Favors line = favor ids checked past the first unchecked one (`pc_ap_favorsanity_ahead`);
  user's save (1-11 contiguous) shows none.
- Tracker: the Furniture / Chess Set red X only shows once every piece is placed and the basement is still missing.
- Verified live (user's seed, ap_peek): old build saved `done=12` (the favor that sent nothing), new build upgraded to
  `banked=1`, the 2nd Progressive Favor Pool spent it as Favor 12. Server: 1-12 checked.
- Harness: tests/ui_shot/tracker_run.py (local server, helper client checks Favors 1-3 + 5-6 first) showed
  "Favors: 5 / 5 / 15 +2" and the (then always-on) basement X's; screenshot in ignore/screenshots/.
- Wrapup tests: run.sh (all C + sync + apworld) OK, ap_config.sh 0 failed, ap_rig.sh 0 failed, run_ut_real.sh 0 failed.


### 2026-11-17: tree bugs wake in lights / fruit trees

- User: wiggling tree (Hidden Bug Hints) never dropped its bug, December. Cause: vanilla only signals a shake to
  insects for plain/cedar/gold trees; bugs spawn on lights/fruit/money/ftr/Bells trees too; lights and fruit trees
  never turn plain. Fix under `BUGFIXES` in `bg_item_tree_fruit_drop` (user approved decomp edit): notify for any
  non-bee tree. Detail in port_bugs.md. Build-verified only (not run in game).
- Same day: ImGui Checks tab line adds percent done, one decimal (`ap_ui_lists.cpp`). User-checked in game, plus
  mini tracker and favors fix (from the earlier session) look fine.
- OBS + OpenGL fullscreen capture report (Windows + NVIDIA, pre-0.6.0; Vulkan fixed it): cause guessed only (window
  rect vs swapchain size under Windows scaling); noted in plan.md "Right after the release" with questions + candidate
  `permonitorv2` fix.
- Wrapup tests: run.sh (all C + sync + apworld) OK, ap_config.sh 0 failed, ap_rig.sh 0 failed, run_ut_real.sh 0 failed.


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


## Sources

- `docs/CHANGELOG.md` for the player-facing release notes.

- `records/research/` for the detailed game/AP research behind these changes.


---
_Compiled from the legacy notes repository during the 2026-12-11 migration. Session text preserved; links adapted._
