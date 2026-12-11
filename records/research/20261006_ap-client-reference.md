# AP client reference notes

Detail moved out of Claude's memory during the 2026-10-06 memory cleanup (verbatim, so nothing is lost).
Memory keeps short summaries and points here. Newer facts may supersede these; check the code.

## From memory `ap-client-project-state` (full text as of 2026-10-06)


Goal: Archipelago multiworld support in the AC (GameCube) PC port, MinGW 32-bit, run on Windows/Wine. Build: see [[chroot-build-setup]] (or the user's `./build_podman.sh`). History of finished work: [`ignore/docs/claude_historical.md`](../history.md) ([[claude-historical-log]]).

**Apworld:** lives in-repo at `apworld/animal_crossing/` (user chose this over forking AP, 2026-09-28); `ignore/ap_env.sh` symlinks it into `ignore/Archipelago/worlds/`. Options (groups via `AnimalCrossingWeb.option_groups`): Intro = skip_intro (off 0 / full 2; 1 reserved), player_name, town_name, gender, face, starting_shirt, house; Town Generation = town_fruit, grass_shape, train_station, town_day, letter_paper, letter_sender, loan_letter_text; Loan Goal group; Quality of Life = no_cockroaches, shops_always_open, no_weeds. All sent via fill_slot_data (plus the v1 goal/loan keys, see next steps). Test yaml `ignore/Archipelago/Players/animal_crossing.yaml` (APQuest one renamed `.off`). Item/location ID scheme must be designed together with it. Reference AP repo (server + docs) is cloned shallow at `ignore/Archipelago`, checked out at tag 0.6.7 (latest release as of 2026-09-28; main reports 0.6.8 but that is unreleased dev). Apworld minimum_ap_version = 0.6.7.

**Architecture details** (overview + layer split in CLAUDE.local.md): `apclient/` has its own `CMakeLists.txt` (`add_subdirectory` near top of `pc/CMakeLists.txt`). `pc_main.c` calls `ap_start` after `pc_settings_load()`, `ap_poll` in `pc_platform_poll_events()`, `ap_stop` in shutdown. Config `ap_config.ini` (`host`/`slotname`/`password`, cwd-relative; ini.h needs `key=value` without spaces). AP config is mandatory (`main()` ~line 393), but **offline mode** exists (2026-10-05): `offline=offline.json` in the ini -> `ap_start_offline` (ap_archipelago.cpp) loads seed/team/player (= existing save folder, so AP saves can be played offline) + slot_data keys via `ap_slotdata_fill`, forces loansanity/timesanity/favorsanity/goal/loan_checks off, state `AP_CSTATE_OFFLINE` (5), no APClient. Template `apclient/offline_example.json` (see [[offline-example-json]]). Offline progress counts as checks when the save reconnects: user accepts (honor system). Logging: `ap_log.*` ring buffer + stderr. Layer-split extras: v1 derives items from the full resent item list (no last-applied index); our persistent AP state goes in a sidecar file written right after a successful game save; direct DLL calls are fine where trivially one line (overlay status); `pc_ap_start_allowed()` lives in pc_ap_logic.c.

**Stack:** vendored header-only libs in `apclient/lib/`, static OpenSSL 3.5.x (Dockerfile), zlib via apt. Needs `_WEBSOCKETPP_CPP11_THREAD_` and `-Wa,-mbig-obj`.

**Status API (user-written, 2026-09-27, uncommitted when noted):** `ap_archipelago.h` exports `ap_getconfig()` and `ap_getconnectstate()` (pointers to the DLL's static plain-C structs; single-threaded so safe). `ap_connectstate` = `state` (`AP_CSTATE_UNKNOWN` 0 = not started/no config, CONNECTING 1, JOINING 2 (room_info, ConnectSlot sent), CONNECTED 3, RECONNECTING 4, SLOTREFUSED -1), `last_refuse_reason` (reasons joined with ", "), `last_connect_error`, `connect_once`. Handlers registered: slot_connected, slot_refused, socket_error, socket_disconnected, room_info, items_received (still a stub loop). Verified apclientpp facts: `slot_disconnected` is never fired; a refusal is not retried on the same socket (state stays ROOM_INFO); socket_error = failed attempt, socket_disconnected = an open connection closed; retry backoff 1.5s doubling to 15s forever; without ws/wss prefix errors alternate ws/wss so error counts can double; error strings are free-form asio text (localized on Windows, may be non-ASCII).

**Overlay:** the user chose the game-font display-list path for now (not fontstash, see [[pc-overlay-text]]). `pc/src/pc_ap_overlay.c` (+ `pc/include/pc_ap_overlay.h`, in `PC_SOURCES`) has `pc_ap_overlay_draw(game)`, called from `src/graph.c` after `pc_pause_menu_draw` (TARGET_PC block), flag `g_pc_ap_overlay_visible`, skips when `g_pc_nes_active`. Game font is ASCII only: map bytes >= 0x80 to '?', truncate (~40 chars/line at scale 1). Scene wipes (overlay list) draw over font-list text. **Don't use `mFont_SetMatrix` in always-on overlays:** it calls `Matrix_push` on the CPU matrix stack, which only play/trademark/save_menu/player_select create (`new_Matrix`); NULL during boot scenes → page fault at `Matrix_push` (seen 2026-09-28), dangling after scene changes. The overlay uses its own `apo_set_font_matrix` (the two gSPMatrix commands only). As of 2026-09-28 the overlay draws a status line bottom-left (scale 0.5) with a dim box behind it: user added `pc_menu_dim_box(graph,x,y,w,h,alpha)` and `pc_menu_fixtext()` (ASCII -> game font code table, bytes >=128 -> '?') to `pc/src/pc_menu_util.c`. Game font = ROM atlas `FONT_nes_tex_font1` (16x16 grid, 12x16 cells, Nintendo charset in `include/m_font.h`; e.g. '/' is a music note, real slash is 174). Colored/boxed text goes through `pc_spantext.{h,c}` (2026-10-04): `AP_CTRL_*` codes from ap_archipelago.h (\x01-\x06 colors, \n newline), DLL sanitizes outside text with `ap_plain()`; toast colors may get a config later (user, not now). Open, user will look later: toasts capped by count not height, no gap between lines. Box/text misalignment FIXED 2026-10-02: font ortho x scale truncated 25.6->25 by FTOFIX32 (2.3% squeeze to center); `pc_text_fix_scale` in pc_text_draw.c compensates. User drops screenshots in ignore/ (I decode PNGs with python struct+zlib).

**Release (2026-10-07):** `ignore/generate_release.sh` -> `release/animal_crossing.apworld` (AP "Build APWorlds" via ap_env.sh; opens a file browser at the end, unavoidable) + `release/AnimalCrossingAP-<world_version>.zip` (bin/ of a podman build into separate `pc/build/release`, so no saves/ROM/ap_config.ini; top folder `AnimalCrossingAP/`). `/release/` is in .gitignore.

**Local test loop (works, 2026-09-28):** `ignore/ap_generate.sh` then `ignore/ap_server.sh` (ws://localhost:38281, hosts newest `output/AP_*.zip`); both source `ignore/ap_env.sh` (uv venv py3.13 in `ignore/Archipelago/.venv`, host Python 3.14 is unsupported; requirements installed once, marker `.venv/.ap_setup_done`; re-pins typing_extensions from requirements.txt because ModuleUpdate's `--upgrade` per-world install (zillion) bumps it and caused a prompt every run; silences pkg_resources warning). In my Alpine sandbox (needs bash+uv, added to claude_start.sh 2026-09-30) ap_env.sh uses `.venv-musl` (exists, set up), requirements minus kivy (no musl wheel), SKIP_REQUIREMENTS_UPDATE=1, seeds to `~/ap_output`, server port 38282 (see [[sandbox-test-isolation]]). Manual equivalent works; the bash script path itself untested until bash is installed. Read slot_data from a seed: `Utils.restricted_loads(zlib.decompress(z.read('*.archipelago')[1:]))['slot_data']`. Generate reads EVERY file in `Players/` regardless of extension; `Players/` now holds the user's `haloocritter.yaml` (don't edit): I generate from my own yamls via `--player_files_path <scratchpad dir>`. A failing Generate waits for Enter: always run `ap_generate.sh ... </dev/null`. APQuest yaml parked at `ignore/apquest_test.yaml`. Client connected fine against APQuest earlier (with AP_GAMENAME temporarily "APQuest"). The AC apworld generates and the client connects with game "Animal Crossing" (confirmed 2026-09-30: slot_data reaches the game).

**Done 2026-09-30 (details in history log):** slot_data -> C (`apclient/{include,src}/ap_slotdata.*`, user-written; `ap_getslotdata()`, fill in the connected handler). Intro+job skip (`pc/src/pc_ap_newgame.c`, hook in `aNPS_setup_game_start`), user-tested: map, own house, names OK. Continue-game "who are you?" skipped (jump to message 30 in `aNPS2_whats_happen`, always on, no new players). AP overlay only on title (logo actor alive) + pause. skip_intro choices: off=0 / skip_all=2 (renamed from full 2026-10-02) (1 reserved for a future "train only").

**pc_ap refactor (2026-10-06):** pc_ap code is now module structs + one `g_ap` facade in `pc_ap_logic.c`: `pc_ap_loansanity`, `pc_ap_credit`, `pc_ap_favorsanity`, `pc_ap_timesanity` (also holds normalized time travel). Config copied in `pc_ap_init` (via `pc_ap_update()` after `ap_poll`, once start is allowed); sidecar = per-module ini sections via `pc_ap_load/save`; `pc_ap_state.c` is file/ini plumbing only. `pc_ap_time.c/.h` are gone (time hooks declared in `pc_ap_logic.h`). DLL gained `ap_item_count(id)`. Rules + remaining candidates: [[pc-ap-module-pattern]]. Built + unit tested, NOT run in game.

**Current work (2026-10-05): v2 = 0.2.0, branch `b0.2`.** Plan: ``ignore/docs/v2_plan.md`` (stages + work split: user designs data flow/function shapes, I do mechanical parts). Scope: timesanity first, then the journal: bugs, fish, fossils, glowsanity, tools in the pool (optional). 0.1 (v1) is done, partly tested, won't be released; full in-game test pass happens for 0.2.

**Done 2026-10-05 (late):** `loansanity` option (default on; off = no loan locations/Progressive House, vanilla upgrades via `pc_ap_house_offer_allowed`; Statue goal requires it, so off is unusable until more goals exist). Normalized time travel also on game start (`pc_ap_time_normalize_start`, hook in `aNPS2_game_start_wait`): natural time passing + vanilla Set clock. Offline mode (above). Overlay seed line = `SessionID: <seed>_<team>_<player>`; user confirmed SessionID line + hidden offline tracker work. Rest NOT run in game.

**Next steps:**
1. **Museumsanity** (next, design not started; ``ignore/docs/v2_plan.md`` top section) + critter spawn rate QoL.
   Later QoL ideas: villagers never move out, turnips never spoil, no falling turnip pattern, one-day rule toggle.
2. Timesanity done and tested in game by the user (offline + real seed, 2026-10-06): apworld options/items/`start_year`/`normalized_time_travel`, DLL fields, `pc_ap_timesanity.c` (was `pc_ap_time.c`), frozen clock hook in `lb_rtc.c` (`lbRTC_GetHardTime` returns slot_data start date; `time_delta` = vanilla offset), clock setters removed (continue villager "Set clock", Rover starts on 10951). Details in history log.
3. **v1 (0.1, done, not released)**: hooks, sidecar, tick, tracker; full short-seed run postponed to the 0.2 test pass. Rule: applied state lives in save/sidecar, never in the DLL; nothing is applied "on arrival". User wants to do much of the game/glue work themselves; offer, don't take over.
4. Known bugs: none open (pc_ap_accepting comment fixed 2026-10-06).
   Refactor runtime check (probably harmless: the title demo sets rtc_enabled FALSE + its own date in mTM_demotime_set): frozen clock still kicks in on the title screen as soon as slot_data arrives (now via `pc_ap_update`), and old sidecars (flat keys) load as zero (OK pre-release).
5. QoL: all done (shops_always_open 2026-10-02: Nook incl. sale days + Able Sisters, untested). Done 2026-09-30: no_weeds, no_cockroaches, skip-intro check all in `pc/src/pc_ap_qol.c` (`pc_ap_qol_*`); flowers_never_wilt removed (GC has no wilting). town_fruit option done (`pc_ap_newgame_town_fruit`, hook in `decide_fruit`); user-tested OK 2026-10-02 (as are grass_shape, train_station); no_weeds/no_cockroaches not yet. Also done (evening): grass_shape/train_station/town_day (`pc_ap_newgame_town`) and starting_shirt (`pc_ap_newgame_shirt`), menu backdrop tint green; grass/station tested OK; others untested.
6. Villager blacklist + starting pool done 2026-10-05 (`pc_ap_villagers.c`, details in history log); needs user runtime test on a new save. Regenerate `apworld/animal_crossing/villagers.py` with `ignore/tools/villager_dump/dump_villagers.py`. Also possible town-gen extras: island villager option (needs islander name -> id table; rolled in mISL_init + finaliser). User skipped town tune.
7. Docs: user still to decide whether imgui_notes, microui_integration, cpu_text_overlay_idea go to `ignore/docs/archive/` (never-built ideas).
8. Later: overlay "always on" vs "title/pause only" option; apworld docstrings should say name/town/gender/face/house only apply with the skip (town_fruit applies always); optional prefill of train name editors from slot_data. Real AP server (wss) test; in-game log viewer.

**slot_data timing (important, verified 2026-10-05; since 2026-10-06 modules read their copied config, set by `pc_ap_init` on the same frame):** slot_data is ALWAYS present before the game can start. `ap_slotdata_fill` runs in the Connected handler (`apclient/src/ap_archipelago.cpp` ~183) before `roomplayer` becomes valid, and "Start game" is gated on `pc_ap_start_allowed()` = `ap_roomplayer_valid` (`pc/src/pc_ap_logic.c`). So town generation, new-game setup, and every in-game hook can rely on slot_data. Don't flag "slot_data might arrive late" as a risk. Size is also a non-issue: client accepts 32 MB messages, server output is uncapped and deflated.

**Saves are per seed (implemented):** `mCD_LoadLand` (`pc_m_card.c`) calls `pc_card_dir_set_root_ap` (`pc_dirs.c`) -> `g_pc_saveroot = saves/ap_<seed>_<team>_<player>` before the home town loads. Anything stored next to the save (AP state sidecar `pc_ap_state.c`, ini.h vendored in `pc/lib/ini`, implementation in pc_main.c) is already seed-scoped: don't propose seed_name guards. Build sidecar paths from `g_pc_saveroot` at use time. Game save data is one global (`common_data.save.save`); Card B reads go to a separate buffer.

Intro/Nook-job skip research: [`ignore/docs/archive/intro_skip_findings.md`](20260928_intro-skip-findings.md) (now implemented).

Design notes: [`ignore/docs/archive/ap_integration_shape.md`](20260927_ap-integration-shape.md) (API shape, durability, verified server behaviour), [`ignore/docs/cpu_text_overlay_idea.md`](../discussions/20260927_cpu-text-overlay-idea.md).

**Build baseline (2026-09-26):** full build is warning-free; keep it that way. Next session focus is the actual Archipelago work (steps above).

**LSP:** `build_mingw.sh` generates `.clangd` (gitignored) and copies container-only headers into `ignore/`.

User's fallback if the DLL approach had failed: a socket-based companion client. Review leftovers: [[ap-client-review-todo]]. Working style: CLAUDE.local.md.

## From memory `pc-overlay-text` (full text as of 2026-10-06)


`pc/src/pc_overlay_text.c` (+ `pc/include/pc_overlay_text.h`) draws text over the finished frame in `pc_platform_swap_buffers`, independent of the game's display lists. Written 2026-09-27; history in [`ignore/docs/claude_historical.md`](../history.md). **Exploratory, probably won't be used:** the code is on the user's local-only git branch `fontstash` (never pushed); the vendored fontstash/stb_truetype/font files are already on `apclient` (commit 9cb00d6). As of 2026-09-27 the user leans against this route: they can explain the fontstash code at a high level but couldn't rewrite it themselves, and they want to be able to (see CLAUDE.local.md). Their alternative idea: their own software renderer draws into an RGBA buffer, which is uploaded to one GL texture and drawn as a single quad at the swap point, reusing this file's GL state save/restore. ImGui ([`ignore/docs/imgui_notes.md`](../discussions/20260927_imgui-overlay-notes.md)) is another option.

- API: `pc_overlay_text(x, y, size, utf8, 0xRRGGBBAA)` queues (32 lines max, 256 bytes each), `pc_overlay_flush()` draws, `pc_overlay_shutdown()`. Coordinates are a virtual 320x240 (4:3) space, scaled by `min(w/320, h/240)` and centered; glyphs are rasterized at native pixel size. Colours are CSS order (`PC_OVERLAY_RGBA`). Shadow colour is derived from luminance.
- Font `fonts/MPLUS1p-Regular.ttf` (cwd-relative, copied to `bin/fonts/` by CMake): Latin/Greek/Cyrillic/Vietnamese + kana + ~5k kanji; no Arabic/Thai/Hangul/emoji, no shaping/RTL. Vendored in `pc/lib/{fontstash,stb,fonts}`.
- Skipped when `g_pc_nes_active`. GL state handling is the risky part: viewport/scissor are restored exactly (GX caches them), everything else via `pc_gx_restore_after_nes()`.
- There are TEMP test lines under `--verbose` in `pc_platform_swap_buffers`; replace with the AP status ([[ap-client-project-state]]).
- **Why not verified fully:** in Claude's sandbox the game scene stays black, so only the overlay itself was checked (Xvfb `-fbdir` screenshot, see [[sandbox-wine-headless]]). The user should check the game's own rendering is unaffected.
- **How to apply:** if revived, prefer this over the display-list helpers (`pc_text_draw`) for anything that must show on every screen or needs Unicode. Network strings are safe to pass (invalid UTF-8 just stops the string), unlike the dropped stb_easy_font.

## From memory `no-build-while-game-runs` (full text as of 2026-10-06)


Relinking crashes the user's running game in Wine. Verified 2026-09-30: the mingw linker rewrites `AnimalCrossing.exe` and `ap_client.dll` in place (same inode), and Wine doesn't lock running files like Windows does. `build_mingw.sh` also `cp`'d SDL2.dll every build (now `cmp -s || cp`).

Fix (user's idea): `ignore/chroot_build.sh` builds into sandbox-local `~/ac_build32` (bind-mounted at `/out`, `BUILD_DIR=/out`), so my builds never touch `pc/build32`. Full rebuild ~46s; the dir is lost on sandbox restart, which is fine.

**Why:** a mid-session build crashed the user's game, reproduced on demand.
**How to apply:** never point my builds at `pc/build32`. The user's editor (clangd) reads `pc/build32/compile_commands.json`, so it only learns about new files after the user builds. The sandbox can't see the user's processes. See [[chroot-build-setup]].

## From memories `sandbox-resets` + `sandbox-test-isolation` (full text as of 2026-10-06)


The user restarts my sandbox now and then; everything outside the repo is wiped (home dir, ~/.local, installed tools).
Only the repo tree (including ignore/) survives.

Seen 2026-09-30: ignore/Archipelago/.venv-musl pointed at a uv-managed Python in ~/.local/share/uv/python that
was gone, so the venv was broken (earlier, before uv existed here, the Python came from somewhere else).
Fixed: ap_env.sh now sets UV_PYTHON_INSTALL_DIR to ignore/Archipelago/.venv-musl-python on Alpine, so the
base Python persists. If the venv still breaks: delete .venv-musl and re-source ignore/ap_env.sh.

**How to apply:** if a tool/venv fails with missing interpreters or modules, suspect a reset first. Keep anything
that must persist inside ignore/. ~/ac_build32 and ~/ap_output are rebuildable (the first build after a reset is
a full one). Related: [[sandbox-test-isolation]], [[chroot-build-setup]].


My tests write only to sandbox-local places (~/ac_build32, ~/ap_output, AP server port 38282), never to the user's
shared folders (ignore/Archipelago/output/, pc/build32, saves) or their port 38281. I only touch the user's own
seeds/saves/etc. when they ask.

**Why:** 2026-09-30 I generated a test seed into the shared output/, where ap_server.sh (newest zip) could have
hosted it instead of theirs. "You have a sandbox for a reason."

**How to apply:** before any new test, check where it writes and what it binds; send it to a sandbox-local
path/port. ap_env.sh already switches outdir/port/venv on Alpine. Related: [[no-build-while-game-runs]].

---
_Migrated from the legacy notes repository (archive/ap_client_reference.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._

_Code, test and tool paths mentioned above still live in the legacy notes repository; see the migration report for the pending code move._
