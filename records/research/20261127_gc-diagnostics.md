# GameCube diagnostics log

Built 2026-11-27 for the rc3 "softlock" reports (two players, Dolphin + Wii, unreproduced here). The user asked for
"as much logging as we can" before their own full-seed Dolphin test, in rc4 for everyone. Player instructions:
`docs/setup_en.md` "Reporting a freeze, crash or softlock".

## What it is

Mailbox v6 (`gc/include/gc_ap_mailbox.h` "diag"), game side `gc/gc_ap_diag.c`, client side
`apworld/animal_crossing/gc_diag.py` (`DiagLog`, called from `ACGCContext.sync`). The client writes
`logs/AnimalCrossingGCDiag_<date>.txt`, not into its own log.

- **State snapshot**, all u32 (`gc_ap_diag`): per game frame scene, game state (`gamePT->exec`), pause menu, input
  hold (`g_pc_pause_input_drain`), reload step, pads (`pad_t.now` before the hold zeroes them), Common + save
  weather, date / time, arena free, own cost; per play frame (`pc_ap_plat_frame`) player position, `now_main_index`,
  acre, submenu, demo, wipe.
- **Event log ring** (64 x 80 bytes, `gc_ap_diag_log`): the game compares the snapshot with the last frame and
  writes one line per change (scene, game state, pause, input hold + the blocking pads every 2 s, reload step,
  weather, date, controller count, acre, player action, submenu, demo, wipe). `ap_log_write` on GC lands there
  too, so every `APLOG_*` in shared code (the 11 `OSReport("[AP] ...")` calls became `APLOG_*`).
- **Watchdog**: an `OSAlarm` re-armed each second from its own handler (the DOL has no `OSSetPeriodicAlarm`). While
  `game_tick` stands still 2 s or more it copies `graphThread.context` (pc, lr, sp, 16 return addresses up the back
  chain) into `hang`. Interrupt context: no printing, no big locals.
- **Crash record**: `OSSetErrorHandler` returns the previous handler, so the REL wraps JUTException's five
  (DSI, ISI, program, alignment, protection; NULL ones stay NULL), records error / dsisr / dar / thread / where,
  busy-waits 3 s for the client, then calls the old handler. No decomp change: `fault.c` / `boot.c` are in the DOL,
  which can't call the REL, and `-d AP_HOOKS` isn't in `cflags_static`.
- **Client detectors**: FROZEN (game_tick still 3 s; quotes a watchdog record only if one was written during this
  stop, else "watchdog silent" after 2 s without a watchdog run = interrupts off), CRASH, STUCK? (input hold 5 s
  after the pause menu; or stick >= 40 held 5 s in free play with the position unchanged), each followed by the
  last 240 state samples. A state line every 30 s with the average cost per frame.
- Self-test (harnesses only): `diag.test` = 1 runs a `tw` trap from `.data` (a program exception on Dolphin and
  hardware; a null write would only be a Dolphin panic with the MMU off), 2 = spin until it changes.
- Addresses: `tools/gc/diag_addr.py LOG` names pc / lr / trace / game states with the build's `static.elf` +
  `foresta.plf`; the REL moves, so the log has an "addresses:" line (anchors `gc_ap_diag_frame`,
  `gc_ap_diag_trap`, `gc_ap_mbox_mem`). Keep the map files of any build given to players.

## Measured (Arch dolphin-emu 2609, `scripts/gc/gc_diag_check.py`)

- Cost: **0.9-1.0 us per frame on average** (sum / frames over 30 s). The per-frame max (up to ~3 ms) is noise:
  `OSGetTime` is wall clock, so a preemption by another thread lands in it.
- Wii link: one more read (~300 B) in the existing batch, the ring (5 KB) only in rounds after it moved: same
  round trips (wii_check now counts 3 requests per idle sync instead of 2).
- E2E 12/12: event lines, input hold + STUCK?, FROZEN at `gc_ap_diag_test+0x80` (trace `gc_ap_diag_frame` >
  `gc_ap_frame_begin` > `graph_main` > `graph_proc`), CRASH pc = `gc_ap_diag_trap`, thread = `graphThread`.
- Gotcha found on the way: **byte stores to the uncached mirror come out as 32-bit writes in Dolphin** (`00 00 00
  67` for 'g'; the tick overwritten too). The game only ever wrote words there before. The log line is built in a
  local `u32` buffer and copied as words. Not checked on hardware; words are safe on both.

## Softlock lead it found: the pause menu's input hold

After the pause menu closes, `gc_ap_pause_pads` (`pc/src/pc_pause_menu.c`) zeroes all pads until every bit of every
pad reads 0. On GC, `contreaddata.c` turns an analog trigger past 30/255 (after `PADClamp`) into a held L / R and a
C-stick past 29 into held C buttons. A pad that rests there (Dolphin triggers mapped to an axis resting half
pressed, as our own `gc_pad.py` notes; worn or third-party pads; Nintendont HID setups; C-stick drift) holds the
game's input forever: the game runs, the player can't move. Vanilla never cares about a held L / R.
Reproduced in Dolphin: C-stick held while closing the menu, 7 s of walking moved 0 units, `hold 1` with pad word
`0001(72,0)`; letting go ended it. PC (`padmgr.c` drain) has the same C-stick gap. Fixed 2026-11-27 (user: go;
built and tested **not at all**, wrap-up without tests): the buttons down when the menu closes stay hidden from
the game until each is let go, everything else goes through (GC `gc_ap_pause_pads` + `gc_ap_pause_held` for the
diag `hold` field, PC `padmgr.c`). The client's 5 s hold is now a "note", not STUCK?. `gc_diag_check.py` step 2
and `check_diag.py` were updated to the new behaviour but not run.

Also found: the GC soak harnesses opened the pause menu with "B+Z", but the combo is Z+Start (stale
`gc_ap_hooks.h` comment), so the 2026-11-27 stuck-weather replay never opened the menu. Fixed in
`gc_acre_soak.py` / `gc_reload_debug.py`; the replay is still to be rerun.

---
_Migrated from the legacy notes repository (research/gc_diagnostics.md; first committed 2026-11-27). Original content preserved; links and paths adapted to this records layout._
