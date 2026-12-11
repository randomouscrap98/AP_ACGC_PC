# v1: house, loans and favors

_Report date: 2026-09-25 through 2026-10-02. Covers the work log for this release line._

## Summary

First working Animal Crossing Archipelago integration. The DLL owns the AP connection and a small C API; the game derives received items, loan checks and the goal from the server's full item list plus its own save. This release established the apworld skeleton, slot_data, loan text/amounts, house progress, favorsanity, toasts, the sidecar state file and the first end-to-end test loop.

## Design and implementation notes

_Migrated from the legacy `archive/v1_plan.md` and kept as the detailed decision record for this release; links and paths were adapted. The original file is also preserved in the private migration backup._

Design: `apworld.md` "v1 design". Line numbers against main commit 9920d6f.
Status 2026-10-02: done = apworld, slot_data, loan text patch + amounts, DLL item list/send location/goal.
Toasts done (`ap_pop_toast`, 2026-10-02). Next = section 2 glue.

## Key simplification: almost everything is derived, not stored

- **Items:** the server resends the full `ReceivedItems` list (index 0) on every connect. Houses received and Bells
  received are counts/sums over that list, recomputed each time. No last-applied index needed for v1.
- **Loan checks:** all checks of loan k are sent when it is paid off. Current loan k comes from the house
  stage; loan k paid = `inventory.loan == 0` and not `renew`; every loan before k is paid. A pure function of
  the save state; no repay hook needed. Re-send all reached checks on every connect (server dedups).
- **Goal:** statue ordered/built is in the save (`size_info.statue_ordered` or `next_size == STATUE`), polled.
- **Stored by us (sidecar):** only `bells_applied` and `favors_done`.

## 1. DLL (`apclient/`)

`ap_archipelago.h` additions (plain C):
- `int ap_items_count(void)`, `int64_t ap_items_get(int i)`: full received list. The handler replaces the list
  when a packet starts at index 0, appends otherwise (`items_received` handler, `ap_archipelago.cpp` ~line 160,
  currently a stub).
- `void ap_send_location(int64_t id)`: keep a set of already-sent ids; send new ones (`LocationChecks`), queue
  while disconnected; on (re)connect send the whole set again.
