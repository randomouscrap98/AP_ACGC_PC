# Nintendont fork

Research for the real-hardware direction (2026-11-21): fork Nintendont to boot the patched AC ISO directly, rebrand
it, and bridge the RAM mailbox to a relay PC over the Wii's network. User boot test: the patched ISO boots in stock
Nintendont. Background and alternatives: [GameCube port, Wii homebrew](20261119_gamecube-port.md).

Source read: FIX94/Nintendont `7a183459939653cb7bcf59ab137c2758a9f9fae0` (2026-11-18, v6.510), clone in
`ignore/nintendont`. "Verified" = read in that source; "guess" = not checked.

## Architecture (verified)
- Loader (PPC DOL, libogc, GRRLIB menu) `loader/source/main.c`: writes NIN_CFG to MEM2 `0x93004000`
  (`loader/source/global.c:57`, `DCStoreRange` main.c:1237), unzips the embedded kernel to `0x92F00000`, reloads a
  patched IOS58 (main.c:688-715).
- Kernel (ARM on Starlet, replaces IOS) `kernel/main.c`: config at physical `0x13004000` (`kernel/Config.h:50`),
  fallback `/nincfg.bin` (`kernel/Config.c:20-37`); waits for `RESET_STATUS=0x0DEA` (main.c:124-140).
- PPC code patched into the game: `codehandler/` (Gecko), `loader/source/ppc/IOSInterface` (BBA socket side),
  PADReadGC, multidol, resetstub; copied into MEM1 at patch time (`kernel/Patch.c:3941-3965`).
- Config struct `common/include/CommonConfig.h` (`NIN_CFG_VERSION` 0xB, magic `0x01070CF6`).
- Toolchain pinned (README "Compiling"): devkitARM r53-1, devkitPPC r35-2, libOGC 1.8.23-1; newer = warnings and a
  crash on return to the menu. `make` at the top. Docker with those versions: guess, untried.

## Autoboot (verified)
- argv[1] = binary NIN_CFG with `NIN_CFG_AUTO_BOOT` + `GamePath` (no device prefix, e.g. `/games/AC/game.iso`;
  `NIN_CFG_USB` picks USB, else SD) skips all menus (main.c:571-582, 251, 832). WiiFlow / USB Loader GX use this.
- meta.xml `<arguments>`: unusable (binary struct; `updateMetaXml()` main.c:133-208 rewrites meta.xml each launch).
- No-code: `/nincfg.bin` with AUTO_BOOT shows a short "B: Cancel Autoboot" then boots (main.c:795-828); shared with
  any stock Nintendont on the device.
- Fork: build the cfg in `main()` and take the argsboot path.

## Branding (verified)
- Name/author `common/include/Metadata.h` (generated meta.xml), version `common/include/NintendontVersion.h`
  (`$$Version:` string read by loaders, main.c:126); HBC `nintendont/meta.xml`, `nintendont/icon.png`.
- `/apps/Nintendont/` fallback when argv[0] is empty (main.c:140-145, `titles.c:95`, `md5_db.c:56`,
  `update.c:181,245`); `update.c` downloads FIX94 releases: disable in a fork.
- Kernel paths `/nincfg.bin`, `/ndebug.log`, `/saves/` (memory cards); nothing checks the app name.

## Kernel networking (verified unless marked)
- `kernel/sock.c` proxies the patched game SO library (only MKDD, Kirby Air Ride, 1080, PSO, Homeland;
  `Patch.c:1841-1849`): requests in a shared buffer at `0x130E0000` -> `IOS_IoctlAsync` on `/dev/net/ip/top`,
  `/dev/net/kd/request`; thread `SOCKAlarm` (1 KB stack, prio 0x78) collects results.
- `SOCKInit()` always runs (main.c:260): 128 KB heap at `0x13040000`, opens both devices; polling only with
  `bbaEmuWanted` (main.c:448). Interface bring-up comes from the game (`nwc_startup` KD ioctl 6, `so_startinterface`
  0x1F; sock.c:469-477); loader sets the network profile only with `NIN_CFG_BBA_EMU` (main.c:1580).
- Main loop: busy loop, `udelay(20)`, timers ~8 ms (interrupts) and 240 Hz (pads) (main.c:334-460).
- Memory: code 0x60000 at `0x12F00000`, data 0x80000, stacks 64 KB (`kernel/kernel.ld:26-28`); failed `malloc`
  calls `Shutdown()` (`alloc.c`): small fixed buffers only.
