# AP client reference: how our code works

Current state of the AP client, apworld and tooling. Player-visible behaviour: `CLAUDE.local.md` "How this fork
differs from vanilla". Open work: [`plan.md`](../records/todo.md) (0.4.x fixes + next), 0.3 / 0.4 decisions in [`archive/v3_plan.md`](../records/reports/20261014_v3-museumsanity-expansion.md), [`archive/v4_plan.md`](../records/reports/20261015_v4-catalogsanity-shellsanity-availability.md). Game-code facts: `research/`. Keep this current; history goes in
[`claude_historical.md`](../records/history.md).

## Components
- **Exe** (`pc/`, `src/`): game + `pc_ap_*` glue. Uses only the DLL's C headers in `apclient/include/` (`ap_archipelago.h`, `ap_slotdata.h`, `ap_log.h`, `ap_common.h`,
  `ap_messages.h`, `ap_ui.h`).
- **DLL** `ap_client.dll` (`apclient/`, own `CMakeLists.txt`, `add_subdirectory` in `pc/CMakeLists.txt`): AP
  protocol + plain C data, plus the optional ImGui text client (below; the one exception, user 2026-10-19, so any
  program using the DLL gets it). Separate DLL because the game replaces global `operator new` with JKRHeap.
  Stack: vendored header-only libs in `apclient/lib/` (apclientpp, wswrap, websocketpp, asio, json, valijson, ini;
  `zlib/` + `cacert/` hold licences only), static OpenSSL 3.5.8 (Dockerfile), zlib via apt, `cacert.pem` downloaded
  from curl.se at configure time. Needs `_WEBSOCKETPP_CPP11_THREAD_` and `-Wa,-mbig-obj`
  (PE section limit). websocketpp 0.8.2 needs asio <= 1.30.2 (vendored: 1.30.2). Dockerfile switches mingw to the
  posix thread model; the exe statically links libgcc/libstdc++/winpthread (end of `pc/CMakeLists.txt`).
- **Apworld** (`apworld/animal_crossing/`, in-repo): `ignore/claude/scripts/ap_env.sh` symlinks it into
  `ignore/Archipelago/worlds/`. Reference AP: `ignore/Archipelago` at tag 0.6.7 = `minimum_ap_version`.
  One file per feature, named after its option (`loansanity.py`, `bug_availability.py`, ...: items, locations,
  rules, slot_data, ids); `world.py` only calls them per generation step (the function contract is in its header
  comment). Generated data: `game_items.py`, `*_data.py`. Since 2026-10-16; decisions in [`plan.md`](../records/todo.md).

## Startup and connection
- `pc_main.c`: `ap_start` after `pc_settings_load()`; `ap_poll` then `pc_ap_update` in `pc_platform_poll_events()`; `ap_stop` in `pc_platform_shutdown()`.
- `ap_config.ini` (cwd-relative; no space before `=`): `host`, `slotname`, `password`, or `offline=<json>`.
  Missing config = error box + exit (`pc_main.c`).
- Offline: `ap_start_offline` (`ap_archipelago.cpp`) reads seed/team/player (= save folder) + slot_data keys from
  the json through the same `ap_slotdata_fill` (a wrapper over the shared C parser `pc_ap_slotdata_parse.c`, built into the DLL; the GC game runs the same parser on the raw JSON the client puts in the mailbox), forces AP-only options off, state `AP_CSTATE_OFFLINE`, no APClient.
- Status API: `ap_getconfig()`, `ap_getconnectstate()` return pointers to the DLL's static structs (single-threaded).
  States: UNKNOWN 0, CONNECTING 1, JOINING 2, CONNECTED 3, RECONNECTING 4, OFFLINE 5, SLOTREFUSED -1;
  `last_refuse_reason`, `last_connect_error`, `connect_once`.
- apclientpp behaviour (verified 2026-09-27): `slot_disconnected` never fires; a refusal isn't retried on the same
  socket; socket_error = failed attempt, socket_disconnected = open connection closed; retry backoff 1.5 s doubling
  to 15 s forever; without a ws/wss prefix it alternates both; error strings are free-form (localized) asio text.
- Logging: `ap_log.*` ring buffer + stderr (stderr goes to NUL unless `--verbose`/`--profile`).

## slot_data
- Parsed into a plain struct (`apclient/{include,src}/ap_slotdata.*`, `ap_getslotdata()`), filled in the Connected
  handler before `roomplayer` is valid. "Start Game" is gated on `pc_ap_start_allowed()` (= roomplayer valid), so
  slot_data is always there before any game code runs. Don't flag "slot_data might arrive late". Size is a non-issue.
- Missing keys fall back to DLL defaults (`ap_slotdata.cpp`); some differ from apworld defaults (only matters for
  hand-written offline json).