- `void ap_send_goal(void)`: `StatusUpdate(CLIENT_GOAL)`; remember and resend on reconnect.
- The DLL keeps no "applied" cursor (it can't follow save reverts). One-off items later: the glue pops via
  `pc_ap_pop_item()` = `ap_items_get(applied_count++)`, with `applied_count` in the sidecar saved with the GCI.
- `int ap_pop_message(char* buf, int len)`: toast text. A print-JSON handler pushes `render_json()` plain-text
  lines (ItemSend: sent and received, names from the auto-fetched data package) into a small queue; returns 0
  when empty. Not repeated on reconnect (the server doesn't resend PrintJSON). Later: filter by type (chat, hints).
  Glue: always-on overlay shows each line for a few seconds; text via `pc_menu_fixtext()`, needs a fallback for
  non-ASCII names.
- `ap_slotdata` (`ap_slotdata.h`) new fields: `goal` (bitmask), `loans[5]` (amounts), `checks_per_loan[5]`,
  `favorsanity`, `bells_tier[3]` (amount per filler tier). The apworld computes these so client and generator
  can't disagree.

## 2. Glue (`pc/src/pc_ap_logic.c` for derivations + tick; `pc_ap_state.c` sidecar DONE 2026-10-02)

**State/derivation (`pc_ap_logic.c`; shared AP meaning + tick live there, one-off features in their own `pc_ap_*.c`, split when it grows):**
- `pc_ap_house_stage()`: upgrades done, from `homes[]` size_info: SMALL=0, MEDIUM no basement=1,
  MEDIUM+basement=2, LARGE=3, UPPER=4. Current loan index k = stage.
- `size_info.renew == TRUE` (built, Nook hasn't named the new loan yet; `loan` is 0 then): loan k is not set
  yet, so it is not "paid" (else its checks would fire before the loan even exists).
- `pc_ap_houses_received()`: count of `Progressive House` in the item list.
- `pc_ap_house_offer_allowed()`: `houses_received > stage` (used by the Nook gate).
- `pc_ap_loans_paid()`: number of loans paid off (pure function of stage/loan/renew), unit-testable
  (`ignore/tests`).

**Tick safe point (researched 2026-10-02, read in code, not tested):**
**One gate for the whole tick (user, 2026-10-02: AP only acts while the player is in game, walking around freely).**
Sending checks/goal only reads the save, but it is gated the same as applying Bells/letters (which write loan,
`bank_account`, mailbox); a check sent a talk later costs nothing. `pc_ap_in_game(play)` = all of:
- `pc_ap_accepting()` (from the save, no sidecar): no AP items applied and no locations/goal sent until the player
  owns their house (user, 2026-10-02: also keeps mail and future items like tools out before then).
  - House: `homes[arrange_idx].ownerID == Now_Private->player_ID`. Intro (`ac_intro_demo_move.c_inc:174`) and skip
    (`pc_ap_newgame.c:133`) both call `mHS_set_use` -> `mHm_InitHomeInfo` (`m_home.c:350`), a few lines before the
    starting loan. Also stops loan 0 at stage 0 before then from reading as "starting loan paid". Also covers
    visiting another town (`player_no` FOREIGNER -> no home).
  - Not the title demo (`mEv_IsTitleDemo()`, `m_event.h:663`): `trademark_goto_demo_scene` (`m_trademark.c:108`)
    only wipes the save if none is loaded, so after quitting to title the demo runs on the real save as player 0
    (who owns a house).
- PC pause: `Game_play_move` already returns early while `g_pc_paused` (`m_play.c:553`), so the hook (end of
  `Game_play_move`) doesn't run then. Fine: nothing is lost, it catches up after.

- No submenu: `play->submenu.process_status == mSM_PROCESS_WAIT` (`m_submenu.h:31`; same test the game uses in
  `Game_play_move` `m_play.c:587`). Covers the repay screen, mailbox, inventory, catalog, letters, etc.
- No demo: `!mDemo_CheckDemo()` (`m_demo.c:1053`, `demo->state != WAIT`). Covers every talk (Nook, Pelly,
  villagers), event messages, doors and scene exits. Saving is a talk (demo), so nothing runs during the save
  conversation.
- No scene transition: `play->fb_wipe_mode == WIPE_MODE_NONE` (`m_play.h:57`). Covers the exit after save+quit.

Nook's job (non-skip intro only): AP runs normally during it (user, 2026-10-02). Checked: nothing in the job writes
the loan, so applying Credits is safe. Pelly offers repay only after the job (`aPG_set_post_status`,
`ac_npc_post_girl.c_inc:45`, `mEv_CheckFirstJob()`), so the loan letter stays pending until the job is done
(done in `pc_ap_loan_letter_update`).

Save then quit: anything applied after the last save but not saved (loan, `bells_applied`, mailbox) reverts
together with the sidecar on the next load and is applied again (balance = credits in the full received list -
`bells_applied`); checks are re-derived. Nothing is applied "on arrival", so nothing is lost. Same rule for future
one-off items: their applied cursor lives in the sidecar, never in the DLL.

Why that is enough (cached values checked):
- Pelly: `postgirl->loan` is copied when the repay submenu opens (`ac_npc_post_girl.c_inc:440`) and compared when
  it closes (`:249`) to decide "you paid" vs "no change"; both happen inside her talk, so the gates cover it.
  `has_bank_account` is decided when she spawns (`ac_npc_post_girl.c:62`, needs loan 0): our apply never sets the
  loan to 0 (stops at 100), so it can't go stale. After the last loan, deposits only change `bank_account`.
- Nook: the upgrade offer needs `loan == 0` (`ac_npc_shop_common.c:1748`, checked at shop entry/wait); again our
  apply never reaches 0. Loan/renew handling is in his talk procs (demo gate).
- Mailbox: written only by our letter and the game's own mail (post office delivery runs in the same frame loop,
  `mPO_business_proc`, no threads); the mailbox screen is a submenu.
Not needed: message-window checks (talks are demos), fade/wipe checks (writing the loan mid-wipe is harmless).

**Per-frame tick `pc_ap_tick(play)`** (DONE 2026-10-02, hook at the end of `Game_play_move`; unit tested, not run in game;
no toasts for now, user still deciding how glue toasts should work) (hook in `Game_play_move`, `src/game/m_play.c:549`):
- Only at a safe point: field scene, no submenu open, no talk/demo active (Pelly caches the loan in
  `postgirl->loan`, `ac_npc_post_girl.c_inc:440`; Nook reads it in his talk procs). Exact checks to verify.
- Bells account: `balance = sum(tier amounts of Bells items) - bells_applied`. If balance > 0:
  loan > 100 and not renew -> pay `min(balance, loan - 100)` (the player pays the last 100 at the post office);
  stage 4, loan 0, not renew -> add to `bank_account` (cap `mPr_DEPOSIT_MAX`). `bells_applied += paid`.
  **Feedback (user, 2026-10-02):** Bell Credits never reach the pocket, so each apply shows a local toast, one per
  apply (not per item), e.g. "3,800 Bells paid toward your loan" / "... deposited to savings" (comma numbers via
  `pc_comma_number`). Toasts come from the DLL queue today (`ap_pop_toast`); needs a glue-side push (overlay
  function, or a DLL `ap_push_toast`): open.
- Send all checks of every paid-off loan.
- Goal: statue ordered -> `ap_send_goal()`.

**Sidecar `pc_ap_state.c`:** `ap_state.ini` (`bells_applied`, `favors_done`, `version`) in the AP save dir
(`pc_card_dir_set_root_ap`, `pc_m_card.c:862`).
- Write right after the GCI save succeeds (`pc_save_write_gci_to`, `pc_m_card.c:281`, after the rename at
  `:414`), from the in-RAM values. Read when the save is loaded (`pc_save_read_gci`, `:431`). Missing file = 0s.
- In RAM between saves; quitting without saving reverts both together. Small window: crash between the GCI
  rename and the sidecar write.

## 3. Decomp hooks (each a `#ifdef TARGET_PC` one-liner calling the glue; need your OK)

`src/actor/npc/ac_npc_shop_common.c`:
1. `:1748` offer condition: `&& pc_ap_house_offer_allowed()`.
2. `aNSC_set_talk_info_start_wait1` (`:1679`), MEDIUM without basement: message `aNSC_MSG_REHOUSE_BASEMENT`
   (11958, forced basement) instead of `aNSC_MSG_REHOUSE_2_OFFER` (choice).
3. `aNSC_start_wait` `:1770` DONE_REHOUSE, MEDIUM without basement: `aNSC_set_make_basement_info()` +
   `aNSC_ACTION_SAY_HELLO_APPROACH` (copy of the LARGE case) instead of the choice action.
4. `:1643` new loan: `pc_ap_loan_amount(k)` instead of `rehouse_loan[i]` / `aNSC_LOAN_BASEMENT`. Same for the
   starting loan: `pc_ap_newgame.c:141` (glue) and `ac_intro_demo_move.c_inc:183` (non-skip intro).
   Nook's text: `pc_ap_msg_patch` in `mMsg_LoadMsgData` (Q17, existing TARGET_PC block).

Favors (`src/actor/ac_quest_talk_init.c`, `src/game/m_quest.c`):
5. `aQMgr_actor_talk_fin_quest_reward` (`:2018`): `pc_ap_favor_done()` (written 2026-10-02, hook not yet):
   count = max(sidecar `favors_done`, highest "Favor n" the server has or we sent this session, via DLL
   `ap_highest_checked`), so an unsaved quit never makes the player redo favors (user: lenient); sends "Favor n"
   if n <= favorsanity. Tick calls `pc_ap_send_favor_checks()` (resend 1..n: favors saved while offline).
   Verified in `tests/ap_rig.sh` (server's checked list in a fresh process). Note: on goal the server auto-releases
   every remaining location, so the favor count jumps to favorsanity then (harmless, game is done). Nook's part-time job errands (`mQst_ERRAND_FIRSTJOB_*`) counting as favors is
   fine (user, 2026-10-02) if they reach this hook; not checked whether they do. Gate with `pc_ap_accepting()`
   (the job is after the house, so it passes). To check: whether the deferred-reward path (`aQMgr_actor_talk_after_reward`
   `:2079`, full pockets) calls it again (double count).
6. Letter contest: `mQst_SendRemail` (`m_quest.c:618`) or `aQMgr_actor_talk_finish_letter` (`:2168`).

Tick:
7. `Game_play_move` (`m_play.c:549`): `pc_ap_tick(play)`.

No hook needed: repay screen, statue (Upper needs House x4 anyway; goal is polled), savings (open by themselves
after the upper loan).

## 4. Overlay (`pc_ap_overlay.c`, pause screen)

Lines: houses received / stage, current loan (+ bells left, checks it releases), favors done / favorsanity,
Bells in the AP account (credited but not yet applied, e.g. waiting for a new loan), goal done.

## 5. Apworld (`apworld/animal_crossing/`)

- Items (outside game item numbers): `Progressive House` x4 (progression) `0x10000`; `Some Bells` /
  `More Bells` / `Lots of Bells` (filler) `0x10001-0x10003`. Remove `Bells (1000)` (0x4000) and the
  "Arrive in Town" placeholder.
- Locations: static name table, per seed only the needed subset. Names "Starting Loan 1".."Upper Loan 196",
  "Favor 1".."Favor 100". Ids: loan k check j = `0x10000 + k * 0x1000 + j`, favor n = `0x20000 + n`.
- Options: done (2026-10-01): `goal`, `favorsanity`, "Loan Goal" group (5 loan amounts, `total_loan_checks`,
  `filler_bells_percent`); empty goal rejected in `generate_early`. Still to do: the check split
  (1 per loan + largest remainder by debt share; defaults give 1/2/2/4/6) and slot_data.
  Default counts: 15 loan checks + 20 favors = 35 locations; 4 houses + 31 Bells.
- Rules: loan k checks need `Progressive House` x k; favors and loan 0 free. Completion: House x4.
- Filler: tiers in fixed ratio (e.g. 1:3:10) and weights; amounts scaled so the pool totals
  `filler_bells_percent` of total scaled debt; amounts to slot_data.
- `fill_slot_data`: the new fields above.
- Test: generate at option extremes (favorsanity 0 + total_loan_checks 5 = fewest locations; must still fill).

## 6. Order of work

1. DLL item list + send location/goal + slot_data fields; apworld items/locations/options/rules. Generate a seed
   (sandbox), connect, log the item list.
2. Glue derivations (stage, loans paid) with unit tests; sidecar.
3. Tick: Bells account, loan checks, goal.
4. Nook hooks (1-3), then favors (5-6).
5. Overlay lines.
6. Your runtime test: full loop on a short seed (low loan amounts, few checks, low favorsanity).

## Detailed work log

This is the migrated chronological work log for the period. It preserves the original session entries; facts that became standalone research are listed in `../history.md`.


### Before 2026-09-25 (recovered from earlier memory notes)

- Built the Archipelago client as a separate DLL (`apclient/` -> `ap_client.dll`) because the game replaces global
  `operator new` with JKRHeap, which doesn't exist before main(); AP C++ globals crashed in the exe. Exe only calls the C API
  (`ap_start/ap_poll/ap_stop`).
- Vendored header-only libs in `apclient/lib/` (apclientpp, wswrap, websocketpp 0.8.2, asio 1.30.2, json, valijson), static
  OpenSSL 3.5.x in the Dockerfile, zlib from apt, cacert.pem fetched at configure time.
- Gotchas hit: websocketpp needs asio <= 1.30.2 and `_WEBSOCKETPP_CPP11_THREAD_`; Dockerfile switches mingw to posix threads;
  the AP object needs `-Wa,-mbig-obj` (PE 32k section limit).
- Verified in Wine: zlib-enabled build links, exe launches, `ap_client.dll` loads, client retries localhost:38281.
- Sandbox notes ([`ignore/docs/claude-sandbox.md`](../private/20260926_claude-sandbox.md)): Alpine, no root/podman; a user-mode `apk` 64-bit mingw toolchain could
  compile-check only (no 32-bit link, no Wine). Now superseded by the chroot (see 2026-09-26).


### 2026-09-25

- Config loading done: `ini.h` (pinned aef7d92) in `pc_archipelago.cpp`, `load_config` static, keys `host`/`slotname`/`password`
  (password optional) in `ap_config.ini`, relative to cwd; `ap_start()` takes no args; `pc_main.c` shows an SDL error box on failure.
- Logging done: `apclient/{include/ap_log.h,src/ap_log.cpp}`, 512-entry ring + stderr, `APLOG_*` macros, `ap_log_get` newest first.
- Silenced decomp header warnings under `TARGET_PC` (`dolphin/types.h`, `types.h`, `dolphin/vi.h`).
- Code review of config/log fixed: ini_destroy leak, optional password, `<sstream>`, static/renamed loader, `ap_log_get` underflow
  check, include guard renamed `AP_LOG_H`. Decided to leave `fprintf(stderr)` inside the mutex on purpose.
- Wrong review claim retracted: `pc_main.c` already checks `ap_start()`. Re-read the code before claiming something is missing.
- `build_mingw.sh` makes `.clangd` and copies container-only headers into `ignore/`.


### 2026-09-26: giving Claude a real build environment

- Goal: stop guessing about the podman build; Claude's sandbox has no podman.
- Considered an SSH-enabled derivative container (`FROM ap-acgc-build` + sshd, high port, key auth). Confirmed Claude's sandbox can
  reach host ports via `host.docker.internal` / `host.containers.internal` (not localhost); the host's :2022 sshd answered.
  Dropped: needs an ssh client + keys + uid/env fiddling. Noted the exposure runs both ways (sandbox can see host services).
- Considered exporting the toolchain and `patchelf`ing it (glibc vs musl). Superseded.
- Chosen: export the image rootfs and chroot into it. Verified `unshare -Urm` + `chroot` work in Claude's sandbox without root.
  - `ignore/export_rootfs.sh` (host): builds `ap-acgc-build` if needed, exports to `ignore/debroot/`.
  - `ignore/chroot_build.sh [cmd...]` (sandbox): userns + bind-mounts repo at /build, /proc, /dev, chroots; default cmd `./build_mingw.sh`.
  - Tested: full build passes (ap_client.dll + AnimalCrossing.exe), git status clean. Still no Wine, so exe can't be run there.
- Memory cleanup: replaced the sandbox-toolchain note with a chroot-build note, trimmed done items out of the project/review notes.


#### 2026-09-26: full rebuild and the build32 mistake

- Did a clean full rebuild by `rm -rf pc/build32`; this destroyed the user's saves, ROM and `ap_config.ini`. Exit 0, 33 warnings, none in `apclient/` (notable: `memcpy` out of bounds in `pc_m_card.c` 633/639/169, `strncpy` truncation and `%u`/`%X` vs `u32` in `pc_disc.c`, uninitialized `idx` in `pc_text_draw.c:214`, 2GB `malloc` in `pc_texture_pack.c:1190`).
- Fix: `cmake --build pc/build32 --target clean` removes only compiled outputs; verified on a scratch `BUILD_DIR` with canary files. Saved as memory [[never-delete-build32]].


#### 2026-09-26: alignment probe (no source changes yet)

- Root cause of the `pc_m_card.c` memcpy warnings: `} T ATTRIBUTE_ALIGN(32);` applies to the typedef name, so GCC doesn't pad `sizeof` (MWCC does). `mCD_keep_mail_c`/`mCD_keep_diary_c` are 47780/47618 under GCC vs 47808/47648 as computed by `ALIGN_NEXT`.
- Probe in `ignore/probe/` (`mk.sh` prunes headers, `dw.sh` compiles with DWARF, `parse.py base fixed` diffs struct sizes/offsets across 534 headers). Moving the attribute to `} ATTRIBUTE_ALIGN(n) T;` in `m_card.h` and `graph.h` changes only those two `sizeof`s (plus alignment metadata for `GRAPH` and `PresentSaveFile_c`). No member offsets move. Byteswap routines use no `sizeof`, only field access. Not yet applied.
- Applied the attribute move (m_card.h x4, graph.h, ac_gyoei.c). Rebuilt via clean target: exit 0, warnings 33->29, memcpy warnings gone, bin/ data preserved.
- Fixed pc_disc.c printf u32 casts, pc_text_draw.c idx zero-init (false positive under -fwrapv), pc_disc.c strncpy -> snprintf.
- Rewrote tlut size/offset math in pc_texture_pack.c (size_t, no negative intermediates). Also fixes a latent over-read: old fallback set bytes=whole palette but kept the offset when indices pointed past the palette. Build exit 0, no warnings from that file.
- pc_texture_pack.c: palette index width now chosen by fmt (8=C4 nibbles, 9=C8 bytes, else C14X2) instead of palette size.
- Verified against Dolphin source (TextureInfo.cpp CalculateTextureName, TexDecoder_GetPaletteSize): index width/palette scan is chosen by texture FORMAT (C4=16, C8=256, C14X2=16384 entries), not TLUT n_entries. Port now matches. Replaced numeric fmt labels in pc_texture_pack.c with GX_TF_* enums (includes GXEnum.h).
- Removed unused vars (pc_assets.c failed, pc_m_card.c offset x2); NOMINMAX guarded with #ifndef in pc_platform.h (libstdc++ os_defines.h already defines it as 1 in C++ TUs).
- Warning cleanup in decomp headers: m_actor.h enum named bank_id_e; linklist.h ctor without <T> and MWCC-only pragmas under #ifdef __MWERKS__; pc_stubs_cpp.cpp SEEK_CUR cast. Not verified with MWCC (no compiler/wine here).
- Added --clean to build_mingw.sh (cmake clean target, never deletes BUILD_DIR); build_podman.sh passes args through (`./build_mingw.sh "$@"`). Tested on scratch BUILD_DIR: canary in bin/ survived, full rebuild ran, unknown option rejected.
- Memory refreshed at end of session (2026-09-26); next: actual Archipelago work.


#### 2026-09-26: sandbox debug tooling (wine/gdb)

- User's new `ignore/claude_start.sh` adds apk packages `python3,git,curl,wine,gdb,strace,ltrace,xvfb,xvfb-run`; all present in the Alpine sandbox. Alpine wine is the new WoW64 build (`i386-windows` present), runs 32-bit exes.
- `wine` + `xvfb-run` hung >3 min in wineboot (prefix creation). Fix that works: headless, no X, mono/gecko disabled, valid `XDG_RUNTIME_DIR`; prefix ready in ~6s, 32-bit `syswow64\cmd.exe` runs. Env recorded in memory [[sandbox-wine-headless]].
- Gotcha: `pkill -f wine` kills the calling shell (matches its own command line); use `pkill -x wine`/`-x wineserver`.
- Ran `AnimalCrossing.exe` from a copy of `build32/bin` (saves untouched). Null display driver: exits at window creation (SDL dummy driver doesn't help under wine). Xvfb + `mscoree,mshtml=d` + XDG_RUNTIME_DIR: game runs 60s without crashing. So the earlier xvfb hang was just mono/gecko/XDG. Next: winedbg --gdb.
- `winedbg --gdb` works: `wine winedbg --gdb "Z:<abs path>/AnimalCrossing.exe"` under xvfb-run (bare filename fails "Couldn't start process"). System gdb 16.3 attaches over the wine stub, `info sharedlibrary` lists ap_client.dll with symbols. Piping commands via stdin works (batch style).
- Full gdb session works: breakpoints on `ap_start`/`ap_poll` (pending bp on, ap_client.dll symbols resolve), backtraces cross DLL/exe boundary with function names (`ap_poll <- pc_platform_poll_events <- VIWaitForRetrace <- JW_UpdateVideoMode <- JW_Init <- boot_main`). Recipe: pipe cmds (`set pagination off; set breakpoint pending on; b X; c; bt; kill; quit`) into `wine winedbg --gdb "Z:<abs>/AnimalCrossing.exe"` inside `xvfb-run -a`. Game copy in scratchpad `game/`, prefix `wp3`.
- Wrote ignore/docs/wine_debug_setup.md (full reproducible wine+gdb setup for the user).


### 2026-09-27: AP integration analysis, status overlay, text rendering


#### AP client usage and server semantics (analysis only, no handler code yet)

- Walked through how `apclientpp` is meant to be used: single-threaded, callbacks fire only inside `poll()` (once per frame from `pc_platform_poll_events`), outbound calls are plain calls, reconnect/timeout are timer-polled inside `poll()`. State machine DISCONNECTED -> SOCKET_CONNECTING -> SOCKET_CONNECTED -> ROOM_INFO -> SLOT_CONNECTED; `ConnectSlot` is called from `room_info_handler`.
- The client is in-memory only (queued `LocationChecks` and status are lost on exit; only the `uuid` file persists). The game save is the source of truth: on every connect diff the save's checked set against `get_checked_locations()` and re-send, re-send GOAL while the save's goal flag is set, persist the highest applied `ReceivedItems` index. Not verified: whether `StatusUpdate` is re-sent on connect.
- Shallow-cloned Archipelago into `ignore/Archipelago` (first clone failed with an early EOF, retry worked) and verified against `MultiServer.py`: locations are deduplicated silently, goal is irreversible, `items_handling` `0b111` is valid, the server resends the full `ReceivedItems` list with index 0 on every connect, and the client uuid is stored in `ctx.client_ids` but never read (a changed uuid has no effect; one per install, slot 0).
- Wrote [`ignore/docs/ap_integration_shape.md`](../research/20260927_ap-integration-shape.md) (suggested API shape, durability, verified server findings).
- Noted in memory that the apworld is part of this project and does not exist yet; item/location ID scheme must be designed with it.


#### Status overlay exploration

- Wanted an AP status line (slot, host, connection state, colours) on the title screen and the pause menu. Existing overlays: `pc_pause_menu_draw` (called from `src/graph.c:389` every frame) and `aAL_pc_menu_draw` in `ac_animal_logo.c`; both use the game's font atlas via `pc_text_draw`/`pc_menu_*` display-list helpers (ASCII only).
- Options written up: game display-list overlay, ImGui in the apclient DLL behind a C bridge ([`ignore/docs/imgui_notes.md`](../discussions/20260927_imgui-overlay-notes.md)), CPU-rendered text at the swap point ([`ignore/docs/cpu_text_overlay_idea.md`](../discussions/20260927_cpu-text-overlay-idea.md)), and microui ([`ignore/docs/microui_integration.md`](../discussions/20260927_microui-integration.md)). Raylib rejected (wants to own the window/context). Nuklear vs microui vs ImGui compared.
- Chosen: draw at the swap point (`pc_platform_swap_buffers`), independent of the game's display lists. First planned `stb_easy_font`, then dropped it (ASCII only, and `charinfo[*text-32]` has no range check, so non-ASCII bytes index out of bounds). Went with fontstash + stb_truetype and a TTF.


#### Text overlay implementation (`pc_overlay_text`)

- Vendored: `pc/lib/fontstash/fontstash.h` (commit 203fec2e, zlib), `pc/lib/stb/stb_truetype.h` (v1.26, commit 6e9f34d5; licence text extracted to `LICENSE-stb_truetype.txt`), `pc/lib/fonts/mplus1p/MPLUS1p-Regular.ttf` (google/fonts a24c9202, OFL, 1.76 MB). Font choice: verified cmap by hand (no fontTools): ASCII, Latin-1/Ext A/B/Vietnamese, most Greek/Cyrillic/Hebrew, kana, 5,082 kanji; no Arabic/Thai/Hangul/emoji. Alternatives were Noto Sans (825 KB, Latin/Greek/Cyrillic only), Unifont (5 MB OTF), Noto CJK subsets (4.5 MB+).
- New: `pc/include/pc_overlay_text.h`, `pc/src/pc_overlay_text.c` (416 lines), `pc/src/pc_fontstash_impl.c` (implementation TU, `-w`, includes `<windows.h>` on Windows for fontstash's `fons__fopen`). API: `pc_overlay_text(x, y, size, utf8, 0xRRGGBBAA)`, `pc_overlay_flush()`, `pc_overlay_shutdown()`. Virtual 320x240 space scaled to the window (`min(w/320, h/240)`, centered), glyphs rasterized at native pixel size; shadow colour derived from luminance (dark text gets a light shadow, bright text a dark one).
- Hooked in `pc_main.c`: flush before `SDL_GL_SwapWindow`, shutdown before `pc_gx_shutdown()`; 3 TEMP test lines shown with `--verbose`. GL state: saves/restores viewport and scissor exactly (GX layer caches them), then calls `pc_gx_restore_after_nes()` for everything else. Skipped while `g_pc_nes_active`.
- CMake: sources, include paths, `-w` for the impl file, post-build copy of the font to `bin/fonts/` and licences to `bin/licenses/` (MPLUS1p-OFL, fontstash, stb_truetype).
- Build passes with no warnings. Verified by running the game under wine+Xvfb with `-fbdir` and converting the XWD framebuffer to PNG: text, shadow and Unicode (Latin ext, Cyrillic, Greek, Japanese) render. NOT verified: coexistence with the game's own rendering, because the game scene stays black in the sandbox even without the overlay.
- Not done: the AP status API (`ap_get_status()` etc.) and replacing the TEMP lines with the real status.


#### Tooling fix

- `ignore/chroot_build.sh` now passes `HOST_DIR="$CB_REPO"` into the chroot so `build_mingw.sh` rewrites `/build` paths in `compile_commands.json` (and refreshes `.clangd`) as `build_podman.sh` does; before, each of Claude's test builds broke the user's LSP until they rebuilt. Verified: 0 `/build/` paths after a build.
- `git clone` note: the clone permission from the user was one-time.


#### 2026-09-27 (end of session): where the overlay work lives in git

- The user is exploring; they may ask for ImGui instead later (see [`ignore/docs/imgui_notes.md`](../discussions/20260927_imgui-overlay-notes.md)).
- Read-only `git` check: the vendored pieces (fontstash, stb_truetype + licence, M+ 1p font + OFL, licence text) were committed on `apclient` as 9cb00d6 "Vendor font lib + font, prepping for ap text"; `origin/apclient` points at that same commit, so it appears to be pushed already.
- The overlay implementation itself is on a local-only branch `fontstash` (fe70461 "fiddling with fontstash", branched from 9cb00d6, no upstream, currently checked out): `pc/src/pc_overlay_text.c`, `pc/include/pc_overlay_text.h`, `pc/src/pc_fontstash_impl.c`, the `pc_main.c` hook (TEMP `--verbose` test lines), the CMake changes and `pc/lib/stb/LICENSE-stb_truetype.txt`. Not pushed. If the ImGui route wins, that branch can just be dropped (or kept); the vendored fontstash/font files on `apclient` would then be unused leftovers.
- Since the user's edits after my version: comments in `pc_overlay_text.h` were converted to `//` and shortened (memory: prefer `//` comments).


#### 2026-09-27 (later): fontstash route in doubt

- Context was lost, so I re-explained from memory. A single RGBA texture + quad (the user has a software renderer that outputs RGBA) is simpler than the fontstash path. It reuses the overlay's GL state save/restore; the choices left are resolution, only uploading when the buffer changes, blend mode and row order. Raising `QUEUE_MAX`/`TEXT_MAX` only grows a static array. The glyph atlas limit is fontstash's own, not the game's font (which is still ASCII-only).
- The user is probably not using fontstash: they understand it at a high level but couldn't rewrite it, and they want to be able to. The code stays on the local `fontstash` branch. Saved as a general preference in memory.
- Game-font text limits: `pc_text_draw` used the shared font list (`FONT_SIZE` 1792 Gfx) and took vertices from the tail of `poly_opa` via `GRAPH_ALLOC`; overflowing either sets the graph error (and `if (!vtx)` could never fire). Changed it to port-owned static pools in `pc_text_draw.c` (4096 Vtx, 2048 Gfx), reset by `pc_text_begin_frame()` (called in `src/graph.c` TARGET_PC block before `game_main`). Each call writes its commands into the pool, ends with `gSPEndDisplayList`, and puts one `gSPDisplayList` in the font list; text past the pool is clipped with a one-time stderr warning. Built clean. NOT runtime-tested (user to check pause/settings menus and title text).
- `pc_text_draw` details: per-call Gfx budget is 7 (setup 6 incl. 2-word LoadTextureTile, + end) + 5 per 7-glyph batch. 1024 glyphs/frame is ~1.7 full 320x240 screens at scale 1.0 (font 16 tall, <=12 wide).
- User wrote `pc/src/pc_ap_overlay.c`/`.h` (skeleton: visibility flag, NES check, SetMatrix/UnSetMatrix) and the call in `graph.c`; I added it to `PC_SOURCES`. Explained frame order: `pc_text_begin_frame` -> `game_main` (scenes, incl. title menu in ac_animal_logo) -> `pc_pause_menu_draw` -> AP overlay -> `graph_draw_finish` -> emu64. Overlay list (wipes) draws after the font list.
- User wrote the AP status side in `pc_archipelago.{h,cpp}`: `ap_getconfig`/`ap_getconnectstate` (AP_API exported), `ap_connectstate` with AP_CSTATE_* states, handlers for slot_connected/refused, socket_error/disconnected, room_info (JOINING). Reviewed twice; remaining nits in the review-TODO memory. Verified in vendored apclientpp: `slot_disconnected` never fires; ConnectionRefused (server MultiServer.py:1987, errors from a Python set so unordered) is not retried on the same socket; socket_error only for failed opens, socket_disconnected for closes after open; backoff 1.5s x2 up to 15s; ws/wss alternation on error when no scheme; wswrap 1.03 passes asio `ec.message()` (localized on Windows).


### 2026-09-28: AP overlay crash fix

- Page fault (read 0x10) in `Matrix_push` via `mFont_SetMatrix` from `pc_ap_overlay_draw`: the CPU matrix stack is NULL in boot scenes (only 4 scenes call `new_Matrix`). Fixed port-side with `apo_set_font_matrix` in `pc/src/pc_ap_overlay.c` (ortho projection + `Mtx_clear` on the font list, no CPU stack). Builds clean; the user tests at runtime.


### 2026-09-28: overlay polish

- ASCII -> game font table (`pc_menu_fixtext` in `pc_menu_util.c`, originally written in the overlay; user moved it). Game font is the ROM atlas with Nintendo charset (`include/m_font.h`), not ASCII: `/`=174, `+`=180, `#`=209, `;`=208, `\`=222; no `$ ^ [ ] { } *`.
- `pc_menu_dim_box` (user-added, from my snippet): `pc_menu_dim_rect` with a rect and without the widescreen stretch tags. Box shows extra left space, constant across window sizes; cause not found (emu64 texrect and font verts both map 320x240 identically). Unresolved, user says low priority.
- Advised: test connection without an apworld by generating an APQuest seed and temporarily sending game name "APQuest"; APQuest (`worlds/apquest`) is the official tutorial world to copy for the AC apworld.


### 2026-09-28: local AP server, apworld skeleton, intro-skip research

- Test scripts in `ignore/`: `ap_env.sh` (uv venv Python 3.13 in `ignore/Archipelago/.venv`, since AP 0.6.x refuses Python 3.14; symlinks `apworld/animal_crossing` into `ignore/Archipelago/worlds/`; installs requirements once with a marker file; re-pins typing_extensions, which ModuleUpdate's per-file `pip install --upgrade` otherwise bumps via zillion's looser pin, causing a prompt every run), `ap_generate.sh`, `ap_server.sh` (newest seed, port 38281).
- Connected successfully against an APQuest seed (AP_GAMENAME temporarily "APQuest"); "invalid slot"/"invalid game" states also displayed correctly.
- `ignore/Archipelago` checked out at tag 0.6.7 (latest release; main says 0.6.8 but is unreleased).
- Apworld at `apworld/animal_crossing/` (in repo; user chose this over forking AP): `archipelago.json` (game, min AP 0.6.7, world_version 0.1.0), `options.py` (skip_intro off/train/train_and_job, player_name, town_name, gender (default random), face, house), `world.py` (placeholder location "Arrive in Town" / item "Bells (1000)", id 1 each; names clamped to 8 printable ASCII; empty player name -> slot name, empty town -> "Archi"; `fill_slot_data` sends resolved values). Option docstrings are the player-facing descriptions. `archipelago.json` is the "manifest"; `.apworld` zips also need version/compatible_version, added by the launcher's "Build APWorlds".
- Generate reads every file in `Players/` regardless of extension (a `.off` rename caused a duplicate-slot error); APQuest yaml moved to `ignore/apquest_test.yaml`.
- Research doc [`ignore/docs/intro_skip_findings.md`](../research/20260928_intro-skip-findings.md): new-game flow (KK `ac_npc_p_sel` -> `SCENE_START_DEMO` train with Rover `ac_npc_guide` -> FG with `ac_intro_demo` + Nook), flags FIRSTINTRO/FIRSTJOB/HRAWAIT/HRATALK, the finaliser `aNGD_scene_change_wait_init`, house commit `aID_retire_rcn_guide_wait`, job end `aID_first_job`, and a proposed skip hooked in `aNPS_setup_game_start`.


### 2026-09-28 (later): item table, QoL options, room id, single-villager research

- `apworld/animal_crossing/items.py`: all 2321 item names from the US ROM (foresta.rel name tables `itemName_*`, `ftrName_table`, `ftrName2_table`; offsets from `pc/src/pc_assets.c`). AP id == mActor_name_t (ITEM1 0x2000|cat<<8|idx, FTR0 0x1000+idx*4, FTR1 0x3000+idx*4). Garbage/null entries skipped; duplicates renamed " xN" (paper/ticket stack), " (furniture)" (furniture sharing an item name), " (0xNNNN)" otherwise; game chars 124->é, 135->ñ. "Bells (1000)" synthetic at 0x4000 (next pow2 over max 0x33c4). `world.py` imports it; pool still just one Bells for one location (table is reference only).
- Generator kept in `ignore/item_gen/`: `extract_rel.py` (CISO -> GC FST -> Yaz0 -> foresta.rel, ROM path hardcoded to pc/build32/bin/rom) then `gen_items.py` (reads foresta.rel, writes items.py, both in cwd).
- Options added: flowers_never_wilt, no_cockroaches, no_weeds (default on), shops_always_open (default off). In slot_data. No game-side code yet.
- Room identity: RoomInfo `seed_name` (apclientpp `get_seed()`), plus team/slot from Connected. Same seed re-hosted keeps the same seed_name.
- Single-villager research: grepped every PLAYER_NUM use in src/. Nothing gated on having >1 player; extras are per-player repeats (Jingle present, money rock/shine spot per player in m_all_grow_ovl, catalogs per player) and social bits (letters/visits to other residents, Santa "other player" lines, Blanca name list, move-out choice counts players met in m_npc.c:3172). Blocking extra villagers also blocks "mule" item farming.


### 2026-09-28: ignore/ becomes a git repo

- `ignore/` is now its own local git repo (outer repo already ignores it), purely a timeline. I may commit there freely as author "Claude" (repo-local identity is the user's); never rewrite history. `.gitignore` excludes Archipelago, debroot, copied headers, probe objects, *.rel. Memory: ignore-git-repo.


### 2026-09-28: name width in the apworld

- Name editor limits: 8 chars AND 80px (`mLE_win_data` edit_col_max, check in `mED_input_footer_line_sub`). Glyph width = 12 - `mFont_Get_FontOffset` (table in `src/game/m_font_offset.c_inc`, source not ROM). Letters max 10px (M, W), so 8 letters always fit; the width limit only matters for wide symbols. My earlier claim that width explained the user's 5-letter cap was WRONG; that cap is still unexplained (keyboard typing path `KEYBOARD_TYPING` in m_editor_ovl.c is a suspect; not investigated).
- `apworld/animal_crossing/name_width.py`: width table + ASCII->game-code remap mirroring `pc_menu_ascii` (pc_menu_util.c); `fit_name()` replaces `clamp_name` in world.py. Player/town option docstrings mention width shortening.
- Later: user dropped the width check (any 8 letters fit; only symbol-spam exceeds 80px). `name_width.py` parked in `ignore/stash/`; world.py back to `clamp_name`, docstrings reverted. 5-letter "haloo" cap left uninvestigated at user request.


### 2026-09-28: pc_save_loaded removal (save load moved to mCD_LoadLand)

- Implemented [`ignore/docs/pc_save_loaded_removal_plan.md`](20260928_pc-save-loaded-removal.md) (see its Status section). Built clean via chroot; user to test.
- Research doc for the save system: [`ignore/docs/save_system_map.md`](../research/20260928_save-system-map.md).
- Follow-up: removed the `pc_save_write_gci()` wrapper (4 calls now call `pc_save_write_gci_to(PC_GCI_PATH, PC_GCI_TMP_PATH)` directly).
- Save paths: FOUR hardcoded places, not three (missed `famicom.cpp:28` `pc_nes_save_dir()`, NES `.sav` written directly). Redirect plan in [`save_system_map.md`](../research/20260928_save-system-map.md) §6.


### 2026-09-28: title menu box

- `ac_animal_logo.c` (`aAL_pc_menu_draw`, PC_ENHANCEMENTS): `pc_menu_dim_box` behind Start/Options/Quit, alpha `aAL_PC_MENU_BOX_ALPHA` 127 (same as AP overlay `_APO_ALPHA`), sized to "Start Game" at selected scale; unselected label colors changed to light tints per title demo. Builds clean; user liked it.


### 2026-09-29: docs moved

- All top-level `ignore/*.md` moved to `ignore/docs/` (git mv); `ignore/X.md` path references in the docs and in memory updated. Bare sibling references (e.g. [`imgui_notes.md`](../discussions/20260927_imgui-overlay-notes.md)) still resolve.


### 2026-09-29: unit tests

- `ignore/tests/`: `run.sh [name...]` builds each `test_*.c` with the chroot mingw gcc (tests `#include` the real `.c`), runs under headless wine with cwd `tests/out/` (wiped per run), exit code = failures. `test.h` has CHECK/CHECK_STR/TEST_DONE.
- `test_pc_dirs.c`: filename check, card paths/root, mkdir_p (36 checks, all pass).
- Also this session: user moved saves to a runtime root (`pc/src/pc_dirs.c`); I replaced the old path macros with `pc_card_file_out`, removed the static temp-buffer getters, added `pc_mkdir_p` and a stronger `pc_card_filename_safe` (Windows reserved chars/device names, 32-byte limit). Plan: DLL exposes seed/team/slot, exe builds `saves/ap_<seed>_<team>_<slot>` and calls `pc_card_dir_set_root` before Start.
- Other bits this session: considered dropping card B entirely (only used for travel; stub `pc_card_b_find_town` would do it), user chose to keep it. Corrected my earlier "build the root in the DLL" advice: exe builds it from DLL-exposed fields. My ignore/ commit 989c885 went out with the user's email (only name overridden); memory now says to set all four GIT_* vars. Root layout: `saves/` keeps its own unused card_a/card_b, rooms get `saves/<room>/card_{a,b}`. Default root is now `"saves"`.
- Added `pc_path_sanitize(char*)` to pc_dirs (in place, keep only A-Za-z0-9 _ - /, rest -> `_`); tests now 41.
- Renamed `apclient/{include,src}/pc_archipelago.*` to `ap_archipelago.*` (guard AP_ARCHIPELAGO_H), updated includes in pc_main.c, pc_ap_overlay.c, pc_m_card.c and apclient/CMakeLists.txt. Rule: everything in apclient is `ap_`.


### 2026-09-29 (later): Start gating

- Agreed layer split: DLL = AP protocol/plain data, `pc/src/pc_ap_logic.c` = AC glue (created, has `pc_ap_start_allowed`), game code = one-line ifdef hooks.
- Title menu: Start blocked until `roomplayer` valid (buzz `MONO(NA_SE_3)`), "Connecting" label in muted orange/gray, box sized to the wider label, chime `NA_SE_SENTAKU_KETTEI` once per boot on becoming ready (file static; header left as `pc_unused[2]`). User wired `pc_card_dir_set_root_ap` into `mCD_LoadLand`. User tested: sound good.
- Save root is `saves`; old `save/` folder in bin is ignored now.
- Reminder of AP test loop: `ignore/ap_generate.sh` then `ignore/ap_server.sh` (ws://localhost:38281, slot TestSlot).


### 2026-09-29: workflow setup (no code changes)

- Global `~/.claude/CLAUDE.md`: standing permission to use subagents for broad read-heavy research (code-flow tracing, codebase sweeps, upstream checks), results as concise findings with file:line; build/fix/review, design and anything the user wants to understand stay inline. In hindsight, candidates would have been intro-skip/save-system research, the PLAYER_NUM sweep, MultiServer/Dolphin/apclientpp checks, and the wine setup trial-and-error.
- New `CLAUDE.local.md` at repo root (layout, layer split, build/test commands, sandbox tools, hard rules, conventions, gotchas). Stable rules moved there from memory; deleted memories `user-workflow-preferences` and `never-delete-build32`, trimmed `chroot-build-setup` (dropped stale "no Wine" note) and `ap-client-project-state`.
- New repo skill `.claude/skills/wrapup/SKILL.md` (memory update, history entry, ignore/ commit, report of unverified items). Not picked up mid-session; should load next session.
- `.claude/` and `CLAUDE.local.md` added to the outer repo's `.git/info/exclude` (local only, not committed).
- Workflow notes: `/compact` (steered) for related follow-ups, `/wrapup` + `/clear` for unrelated work or after repeated compacts; `/code-review` for bugs in a finished diff, plain "right track?" questions for direction; plan docs stay in `ignore/docs/` (plan mode is only an approval gate).


### 2026-09-30: slot_data, intro skip, continue-game skip, build isolation

- Explained apworld options / slot_data flow (YAML per-game section -> option classes -> `fill_slot_data` -> Connected packet `slot_data` -> apclientpp handler JSON).
- User wrote `apclient/{include,src}/ap_slotdata.*` (`ap_slotdata` struct, `ap_getslotdata`, `ap_slotdata_init`, C++-only `ap_slotdata_fill` via `json_fwd.hpp`). Fixes I pointed out: C++ block was inside `extern "C"` (template-with-C-linkage errors); `ap_slotdata.cpp` missing from `add_library` (I added it; clangd "file not found" was the missing compile_commands entry).
- `pc_ap_name_to_game()` in `pc_ap_logic.c`: ASCII -> game charset via `pc_menu_fixtext`, space padded, no terminator (game names are 8 bytes, CHAR_SPACE padded). User accepts '?' / '(' substitutions.
- Apworld: removed skip_intro `train` (kept ids: off=0, train_and_job=2). Not regenerated by me (sandbox has no bash).
- Intro+job skip: `pc/src/pc_ap_newgame.c/.h` (`pc_ap_skip_full_intro`, `pc_ap_newgame`): identity (names, gender, face) -> copy of train finaliser `aNGD_scene_change_wait_init` minus job flags/face/train exit -> house commit (`mHS_set_use` also writes owner ID, so names first; collect bits, `mHm_SetNowHome`, loan 17400, HRAWAIT on + `mTM_off_renew_time(DAILY)` as at job end) -> door to SCENE_FG at the house (like aNPS2 "home" door) + fade + `map_flag = TRUE`. Hook in `ac_npc_p_sel_schedule.c_inc` (`pc_ap_newgame(play); return TRUE;` under TARGET_PC). `map_flag` is a Common (runtime) flag; continue path re-sets it. User-tested: map, own house, names OK. NOT verified: Nook's next-day talk.
- Corrected: "clothing lost by skipping job" was wrong (finaliser gives a random shirt).
- Crash while game running: every build `cp`'d SDL2.dll in place (fixed in `build_mingw.sh:116`: `cmp -s || cp`). Then verified the mingw linker ALSO rewrites exe/dll in place (same inode), contradicting my earlier "ld unlinks first" claim. Fix: `ignore/chroot_build.sh` builds to sandbox-local `~/ac_build32` mounted at `/out` (BUILD_DIR). Full build ~46s. CLAUDE.local.md updated.
- Continue-game "who are you?": messages live in ROM scripts with control codes (page breaks, SET_SELECT_WINDOW, demo orders, next-message). First try: skip to msg 18 (still has "of course you're <name>" page). Second: hidden choice window (m_choice PC flag) -> worked but clunky; parked as `ignore/trials/hidden_choice/` patch. Final: `aNPS2_pc_continue_first_player` in `ac_npc_p_sel2_talk.c_inc` jumps from "Shall we get started? Yes!" straight to msg 30 (the "still want to play? Sure" reply: short ack + get ready + loading, sets order 1 like 18), or msg 29 if travelling. Always on; removes new-player creation. User-tested OK.
- `ignore/tools/msg_dump/` (subagent-written): ROM message dumper (CISO->FST->Yaz0->RARC, `message_data*.bin` in forest_2nd.arc), with p_sel2 dumps in `out/`.
- AP overlay: now only when `g_pc_paused` or title logo actor alive (`Common_Get(clip.animal_logo_clip) != NULL`). User-tested: shows on title incl. fade-in, gone after.
- Title menu colors vary by `titledemo_no` (5 recorded title demos); selected colors were pre-existing, our 09-28 change was only the unselected tints.


### 2026-09-30 (later): QoL options, town fruit, sandbox AP tooling

- New `pc/src/pc_ap_qol.c` + `pc/include/pc_ap_qol.h` (in PC_SOURCES):
  - `pc_ap_qol_no_weeds()`: hook in `mAGrw_RenewalFgItem_ovl` (`src/game/m_all_grow_ovl.c`) sets the Wisp flag `clear_grass` TRUE before its check, so all weeds are cleared and `mAGrw_SetGrass` is skipped. Edge: if `event_notification_active`, the flag isn't reset and stays in the save (harmless; one extra clear later if option turned off).
  - `pc_ap_qol_cockroaches()`: hook at end of `mCkRh_DecideNowGokiFamilyCount` (`src/game/m_cockroach.c`), zeroes `goki.num` for all 4 homes + island cottage. Outdoor cockroach (insect 0x2D1C, journal bug) is a separate spawner (`ac_set_ovl_insect.c`, every month, ~2-5%, on trees/spoiled turnips/ground); unaffected.
  - `pc_ap_qol_skip_intro()`: moved from `pc_ap_newgame.c` (was `pc_ap_skip_full_intro`); hook in `ac_npc_p_sel_schedule.c_inc` renamed, `ac_npc_p_sel.c` includes pc_ap_qol.h.
- flowers_never_wilt removed everywhere (options.py, world.py, ap_slotdata.h/.cpp): GC flowers only go leaves -> bloom, no wilted state exists.
- Town fruit: apworld `TownFruit` Choice (apple 0, cherry 1, pear 2, peach 3, orange 4 = mAGrw_FRUIT_* order; coconut is island-only), default random; slot_data `town_fruit`; `ap_slotdata.town_fruit` (% 5); `pc_ap_newgame_town_fruit()` called at end of `decide_fruit` in `src/game/m_start_data_init.c` (after the original RANDOM, so RNG use unchanged). Applies to every new town, skip or not.
- Why wrapper functions instead of direct slot_data reads in game code: keeps AP headers/struct out of decomp files, option encoding in one place, rule can grow without touching hooks; also means a non-AP build could stub `pc_ap_*` (plus pc_main/overlay AP calls).
- Sandbox AP tooling: `claude_start.sh` adds bash, uv. `ap_env.sh` on Alpine: `.venv-musl` (host .venv is glibc), requirements minus kivy (no musl wheel, fails to build), `SKIP_REQUIREMENTS_UPDATE=1`, `outdir=~/ap_output`, `port=38282`; host unchanged (`output/`, 38281). ap_generate passes `--outputpath`, ap_server uses `$outdir`/`$port`. Mistake: my first test seed went to shared `output/` (deleted); rule saved to memory.
- Verified: builds warning-free; manual generate in sandbox shows slot_data with `town_fruit` and no flowers key. NOT verified: any of it in-game (weeds gone after a day change, no house roaches, chosen fruit trees, skip still works after the move); bash script path of ap_env.sh.


#### 2026-09-30 (evening): menu tint, town-gen options, shirt, option groups

- Menu backdrop tint: `pc_menu_dim_rect`/`pc_menu_dim_box` (`pc/src/pc_menu_util.c`) prim color black -> `16, 56, 24` (forest green, AC look). Covers pause/settings backdrop + AP status box. Not seen in game by me.
- New apworld options (all default random), slot_data keys, `ap_slotdata` fields, applied by `pc_ap_newgame_town()`:
  - `grass_shape` (triangle 0 / square 1 / circle 2 = `mFM_BG_TEX_*`; `bg_tex_idx`). It's the pattern in the grass texture (GC has no worn grass; I first described it wrong). Also sets `island.grass_tex_type`, because `mISL_init` copies bg_tex_idx before our hook. Enum-name -> texture mapping not checked visually.
  - `train_station` Choice 0-14 = `station_type` (3 models x 5 palettes, `ac_station.c`). Game has no names besides furniture "station model 1-15" (read from ROM ftrName2_table); names from the user's pictures: `wood_green_roof`..`brick_brown_roof`, display names via `get_option_name` override ("Wood (Dark), Red Roof", "Brick (Tan), Green Roof"). Missing key -> -1 -> game's pick.
  - `town_day` Range 1-31; 4 (fireworks) rerolled in `generate_early`; C ignores 0/4/out of range.
  - Hooks (decomp, TARGET_PC, user-approved): end of `mSDI_StartInitNew` (`m_start_data_init.c`) and after the town_day roll in `aNGD_scene_change_wait_init` (`ac_npc_guide_move.c_inc`; include in `ac_npc_guide.c`). Skip path calls it from `pc_ap_newgame_finalise`.
- `starting_shirt` Choice: 16 start shirts in ITM_CLOTH000-015 order (boys 0-7 flame..speedway, girls 8-15 folk..gelato; names from ROM itemName_cloth), `random_gender` = 16 default ("Random (Gender)") keeps the game's gender-list roll. `pc_ap_newgame_shirt()`; hook (decomp, TARGET_PC, flagged) at end of `mPr_SetNowPrivateCloth` (`m_private.c`), covers train, second-player arrival, our finaliser; title demo unaffected.
- Option groups via `AnimalCrossingWeb.option_groups` (world.py): Intro (skip_intro, player_name, town_name, gender, face, starting_shirt, house), Town Generation (fruit, grass, station, town day), Quality of Life. skip_intro `train_and_job` renamed `full` (value 2 unchanged; user fixed their yaml).
- Other intro randomness surveyed: island villager (moderate, needs name table), starting villagers/map (hard), town tune/flag fixed defaults (in-game). Tune skipped by user (can't hear it in options).
- Sandbox: resets on restart wipe ~ (uv Python gone -> .venv-musl broken; also ~/ac_build32 so my first build was full). `ap_env.sh` now sets `UV_PYTHON_INSTALL_DIR=ignore/Archipelago/.venv-musl-python` on Alpine; venv rebuilt. User's one unexplained full rebuild wasn't reproducible; dropped.
- Verified: warning-free build; apworld loads in AP (groups, display names, from_text). NOT verified: generation of a seed with the new options, anything in game (tint, grass, station, town day incl. intro-on path, shirt).


### 2026-09-30 (night): apworld research session

- New running doc `docs/apworld.md` (findings only): item/location counts and progression overflow (Q1),
  fish/bug time slots (Q2: 4 slots = fish clock 4-8/9-15/16-20/21-3, or 3 with twilight), Idea 1 player-set
  month/slot calendar (deferred; software clock exists in `mTM_time`, fish tables per half-month), Idea 2
  AP-managed spawn pools (hooks in the range_data functions, buffers 43/40), weekdays (Q4, poor unlock axis),
  holidays (Q5 -> [`docs/holidays.md`](../research/20260930_holidays.md), Tortimer gift hook `mSC_trophy_set` covers ~25), backward-time
  penalties (Q6), villager move-outs (Q7, only `mNpc_ForceRemove` is live on PC).
- Tool `tools/event_schedule/event_schedule.py` (schedule table -> markdown). Spawn-table scripts were
  scratchpad only (not saved).
- Subagents did holiday items/hooks and move-out research; core hooks spot-checked. Nothing in-game verified.


### 2026-10-01: apworld research (date jumps, quests, museum, fossils, tools, shop)

- New docs: [`docs/hra.md`](../research/20261014_hra.md) (2 HRA gifts: house model 70k, manor model 100k; hook `mMkRm_ProcAfterSending`),
  [`docs/loans.md`](../research/20260925_house-loans.md) (5 loans 17,400/148,000/398,000/49,800 basement (mandatory)/798,000; statue after).
- `docs/apworld.md` grew Q8-Q13 + a Museum section; all findings, line numbers against main commit 9920d6f (note at top):
  - Q8 date jumps: forward (weeds uncapped, turnips spoil past a Sunday, roaches, move-outs), mid-session changes
    (scene reload needed for season/event day/Kabu), date-bound systems, full sweep of saved date fields for backward
    jumps (10 to clamp/skip: post office, save_check, bridge, holiday last_date, grow times, auto notice time,
    perfect-town streak, radio card, fish records; store upgrade just reschedules).
  - Q9 villager quests (~10 single-town kinds, gates, one reward hook `ac_quest_talk_init.c:2018`), favorsanity logic
    (in-order locations, tool batches), Melee apworld lottery reference (read from melee.apworld 2.0.1 in scratchpad).
  - Museum: journal checks + MacGuffins, donation checks via own table, split display, plaque sender name idea,
    fossil assessment is mail-only (checked).
  - Q10 fossil pools (hook `mMsm_GetFossil`) vs buried items; glowing spots (`SHINE_SPOT`, hook in get_scoop).
  - Q11 custom dialogue (hook `mMsg_LoadMsgData`, voices automatic). Q12 tool sources (7 hooks; user: Nook sells
    received tools instead of unbreakable axe; golden axe not axe-gated). Q13 AP items in shop (one goods-table
    entry, hand-over uses leaf/present icon), item id space (~3000 free ITEM1 ids, but lookups need intercepting;
    shopsanity needs no per-location ids).
- Decisions recorded as "user direction"; Idea 1 (frozen time, month/time-block items) is the leaning, Idea 2 parked.
- Corrections: a subagent claimed weather only re-rolls on load (wrong: `mTM_renewal_renew_time` runs every frame);
  another guessed the island is unreachable (wrong on PC).
- Mistake: one `cd` failed and a `git commit -a` ran in the outer repo; it failed (no identity), verified nothing staged.
- Nothing tested in game; all research is code reading (several subagents, key claims spot-checked).


#### 2026-10-01 (later): v1 goal design + first apworld/slot_data code

- Research added to `docs/apworld.md`: Q14 house upgrades as progressive items (Nook's offer gate is one
  condition, `ac_npc_shop_common.c:1748`; order Medium -> Basement -> Large -> Upper reuses vanilla messages),
  Q15 mail as delivery queue (mailbox 10, post office 5 town-wide; vs lost and found = one dialogue per item),
  Q16 catalog unlock (+ [`docs/catalog.md`](../research/20261012_catalog.md), `tools/catalog/not_for_sale.py`: ~450 unorderable; orderable =
  in a shop list; don't set fish/bug model bits, the journal reads them), Q17 loan amounts hardcoded in 6 ROM
  messages (patch in `mMsg_LoadMsgData`'s existing TARGET_PC block). In-game time change exists (continue
  villager "other things" menu, stores `time_delta` in the save; user confirmed the menu survives the skip).
- **v1 design** (apworld.md "v1 design", [`docs/v1_plan.md`](20261002_v1-house-loans-favors.md)): Progressive House x4, Small/Modest/Large Bell Bag
  filler (value 1:3:10, weights 30/60/10, amounts computed in fill_slot_data from placed + precollected bags),
  goal Statue (OptionSet for future multi-goal), loan checks split over 5 loans (1 each + largest remainder by
  debt share), all released on payoff; favors in order. AP Bells -> invisible account, never below 100 left on a
  loan; balance derived (received - applied), only `applied`/`favors_done` stored in a sidecar written after save.
- Code (user's repo, uncommitted): `apworld/animal_crossing/options.py` (goal, 5 loans, total_loan_checks,
  filler_bells_percent, favorsanity; "Loan Goal" group), `items.py` (AP items 0x10000-3), new `locations.py`,
  `world.py` (regions/items/rules/goal/slot_data, empty goal rejected); `apclient` `ap_slotdata.{h,cpp}` read
  goal/loans/loan_checks/favorsanity/bell_bags.
- Verified: seeds generate at default (35 locs), min (5) and max (300) options; bag totals match target within
  rounding; empty goal raises OptionError; build warning-free. NOT verified: client against a live seed; anything
  in game.
- Corrections: the starting loan (17,400) is still owed after the job/skip (loans.md said paid; fixed). Default
  check split is 1/2/2/4/6 (I first said 1/3/1/4/6). Bank account opens only after the last loan.


### 2026-10-02: v1 loan text/amounts, DLL items/checks/goal, apclient test rig

- Loan text patch (user-written, reviewed): `pc_ap_msg_patch(index, msg_data, size)` in `pc/src/pc_ap_logic.c`,
  called from `mMsg_LoadMsgData` (`m_msg_main.c_inc`) before `msg_len` is recounted; Kapp'n truncation moved in.
  Review caught: shift loop wrong direction/offset (-> memmove from end of needle), comma groups not zero-padded
  and wrong moduli, missing `len += shift`. `strstr` unusable: msg 2107 has 0x00 control-code bytes before the
  amount (checked with msg_dump); digits/comma are ASCII in the game charset.
- Loan amounts: `pc_ap_loan_amount(k)` (user) in `pc_ap_newgame.c`, intro `ac_intro_demo_move.c_inc:183`; I added
  the Nook hook in `ac_npc_shop_common.c` renew branch (basement -> 2, else `ap_loan_idx {1,3,4,-1}`, statue -> 0).
  Correction: I said the TARGET_PC intro hook needed an MWCC check; it doesn't.
- DLL: item list `std::vector<int64_t>` (user; fixed int16 truncation), clear on index 0, `Sync()` on gap/overlap;
  `ap_send_location` (user; RAM set, resend all in slot-connected handler); `ap_send_goal` (me; flag, resend on
  connect). Verified in apclientpp: LocationChecks queues when not connected and flushes on Connected;
  StatusUpdate's stored `_clientStatus` is never resent; handlers run inside poll (no threading race).
- Decided: DLL keeps no applied cursor (save reverts); one-off items later popped by glue with cursor in sidecar.
  Toasts via PrintJSON + render_json -> `ap_pop_message` (planned, [`docs/v1_plan.md`](20261002_v1-house-loans-favors.md)). Critters: progressive
  pool as an option on top of Idea 1 is feasible later.
- Tests: `tests/test_pc_ap_logic.c` (23 checks: comma numbers, replace, msg patch) + per-test `.flags` sidecar in
  run.sh; fixed run.sh for 2+ tests. New `tests/ap_rig.sh` + `tests/ap/ap_rig.c`: real DLL vs fixed yaml seed on
  port 38283 (`--disable_save`, fifo console, req_/ack_ files); 17 checks pass (connect, slot_data, start
  inventory, /send, reconnect resend, location + goal once, resent after restart). Can't observe DLL-side dedup.
- User CLAUDE.md: may suggest Haiku subagents for bulk mechanical codegen at decision points only.
- NOT verified: anything in game (text patch, loan amounts, Nook hook).


#### 2026-10-02 (later): toasts, AP settings, version display, text alignment fix

- Toasts (DLL, user started handler): PrintJSON `PrintJSONArgs` handler in `ap_archipelago.cpp` keeps ItemSend/Hint
  involving our slot (to_me/from_me, null-safe) and all Goal messages; builds its own short lines (no locations,
  screen too small): "P found their I" / "P sent I to R" / "Hint: R's I is in F's world" / "P completed their goal!".
  Color markers in `ap_archipelago.h`: `AP_TOAST_RESET "\x01"`, `_PLAYER "\x02"`, `_ITEM "\x03"`. `std::deque`
  capped at 16 (`AP_TOAST_MAX`), `ap_pop_toast`. Goal PrintJSON is one plain text node (MultiServer.py:857) so
  the name is rebuilt from `args.slot`. `/send` emits no PrintJSON (only location checks do, MultiServer.py:1163).
- Settings (`pc_settings.{h,c}`, new `[Archipelago]` section): `ap_status_always` (0 title+pause), `ap_toast_seconds`
  (10, 0 = off), `ap_toast_max` (8, 1-16). Existing settings parser already handles strings; 4 places per setting.
- Overlay (`pc_ap_overlay.c`): status split into `pc_ap_draw_status`; toasts top-left (`pc_ap_update_toasts` runs
  every frame even when hidden, SDL_GetTicks timer keeps running in pause, `pc_ap_draw_spans` colors white/green/red,
  clips at screen edge); version bottom-right on title/pause only (`pc_ap_draw_version`): green match, red "(!)"
  mismatch, white before slot_data. User confirmed toasts work in game.
- Version: `pc/CMakeLists.txt` (min 3.19) reads `world_version` from `apworld/animal_crossing/archipelago.json`
  into `PC_AP_VERSION` (CONFIGURE_DEPENDS); apworld `fill_slot_data` sends `world_version` string; DLL
  `ap_slotdata.world_version[16]`. Verified in a sandbox seed. User's "mismatch" was a seed generated before.
- Intro skip now removes the 1000 Bell QUEST bag (m_start_data_init.c:263) in `pc_ap_newgame_house` (Nook takes it
  in the normal intro; quest cond blocks dropping it on the wallet). NOT runtime-tested (needs new game).
- Apworld: SkipIntro `full` renamed `skip_all` (value 2), test yamls updated. New `ignore/ap_options.sh`
  (OptionsCreator, kivy; can't run in sandbox).
- Text/box misalignment FIXED: font ortho x scale 2/5120*65536 = 25.6 truncated to 25 by FTOFIX32 (pc_mtx.c),
  squeezing text 2.3% toward center (y 0.4%); texrect boxes bypass it. `pc_text_fix_scale` in `pc_text_draw.c`
  compensates (also affects pause menu). Measured from user screenshots: text start 89 -> 84px vs box 80.
  Wrong guesses on the way: glyph bearing; inherited viewport (tested, no effect, reverted).
- User runtime-tested OK: toasts, square grass, town fruit, train station.
- Sandbox: game renders all black under Xvfb now (0 non-black px), so visual checks need user screenshots.


#### 2026-10-02 (evening): sidecar, house derivations, loan letter, stationery, favors, tick

- Sidecar: user wrote `pc/src/pc_ap_state.c` (ini.h vendored into `pc/lib/ini`, impl in `pc_main.c`); I made the
  write atomic (tmp + remove + rename, Windows rename can't overwrite), added it to PC_SOURCES, load in
  `mCD_LoadLand` after the GCI, save at the end of `pc_save_write_gci_to` (home town only, not Card B). Path
  `card_a/ap_state.ini` via `pc_ap_state_path`. Fields now: `bells_applied`, `favors_done`, `loan_letter_pending`.
  Gap: a `.bak` GCI fallback load still gets the newest sidecar. Seed guard not needed: save root is per seed
  (`saves/ap_<seed>_<team>_<player>`; I had wrongly proposed a seed_name field, corrected).
- Derivations in `pc_ap_logic.c` (not a new pc_ap_house.c; split later if it grows): `pc_ap_my_home`,
  `pc_ap_house_stage`/`_stage_from`, `pc_ap_loans_paid`/`_from`, `pc_ap_house_offer_allowed`; user wrote
  `pc_ap_houses_received`. Home = `homes[mHS_get_arrange_idx(player_no)]`.
- `pc_ap_accepting()`: gate for ALL AP effects (user: nothing before the house). Derived from the save: house
  `ownerID == Now_Private->player_ID` (intro and skip both use mHS_set_use) and not `mEv_IsTitleDemo()` (after quit
  to title the demo runs on the real save as player 0, m_trademark.c:108). Replaced a short-lived sidecar
  `loan_started`/`has_house` flag and `pc_ap_start_loan` (call sites reverted).
- Bell Bag items renamed Bell Credit (apworld names/constants, slot_data `bell_credits`, DLL `bell_credits[]`,
  `AP_BELLCREDIT_NUM`). Old seeds lose Bells amounts.
- Letters: `pc/src/pc_ap_mail.c` `pc_ap_send_letter(body, present)` writes straight into the mailbox (copy of
  mMl_get_mail_to_player_com), header "Dear <name>," (header_back_start 5), footer "Archipelago", sender "AP"
  (8-char limit), paper from slot_data. Loan letter: `pc_ap_loan_letter_due/_update`, single sidecar field
  `loan_letter_pending` (0 none, else loan+1); waits while mailbox full and during Nook's job (Pelly only offers
  repay after it); dropped if the loan was paid first.
- Apworld option `LetterPaper` (Town Generation, default airmail, 64 papers) -> slot_data `letter_paper`.
- `ignore/tools/paper_dump/paper_dump.py`: software-rasterizes all 64 stationery designs from the ROM via the decomp
  display lists (out/NN_name.png + all.png). Handles gsSPNTriangles_5b. Images can't go in option docs (WebHost
  rich text maybe, but Nintendo assets).
- Favors: `pc_ap_favors_done` = max(sidecar, highest "Favor n" from DLL `ap_highest_checked` = server's checked
  list + sent this session) so unsaved quits never make the player redo favors (user hates redoing);
  `pc_ap_favor_done` (for the reward hook, not hooked yet), `pc_ap_send_favor_checks` (tick resend). Nook job
  errands counting as favors is fine (user). On goal the server auto-releases all locations.
- Tick: `pc_ap_tick(play)` hooked at the end of `Game_play_move` (m_play.c, TARGET_PC). Single gate
  `pc_ap_in_game`: accepting + submenu WAIT + !mDemo_CheckDemo + fb_wipe_mode NONE (user: AP only while walking
  around). Sends loan checks (0x10000+k*0x1000+j), favor checks, goal (`pc_ap_goals_done`, slot_data goal bits),
  applies Bell Credits (loan down to 100, savings only when stage 4 + loan 0, else wait; simple if/else, user
  preferred over a pure struct-returning function), loan letter. No glue toasts yet (user still deciding).
  Safe-point research in [`docs/v1_plan.md`](20261002_v1-house-loans-favors.md) (Pelly's cached loan, has_bank_account, Nook gate all need loan 0, which
  the apply never produces).
- Tests: test_pc_ap_logic 87 checks (derivations, accepting, loan letter, favors, whole tick on a fake save);
  ap_rig.sh now runs a second fresh process (phase 2) to test the server's checked list; goal moved last; rig yaml
  `skip_intro: full` was stale (now skip_all). All pass.
- NOT verified in game: sidecar save/load, tick (loan reduction, checks during play), letter in mailbox/paper/
  header layout, LetterPaper option in game. Nook offer gate still not hooked (Nook offers upgrades freely).


### 2026-10-02: AP design review + fixes (room change, sidecar backups, pc_ap_strings split)

- Design review of all AP code (DLL, glue, decomp hooks). Verdict: sound (derive from full item list +
  sidecar counters, idempotent per-tick checks, single gate, per-seed save root). Open findings moved to memory
  review TODO (C/Python ID + slot_data default duplication, release -> favors_done jump, minor ones).
- Room change: `ap_archipelago.cpp` slot_connected compares seed/team/player with the first roomplayer; on
  mismatch sets `g_ap_room_changed`, state SLOTREFUSED, reason "Seed changed, restart" (short so the status line
  fits ~80 chars at scale 0.5), returns before slot_data fill. items_received/print_json ignore while set (same
  poll batch). `ap_poll` destroys g_ap after poll() (not safe inside a handler) and re-asserts state (closing may
  run the disconnect handler). Also triggers on the title screen before Start (simpler; just restart).
- Sidecar backups: `pc_m_card.c` rotates `ap_state.ini` with `pc_save_rotate_backups` after the home GCI write;
  `pc_save_check_and_load(&backup_no)` reports the .bakN loaded, `mCD_LoadLand` loads `ap_state.ini.bakN`
  (`pc_ap_state_path(out, size, backup)`). Missing backup sidecar -> zeroed state (errs toward re-giving Bells).
  Known gap: GCI rename failure after rotation leaves the chains one step apart (rare, left).
- Split `pc/src/pc_ap_strings.c` + `pc/include/pc_ap_strings.h` (in PC_SOURCES): name_to_game, text_to_game (from
  pc_ap_mail.c), msg_patch + find_bytes/replace_msg_text/comma_number. `m_msg_main.c_inc` include swapped to
  pc_ap_strings.h (TARGET_PC block, include only). Tests split: test_pc_ap_strings (26) + test_pc_ap_logic (64).
- Verified: full build warning-free, both tests pass. NOT verified in game: room-change shutdown, backup sidecar
  load, overlay text for the new reason. Final string change not rebuilt (one literal).


### 2026-10-02: shops_always_open, Nook/favor hooks, Bell toasts, letter options

- shops_always_open (`pc_ap_qol_shops_always_open`): `mSP_ShopOpen` (`m_shop.c`) returns OPEN after the renewal
  check; on sale days only the out-of-hours PRE/END checks are skipped (bare `{}` block guarded by an ifdef'd `if`),
  PREEVENT/OPENEVENT/ENDEVENT stay vanilla (OPENEVENT drives `mSP_SetTanukiShopStatus`, forcing OPEN would cancel the
  sale). First job + renewal vanilla. Able Sisters: `aNW_check_opend` returns TRUE (`ac_needlework_shop_move.c_inc`;
  vanilla closed 2-7am; lights follow). Nook's kick-out code not found (user OK either way).
- Nook (`ac_npc_shop_common.c`): DONE_REHOUSE condition `&& pc_ap_house_offer_allowed()`; MEDIUM without basement
  forced: `aNSC_MSG_REHOUSE_BASEMENT` in start_wait1 and `aNSC_set_make_basement_info()` + SAY_HELLO_APPROACH in
  start_wait. Correction: roof colour choice IS the expansion order (`aNSC_check_roof_col_order` does
  next_size += 1), so the gate has no roof-colour side effect (I first said it did).
- Favors: `pc_ap_favor_done()` at the top of `aQMgr_actor_talk_fin_quest_reward` (runs once per completed favor;
  full pockets only sets give_reward, the later pickup `aQMgr_actor_talk_after_reward` is separate -> no double
  count; contest re-completions count, lenient). Letter contest: hook in `mQst_SendRemail` success (`m_quest.c`);
  correction: it runs when talking to the villager after the letter (only caller ac_quest_talk_init.c:1423), not on
  a day change; full mailbox retries next talk. First-job errands likely don't reach the reward hook (separate
  FIRST_JOB talk path), not verified.
- Bell toasts: `pc_ap_overlay_toast(text)` pushes straight into the overlay's on-screen list (no DLL queue; full ->
  drop oldest; respects ap_toast_seconds 0). `pc_ap_apply_bells` toasts "N Bells paid toward your loan" /
  "N Bells deposited to savings" (none when deposit 0). `pc_comma_number` now public (pc_ap_strings.h).
  test_pc_ap_logic: stubs + toast checks (69 pass).
- apworld: LetterSender (FreeText, default/empty "Archipelago", max 32 = MAIL_FOOTER_LEN, footer only; mailbox
  still "AP"), LoanLetterText (FreeText, '|' = line break -> '\n' in apworld `letter_text`, max 192, empty =
  default). Both in the "Town Generation" group after LetterPaper. slot_data `letter_sender`, `loan_letter_text`
  -> `ap_slotdata` char arrays; mail footer + loan letter body read them. Spaces around '|' kept (user: fine).
- Verified: builds warning-free, tests pass, seed generates with the new slot_data keys. NOT verified in game:
  anything above (shop hours, sale day, Able Sisters night, Nook gate/forced basement message text, favor counting,
  letter contest, toasts, custom letter text/footer width).
- User is writing the pause-screen overlay lines themselves (right-align: see `pc_ap_draw_version` pattern).


## Sources

- `docs/CHANGELOG.md` for the player-facing release notes.

- `records/research/` for the detailed game/AP research behind these changes.


---
_Compiled from the legacy notes repository during the 2026-12-11 migration. Session text preserved; links adapted._