- Guess: a server = own `thread_create` thread (syscalls.h:5) doing blocking `IOS_Ioctl` startup / socket / bind /
  listen / accept / recv / send (ioctl numbers in `sock.h`); blocked thread costs no CPU. IOS58 listen sequence unchecked.

## MEM1 access and caches
- Kernel uses physical addresses (`P2C(x)=x&0x7FFFFFFF`, `global.h:167`), syncs its own side with
  `sync_before_read` / `sync_after_write`. Broadway's cache is not coherent with Starlet: the IOSInterface stub does
  explicit `dcbi`/`dcbf` (`loader/source/ppc/IOSInterface/source/cache.c:21-44`). (verified)
- So (inference): the game must `DCFlushRange` after writing mailbox parts and `DCInvalidateRange` before reading
  them, with counts/heads flushed after their entries. Dolphin doesn't model this, so only testable on hardware.

## Reusable debug features (verified)
- Gecko codehandler readmem/writemem over USB Gecko EXI only (`codehandler/codehandler.s:75,630`); GCT cheats;
  kernel log `dbgprintf` -> `/ndebug.log` (`kernel/vsprintf.c:300-319`). No network debug/memdump to reuse.

## Licence (verified)
- GPLv2 only (`kernel/main.c:9`, `loader/source/main.c:9`, `resetstub/COPYING`); no top-level LICENSE. A distributed
  fork ships/offers full source + licence text and says it's modified; the relay/client talk TCP and stay separate
  works (inference, not legal advice).

## Client side (verified in our code)
- `gc_client.py` RAM access is the `DolphinRAM` class (hook / unhook / read / write, `gc_client.py:54`); a TCP
  backend can sit beside it. The mailbox search reads all 24 MB of MEM1 (`gc_client.py:85`): too slow over Wi-Fi,
  needs a shortcut.

## Decisions (user, 2026-11-21)
- Fork lives in this repo as `nintendont/` (GPLv2 folder, copied at the pinned SHA; user commits). No Nintendont code
  in the game or DLL.
- Name "Animal Crossing AP"; user makes the HBC icon (128x48 PNG) and menu background (640x480). Updater removed.
- Hardcoded settings: memory card emulation on (251 blocks), widescreen off, native controllers, cheats/debug off.
- One loader screen: big Wii IP + client connection status on top, ISO picker underneath only if the saved ISO
  path is missing; boots only when both are satisfied. Waits forever (no offline boot).
- Per-seed card: the kernel loads the card file once at start (`kernel/EXI.c:146`, name `kernel/GCNCard.c:94`), so
  the loader gets seed/team/slot from the client during the wait and sets `/saves/ap_<seed>_<slot>.raw` in the config.
- After boot the client reconnects to a kernel TCP server (find mailbox / read / write, MEM1 only); `gc_client.py`
  gets `NintendontRAM`. Game mailbox code adds cache flush/invalidate (hardware-only test).
- Milestones: 1 copy + container toolchain + clean build; 2 rebrand + picker/autoboot + hardcoded cfg; 3 wait screen +
  seed handshake + card name; 4 kernel server + client backend; 5 game cache flushes.
- Risk to check on hardware: AC's NES games save to the card too; emulated 251-block card should have room (guess).

## Milestone 1: in repo + build (2026-11-21)
- `nintendont/` = `git archive` of the pinned SHA + `COPYING` (GPLv2, from resetstub) + `FORK.md`.
- `Dockerfile.nintendont` (Debian 12, make/zip): devkitARM r53-1, devkitPPC r35-1 (r35-2 is Windows-only in the
  archive), devkitppc-rules 1.0.1-1 (wii_rules; split from devkitPPC in 2019), libogc 1.8.23-1, gamecube-tools 1.0.3,
  general-tools 1.2.0 from https://wii.leseratte10.de/devkitPro (third-party archive: if it vanishes, the tarballs are
  in `ignore/out/devkitpro/pkgs`, reproducible only while the archive or README's mediafire lives), sha256-pinned.
  Docker Hub devkitpro images skip 2019-02..2020-07, so none matches.
- `build_nintendont.sh` builds out of tree (copy to build/nintendont/src; upstream rewrites tracked loader.dol /
  kernel.zip in place), serial make; `build_podman.sh --nintendont`. Verified in Claude's chroot: clean + no-op
  incremental. Stock (unbranded) output, not run on a Wii.