- `pc_ap_init` copies config into the modules once, via `pc_ap_update()` after `ap_poll` when start is allowed.

## pc_ap code structure
Rules (agreed with the user): memory `pc-ap-module-pattern`. Short version: module = `pc_ap_<name>.{h,c}` with a
struct (config from slot_data, persisted fields, transient fields); modules read DLL state but never write the DLL;
the only global is `g_ap` (defined in `pc_ap_logic.c`, shared with the `pc_ap_logic_<feature>.c` facade files through `pc_ap_logic_internal.h`; the facade: hooks, sending, toasts, mail, clock). `g_ap` holds
loans, credit, favors, time, museum, mail, tools, store. Older one-shot files (`newgame`, `villagers`, `qol`, `strings`,
`overlay`) are not modules: they read `ap_getslotdata()` directly, write game state, and `src/` calls them directly.

| File | Role |
|---|---|
| `pc_ap_logic.{h,c}` | facade core: `g_ap`, init / load / save, gates, Date & Time reload, tick (one sequence) |
| `pc_ap_logic_<feature>.c` | one per feature (loans, museum, trees, radio, traps, ...): its hook wrappers, getters, facade-side logic; `g_ap` via the private `pc_ap_logic_internal.h` |
| `pc_ap_loansanity` | loan checks, house offer gate, loan amounts, loan-ready letters |
| `pc_ap_credit` | Bell Credits applied to loan/savings |
| `pc_ap_favorsanity` | favor counter -> favor checks |
| `pc_ap_timesanity` | frozen clock, date rewrite (normalized time travel), stepping helpers, reload state |
| `pc_ap_time_menu` | Date & Time pause page (input + draw, weather symbol) |
| `pc_ap_catalog_menu` | Catalog pause page (Catalogsanity pools, two columns, scroll; locked pools hidden) |
| `pc_ap_critter_menu` | Bugs / Fish pause pages (month paging, slots, day half, weather; status colours) |
| `pc_ap_critter_data` | Generated (`pc/tools/ap/dump_museum.py`): slots per month + half, weather hint |
| `pc_menu_list` | Shared paged list for pause pages (header, status line, rows x columns, scroll, "..." markers) |
| `pc_ap_museumsanity` | display sync, donation view, catch/dig checks, spawn weights |
| `pc_ap_tools` | tool gating + mailing received tools |
| `pc_ap_store` | Nook Store Upgrades: target store level (progressive/sales/catalog, +1 per renovation), sales clamp, catalog count |
| `pc_ap_catalogsanity` | Catalogsanity: pools from slot_data, open pools (= Progressive Catalog Pools received, none at start), open-pool items in the catalog (`mSP_CollectCheck`) -> "Catalog: X" ids, sent every tick by the facade; the picker for `mSP_SelectRandomItem_New` (new open-pool items for sources, everything else for the rest; Catalog Sources bits), Wisp's pick, allowed check (passwords) + safe item (villager hand-overs) |
| `pc_ap_mail` | send a letter (+ present) to the player's mailbox |
| `pc_ap_weather` | fixed weather per date, rain day |
| `pc_ap_newgame` | intro skip, starting house, new-town settings (fruit, grass, station, day), starting shirt |
| `pc_ap_villagers` | blacklist + starting pool |
| `pc_ap_qol` | QoL flag checks (Settings > AP values via `pc_ap_setting`, slot_data for shops/turnips/intro) + clearing cockroaches |
| `pc_ap_settings` | Settings > AP values: start from slot_data, `ap_settings.ini` in the save folder wins (facade `pc_ap_settings_open` in `mCD_LoadLand`, `_apply` from the menu, `pc_ap_settings_push` copies odds/chances/normalized into the modules); menu stepping |
| `pc_ap_shells` | Coconuts Wash Up pick (town, 3%); the facade's `pc_ap_shell_item` (`mFI_GetShell` hook) calls it after Shellsanity |
| `pc_ap_shellsanity` | beach items (ids 0x2531+month, own draw type + logo `pc_ap_beach_logo.c`), wash-up roll + per-month cap, pickup = next unsent "Beach: Month k" |
| `pc_ap_treesanity` | tree items (ids 0x253D+fruit, the beach items' draw type), AP items per bearing tree (checks left - ground items, max 3), pickup = next unsent "Tree: Fruit k", Nook's sapling slots, foreign fruit swap. Facade: `pc_ap_tree_*` (bg_item drop/draw hooks; ground count once per frame), `pc_ap_ground_*` (beach + tree items), `pc_ap_shop_sapling`, `pc_ap_other_fruit` / `pc_ap_gate_fruit` / `pc_ap_fruit_allowed`; pause page `pc_ap_tree_menu` |
| `pc_ap_strings` | message patches (loan amounts, Set clock, Rover); ASCII -> game charset (`pc_ap_name_to_game`,
  `pc_ap_text_to_game`), `pc_comma_number` |
| `pc_ap_state` | sidecar file/ini plumbing |
| `pc_ap_overlay` | status/seed/version lines, toasts, mini tracker, screen cover (reload) |
| `pc_ap_ui` | the DLL's text client in the pause menu: lazy start, SDL input -> `ap_ui_*`, window framebuffer bound around the draw, SDL text input while typing |

## AP text client (0.5.1)
- DLL: `ap_messages.cpp` (log: every PrintJSON as coloured segments, AP's text client colours, `AP_MSG_MAX` 3000
  lines, a kind per line for the filters: `AP_MSG_SELF/OTHERS/CHAT/SYSTEM` from the PrintJSON type + slot; `ap_say`,
  the server echoes commands as chat; this game's item/location names `ap_game_name*` for `!hint` completion, taken
  by `ap_names_store` in `ap_archipelago.cpp`: apclientpp's default data package cache subclassed, because a current
  cached package is only loaded, with no request and no data_package_changed callback) + `ap_ui.cpp` (Dear ImGui 1.92.9b core only, vendored in
  `apclient/lib/imgui`; build options `src/ap_imconfig.h`, asserts off). C API `ap_ui.h`: input (mouse, keys in
  `AP_UI_KEY_*`, UTF-8 text) in, `ap_ui_frame(w, h, dt)` returns `ap_ui_draw_data` (plain C: vertex/index/command
  lists + texture create/update/destroy ops with small int ids, valid until the next frame); no graphics calls and no
  SDL in the DLL (Linux links SDL3 statically). Renderers in the game (2026-11-14): `pc_ap_ui_gl.c` (GL 3.3, then
  `pc_gx_restore_after_nes`), `pc_ap_ui_sdl.c` (Vulkan: queued by `pc_ap_ui_draw`, drawn by `pc_gpu_sdl_present`
  onto the swapchain after the frame blit; `shaders/ap_ui.*`). Fonts: all of Noto Sans + symbol subsets of Noto Sans Symbols 2 / Symbols / Math merged in
  (★ ♀♂ ♪ arrows ≤ ...; `ExtraSizeScale` per font from its hhea metrics so they match Noto Sans' size;
  `apclient/lib/fonts/README.txt`), each embedded by `apclient/embed_font.cmake`. Window state (expanded, x/y/w/h, scale) in `ap_ui.ini` next to the exe.
  When the game window's size changes (or on the first frame), the window is shrunk / moved to fit inside it (edges
  allowed); between size changes the player may move or stretch it past the edges.
