# GameCube / Dolphin version (feasibility)

Someone asked whether our AP changes could be applied to the real decomp to make a build that runs in Dolphin,
on a Wii with Nintendont, or on a modded GameCube. This page covers how hard that is and what shape it would take.
Researched 2026-11-19 with grep counts over this repo plus general knowledge of other AP GameCube games. Nothing
was built or tried, and every effort estimate is a guess.

## User goal (if it happens)
- Use the **same apworld and yamls** as the PC port: same item and location ids, same slot_data, no separate GC apworld.
- Ship an **ISO patch** (or something like Riivolution) alongside the PC port downloads as an extra option.

## Measured (2026-11-19)
- About 18k `TARGET_PC` sites in 2,874 files under `src/` and `include/`. Almost all are port plumbing (endianness,
  pointers, GX) that the real decomp doesn't need.
- AP and feature hooks into the glue (`pc_ap_*`, `pc_outdoor_ftr_*`, `pc_planting_*`, `pc_map_divination_*`):
  **322 call sites in 89 files**. This is what would be re-applied under a new define (for example `AP_GC`).
- `pc/src/pc_ap_*.c` is about 7.9k lines over 38 files, mostly plain C over game structs. Only 1 file uses `fopen`
  and 2 use SDL, but 20 include the DLL headers (`ap_archipelago.h`, `ap_slotdata.h`, ...).
- `apclient/` outside `lib/` is about 2.5k lines. On GC this would be replaced, not ported.

## Shape (copy the other AP GameCube games)
Wind Waker, Twilight Princess, Metroid Prime and Luigi's Mansion AP all split the work this way:
- **In the game:** a patched DOL/REL built from the decomp with our logic compiled in. It talks through a fixed RAM
  "mailbox" with these parts: incoming item queue + index, sent-location bits, a binary slot_data block, goal flag,
  connection status byte.
- **On the PC:** a Python client does the websocket/JSON/TLS work and copies data in and out of the mailbox through
  Dolphin's memory API (the `dolphin_memory_engine` package). It can ship **inside the apworld** as a launcher
  component, which fits the "same apworld" goal.
- Our existing boundary maps onto this cleanly: the DLL's C headers become mailbox reads and writes on GC.
  `ap_slotdata.h` is already a plain C struct, so the PC client can parse the JSON slot_data and write a packed,
  big-endian copy of it.

## Same apworld + yamls
- Ids and slot_data are unchanged, so the server sees no difference. The apworld doesn't need to know which client
  connects.
- Options the GC build can't support get forced off or ignored on the game side, the same way offline mode handles
  AP-only options (`ap_start_offline`). A seed that needs something the GC build lacks could be refused with a reason,
  like the `slot_data_version` check.
- Settings that live in `settings.ini` / `ap_settings.ini` on PC (QoL toggles, odds) would use slot_data defaults or
  fixed values, unless a small in-game settings page is ported.

## Shipping the patch
- It can't contain Nintendo code, so it would be a **binary diff** of the rebuilt `static.dol` / `foresta.rel` against
  the originals, applied to the user's own ISO. Precedent: AP's `APProcedurePatch` / delta patches, and the TWW
  randomizer's "build ISO from your ISO". We already have a disc library in `ignore/claude/tools/gc_disc.py`.
- The patch depends on the release, not the seed, so it can be a fixed release asset next to the PC zips. No
  per-seed patch generation is needed.
- **Riivolution only patches Wii discs** (as far as I know), and Nintendont doesn't use it, so it doesn't fit a GC
  game. Gecko codes are too small for this much code. A patched ISO is the realistic format, and Dolphin and
  Nintendont both load one.