- Parity check vs the user's `build_podman.sh --nintendont` (2026-11-21): kernel.bin identical except 2 bytes of
  `__TIME__`; objects differ only in debug-info source paths; loader.dol differs only by the embedded kernel.zip
  (Python shim deflate vs Info-ZIP, 32 bytes) and, relinked with the user's kernel.zip, only by the `__TIME__` bytes
  of the menu "Built" line. So Claude's chroot builds are functionally the same; hardware tests use the user's build.

- Clean-checkout check (2026-11-21): our root `.gitignore` (`*.exe`, `*.dol`) had kept 6 upstream files out of git
  (Windows tools zip/bin2h/NinPattern/controller_ini_to_array .exe, prebuilt `loader/loader.dol`, `HID_Test.dol`). None
  is used on Linux (Makefiles pick the .exe only with `OS=Windows_NT`); a `git archive HEAD` export builds the same
  app. Deleted from the tree (user OK), listed in `nintendont/FORK.md`. Line endings: root `* text=auto` stores LF;
  the working copy kept upstream's CRLF (git add warnings) until the 144 files were rewritten from the index.
  Upstream diffs need `--ignore-cr-at-eol`.

## Milestone 2: rebrand + autoboot + fixed settings (2026-11-21, built, not run on a Wii)
Changes in `nintendont/` are marked `// AP:`.
- Name "Animal Crossing AP": `common/include/Metadata.h` (generated meta.xml), `nintendont/meta.xml`, menu header
  (`PrintInfo`), app dir fallback `/apps/AnimalCrossingAP/` (main.c, titles.c, md5_db.c). Version string kept 6.510.
- Updater: X in Settings removed (update.c still linked, unreachable). Settings menu: B no longer opens it.
- Own config file `/acap_cfg.bin` (`AP_CFG_PATH`, loader/include/global.h) on the boot device; the game-device copy
  of nincfg.bin is no longer written (kernel reads it only without the in-memory config). Stock Nintendont's
  `/nincfg.bin` is untouched.
- `ApFixedSettings` (main.c): keeps only NIN_CFG_USB + AUTO_BOOT; MEMCARDEMU + SKIP_IPL on; everything else off
  (cheats, debugger, widescreen, force progressive, OSReport/log/LED, multi card, native SI, BBA, hybrid EXI, arcade,
  CC rumble, remove read-speed limit); video/language auto; 4 pads; 251 blocks. NATIVE_SI off on purpose (= GC ports
  plus Classic / Wii U Pro / gamepad controllers; on would allow GC ports only).
- Autoboot: saved path exists (`ApSavedGameExists`) -> upstream "hold B" window ("B: Pick another game") then boot;
  else the stock picker (SD/USB, then game list). After picking, the config is always saved.
- Not done: argv boot from other loaders still honours the passed config (no fixed settings).
- User hardware test 2026-11-21: milestone 2 works on a real Wii.
- Decision: milestone 3 drops the hold-B window (the wait screen waits for the client anyway); the wait screen gets a
  "change game" button instead, which opens the picker even when the saved ISO exists.

## Milestone 3: start screen + per-seed card (2026-11-21, built, not run on a Wii)
- `loader/source/ap_wait.c` (`ApWaitScreen`), called from main.c instead of the picker / hold-B window (argv boots
  from other loaders keep the upstream path). libogc `net_init_async` (the old updater used `net_init` at the same
  stage), then a non-blocking TCP listener on port 38290 (`AP_WAIT_PORT`). Screen: address in a 40 px font, client
  status, game path or "press A", "starts when both are ready"; A = stock picker, Start/Home = exit. Network shut
  down (`net_deinit`) before boot.
- Handshake (text lines): Wii `ACAP 1`; client `CARD <name>` (1-40 of A-Z a-z 0-9 _ -); Wii `OK` / `ERR ...`, then
  closes. A later connection replaces the name. Silent clients dropped after 10 s. Test:
  `python3 ignore/claude/tools/wii_card.py <wii-ip> [name]`.
- Card name travels in `NIN_CFG.CheatPath` (`NIN_CFG_AP_CARD`, CommonConfig.h; cheats always off), cleared at the
  start of each boot. Loader creates `/saves/<name>.raw` (buffers enlarged); kernel `GCNCard_Load` slot A uses the same
  name (`filename` 0x20 -> 0x40). Struct layout unchanged.
- Client side: see milestone 4a.

