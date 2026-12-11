# scripts/gc

GameCube / Dolphin harnesses (0.7.0; [GameCube port](../../records/research/20261119_gamecube-port.md) "Probe log").

- [dolphin_setup.sh](dolphin_setup.sh): once per sandbox reset: builds [shm_shim.c](shm_shim.c) and a uv-managed venv
  (`ignore/out/gc_venv`) with dolphin_memory_engine 1.3.1 patched by [dme_shm_shim.patch](dme_shm_shim.patch).
- [dolphin_run.py](dolphin_run.py): headless sandbox Dolphin (Arch `dolphin-emu`) as a child + DME hook; module (`with dolphin(iso) as d`)
  or CLI smoke test (game id + MEM1 read). Output in `ignore/out/gc/`.
- [gc_build.sh](gc_build.sh): Claude's GC build in `ignore/out/ac_gc_build` (`GC_TREE`): copies the sources, `configure.py
  --non-matching` + ninja there; the user's build/, build.ninja and .ninja_log stay untouched. Extra args go to ninja.
- [gc_disc_build.sh](gc_disc_build.sh): extracted-disc folder `ignore/out/gc/disc_build` with our `static.dol` /
  `foresta.rel.szs` (from `$GC_TREE`) over the vanilla files; boot `disc_build/sys/main.dol`.
- [gc_boot_check.py](gc_boot_check.py): boots a disc, prints each `game_class_p->exec` change (symbol names from our
  `foresta.plf` or the vanilla `symbols.txt`), exit 0 once the title (`play_main`) runs. Its helpers (REL section
  table, symbols) are importable for other RAM probes.
- [gc_pad.py](gc_pad.py): pad input for harness runs via Dolphin's Pipe device (`pad_setup()` writes the FIFO +
  GCPadNew.ini / Dolphin.ini into `dolphin_user`; `Pad().tap("A")`, `stick(x, y, secs)`).
- [gc_heap_watch.py](gc_heap_watch.py): lowest free heap per scene while a run plays (user save, Resetti skipped, house door patched to any scene, player position / walk-to / town map steps)
- [gc_diag_check.py](gc_diag_check.py): diagnostics log end to end (walk, pause input hold with the C-stick held, self-test hang + crash), checks the client's diag log
- [gc_acre_soak.py](gc_acre_soak.py): acre-transition soak (pi, 2026-11-26): walk / teleport across a border, RAM fixture, hang detection, heaps, graph stack high-water mark; run under xvfb-run + timeout
- [gc_resetti_check.py](gc_resetti_check.py): Resetti setting on GC: user save (reset code armed) with disable_resetti 0|1 in the client JSON, reads reset_flag in town (PASS = 1 / 0)
- [gc_heap_check.py](gc_heap_check.py): free memory (play THA, zelda_arena, malloc_arena) at the title and in a new
  town after the pad-driven intro; `build` or `vanilla`.
- [gc_save_boot.py](gc_save_boot.py): installs a GCI (default: the PC render fixture save) in Card A, boots a disc,
  Start / A spam, frame dump -> `ignore/out/gc/shots/<tag>_sheet.png`. PC saves load on the GC build (2026-11-19).
- [gc_palette_probe.py](gc_palette_probe.py) + [gc_palette_analyze.py](gc_palette_analyze.py): field palette writes through DME in town + frame analysis (foliage trap probe, 2026-11-28)
- [gc_newtown_save.py](gc_newtown_save.py): pause Save in a brand-new town (empty card), the 2026-11-20 crash; logs alerts via Logger.ini + HLE map, patches osShutdownStart so the crash hangs instead of rebooting; PASS = no alert + town saved
- [gc_ap_e2e.py](gc_ap_e2e.py): end-to-end (phase 3): local server (port 38284, seed of
- [gc_ap_e2e_beach.py](gc_ap_e2e_beach.py): beach hints end to end: an AP Hint written next to the player, picked up by pad (B), server hint, mailbox answer, letter in the pockets (port 38285; seed from tests/gc/players_beach, command in the header).
- [gc_ap_e2e_deathlink.py](gc_ap_e2e_deathlink.py): DeathLink end to end: a listener client on the slot sends a death (ring -> game -> bee sting, nothing sent back) and a Bee Trap item's sting goes out (port 38286; seed from tests/gc/players_deathlink; stings from the diag log, action 96).
  `tests/gc/players/GcSlot.yaml` in `ignore/out/gc/e2e/seed`), Dolphin with the fixture save, the apworld's
  `gc_client.py` in-process; checks mailbox, slot_data in, Start gate, credit (slot_data amount) off the loan.
  `--shots`: frame dump + contact sheet (`SHOT_EVERY=<frames>`). Logs `ignore/out/gc/e2e/`.
  `--save`: then saves at the house gyroid (walks left into it), checks the AP card file exists, boots again on
  that card and checks the credit isn't paid twice (= the file was read). `DROP_AP_CARD=1` deletes the file before
  the second boot (negative check: must FAIL). Pipe stick values are 0..1 with 0.5 = centre.
  The card gets a harness-written AP file for the fixture town (this seed, empty state); `--save` needs the game's
  write (`applied=` in the file). `CARD=plain` (no AP file) / `other` (another slot's) / `empty` (no town): the
  title card check (stage 5) must refuse / refuse / allow (verdict read from `s_check_step` / `s_check_refusal`).
- [gc_offsets.py](gc_offsets.py): struct offsets / sizes as MWCC 3.0a5 (or 1.3.2) sees them, for reading game state
  by symbol + offset.
- [gc_gdb.py](gc_gdb.py): client for Dolphin's GDB stub (`GDB_EXTRA` on the dolphin() call; the sandbox gdb has no
  PowerPC): stop / continue, registers (`p`), memory, symbolized backtrace of the stopped thread; `threads(d)` walks
  the OS thread list in RAM (saved contexts) for every thread's backtrace without stopping. Stub breakpoints (Z0)
  never fired here (JIT and interpreter); to catch a code path, spin on a volatile in it temporarily and stop.
- [gc_pause_inv_check.py](gc_pause_inv_check.py): pause Save / Date & Time over the open Start menu (save | held | time | hour | exchange; `SHOTS=n` frame sheet), RESULT PASS / FAIL.
- [gc_face_tool_check.py](gc_face_tool_check.py): Gyroid Face trap + held tool across a pause Save reload (RESULT tool kept / TOOL LOST).
- [gc_reload_debug.py](gc_reload_debug.py): stage 7b harness: user save, `--steps` (default pause Save), then GDB
  samples + all-thread backtraces; `--shots` / `--every N` frame sheet. Date & Time steps:
  `B+Z,w:1,D_DOWN*2,A,w:1,D_DOWN*2,D_RIGHT,w:1,A,w:1,A,w:1,D_DOWN,w:1,A`. gc_heap_watch steps gained `rtc`
  (Common rtc_time, rtc flags, Save time_delta).
- [gc_errors.sh](gc_errors.sh): GC build with `ninja -k 0`, then every failed unit recompiled with 30 errors, compact (stage 4).
- [gc_bgm_fade_check.py](gc_bgm_fade_check.py): BGM fade at scene changes (m_play.c `S_back_title_timer` left when the
  fade check passes; 0 = 120-frame fallback) + audio queue wraps, while loading the user save's town; `--vanilla`.
- [gc_gameplay_shots.py](gc_gameplay_shots.py): plant vision + map divination screenshots (client settings forced on, walk, map cursor over every acre).
- [gameplay/](gameplay/run_all.sh): Gameplay settings on vs off on GC (plumbing, cockroaches, item / bug hints, instant text, less mail); `run_all.sh` ~30 min, output `ignore/out/gc/gameplay`.
- Static (DOL) addresses: harnesses look them up with `gc_boot_check.static_sym` (static.elf); hard-coded ones broke when the DOL changed (2026-11-21).