- It needs the same ISO revision the decomp targets. Check which one before promising anything.
- **Built 2026-11-20** (user: full ISO but small, deltas inside the apworld, USA only):
  `apworld/animal_crossing/gc_patch.py`. Release step (`generate_release.sh`, repo root): GC build, then
  `gc_patch.py make` writes `main.dol.bsdiff4` (22 KB) + `foresta.rel.szs.bsdiff4` (1.7 MB) + `manifest.json`
  (version, source/target sha1 per file) into `apworld/animal_crossing/data/gc/` (gitignored), which "Build APWorlds"
  zips in. Player: launcher "Animal Crossing GameCube Patcher" (TOOL) -> open dialog (disc) -> save dialog ->
  messagebox; with args (`aplite.sh "Animal Crossing GameCube Patcher" IN [OUT.iso]`, no OUT = "Animal Crossing AP <ver>.iso"
  next to IN) it patches on the command line, exit 1 + message on error (`run_cli`); standalone CLI `gc_patch.py patch IN OUT.iso`
  (and the release step `make`). Uses AP's `bsdiff4` (core requirement), no other deps.
  - Input: ISO (full / trimmed / NKit: only header, apploader, DOL, FST and files are read) or CISO; GAFE01 rev 0
    checked; RVZ / WIA / GCZ get "convert to ISO in Dolphin" (dolphin-tool can't convert *CISO* to ISO: inaccurate
    data size, so CISO stays a direct input). NKit not tried (may fail the boot-area check).
  - Checks (user: "patched and it doesn't boot" will be the common report): manifest `disc` = sha1 of the boot area
    (FST fields 0x424-0x42F zeroed), main.dol and all 10 files; every mismatch is named ("audiorom.img differs: bad or
    modified dump"); already-patched gets its own message; patched files' sha1; then `verify()` reads the written ISO
    back (cut short / wrong file -> "written wrong; disk full or antivirus?"). Whole patch incl. checks 0.18 s.
    Tested each case (flipped audiorom byte in input and output, truncated output, trimmed vanilla input).
  - Output: rebuilt ISO, boot area copied (to the DOL at 0x1E000), then DOL, FST, files in disc order, all 0x8000
    aligned; FST offsets/sizes + boot.bin 0x424-0x42F rewritten. 28 MB (vanilla files sit at ~1.37 GB of a 1.46 GB
    disc). `dolphin-tool verify`: only "unusual size" (low), like any trimmed dump.
  - Tested: CISO and full-ISO inputs give byte-identical output; extracted output = build files, other files = vanilla;
    patcher runs from a zipped package (pkgutil); component registers in the AP checkout; the patched ISO boots to
    the title in Dolphin 2603a (`scripts/gc/gc_boot_check.py`).
    Not tried: Nintendont / Swiss on real hardware with the trimmed ISO, the launcher GUI dialogs.

## What carries over vs. not
- **Carries over** (game-side C): slot_data effects, sanity checks (Treesanity, Shellsanity, Catalogsanity,
  Museumsanity, favors, Timesanity), QoL hooks, goals, mailed items, Bell credits. The pause AP pages carry over too
  if they draw only through the game's font and graphics (not verified).
- **Rewrite:** the sidecar and ini files (per-seed save dirs, banked favors, Global Storage, outdoor furniture list).
  These need room in the memory card save or a second card file. GC has no filesystem.
- **Drop:** ImGui text client (the PC client and AP text client take over), renderers, screenshots, crash handler,
  keybindings, window/Linux code, automated tests.
- **Port fixes AP depends on** (strict quest expiry, Nook renovation under Timesanity, insect list, ...) have to come
  along as real decomp patches, behind `BUGFIXES` or the new define.

## Hard parts
1. **Memory:** GC has 24 MB and AC's heaps are tight. Extra code grows `foresta.rel` and shrinks the arena. Nobody
   knows yet whether everything fits; a feature subset may be required.
2. **Endianness:** pc code may assume little-endian (sidecar parsing, `pc_save_bswap.c` callers, anything that reads
   save bytes). Each spot needs auditing on PPC.
3. **Compiler:** the code would build with MWCC (C89-ish, stricter), or with GCC as a non-matching object linked into
   the REL. Either way the build no longer matches, which the decomp tooling allows.
4. **Two targets:** every future AP feature would need a GC check (memory, save space, no file IO). This ongoing cost
   is larger than the one-time port.

## Real hardware
- **Dolphin:** realistic through the memory-API bridge.
- **Vanilla A/B check (2026-11-29):** the AP ISO keeps disc id `GAFE01`, so vanilla and AP share Dolphin's memory
  card: boot the vanilla ISO on the AP town (back up the card, don't save) to tell our bugs from vanilla/Dolphin.
  Found the GC stereo swap this way ([port_bugs](../../docs/port_bugs.md)).
- **Nintendont on a Wii:** I don't know of a way for a PC to read or write game RAM, and its BBA support is uncertain
  (guess). Would need research, possibly a custom Nintendont build.
- **Modded GameCube with a BBA:** the game would need its own TCP/IP stack inside the Nintendo SDK environment, and
  TLS is impractical. Realistically that means a relay PC on the LAN plus a custom protocol. Lots of work for a small
  audience.
- **Out of scope** unless someone else owns the networking. The mailbox design leaves it open: anything that can move
  the mailbox bytes can serve as the bridge.

### Wii homebrew (preferred direction, user 2026-11-21)
Discussion only, nothing tried; costs are guesses.
- **B'. Nintendont fork + mailbox bridge (preferred, user idea 2026-11-21):** keep Nintendont whole (its loader, ARM
  kernel and game patching are what run the GC game in Wii mode); add one kernel task that finds the mailbox by its
  magic and syncs it over TCP with a relay PC. Same patched ISO as Dolphin, no SDK port; `gc_client.py` gets a second
  backend (TCP to the Wii instead of Dolphin memory), client logic unchanged.
  - Main risk mostly answered: Nintendont's BBA emulation already does networking from the kernel during gameplay
    over the Wii's stock networking, Wi-Fi or USB LAN, network profile selectable
    ([BBA_Readme](https://github.com/FIX94/Nintendont/blob/master/BBA_Readme.md); `kernel/Patch.c` includes `sock.h`;
    [issue #144](https://github.com/FIX94/Nintendont/issues/144)). `kernel/sock.c` not read yet.
  - New on real hardware: **cache coherence**. Dolphin doesn't model the PPC cache; ARM writes to MEM1 can be hidden by
    stale cache lines and game writes may sit in cache. Game side needs `DCInvalidateRange` before reading and
    `DCFlushRange` after writing the mailbox (cheap, can't be tested in Dolphin).
  - Starlet load: FIX94 says BBA emulation strains it
    ([gc-forever](https://www.gc-forever.com/forums/viewtopic.php?t=3040&start=75)); our traffic is tiny and can be
    throttled (guess).
  - Cost: GPL fork, devkitARM + devkitPPC toolchain, tracking upstream fixes.
- **A. Wii-mode build (fallback):** Broadway runs Gekko code; what changes is the SDK layer (OS, DVD, EXI, pads, AI/DSP,
  VI, MEM2 map). The decomp links Nintendo's GC SDK statically; swap that layer for devkitPPC / libogc (Wii), the same
  kind of job as the PC port's `pc_*` layer. Gain: Wi-Fi sockets through IOS, so the game talks to the network itself.
  Ships as a homebrew `.dol` (Homebrew Channel) reading assets from the user's disc / ISO. Mailbox + logic modules
  carry over unchanged.
  - First cut: plain TCP to a **relay PC** running the normal client (the relay replaces Dolphin's memory access).
  - Later: in-game AP client (WebSocket + JSON, probably TLS for archipelago.gg; whether plain `ws://` is accepted is
    unchecked).
- **vs. GC + ETH2GC (Swiss):** game drives the adapter, relay PC on the LAN. Guess, unchecked: ETH2GC uses a W5500
  (hardware TCP), so only an EXI/SPI driver. Smaller audience than Wii.
- Step 0 for any of these: boot the patched ISO in Nintendont / Swiss (plan.md packaging item).

## Effort (guesses)
1. **Probe (1-2 weeks):** upstream decomp built non-matching with one `pc_ap`-style module + mailbox. A Python client
   in Dolphin sends one location and receives one item. Measure the free arena. This answers "possible?".
2. **Logic modules (weeks to months):** mostly memory and memory-card storage work, plus the endian audit.
3. **Release packaging:** diff patcher + apworld launcher component + docs.
4. **Real hardware:** open-ended.

## Probe log
### 2026-11-19: step 1 (build) and step 5 (Dolphin + DME), Claude's sandbox
**ROM:** `sys/main.dol` and the decompressed `foresta.rel.szs` from the user's CISO match `config/GAFE01_00`
(sha1 2AE8F56E... / C59D278A...). Extracted with `gc_disc.py` into `orig/GAFE01_00/` (gitignored).
`configure.py` downloads dtk / MWCC / wibo / binutils fine. `--build-dir` is broken (the assets include path is
hardcoded to `build/GAFE01_00/bin/assets`), so the build goes to `build/GAFE01_00` (next to `build/windows32`; no overlap).

**The fork's source does not build with MWCC.** `ninja -k 0`: 88 units fail to compile. 71 of them already fail on
the fork's first commit (5fb5dee9 = the upstream PC port snapshot, built from `git archive` in `ignore/out/gc_base`),
so upstream broke MWCC long before us. 17 are ours (effect / fbdemo / calendar / notice files, `f_furniture.c`, `ja_calc.c`).
Causes (first errors; counts inflated by cascades):

- `nullptr` (~970 errors, most JSystem / jaudio units): `include/types.h` defines it only for C; MWCC's C++ has none.
- `#include <stdbool.h>` (jaudio): MWCC has no such header.
- With both simulated (`-d nullptr=0`, a stdbool shim dir) **29 units still fail**: C99 declarations after statements
  (our dt / effect code), designated initializers (`ef_effect_control.c`), non-constant aggregate initializers
  (`sys_matrix.c`, `ef_hanabi_dummy.c`), `PC_DIAG` used outside `TARGET_PC` (`game.c`, `m_play.c`), UTF-8 bytes that
  aren't Shift-JIS (`m_play.c`, `emu64.c`, jaudio threads, Famicom), `sinf` (`ja_calc.c`), a C++ cast in
  `jsyswrapper.cpp`, `ks_nes_core.cpp` (an "illegal function definition" cascade). List:
  `ks_nes_core.cpp famicom.cpp ef_effect_control ef_hanabi_dummy ef_dust m_notice_ovl m_calendar_ovl ef_hirameki_den
  ac_field_draw m_fbdemo_fade ef_flash m_fbdemo_wipe1 m_fbdemo_triforce sys_matrix graph f_furniture ef_clacker
  ac_airplane ef_reset_hole ef_yukihane ja_calc m_play jsyswrapper game emu64 neosthread dvdthread dspbuf aictrl`.

**Linking the original object for broken units is not a way around it.** Tried with
`gc_configure.py` (NonMatching units -> dtk links the split original object):
- Single jaudio units: ~100 undefined symbols (original objects use C++-mangled names, our source C linkage or the
  reverse). Whole libraries (jaudio_NES/, JSystem/, Famicom/) as originals: `static.dol` links.
- `foresta.rel`: `powf` missing. Upstream's delta-time work (Cuyler36, 8235fe06) put `DTCONV_GRAPH` =
  `powf(v, graph->dt_num_60fps_frames)` into shared game code; GC MSL has no `powf` (and no `pow` in the DOL).
- Worse: the same work **appended fields to `GRAPH`** (`dt_num_60fps_frames` at 0x370). `graph.c` is one of the broken
  units; its original object allocates the old GRAPH, and recompiled code would read past it. So fallback is only
  safe for units whose structs didn't change, and that isn't checkable unit by unit.
- Conclusion: the GC build needs the fork's `src/` MWCC-clean again (decomp edits, ask first). Mechanical, not
  risky for PC (syntax only), but it touches ~30 decomp files plus `types.h`, plus `PC_DIAG` / `powf` / `sinf`
  shims for GC.

**Dolphin + DME in the sandbox: works** with the apk `dolphin-emu-nogui` (2603a; flatpak install was refused by the
permission classifier, so nothing tested against the flatpak 2606a the user plays). Vanilla CISO boots headless
(JIT64, Null video, no audio), DME reads MEM1 (`GAFE01`, ArenaHi 0x817FFEE0). Three sandbox-only quirks, all handled in
`dolphin_run.py` / `dolphin_setup.sh`:
1. `/dev/shm` is 62.5 MB, Dolphin's arena 67,371,008 bytes (strace: `ftruncate` on the shm fd) -> SIGBUS in the third
   mapping. `LD_PRELOAD` `shm_shim.c` moves `shm_open` to `/tmp/shm_shim`.
2. DME only accepts `/dev/shm/dolphin-emu*` mappings (`LinuxDolphinProcess.cpp:41`): local patch
   `dme_shm_shim.patch`. Process name: `DME_DOLPHIN_PROCESS_NAME=dolphin-emu-nog`
   (comm is cut to 15 chars; DME only knows `dolphin-emu`, `-qt2`, `-wx` by default; players on nogui would need it too).
3. yama `ptrace_scope` 1: `process_vm_readv` EPERM unless the reader is Dolphin's ancestor, so the runner launches Dolphin.
DME has no musl wheel and Alpine has no `Python.h`: built in a uv-managed Python venv (`ignore/out/gc_venv`).

### 2026-11-19: diff against the real decomp
- Reference: [ACreTeam/ac-decomp](https://github.com/ACreTeam/ac-decomp) (linked from the parent port's README),
  clone in `ignore/out/ac-decomp`. HEAD 986dce25 (2026-11-07, USA + PAL 100%). The PC port's base is closest to
  ac-decomp 7030f2ee (2026-03-26): most files equal to the port snapshot 5fb5dee9 there.
- `strip_pc.py` removes `TARGET_PC` blocks (what MWCC sees). Fork HEAD vs ac-decomp HEAD:
  5,047 of 5,674 src/include files identical, 627 differ. Vs 7030f2ee: **517 differ**: dt work ~187 (upstream port,
  merged later, 441 `graph->dt_num_60fps_frames` uses, 76 `graph_dt_60hz_ticks`, 22 `DTCONV_*` = `powf`), upstream-port
  other ~163 (gbi.h, emu64, ultratypes, sys_matrix ...), ours ~167 (AP / BUGFIXES / QoL outside `TARGET_PC`).
- dt keeps original behaviour at `dt_num_60fps_frames` = 1.0 per game frame (graph.c init value): on GC, a constant
  1.0 makes the `DTCONV_*` macros identity and needs no `powf`.

**Next (done 2026-11-19, phase 1 below):** OK to make `src/` MWCC-clean (list above), then rerun `ninja` for a full non-matching
build and boot it in Dolphin before adding any AP code.

### 2026-11-19: phase 1 (GC build of our tree, vanilla behaviour): boots to the title
**Result:** `python3 configure.py --non-matching && ninja` builds `static.dol` + `foresta.rel` from our whole tree
(no original objects), and it boots in Dolphin 2603a (sandbox, JIT64, Vulkan on lavapipe / Null) to the title demo,
runs 5 min at 60 game frames/s with `graph->dt_num_60fps_frames` = 1.0 exactly. Screens:
[2026-11-19_gc_build_title.png](assets/2026-11-19_gc_build_title.png) (frames 0 / 300 / ... / 1200 of the dump).
Vanilla extracted disc and our build reach `play_main` at the same time (~10 s headless).

**Changes** (outer repo, uncommitted, user reviews):
- Headers: `types.h` `nullptr` = 0 for MWCC C++ too (as ac-decomp); `include/libc/stdbool.h` stand-in (PC never sees
  `include/libc`); `pc_diag.h` moved `pc/include` -> `include/` with a `PC_DIAG(...)` no-op off PC (MWCC rejects an
  empty `...` after named args), included unconditionally in graph.c / game.c / m_play.c.
- dt on GC: `graph_proc` forces `dt_num_60fps_frames` = 1.0 / `dt` = 1/60 s per frame (`#ifndef TARGET_PC`).
  Measured before that: real-time dt hovered at 1.0 with spikes to 1.2-1.6 on slow frames, which would let dt-scaled
  code run ahead. `m_lib.h`: `DTCONV` / `DTCONV_GRAPH` = identity on GC, new `DTCONV_FRAMES(v, frames)` for the 18
  direct `powf(v, dt)` calls in effects / notice / airplane / gyo_release (all `dt` = a copy of dt_num_60fps_frames).
- C89 in place (shared with PC): mixed declarations (airplane, field_draw, clacker, dust, effect_control, flash,
  hanabi_dummy, hirameki_den, reset_hole, yukihane, nog_nabe, fbdemo fade / triforce / wipe1, graph.c),
  `ef_effect_control.c` designated-initializer table -> id list filled on first use, `sys_matrix.c` non-constant
  initializer, `emu64.c` `= {}` (MWCC put the zero template in `.sbss2`, which the link script lacks).
- Other: `libc/math.h` include dropped from m_notice_ovl / m_calendar_ovl (clashed with MSL; PC gets math.h from
  types.h); ja_calc.c includes `MSL_C/math.h` for a global `sinf`; jsyswrapper_main.cpp cast on the `void*` return;
  ks_nes_core.cpp `ksNesReset` had an extra `{` in the GC branch (upstream port bug).
- `configure.py`: `NonMatching = config.non_matching`, so `--non-matching` also builds rspsim / jammain_2 /
  ks_nes_draw from source (before: original objects, C++ name mismatches at link).

**Sizes vs vanilla** (loaded): foresta.rel .text +54,820, .rodata +3,020, .data +288, .bss +1,088 (= +59 KB, the
dt / upstream / BUGFIXES code already outside `TARGET_PC`); static.dol +224 text, -160 data, +16 bss.

**Free memory at runtime** (`gc_heap_check.py`, title and new town after the intro):

| | vanilla | our build |
|---|---|---|
| play THA size (all handed to zelda_arena, THA free 0) | 3,273,344 | 3,185,280 |
| zelda_arena free, title | 2,971,184 | 2,882,416 |
| zelda_arena free, town (station, night, snow) | 2,945,904 | 2,856,880 |
| malloc_arena free (game struct + THA taken from it) | 256,000 | 256,000 |

The REL growth comes straight out of the play arena (-88 KB). ~2.8 MB free in a fresh town: big-looking headroom,
but peak scenes (NES game, museum, island, full house) not measured.

**Matching baseline** ([gamecube_unit_baseline.txt](assets/gamecube_unit_baseline.txt), from
`unit_diff.py`): 361 of 4,103 units differ from the original (objdiff fuzzy 97.35%).
272 "src-diff" (source incl. `.c_inc` differs from ac-decomp 7030f2ee: dt, upstream port, ours), 89 "same-src"
(headers only). Checked samples of same-src: struct growth from the dt work, e.g. `cKF_FrameControl_c.previous_frame`
(+4 bytes in every skeleton actor). 124 headers differ for MWCC from the base, 8 are new. Later phases: rerun and
diff against this list to catch unintended changes.

**PC regression:** chroot build warning-free (full), unit tests 0 failed (206 apworld), render_check compare vs a
HEAD build: all scenes identical except the version text on title / pause (v0.7 from the uncommitted
`archipelago.json` bump vs v0.6 in HEAD).

**Known GC differences from vanilla left in on purpose** (shared code, decision 2): upstream's 60 fps smoothing
(effects lerping between table frames, two-pass effect move, fbdemo accumulators) also runs on GC; at dt = 1.0
it is close to vanilla, not identical.

**Past the title (same day):** with pad input through Dolphin's Pipe device (`gc_pad.py`),
Start + A presses (Start now and then) ran the vanilla new-game flow: K.K.'s questions, the train with Rover (name /
town name entry accepted blank via Start), arrival at the station of a new snowy town at night (real date,
November). Sheet: [2026-11-19_gc_build_intro_to_town.png](assets/2026-11-19_gc_build_intro_to_town.png). Not
walked around yet.

**Tooling:** `gc_disc_build.sh` (extracted-disc folder with our dol/rel; Dolphin
boots `sys/main.dol` as a disc), `gc_boot_check.py` (follows `game_class_p->exec` via
the REL's section table; exit 0 at `play_main`). Frame dumps: tooling.md "Dolphin + DME".

### 2026-11-19: phase 2 start: PC save on the GC build
The PC render fixture GCI (`tests/render/fixture_save/card_a`, a 0.6 PC save of an intro-skip town) loads on the GC
build (Dolphin 2603a, sandbox): Tom Nook's continue screen offers its player, the town loads, the inventory opens.
Sheet: [2026-11-19_gc_fixture_save_boot.png](assets/2026-11-19_gc_fixture_save_boot.png)
(`gc_save_boot.py`). So harness tests can start from PC-made saves, skipping the intro.

### 2026-11-19: phase 2: mailbox + client, one location + one item end to end
**Result:** `gc_ap_e2e.py` PASS (Dolphin 2603a, sandbox, local server 38284): the
apworld's `gc_client.py` finds the mailbox by its magic, connects as GcSlot, the start-inventory Small Bell Credit
takes the fixture save's loan 15000 -> 14000, `probe_trigger` (= a finished favor) sends Favor 1, the server
confirms it and the game sees it in the checked list. A real favor in game not tried (harness can't reach one yet).

**Shape** (decisions in [plan.md](../todo.md) "Phase 2"):
- `AP_HOOKS` (PC: `pc/CMakeLists.txt`; GC: `configure.py --non-matching` adds it to the REL flags with
  `-i pc/include -i apclient/include -i gc/include`). Moved off `TARGET_PC`: `pc_ap_tick` in `m_play.c`,
  `pc_ap_favor_done` in `m_quest.c` / `ac_quest_talk_init.c`, and their `pc_ap_logic.h` includes. Everything else
  in `src/` is still `TARGET_PC`; PC defines both, so a PC-only site may use `pc_ap_logic.h`.
- `gc/` (outer repo): `include/gc_ap_mailbox.h` (layout + protocol comment), `gc_ap_backend.c` (the
  `ap_archipelago.h` functions the probe needs, over the mailbox), `gc_ap_probe.c` (throwaway: `pc_ap_tick`,
  `pc_ap_favor_done`). Linked into foresta.rel by `configure.py`'s `link_order_callback` (Rel "ap_gc", not in
  splits.txt; `AP_GC_UNITS`).
- Mailbox: `gc_ap_mbox` in .bss, header filled on the first `pc_ap_tick` (magic written last). Header = 8-byte
  magic `ACAPMBOX`, version, size, offset + capacity of each section, so the client hardcodes only the header.
  Lists append-only (items in AP index order, checked locations unsorted), send ring head/tail, client heartbeat
  (5 s timeout -> `AP_CSTATE_CONNECTING`). `ap_send_location` drops repeats (checked or still in the ring) like the DLL.
- Client: `apworld/animal_crossing/gc_client.py` (CommonContext, items_handling 0b111; `DolphinRAM` is the only
  class touching DME). Run from an AP checkout: `python -m worlds.animal_crossing.gc_client`. `/probe_favor` sets
  the trigger. Not a launcher component yet (phase 3 packaging; DME dependency question still open).
- Headers: `include/libc/stdint.h` got the fixed-width types on GC; `include/dolphin/types.h` includes it instead of
  its own `uintptr_t` typedef (same type). Unit list: only `m_quest` / `ac_quest_talk_init` newly differ (hook
  sites), baseline updated ([gamecube_unit_baseline.txt](assets/gamecube_unit_baseline.txt), 363 units).

**Memory** (measured): `gc_ap_mbox` 35,232 bytes (items 2560 x 8 = 20,480, checked 2560 x 4 = 10,240, send 256,
slot_data space 4,092), backend `ap_connectstate` 3,088 (PC's 1 KB strings; shrink in phase 3), code 1.5 KB.
`gc_heap_check.py` vs phase 1: play THA and zelda_arena free both -36,608 at title
and in a new town (town free 2,820,272). Cheap later cuts if needed: u16 item ids (ours are 0x10000-0x10302),
a smaller `ap_connectstate`.

**Known probe limits:** state in RAM only (a restart re-applies credits); credit fixed at 1000 Bells (slot_data
on PC); no seed/slot check against the save; `ap_getitem_location` / `ap_player_name` not implemented.

**PC regression:** chroot build warning-free, unit tests 0 failed (`tests/run.sh` flags gained `-DAP_HOOKS`).

### 2026-11-19: phase 3 research
**MWCC for the shared AP code:** `pc_ap_*` is C99 (mixed declarations, `for(int ...)`). GC/1.3.2 and 2.6 reject
`-lang=c99`; **GC/3.0a5 accepts it** and compiles the logic modules and the facade unchanged. Plan: AP units (gc/ +
shared pc/src files) on 3.0a5 `-lang=c99 -d AP_GC_UNIT`, the game stays on 1.3.2. The DOL has `memset`, `memcpy`,
`memmove`, `memcmp`, `snprintf`, `vsnprintf`, `strtol`, `malloc`/`free` (libc64 malloc_arena), `strlen`..; no
`strtoul`, `atoi`, `qsort`. `include/libc` declares them for AP units only (`#ifdef AP_GC_UNIT`).

**Memory card (GC `src/game/m_card.c`, not pc_m_card.c):**
- Town save `mCD_SaveHome_bg` (:3629) is async (18-step proc table, polled per frame, `CARD*Async`), only caller
  `aNRST_save` (ac_npc_restart_talk.c_inc:191; save-continue param 1, save-quit param 0). Other town writers:
  `mCD_InitGameStart_bg` :5096, station `mCD_SaveStation_NextLand_bg` :6513 / `_Passport_bg` :7086, erase paths.
- Load `mCD_LoadLand` (:3795) is synchronous (`mCD_read_fg` :824, blocking), chan 0 then 1, sets `memcard_slot`
  (:3913-3917). Callers: `title_action_data_init_start_select` (ac_animal_logo_misc.c:96), `mCD_ReCheckLoadLand`.
  `mCD_read_bg` (:809) is an empty stub.
- Model to copy: the NES save `famicom_internal_data_save/_load` (famicom.cpp:2973 / :2911), one 8 KB block,
  synchronous (`memcard_data_save` :821: mount, check town file exists, backup rename `name~`, CARDCreate,
  CARDWrite, verify read, Get/SetStatus, delete backup). Called after a successful town save via
  `mCD_create_famicom_file(chan)` (:3615) at **:3694 and :3711**: the hook point for our file (both save paths).
  Its load twin `mCD_load_famicom_file` (:3621) is never called. Load hook: end of `mCD_LoadLand` when found.
  Foreign towns: famicom hook skips on `mLd_PlayerManKindCheck()` (:3616), same guard for us.
- File names: "DobutsunomoriP_MURA" (town), "_MURA_d" (temp), "_PL_<n>" (passport), "_Omake_", "_F_SAVE" (NES).
- Buffers: heap `zelda_malloc_align(size, 32)` (`mCD_malloc_32` :146), work area `CARD_WORKAREA_SIZE`.
- Full card: check `CARDFreeBlocks` (8 KB + 1 entry) only when our file doesn't exist; skip quietly if it fails.

**dolphin-memory-engine packaging:** core Archipelago ships DME since 0.6.1 (TWW merged 2025-03, its
`worlds/tww/requirements.txt`; frozen builds include it). TP / Metroid Prime / LM / SMS rely on core's copy. So:
lazy `import dolphin_memory_engine` in the client, clear message on ImportError ("Archipelago >= 0.6.1"), optional
`requirements.txt` for source installs, launcher `Component(..., component_type=Type.CLIENT, func=run_client)`
with `launch(main, name=..., args=args)` (TWW `worlds/tww/__init__.py:31-52`). Pitfalls in their docs: no admin,
"Emulated Memory Size Override" off, Linux Flatpak Dolphin recommended, macOS needs a debug-entitled Dolphin.

### 2026-11-19: phase 3 stage 4 (hook sites on GC)
- `tools/gc/hook_blocks.py --convert`: 166 pure `#ifdef TARGET_PC` hook blocks -> `AP_HOOKS` (67 files). The 22 mixed
  ones by hand: AP includes split from PC-only ones (`pc_outdoor_ftr.h`, `pc_platform.h`, `pc_debug.h`,
  `pc_automated.h`, `pc_planting*.h`); game headers and `pc_settings.h` / `g_pc_settings` are fine on GC
  (`gc/gc_ap_port.c` has the defaults). Then helper blocks the hooks need (prototypes, statics, the
  `aSOI_ut_mask` table, `ap_loan_idx`, the beach draw type in the 4 bg_item enums + part tables,
  `Player_actor_Set_EffectBgTree` un-static, p_sel2's Date & Time reload helpers).
- MWCC 1.3.2 is C89: declarations after statements and `for (int ...)` at hook sites got a `{ }` block;
  `_Static_assert` in `pc_ap_beach_draw.c_inc` became a negative-array typedef. PC preprocesses the same (it defines
  both `TARGET_PC` and `AP_HOOKS`).
- New AP units: `pc_ap_newgame.c`, `pc_ap_villagers.c`, `pc_ap_beach_logo.c`. GC title Start now also calls
  `pc_ap_villagers_apply` (the PC title menu did; the vanilla start path didn't). Short Shop Talk moved too.
- Left PC-only (`hook_sites.py --pc-only`: 4 sites): the PC title menu (`PC_ENHANCEMENTS`). Gameplay QoL in src/ is `GAME_ENHANCEMENTS`
  (on for GC too, 2026-11-20); camera / widescreen / title stay `PC_ENHANCEMENTS`. Gameplay settings that
  aren't AP (Resetti, instant text, bite sound, map divination, planting, outdoor furniture) wait for the GC
  feature subset / Settings page.
- Card file verified 2026-11-20 (`gc_ap_e2e.py --save`, Dolphin 2603a): saving at the gyroid writes
  `DobutsunomoriP_AP` (header, seed/team/slot, settings + state ini; `[credit] applied=600`), a second boot on that
  card reads it (credit not paid again); with the file deleted first the credit is paid again (negative check).
- `scripts/gc/gc_errors.sh`: `ninja -k 0`, then each failed unit with 30 errors, compact.
- Memory (`gc_heap_check.py`, title): zelda_arena free 2,668,144 -> 2,626,416
  (-41,728) vs stages 1-3. The "town" row now equals the title one: the harness's new-town intro can't pass the
  Start gate without slot_data (harness limit, not a game bug).
- Verified: GC build OK (no new warnings), gc_ap_e2e.py PASS, PC chroot build warning-free, tests/run.sh 0 failed;
  unit baseline 363 -> 385 (all new ones src-diff = hook sites; m_card from stages 1-3).

### 2026-11-20: phase 3 stage 5 (title card check)
- Decisions (user 2026-11-20): refuse a plain town (no AP file) like PC never imports one; check before Start.
- `gc/gc_ap_state_card.c` end: async state machine, one step per frame like the game's `mCD_*_bg` (no stall):
  per channel CARDProbeEx -> CARDMountAsync -> CARDCheckAsync -> CARDOpen town (directory only) -> CARDOpen AP file ->
  CARDReadAsync 512 bytes (header) -> compare magic / version / seed / team / slot. First card with a town decides
  (as `mCD_LoadLand`). No town anywhere: allowed (new town), but refused when the first card with room for the town
  (57 blocks) lacks a 58th block / second file entry for the AP file (else the AP file write would fail forever).
  Unreadable card or AP file: allowed (the game reports card errors; a missing file errs toward Bells again).
  After done, EXIProbe on both slots each frame: a card in/out checks again. (CARDProbe isn't linked in the DOL.)
- Reasons on the overlay status line (`AP_CSTATE_SLOTREFUSED`, from `gc_ap_card_title_refusal` in the backend):
  "This card's town has no AP file: use another card", "... is from another AP slot", "This card's AP file is from a
  newer version", "Memory card needs 1 more free block for the AP file".
- Hook: facade `pc_ap_title_start_ok()` = `pc_ap_start_allowed() && pc_ap_plat_title_ready()` (PC: 1), moved to the
  front of the title Start condition so it runs every frame.
- CARDMount's 40 KB work area is static now (also used by the card load/save): the zelda arena is rebuilt per
  scene and the title demo can start mid-check. Title zelda_arena free 2,626,416 -> 2,581,680 (-44,736).
- Verified (Dolphin 2603a, gc_ap_e2e.py): CARD=plain / other refused (verdict read from the statics, Start stays on
  the title), CARD=empty allowed, default (harness-written AP file for the fixture) + `--save` PASS twice. Found: the
  `--save` file check passed without a game write once (the save walk can miss; the file existed already) -> now
  requires `applied=` in the file. PC build warning-free, tests OK.
- Not verified: real hardware card timing, card swap at the title, the free-block refusal.

### 2026-11-20: phase 3 stage 7a (GC pause menu core)
- Heap first ([gamecube_heap_peaks.md](20261120_gamecube-heap-peaks.md)): no cut list needed.
- `pc_pause_menu.c` + the 8 AP pages + `pc_menu_list.c` / `pc_menu_repeat.c` in the GC REL (AP_GC_UNITS). PC-only
  behind `TARGET_PC`: Settings entry/page (until 7c), Quit + confirm action, SDL event handler + stick latch,
  `pc_menu_repeat_tick` (GC: `pc_menu_repeat_update` with `pc_ap_plat_ms`, fixed 400 / 70 ms).
- GC pad adapter `gc_ap_pause_pads` (end of `pc_pause_menu.c`), called from `padmgr_RequestPadData` after the copy
  into the game's pads (AP_HOOKS && !TARGET_PC): Z held + Start opens it, or Z while the inventory is open (`g_pc_pause_inv_open`: submenu PLAY + current_menu_type INVENTORY, set in `pc_ap_play_hold`, cleared by the pad hook); Start closes from any page (Settings: like B); B+Z until 2026-11-20, Z alone still reaches the game; the opening press doesn't
  act in the menu); A confirm, B / Start cancel, d-pad + stick (per-axis latch 48 / 32) like the PC pad; all pads
  zeroed while paused and until every button is up after Resume (PC's padmgr drain).
- Decomp guards TARGET_PC -> AP_HOOKS: `graph.c` pause draw, `m_play.c` Game_play_move freeze, `famicom_emu.c`
  `g_pc_nes_active` (no pausing the NES), `m_field_assessment.c` `l_good_block_num` non-static (Bugs / Fish page).
- Memory: town zelda_arena free 2,550,224 -> 2,503,536 (-46,688) on the user's save.
- Harness: `gc_heap_watch.py` steps `B+Z` (combo), `sym:NAME`, `pads`; `gc_pad.py` no longer maps the analog
  triggers (resting at 0.5 they made the game read L + R held all the time: earlier harness runs had that too).
- Verified (Dolphin 2603a, user's save): B+Z opens "- Paused -" (Resume / AP / Date & Time / Storage grayed / Save),
  AP list (Bugs / Fish / Fossils / Back), Fish page with sections, B back out, Resume, the player walks again
  (drain cleared). gc_ap_e2e PASS, GC build no new warnings, PC chroot build warning-free, tests/run.sh OK.
- Not verified: Date & Time / Save on GC (7b), Storage page on GC, the NES / title blocks, real hardware.

### 2026-11-20: phase 3 stage 7b (Save / Date & Time on GC)
- The GC save steps in play frames (reload step SAVING: `pc_ap_reload_prepare` = new date unless Save only + the save
  villager's preparations, then `mCD_SaveHome_bg(0, &chan)` once per frame until not BUSY, then the fade);
  `pc_ap_plat_save_in_play` (PC 0: synchronous save in trademark_init as before, GC 1).
- Hang after the save (pc_ap_time_reload_main never returned). Found with Dolphin's GDB stub
  (`gc_gdb.py`, per-thread backtraces from the OS thread list): graph thread blocked in
  `arena_lock` <- `__osMallocAlign` <- `zelda_malloc_align` <- `mCD_bg_get_area_common` <- `mCD_LoadLand`.
  play_cleanup's `zelda_CleanupArena` bzeroes the arena including its lock queue, so the first zelda_malloc in the
  trademark state waits forever on a zero-capacity message queue (vanilla only loads from the title's play scene;
  PC's `mCD_LoadLand` never mallocs). Fix: `pc_ap_plat_reload_arena(game, on)` around the load in
  `pc_ap_time_reload_title`: GC carves a temporary zelda_arena from the trademark's own THA (play_init's carve;
  GAME_HYRAL_SIZE 1 MB, barely used there) and cleans it up before the next state; PC no-op.
- Date & Time then reloaded but kept the old date: the town file on the card had only the old `time_delta`; Dolphin's
  OSReport log showed 5 x `__osFree: invalid free` and `[AP] ... save failed`. A temporary spin in `__osFree`'s
  invalid branch (reverted) + GDB stop: `zelda_free` <- `mCD_write_comp_bg` <- `write_main_2` <- the save tick. With
  the new date set, the live town reacted to the jump during the save frames (April 5 = Cherry Blossom Festival:
  the announcement scene started, player moved to the station), which rebuilt zelda_arena under the running card
  write (its static work_p / read_p went stale). Fix: `pc_ap_play_hold(play)` at the start of `Game_play_move`
  (replaces the bare `g_pc_paused` check, m_play.c AP_HOOKS): returns 1 while paused, and while SAVING it runs the
  save step and holds the world (the screen is covered anyway). PC never enters SAVING: pause behaviour unchanged.
- Verified (Dolphin 2603a, user's save, `gc_reload_debug.py`): Save -> covered save -> player select -> town,
  "Game saved" toast, player walks; Date & Time April 4 -> 5 -> same path, clock 2027-04-05 after the reload and
  the festival announcement plays (vanilla on that date); both in one session; no invalid frees, no save failure in
  the log. gc_ap_e2e PASS; PC chroot build warning-free; tests/run.sh OK (test_pc_ap_logic needed a g_pc_paused stub).
- Not verified: real hardware card timing; Date & Time under Timesanity / a backward jump on GC; a save error path
  ("Save failed" toast) on GC.

### 2026-11-20: phase 3 stage 7c (Settings page on GC, Overlay tab)
- `pc_settings_menu.c` in the GC REL (AP_GC_UNITS). Tabs: PC Video / Audio / Controls / Gameplay / Overlay / AP;
  GC Gameplay (the 6: no cockroaches, no fishing trash, easier critters, hidden bug / item hints, short shop talk) /
  Overlay / AP. New Overlay tab on both: Status line (Always / Menus), Tracker (Always / Menus), Toast time (Off, 3,
  5, 8, 10, 15, 20, 30, 60 sec), Toast count (1-16), and on PC the AP text client (moved from Video). Formerly hidden
  settings.ini keys on PC. PC-only behind TARGET_PC: window / render / renderer rows, keybindings editor + SDL
  capture, restart page. Apply / Discard / Keep editing prompt shared. Tab row gaps shrink to fit (6 tabs on PC).
- GC global settings: `gc_ap_port.c` owns g_pc_settings; `pc_settings_apply` no-op, `pc_settings_save` writes
  `gset[]` + `gset_game_gen++`. Mailbox v3: header words 39-42 = gset_off / gset_max / gset_game_gen /
  gset_client_gen, section `s32 gset[GC_AP_GSET_NUM]` (index = GC_AP_GSET_*, append-only, game clamps to
  pc_settings.c's ranges). Client (`gc_client.py`): GSET_NAMES (same order), stored by name in
  `Utils.user_path("animal_crossing_gc_settings.json")`; on a new mailbox / game restart (gset_client_gen not what it
  wrote) it saves the game's values if the game already applied some (game_gen != 0), then writes the stored ones
  and a new client gen; on a game_gen change it saves. Works without a server connection. Unknown names kept.
- AP tab on GC writes the card image in RAM: help line "Saved for this town with your next save".
- Verified (Dolphin 2603a): Settings from the pause menu, Overlay > Status line Always > Apply -> JSON written,
  status line shown in town; next boot restores it from the JSON (Overlay shows Always); AP tab reachable with the
  per-town values. PC: winsize_run.py screenshot (6 tabs fit), build warning-free, tests/run.sh OK (test_gc_mailbox
  + check_slotdata cover the new header words and the settings count), gc_ap_e2e PASS.
- Not verified: Toast time / count effect on GC in game; the Gameplay 6 actually toggling behaviour on GC; PC
  Overlay tab rows in a real game run (only the tab row seen); client from the AP launcher.

### dt on GC: options (discussed 2026-11-19)
Upstream's delta-time work lets PC run game logic above 60 fps (`max_fps`). GC uses it with dt fixed at 1.0.
- A (current): shared code, dt = 1.0. Costs: most of the +55 KB text, struct growth (`cKF_FrameControl_c.previous_frame`),
  smoothing rewrites close to but not identical to vanilla.
- B (user OK if needed): macro that is constant 1 on GC so MWCC folds dt math; mechanical, PC unchanged.
- C: `#ifdef TARGET_PC` + vanilla `#else` copies (rejected as decision 2; maybe for single files with a real difference).
- D: drop dt from the fork (PC loses >60 fps logic): no.

## Open decisions (if pursued)
1. Feature subset for GC (which options are forced off).
2. MWCC vs a GCC-built object.
3. Where per-seed state lives on the memory card.
4. Whether the GC code shares source with `pc/src/pc_ap_*.c` (one source, two targets) or forks. Sharing is better
   for keeping them in sync but needs the DLL boundary kept clean.

### 2026-11-20: gameplay batch 1 for playtesters (Resetti, instant text, bite sound, less mail)
- Why they were missing: hooks still behind `TARGET_PC` (not a technical problem); Resetti lived in PC-only
  `pc/src/pc_m_card.c`. Effort table for the rest (map divination, plant vision = medium; outdoor furniture = large,
  out of scope for the first playtest): conversation of 2026-11-20, summarized in plan.md.
- Guards `TARGET_PC` -> `AP_HOOKS`: `m_msg.c` (statics + pc_settings include; `pc_bswap.h` stays PC-only),
  `m_msg_cursol.c_inc` (2), `m_msg_main.c_inc`, `m_msg_normal.c_inc`, `m_post_office.c`, `m_private.c` (2),
  `m_shop.c` (2), `ac_uki.c` include, `ac_uki_move.c_inc` (2), `m_mark_room.c` (hook moved after the `all_mark`
  declaration/loop: C89 for MWCC; same behaviour, the loop has no side effects).
- Resetti: new hook at the top of `mCD_SetResetInfo` (`m_card.c`, GC only; user OK'd the decomp edit): setting off =
  return after clearing `reset_flag` (no flag, no `reset_count++`; the reset code is still armed on save), as
  `pc_m_card.c` does on PC. Default on (Resetti disabled) like PC.
- Mailbox gset appended (no version bump: client reads `gset_max`, slot_data found by offset): DISABLE_RESETTI,
  INSTANT_TEXT, BITE_SOUND, LESS_MAIL (14 total); `gc_client.py` GSET_NAMES same order; GC Gameplay tab rows in PC
  order (10, list scrolls with 7 visible).
- Verified (Dolphin 2603a): new harness `scripts/gc/gc_resetti_check.py 0|1` on the user's save (a PC save, reset
  code armed): disable_resetti 1 -> reset_flag 0, 0 -> 1 (both PASS). Gameplay tab screenshot: all 10 rows, help
  lines. GC build + PC chroot build warning-free, tests/run.sh OK (check_slotdata: 14 global settings), gc_ap_e2e PASS.
- Not verified on GC: instant text, bite sound, less mail behaviour in game; the 6 earlier options' behaviour.
  (Superseded: see "Gameplay options verified" below.)

### 2026-11-23: Gameplay options verified on GC (pi, Dolphin 2603a)
- Harness `gameplay/` (`run_all.sh` ~30 min, 8 boots; output `ignore/out/gc/gameplay`;
  pi report `ignore/pi-report_gc_gameplay.md`). All 9 gset values reach `g_pc_settings` on and off; every hook is
  compiled in (`AP_HOOKS` in `cflags_foresta`; hook symbols found in the built objects).
- VERIFIED on vs off: no cockroaches (house goki 10 -> 0, cottage 7 -> 0 after a reload), hidden item hints
  (sparkle actors at a furniture tree 117/120 polls vs 0), hidden bug hints (hive drawn in the bee tree, picture
  pair), instant text (one A press: end cursor 0 -> 76 at once vs typing on), less mail (12 loads: 0 HRA letters vs 2).
- CODE-ONLY (compiled in, reads the right field, branch behind RNG / a shop): no fishing trash, easier critter catch,
  short shop talk, bite sound. Nothing broken.
- Probe tricks: town re-init by pause Save (`Z+START`, `D_DOWN*4`, A) reruns `mSDI_StartInitFrom`; `goki.time`
  rewritten every 50 ms (each save resets it); `g_pc_settings` is in foresta `.data` (section 5); `mMsg_window`
  MWCC offsets are +4 vs the header comments. Entering a house by pad didn't work from the fixture spawn.

## MWCC warnings in the GC build (measured 2026-11-20)
Full `configure.py --non-matching` build (separate build dir, `ninja -k 0`): 176 MWCC warnings, all decomp code, none
from `gc/`, `pc/` or AP hook lines. 162 "function has no prototype" (m_design_ovl.c 49, ac_npc_post_girl.c_inc 49,
ac_ev_carpetPeddler.c_inc 25, ac_ev_speech_soncho_talk.c_inc 11, rest 1-5 each): every source line also exists in
ac-decomp. 13 "return value expected" at function ends in jaudio_NES / famicom.cpp (decomp style for matching).
2 const pointer conversions (OSLink.c, DebuggerDriver.c: Dolphin SDK). 1 uninitialized `uVar6` in jammain_2.c
`RegCmd_Process` (comment "Uninitialized! Naughty!", from the PC port's initial import; the original game's read;
ac-decomp rewrote the function, our copy is NonMatching). Left as is (decomp, matching-shaped).

## Overlay inside the GC picture (2026-11-20)
The game pans the VI to part of the 640x480 XFB in play (`JW_UpdateVideoMode`, `src/static/jsyswrap.cpp`:
`video_pan` 20, 6, 598 x 464; the logo screen uses the full frame), stretched to `viWidth` 660. Dolphin emulates it
(frame dumps 608x472); its own Crop option is off by default. The PC port shows the full frame, so the overlay's 2-unit
edge gap put boxes outside the GC picture. User picked keeping vanilla framing (nostalgia) over showing the full frame:
`pc_ap_overlay.c` `_APO_SCREENPAD_X/_Y` = 13 / 7 (320x240 units) on GC, 2 / 2 on PC. Verified in an e2e frame dump
(title status / version / "Waiting on save", loan toast all inside).

## New-town Save crash (found and fixed 2026-11-20)
User report (flatpak Dolphin 2606a, patched ISO): first pause-menu Save in a brand-new town -> Dolphin alerts
"Invalid read from 0x01fe0202, PC 0x80064524" (`JKRExpHeap::allocFromHead`), then "Invalid write to 0x00000000 /
0x00000008, PC 0x804c2c14 / 0x804c2bf8" (`bg_item_common_draw_loop_type1`, the bg_winter_item copy). Existing towns
save fine. Repro: `gc_newtown_save.py` (FAIL before a fix).
- Chain, measured in Dolphin 2603a:
  1. Player select, new game: `aNPS_think_main_proc` (ac_npc_p_sel_schedule.c_inc) calls `aNPS_setup_game_start`
     while `strum_timer <= 0.0f`; after success it sets `strum_timer = -1.0f`, which is still `<= 0`, so it calls
     `mCD_InitGameStart_bg` again every frame until the scene really changes. Each call starts a new run that
     allocates `l_memMgr`'s three work areas (save buffer + 2 x CARD work area) from player select's zelda_arena and
     needs >= 112 frames to free them. The fade wins: the last run is cut off at proc 4, pointers kept.
  2. The town scene builds its own zelda_arena over the same memory; here the 80 KB bg_winter_item actor sits at
     0x81524ce0, around the stale card work areas 0x81525b40 / 0x8152fb80.
  3. Pause Save: `mCD_bg_get_area_common` only mallocs NULL pointers, so the save reuses the stale ones (the arena
     block list is identical before and after). Step 1 (`erase_dummy`) mounts the card into them: CARD directory data
     over the actor's `draw_table[].draw_data.draw_pos` list.
  4. Next draw: the bg_item loop (`while next_add_cnt != 256`) runs ~5,800 entries; each `_Matrix_to_Mtx_new` takes
     64 bytes from POLY_OPA's tail, which walks from 0x8138aef8 down through the graph thread's stack
     (0x81330988-0x81332988): its `gfx` local and saved LR become 0 -> writes to 0x0.., jump to 0 (ISI).
  5. The fault handler `fault_callback_vimode` (boot.c) restarts at once: its B+X+Start test
     `(buttons == PAD_BUTTON_B) | (PAD_BUTTON_START | PAD_BUTTON_X)` is always true. On the user's Dolphin the alerts
     come first (what gets hit depends on what lives under the stale pointers: the JKR free list there).
- Why only new towns: loading an existing town goes through `mCD_LoadLand`, which frees and clears the manager.
  Vanilla clears it only in `mCD_InitAll` (trademark) and `mCD_toNextLand` (travel).
- Fix (user-approved): `aNPS_think_main_proc` calls `aNPS_setup_game_start` only while `strum_timer == 0.0f`
  under `#ifdef AP_HOOKS` (vanilla `<= 0.0f` in the `#else`, so the matching build is unchanged). Every write to
  `strum_timer` checked: 440 (init), 150 (talk end), 0 (automated autostart), -1 (started), countdown clamped to
  exactly 0, so 0 = waiting / busy (keeps calling, as the bg job needs), -1 = stop. No safety net added in m_card.c.
- Verified (Dolphin 2603a): gc_newtown_save.py PASS (manager empty before the Save, save steps 2..19 incl. create_file,
  reload via player select to the town, town file on the card, no alerts); gc_ap_e2e PASS; GC warnings still 176;
  PC chroot build warning-free; tests/run.sh OK. Not run: the matching build; vanilla (does it leak too? not checked).

### 2026-11-21: gameplay batch 2 (map divination, plant vision)
- Units `pc_map_divination.c`, `pc_planting.c`, `pc_planting_marks.c` in AP_GC_UNITS; hooks `TARGET_PC` ->
  `GAME_ENHANCEMENTS` (m_map_ovl.c x3, bg_item_common.c_inc x3 + include, draw-type enums / tables in the 4 bg_item
  variants). Mailbox gset appended MAP_DIVINATION, PLANTING_MARKS (16); `gc_client.py` GSET_NAMES; GC Gameplay tab
  12 rows (PC order). GC MSL lacks `lroundf` / `ceilf`: replaced with integer rounding (same results on PC).
- Heap (gc_heap_watch.py, user save, lowest free in zelda_arena): first version cost 154,688 bytes in every scene;
  143,360 of it plant vision's whole-field fade tables (`s_alpha` f32 + `s_drawn` u32 per square). Replaced (user go)
  with a 16x16 wrapping grid (3 KB, `pc_planting_fade`, unit test for the wrap). Final cost 14,496 bytes:
  title 2,523,120 -> 2,508,624, town 2,770,416 -> 2,755,920; malloc_arena unchanged (256,000).
- Verified (Dolphin 2603a, `scripts/gc/gc_gameplay_shots.py`): plant vision X marks around the player
  ([shot](assets/gc_plant_vision.png); 55% pinkish red over grass reads brown), map divination on every acre (dig spots,
  smile after residents at home, walking villagers, bubble grows) ([sheet](assets/gc_map_divination.png)). e2e PASS.

---
_Migrated from the legacy notes repository (research/gamecube_port.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._

_Code, test and tool paths mentioned above still live in the legacy notes repository; see the migration report for the pending code move._