- Bug (fixed 2026-11-21): libogc's `net_accept` returns -EINVAL when addr is NULL (seen in libogc.a
  disassembly), so the start screen never accepted the handshake; a sockaddr buffer is passed now.

## Milestone 4a: discovery + client handshake (2026-11-21, built, not run on a Wii)
- One client (user): `gc_client.py` keeps Dolphin and gets the Wii side in `apworld/animal_crossing/gc_wii.py`.
- UDP discovery on the same port 38290 (user picked it over typing the address): the client sends `ACAP?` every
  2 s to 255.255.255.255 + each local x.y.z.255 (/24 guess; limited broadcast leaves through one adapter on Windows)
  + the `/wii <address>` one (saved as `wii_address` in `animal_crossing_gc_settings.json`); the start screen
  (`ApUdpPoll`, non-blocking, up to 4 packets a frame) answers the sender `ACAP 1 <game 0/1> <card or ->`. The
  client asks, the Wii answers, so the PC never listens (no firewall prompt; Windows lets replies in, guess).
  Probing only while no Dolphin mailbox is connected.
- `wii_task` / `ACGCContext.wii_step`: picks the saved address, else the Wii talked to before, else the first
  answer ("several Wiis" warned once per set); once the AP slot is known sends `CARD ap_<seed>_<team>_<slot>`
  (`gc_wii.card_name`, max 40, odd characters `_`) over the milestone 3 TCP handshake when the Wii's card differs;
  status lines in `/wii`. After boot the client can't reach the game yet (milestone 4b: kernel server).
- Test: `tests/gc/wii_check.py` (fake Wii in Python on 127.0.0.1:38293).

- Hardware findings (2026-11-21, kernel server): `/dev/net/kd/request` can't be opened a second time (-10; sock.c
  holds it), but the network stays up after the loader (IP right away). The server listened and accepted, but the
  first receive into a kernel-stack buffer never returned: IPC buffers must come from sock.c's `soHeap` (0x13040000
  region; the net module can't reach the kernel's own .bss/stack). Fixed by allocating all of them there.

- Kernel server, final hardware findings (2026-11-22, working: client stays connected, reads ~44 ms median):
  - Thread stack: IOS thread_create wants the stack TOP; passing the array start let the thread overwrite kernel
    data below it (garbage socket params -5/-28, a freeze, "flaky" runs). Now do_thread_create(top) like
    kernel.ld's stacks. (sock.c makes the same mistake for its own idle thread.)
  - Buffers: static kernel memory is fine (the soHeap detour came from the stack bug). Flush before IOS calls;
    never invalidate after: the net module copies received data in through the same ARM cache.
  - Partial receives / sends continued at unaligned addresses desynced the stream: receive into an aligned
    scratch, move unsent bytes to the buffer start.
  - Replies in one send (two small sends: ~2 s per request). Priority 0x70 (below main 0x50 replies stalled once
    the game ran); the mailbox search pauses every 32 KB.
  - IOS58 is reloaded before the start screen, so the loader's network is the game's: no net_deinit at boot;
    /dev/net/kd/request is held by sock.c (borrowed via SOCKGetNwcFd); always run NWC + SO startup.
  - Remote control: kernel `Q` sets "APQX" at 0x930031C0 (free line, mem_map.txt), PADReadGC takes its Home exit
    -> HBC in ~10 s. Start screen: `EXIT`, `LOG` (last session's /acap_kernel.log). Unattended rounds:
    tools/wiiload.py -> wii_card.py -> client -> wii_ram.py quit.

## Milestone 4b + 5: kernel RAM server, uncached mailbox (2026-11-21, built, not run on a Wii)
- Kernel `kernel/ap_server.c` (thread prio 0x48, below the main loop's 0x50: the main loop sleeps every pass, so
  a long search never holds up timers / pads; static buffers, no heap). Brings the network up itself (own fds:
  kd ioctl 6 NWC startup with -29 retry, top 0x1F startup, poll 0x10 gethostid up to 60 s; unverified sequence,
  modelled on libogc's net_init), TCP 38291, one client at a time. Requests 12 bytes BE (cmd, a, b): `P` ping
  (magic + version 1), `F` find "ACAPMBOX" from address a (client re-asks past false matches), `R`/`W` up to 4 KB
  in MEM1 (0x80/0xC0/physical), `L` log ring.
- Log: 4 KB ring in the kernel; written whole to `/acap_kernel.log` (game drive) from the main loop only
  (`ApLogFlushDue`/`ApLogFlush` branch beside the card save: the card emulation uses FatFS there), milestone
  lines at once, others within 10 s.
- Game (milestone 5): `gc_ap_mbox` is now a macro for the uncached mirror of `gc_ap_mbox_mem` (in foresta.rel's
  bss); one DCFlushRange before first use. Hot data copied to cached memory: slot_data (once, like the DLL) and the
  received items (append-only sync per frame); `ap_location_checked` no longer re-syncs per call (uncached read).
  Dolphin can't time cache effects, so the cost isn't measurable here (estimate: header fields + new entries per
  frame). gc_ap_e2e PASS.
- Client: `gc_wii.NintendontRAM` (blocking; `find_magic`, `log`); `game_sync_task` replaces dolphin_sync_task
  (alias kept): Dolphin first, else the Wii's server at the found / `/wii` / last-carded address (`wii_last` in
  the settings json); sync + mailbox calls run in `asyncio.to_thread`, coroutines via `run_soon`. wii_check adds a
  fake kernel. Tools: `tools/wii_ram.py IP [log]`, `tools/wiiload.py IP [dol]` (HBC network load, port 4299).
 Hardware unknowns: IOS delivering
  broadcasts to a bound UDP socket, `net_recvfrom` filling the sender, `net_sendto` with `sin_len` 8 (libogc
  quirk, guess).

## Disc image upload, `/wii_iso` (2026-11-23, built, not run on a Wii)
- Debug feature (user): client `/wii_iso <path>` (`gc_wii.send_iso`, address = saved / found / last like CARD) or
  `tools/wii_iso.py IP PATH`. Start screen protocol: `ISO <size>\n` + raw bytes -> `OK` / `ERR <reason>`.
- Loader writes `/games/ACAP_UPLOAD/game.iso` (directly: the first hardware run failed `f_rename` .tmp -> .iso,
  code unknown, and nothing else in the loader ever renamed; file ERRs now carry the FRESULT; a failed upload deletes
  the file) on FatFS's default drive (= where `/acap_cfg.bin` goes, SD if
  mounted), size check only (no hash), `FlushDevices()` before `OK` (f_close doesn't flush Nintendont's disk cache).
  That image is this boot's game; `ApKeepSavedGame` puts the game chosen before the first upload (saved or A-picked)
  back into the `/acap_cfg.bin` copy. Previous upload overwritten, no cleanup. Card / `/saves` follow the game device,
  so an SD upload with a USB-saved game uses SD's card for that boot.