- Game (`pc_ap_ui.c`): only while paused (`g_pc_paused`), Settings > Video "AP text client" on (`settings.ini`
  `ap_text_client`), not offline, not during keybinding capture. Mouse always goes to it then; keys/text only while
  its text line is active (`ap_ui_wants_text`, tracked with `IsItemActive`: `io.WantTextInput` lags a frame); Esc
  always the pause menu's. Closing the menu releases keys and leaves the text line (`ap_ui_release_all`).
- Log tab (0.5.1 part A): checkboxes Everyone (other players' item/hint lines) / Chat / System, each shows its kind,
  all on by default, saved in `ap_ui.ini` (`everyone`, `chat`, `system`);
  right-click a row -> "Copy line"; Up/Down = sent-line history (100); after `!hint ` / `!hint_location ` a list
  of up to 8 names (prefix matches first, then containing; spaces allowed), Tab/click takes one, Up/Down choose (a
  click refocuses the line with the cursor at the end: focusing selects all otherwise). Your own chat and commands
  (Chat PrintJSON with your slot + team; the server echoes commands as chat) = name magenta + text orange.
- Lists (part B, Hints / Items / Checks tabs, `ap_ui_lists.cpp`; Log tab `ap_ui_log.cpp`, command line
  `ap_ui_cmdline.cpp`, window + owner of each part's struct `ap_ui.cpp`, shared helpers `ap_ui_internal.h`; open tab in `ap_ui.ini` `tab=`), data from
  `ap_info.h`:
  - Hints: data storage `_read_hints_<team>_<slot>` (SetNotify + Get at slot connect; retrieved / set_reply
    handlers), table Item / For / In world of / Location / (Entrance) / Status, sorted by status (Priority,
    Unspecified, No priority, Avoid, Found faded last), status drop-down on your own unfound items (`UpdateHint`).
  - Items: every received item newest first (+ location, flags per item), search, starting inventory / cheats gray.
  - Checks: `get_missing_locations` / `get_checked_locations`, grouped by name (text before ":", else name minus a
    trailing number, else first word: 11 groups for AC), collapsible "N left of M", search opens matching groups,
    "Show checked".
  - Any active text field makes `ap_ui_wants_text` true (`ui_note_text_field`), not only the command line.
- The render target's present leaves its offscreen FBO bound ("late draws land in the buffer"): `pc_ap_ui_draw`
  binds framebuffer 0 around `ap_ui_frame` (without it nothing showed).
- Tests: `test_ap_messages.cpp`; `tests/ui_shot/run.sh` (harness exe with the real UI + ImGui under Xvfb + Wine,
  scripted clicks/typing, screenshots); `tests/ui_shot/game_run.py [--linux|--off]` (the real game + AP server, Esc /
  click / type via python-xlib XTEST, screenshots). Research: [`research/imgui_text_client.md`](../records/research/20261019_imgui-text-client.md).

## Versions (backwards compat from 0.5.0)
Old seeds, yamls and saves keep working; newer data on an older client is refused. **The rules (when to bump, once
per release, upgrade steps for new keys, append-only ids, kept yaml keys) are only in the code** (public, one copy):
the comments at `SLOT_DATA_VERSION` (`apworld/animal_crossing/world.py`) and `PC_AP_STATE_VERSION`
(`pc/include/pc_ap_state.h`). This section is the machinery around them that only lives in our tests. Design history:
[`archive/v5_plan.md`](../records/reports/20261031_v5-compatibility-and-features.md) "Backwards compatibility"; upgrade steps design: [`archive/v5_plan.md`](../records/reports/20261031_v5-compatibility-and-features.md) "slot_data upgrade steps".
- Three numbers: `world_version` (release, `archipelago.json`); `slot_data_version` (`SLOT_DATA_VERSION` in
  `world.py` = `AP_SLOTDATA_VERSION` in `ap_slotdata.h`, sync-checked); sidecar `version=` (`PC_AP_STATE_VERSION`,
  one number for `ap_state.ini` + `ap_settings.ini`, stamped by `pc_ap_state_write`).
- Bump reminder: the compat tests fail ("bump it") on a new id / slot_data key (`check_compat.py`) or sidecar key (`test_pc_ap_logic`)
  while the version still equals the newest frozen release's. A logic-only option's key (for Universal Tracker, the
  client never reads it) goes in `UT_ONLY_KEYS` there instead of a bump.
- Dropping things on purpose (no bump needed: old data just has extra keys): a slot_data field the client stops
  reading goes in `REMOVED_FIELDS` (`test_compat_slotdata.cpp`), a sidecar key it stops writing in
  `t_compat_changed` (`test_pc_ap_logic.c`). First use: the six QoL toggles moved to Settings > Gameplay (0.5.3).
- **Release step** (every release, not only bumps): on the final release commit, before tagging,
  `tests/compat/freeze.sh <version>` + full tests, commit the fixtures in ignore/claude/. Frozen: 0.5.0-0.5.5.
- **What opens what travels with the seed** (from 0.5.0): `bug_passes` (per bug), `fossil_series` (per fossil),
  `fossil_seasons`, and `fish_passes`: per pass a list of `[fish index, area]` (area `""` = everywhere it spawns,
  else `river` / `waterfall` / `river_mouth` / `lake` / `pond` / `sea`; only the killifish is split today). The
  client locks a fish's spawn row unless a received pass lists it for that row's area (a gated fish never spawns
  where no pass lists it); the apworld: a fish needs any pass listing it. Client and Universal Tracker (the
  feature's `setup` reads `world.ut`) use the seed's copy, so the apworld's tables (`museum_data.py`, generated by
  `dump_museum.py`; fossil ones in `fossil_availability.py`) may change for new seeds; new passes = data (append
  the item, raise `AP_*_NUM`, bump `slot_data_version`). Still in client code, so frozen (a change needs a mode
  key): Timesanity's hour slots, fossil season months (`l_season_of_month`; both sync-checked), chess counts,
  `pc_ap_museumsanity_fossil_series` (vanilla odds only). Fish can't be moved to water the game has no spawn row
  for (needs injected rows; idea in [`plan.md`](../records/todo.md)). `compat/0.5.0/tables.json` = the client's built-in tables before
  the move; `test_compat_slotdata` checks every 0.5.0 blob still parses to them, `check_ut.py` that UT follows a
  seed's (edited) tables.
- Never change: the game name `"Animal Crossing"` (AP keys everything by it); the GCI save layout (no PC-only
  fields or alignment changes in the game's save structs: new state goes in sidecars). Client caps (`AP_CATALOG_MAX`,
  `AP_FURNITURE_SET_MAX`, 32-bit fish pass masks) may grow: a seed past them is new and bumps the version anyway.
- Option values: `compat/<release>/option_values.json` (choices, range bounds, set keys of every option);
  `check_compat.py` fails "bump it" when one whose key is in slot_data changes while the version is unchanged (an
  old client would clamp the new value to its default).
- Upgrade on load (built 0.5.1): `apworld/animal_crossing/slot_data_upgrades.json` (its `_readme`) is the one list
  of steps, per slot_data_version: `renamed`, `remapped`, `added`, `removed` (in that order); what they can't say (a
  changed meaning, split, merge) gets a new op built on both sides (user: no code-step hook until one is needed).
  Applied by `slot_data_upgrade.py` (`interpret_slot_data`, so Universal Tracker restores options from upgraded
  data) and by `ap_slotdata_upgrade` (`ap_slotdata.cpp`; the json is
  embedded at build time by `apclient/embed_upgrades.cmake`, `run.sh` makes the same header for the tests). After
  it, both sides only see the current format; the parser's inline defaults only guard against bad input.
  UT-only keys get an `added` step too (UT would otherwise use today's option default). Tests: `slot_data_upgrade_cases.json` run by both
  `test_ap_slotdata` and `check_compat.py`; `test_compat_slotdata` writes every frozen blob's upgraded json to
  `ignore/out/tests/out/upgraded/`, `check_compat.py` requires the Python upgrade to match and every key sent today to exist after
  the upgrade ("add an added step"). Sidecars: `pc_ap_state_upgrade` (`pc_ap_state.c`, still empty; same idea,
  client only). Behaviour differences = a named per-feature mode in the config, never a version check in feature
  code.
- Newer seed: `SLOTREFUSED` "Seed needs a newer client" (Start blocked). Newer sidecar: `pc_fatal_error` box +
  exit before it's read or overwritten.
- A renamed item/location gets an item/location group named after the old name.
- Fixtures: `ignore/claude/tests/compat/<release>/` (`index.md` there), frozen by `compat/freeze.sh <release>` at each
  release; checked by `test_compat_slotdata.cpp`, `test_pc_ap_logic.c` (`test_compat_sidecars`) and
  `apworld/check_compat.py`.

## State and persistence
- **Saves per seed**: `mCD_LoadLand` (`pc_m_card.c`) -> `pc_card_dir_set_root_ap` (`pc_dirs.c`) sets
  `g_pc_saveroot = saves/ap_<seed>_<team>_<player>` before the town loads. Everything next to the save is
  seed-scoped; `g_pc_saveroot` is static, so build paths with `pc_card_dir_out` / `pc_card_file_out` at use time.
  No seed_name guards needed.
- **Sidecar** `ap_state.ini` in `card_a/`, sections `loans`, `credit`, `favors`, `tools` (timesanity and museum
  persist nothing), via `pc_ap_load/save`. Home-town saves only (never Card B): the sidecar temp is written before
  anything rotates, then `pc_save_commit` (`pc_dirs.c`) rotates and renames GCI + sidecar together (a failed GCI
  rename restores both), so `.bakN` pairs always match; load picks the copy matching the loaded backup (`backup_no`).
- **Applied state lives in save/sidecar, never in the DLL.** Items are derived from the full item list the server
  resends on every connect (no last-applied index); nothing is applied "on arrival". E.g. Bell Credits:
  balance = received total - `applied`.
- Offline progress counts as checks on reconnect (honor system, accepted).

## IDs (apworld: each feature file's `ITEMS` / `LOCATIONS`; C mirrors in module headers)
- Game items: real `mActor_name_t` values (< 0x10000). AP-only items from 0x10000: Progressive House 0x10000,
  Progressive Nook Store 0x10004, Progressive Catalog Pool 0x10005, Progressive Favor Pool 0x10006, months 0x10010+m, time slots 0x10020+s, museum items 0x10100 + cat*0x40 + idx, fossil series 0x10200+s, fish passes 0x10240+p, bug passes 0x10280+p, Bell Credits 0x10300 + tier (0-2) (64 ids each; 0x10001-0x10003 and 0x10030-0x1005F held them before 0.5.0: never reuse)
  (cat: fossil 0, painting 1, bug 2, fish 3).
- Locations: loan k (0-4) check j (1-based) = 0x10000 + k*0x1000 + j; favor n (1-based) = 0x20000 + n;
  donate = 0x30000 + slot; find (catch bug/fish, dig fossil) = 0x30100 + slot (painting finds reserved, unused);
  catalog = 0x40000 + game item id (shop-list id; stationery = the x4 stack id); beach month m check k = 0x50000 + m*0x100 + k.
- C mirrors: `PC_AP_*` defines in the loansanity, favorsanity, credit, timesanity and museumsanity headers.

## Text and overlay
- Game font = ROM atlas with Nintendo charset (`include/m_font.h`); convert ASCII with `pc_menu_fixtext()`
  (bytes >= 0x80 -> '?'). Colored text: `pc_spantext.{h,c}` consumes the `AP_CTRL_*` codes defined in `ap_archipelago.h`; the DLL
  sanitizes outside text with `ap_plain()` (control bytes -> spaces).
- Overlay `pc_ap_overlay_draw(game)` from `src/graph.c` after the pause menu; skipped while NES runs (except the screen cover). Uses its own
  `pc_menu_set_font_matrix` (`pc_menu_util.c`, also used by the pause menu; never `mFont_SetMatrix`: CPU matrix stack is NULL in boot scenes).
- `pc_text_fix_scale` (`pc_text_draw.c`) compensates the FTOFIX32 truncation of the font ortho scale.
- Message patching: `pc_ap_msg_patch` in the `TARGET_PC` block of `mMsg_LoadMsgData` (`m_msg_main.c_inc`).

## Build, test, release
- Tests: see "Tests" below. Build/sandbox recipes: `CLAUDE.local.md`, the private tooling notes.
- AP loop: `ignore/claude/scripts/ap_generate.sh` then `ignore/claude/scripts/ap_server.sh`; both source `ignore/claude/scripts/ap_env.sh` (uv venv, Python 3.13;
  host 3.14 unsupported). Venv: `ignore/out/claude_venv/glibc` (host) / `sandbox` (Claude's container; seeds to `~/ap_output`, port 38282); generate_release.sh uses its own `.venv-release` in the clone.
  Generate reads every file in `Players/` (user's yamls; Claude uses `--player_files_path <scratchpad>`); a failing
  Generate waits for Enter, so run it `</dev/null`.
- Read slot_data from a seed: `Utils.restricted_loads(zlib.decompress(z.read('*.archipelago')[1:]))['slot_data']`.
- `ignore/claude/tools/start_ref/start_ref.py` (uv + Pillow) -> `pc/res/start_reference.png`: faces + starting shirts on an
  airmail letter, game font. Disc + texture helpers (CISO/FST/Yaz0/RARC, assets, GX decode, BTI, game font): `ignore/claude/tools/gc_disc.py`.
- Generated code: see "Generated code" below (generators in `pc/tools/ap/`). Other tools in `ignore/claude/tools/`: event_schedule, paper_dump,
  save_dump, crash_decode. `ignore/claude/tests/check_apworld_sync.py` checks C copies against the apworld.
- Build dirs: `build/windows32`, `build/linux32` (user builds, saves/ROM in bin/).
- Release (host, podman): `./generate_release.sh [rcN]`: Archipelago at `$ARCHIPELAGO`, default `ignore/Archipelago`
  (offers to clone tag `AP_VERSION`, now 0.6.7), its own `.venv-release` there; nothing from ignore/claude -> `release/animal_crossing.apworld` (`Launcher.py "Build APWorlds"`) + Wii zip / source zip +
  `release/AnimalCrossingAP-<ver>.zip` / `-linux.tar.gz` (bin/ of podman builds in `release/windows32` /
  `linux32`: no saves/ROM/config). `release/` is gitignored. Optional arg `rc1` = display suffix
  (`PC_VERSION_SUFFIX` -> `PC_AP_VERSION_FULL`: overlay, crash report, startup log, file names; seeds stay x.y.z).
- LSP: `build_mingw.sh` writes `.clangd` and copies container-only headers into `ignore/`.

## Generated code
Never edit these by hand: change the generator, then run `pc/tools/ap/gen_all.sh` (rewrites all of them).
`pc/tools/ap/gen_all.sh --check` writes nothing and fails if any is out of date; the unit tests run it
(`check_apworld_sync.py`), so a decomp/apworld change that affects the data shows up there.

| Output | Generator | From |
|---|---|---|
| `apworld/animal_crossing/museum_data.py` (logic: months + slots per bug/fish, either half) | `pc/tools/ap/dump_museum.py` | spawn tables in `src/actor/ac_set_ovl_insect.c` / `ac_set_ovl_gyoei.c`, names from `game_items.py`; hand-set SPECIAL cases (bee, ant, coelacanth) |
| `pc/src/pc_ap_critter_data.c`, `pc/include/pc_ap_critter_data.h` (Bugs/Fish pause pages: slots per month + half, weather hint) | same script, same rules | + spawn areas (weather), SPECIAL_WEATHER (firefly, coelacanth) |
| `apworld/animal_crossing/catalog_data.py` (Catalogsanity eligible items) | `pc/tools/ap/gen_catalog_data.py` | decomp shop lists; exclusions in the script |
| `apworld/animal_crossing/game_items.py` (game item names -> ids) | `ignore/claude/tools/item_gen/gen_items.py` (not in `gen_all.sh`; needs `extract_rel.py` + the ROM; reproduces the file exactly, checked 2026-10-17) | `foresta.rel` name tables |
| `apworld/animal_crossing/villager_data.py` (town villagers, personality) | `pc/tools/ap/dump_villagers.py` | names from the ROM (`build/windows32/bin/rom/*.ciso`, read only), `npc_looks_table`, `npc_grow_list` |
| `pc/src/pc_sound_test_names.c` (sound test: NA_SE_* / BGM_* names) | `pc/tools/ap/gen_sound_names.py` | enum entries in `include/audio_defs.h` (identifiers only; the compiler resolves values) |
| `pc/src/pc_ap_beach_logo.c` (Shellsanity beach item: CI4 logo texture, palette, material DL) | `pc/tools/ap/gen_ap_logo.py` (needs Pillow: `uv run --with pillow`) | `ignore/Archipelago/data/icon.png`; steps in the script header |
| `pc/src/pc_planting_marks.c` (planting ground marks: I4 X / ! textures, materials, ground quad) | `pc/tools/ap/gen_plant_marks.py` | ASCII art in the script |

Not ours: `pc/include/pc_shader_seed.h` (`pc/tools/gen_shader_seed.py`, PC port's shader precompile list); not in
`gen_all.sh`.

## Tests
Everything lives in `ignore/claude/tests/`. One command runs all but the rig: `ignore/claude/tests/run.sh` (about 12 s;
`run.sh test_x test_y` runs only those C tests + the sync check, no spheres). Nonzero exit if anything failed. The
`ImportError ... Fill` lines at the end are Archipelago's own noise (circular import), not a failure.

| Suite | Covers | Run | In `run.sh` | Needs |
|---|---|---|---|---|
| C unit tests (`test_*.c`, 23 files, ~2400 checks) | port logic: each `pc_ap_*` module, the facade, pause pages, a few port/decomp functions | `run.sh [test_x ...]` | yes | chroot mingw + wine |
| `check_apworld_sync.py` (~23 checks) | C copies of apworld IDs/tables match the apworld; generated files current (`gen_all.sh --check`) | `(source ignore/claude/scripts/ap_env.sh && python ../claude/tests/check_apworld_sync.py)` | yes | Archipelago venv; the ROM (villager generator) |
| apworld spheres (`apworld/check_spheres.py`, `apworld/yamls/*.yaml`, 19 yamls x 12 seeds) | apworld fill: start inventory, pool counts/classes, every location lands in the first sphere where its rule holds (rules written a second time in the script on purpose); prints sphere-1 size (WARN < 5) and tool spheres | `ignore/claude/tests/apworld/run.sh [yaml ...]` (`SEEDS=n`) | full runs only | Archipelago venv (`ignore/claude/scripts/ap_env.sh`) |
| apclient rig (`ap_rig.sh`, `ap/ap_rig.c`) | the real `ap_client.dll` against a live server: connect, slot_data parsing, items, reconnect, locations, highest checked, then a fresh process (server's checked list), goal (auto-release), then a fresh process against a server restarted on a second seed of the same yaml (refused, queued check not sent) | `ignore/claude/tests/ap_rig.sh` (~35 s) | no | venv, chroot, wine; port 38283 |
| apclient config (`ap_config.sh`, `ap/ap_config_test.c`) | the real `ap_client.dll`, no server: `ap_config.ini` template created when missing, spaces around `=`, empty/missing keys, offline json errors -> `AP_CSTATE_BADCONFIG` + reason | `ignore/claude/tests/ap_config.sh` (~10 s) | no | chroot, wine |

C unit tests, one line each:

| File | Covers |
|---|---|
| `test_pc_ap_logic.c` | the facade as integration: init, houses/loans, letters, favor hook, sidecar, whole tick on a fake `common_data` save, time hooks (clock, date request, gate, reload), catalog picker/sources/allowed, goals. Real modules + sidecar code. |
| `test_pc_ap_loansanity.c` | config, offer gating, check ids, loan letter, sidecar section |
| `test_pc_ap_credit.c` | received credits to loan or savings, sidecar section |
| `test_pc_ap_favorsanity.c` | favors done (local vs server), completing favors, resend ids, sidecar section |
| `test_pc_ap_timesanity.c` | config, frozen start date, owned months/slots, date requests, one-day rule, turnip stash, stepping |
| `test_pc_ap_museumsanity.c` | config, item -> museum slot, display sync, received counts, donate/find checks, senders, fossil + critter spawns, critter status, fish weight rounding |
| `test_pc_ap_fish_odds.c` | fish odds end to end: October night table, pass locks, dynamic odds, copy of the decomp picker, SSE floats (the angelfish rounding bug) |
| `test_pc_ap_store.c` | Nook store target level per mode, sales clamp |
| `test_pc_ap_tools.c` | which tools the game may hand out, mailing order, letter text, sidecar section |
| `test_pc_ap_mail.c` | letter fields (incl. random per-letter paper), NULL home, full mailbox |
| `test_pc_ap_strings.c` | comma numbers, message text replace, loan message patch, game charset |
| `test_pc_ap_villagers.c` | blacklist + starting pool on `npc_grow_list`, starter pick |
| `test_pc_ap_weather.c` | per-date roll (stable, even, differs per town), rain day, names |
| `test_pc_ap_shells.c` | coconut pick: town only, 3 of 100 rolls, off = vanilla |
| `test_pc_ap_settings.c` | slot_data start values, ini load (missing keys, clamping), round trip, menu stepping |
| `test_pc_ap_shellsanity.c` | beach ids/location ids, checks left per month, wash-up roll + cap, pickup order |
| `test_pc_ap_treesanity.c` | tree ids/location ids, bearing trees, AP items per tree, pickup order, Nook slots, foreign fruit swap |
| `test_pc_ap_tree_menu.c` | Trees page lines, "(Locked)" fruit, cancel |
| `test_pc_ap_time_menu.c` | Date & Time page input (rows, stepping, Change/confirm, Back) |
| `test_pc_ap_catalog_menu.c` | Catalog page: paging, scroll, names, locked pools, drawing (counting stubs) |
| `test_pc_ap_critter_menu.c` | Bugs/Fish pages: half pick, month paging, locked months, line contents/colours, fish/bug pass sections, generated data spot checks |
| `test_pc_ap_shell_menu.c` | Shells page: found/total per month and overall, star when complete, "(Locked)" months, back |
| `test_pc_ap_ftr_menu.c` | Furniture Set / Chess Set pages: gray / white+star / gold+key per piece, chess counters, found status, done + basement messages, back |
| `test_pc_ap_qol.c` | each QoL getter reads its own source (Settings > AP vs slot_data), Easier Critter Catch amounts, cockroach clearing |
| `test_pc_ap_overlay.c` | toast queue (max, expiry, toasts off drains the DLL, drop oldest, fade), tracker text per mode, what is drawn where (title/pause, submenus, offline, version, NES, screen cover) |
| `test_ap_messages.cpp` | text client log: line splitting, AP_MSG_MAX cap, colour names |
| `test_pc_dirs.c` | card paths, save root, mkdir_p, filename check, backup rotation + paired commit (failure paths) |
| `test_m_quest_limit.c` | decomp `mQst_CheckLimitOver` under a frozen clock (rest of m_quest.c stubbed by asm labels) |

Writing a C test:
- `ignore/claude/tests/test_<thing>.c`: `#include "test.h"`, then the real source (`#include "../../pc/src/x.c"`), so nothing
  links against the game. Stub every game/DLL function the source calls (DLL reads like `ap_location_checked` are
  usually a tiny fake list). `CHECK(cond)`, `CHECK_STR(got, want)`, end `main` with `TEST_DONE()`.
- Game include paths and defines (`-DTARGET_PC`, ...) are the default in `run.sh` (`FLAGS`); an optional
  `test_<thing>.flags` adds extras only (only `test_m_quest_limit.flags` today).
- `run.sh` picks up new `test_*.c` by itself. Builds with `-Wall -Wextra`; a test that doesn't compile is reported
  as failed and the rest still run.
- `test_pc_ap_logic.c` includes `pc_ap_logic.c`: any new facade dependency needs a stub or include there, so run the
  full suite after touching the facade.
- Prefer integration-style checks (whole tick on a fake save) over many tiny pure-function tests.
- To prove a test catches a bug: break the source on purpose, run, restore (copy the file aside; no git in the
  outer repo).
- GCC 14 -O1 can reuse a getter's result across a store to the stub global it reads (a real miscompile, repro in
  [`research/gcc14_modref.md`](../records/research/20261015_gcc14-modref.md)): `run.sh` builds every test with `-fno-ipa-modref`. Older tests also use `noinline`
  helpers for the same reason.

Keeping the other suites current:
- New C copy of an apworld id/table: add a check to `check_apworld_sync.py` (`c_define` / `c_int_array` helpers).
- apworld logic change: update the rules in `check_spheres.py`, and add a yaml to `apworld/yamls/` for a new option.
- The rig: run it after changing the DLL (`apclient/`) or slot_data parsing. It hosts the fixed
  `ap/players/RigSlot.yaml` (seed cached in `~/ap_output/rig` by yaml + apworld hash); slot_data checks in
  `ap_rig.c` depend on that yaml's options. Exe and script sync through files (`req_<name>` / `ack_<name>`). Two seeds are cached (`~/ap_output/rig/1`, `/2`); `expect ... current` counts only the running server's log lines (`server.log` spans restarts). Logs
  in `ignore/out/tests/ap/out/` (build, gen, server, rig logs).