- libogc `net_recv` copies through a 64 KB net heap: receives are 16 KB (a 256 KB recv just fails); 256 KB per
  `f_write`. Screen: "Receiving x / y MB", then "Uploaded .. MB in .. s (.. MB/s)" for ~4.5 s before boot.
  Stall limit 60 s. Hardware unknown: Wi-Fi throughput (patched ISO = 28 MB).
- First hardware run (2026-11-24, user's flaky Wi-Fi): full 26.6 MB arrived, then "cannot rename". During the upload
  the start screen answered UDP probes 20/20 but in 110-730 ms (card writes stall the loop); the client waited 0.5 s
  per round, so it printed "Lost the Wii". Client now collects answers over the whole 2 s, says lost after 3 silent
  rounds, and skips wii_step during an upload; a reset mid-upload says the reason is on the Wii's screen.
- Root cause of "cannot rename" and then "write error (1)" (2026-11-24, found by Claude driving the Wii): the
  loader's `disk_ioctl` (loader/source/diskio.c) didn't handle `CTRL_SYNC`, so every `f_sync` / `f_close` /
  `f_rename` returned FR_DISK_ERR after writing everything (stock code never checks `f_close`). Fixed: CTRL_SYNC
  flushes the loader's disk cache (`_FAT_cache_flush`), which replaces the manual `FlushDevices()`.
- Speed (same run, 26.6 MB patched ISO): 248.8 s = 0.11 MB/s, card writes 16.8 s of it (the Wii now answers
  `OK card writes <ms> ms`). So the network side is the limit, not the SD card / read-before-write disk cache.
  Guess, unmeasured: the per-frame receive loop + IOS TCP window over ~100+ ms latency, or the guest Wi-Fi's legacy
  b rates. Baseline to compare: HBC wiiload speed on the same link.
- wiiload.py timeout 10 -> 60 s (a send stalled once on the flaky link).

---
_Migrated from the legacy notes repository (research/nintendont_fork.md; first committed 2026-11-21). Original content preserved; links and paths adapted to this records layout._
