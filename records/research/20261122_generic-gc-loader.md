# Generic GameCube AP loader (idea)

User question 2026-11-22: could the Nintendont fork serve most GameCube Archipelago games, if their client devs
import a small Python module from us? Not planned; findings and a sketch only. Our fork: [nintendont_fork](20261121_nintendont-fork.md).

## How GC AP clients talk to the game
- Dolphin + `dolphin_memory_engine` (DME): read / write the console's RAM from the PC. Verified for The Wind
  Waker, the GC game in our Archipelago 0.6.7 checkout (`worlds/tww/TWWClient.py`): module-level calls only,
  8 functions: `hook`, `un_hook`, `is_hooked`, `read_byte` (14 uses), `read_bytes`, `read_word`, `write_byte`,
  `write_bytes`. Items: it writes item ids into `GIVE_ITEM_ARRAY_ADDR`, which the patched game polls; checks:
  reads flags in the save data in RAM. Other GC AP games (Metroid Prime, Luigi's Mansion, Sunshine, TTYD, ...)
  use DME too as far as I know (not checked here).
- Their game patches are ISO patches, so the disc side should boot in Nintendont (per game Nintendont
  compatibility aside).

## What carries over as is
- The kernel RAM server (R / W / F over MEM1, 24 MB, all a GC game has besides ARAM), the start screen, discovery,
  `/wii`, the per-seed card handshake (card name from seed / team / slot works for any game).
- A drop-in Python module with DME's function names over `NintendontRAM` (`gc_wii.py`): a client switches with an
  import (`import ap_wii_ram as dolphin_memory_engine`) plus an address setting.

## The catch: the game's CPU cache
Dolphin doesn't model caches, so DME always sees the truth. On a Wii the kernel reads and writes MEM1 behind the
Gekko's write-back caches (32 KB L1 D, 256 KB L2):
- Client writes: a line the game keeps hot (TWW polls its give-item array every frame) stays in the CPU cache, so
  the game may never see the new bytes, and a dirty line's write-back can overwrite them. AC avoids this only
  because we changed the game (uncached mailbox, flushes); other games' patches don't.
- Client reads: dirty lines not yet written back read stale. Probably rare for save flags (the cache churns fast),
  not guaranteed.

Fix sketch: do the memory work on the game's CPU. Nintendont already runs its own PPC code in the game every pad
read (`PADReadGC`, which takes our quit flag at 0x930031C0). A request ring in the shared region: writes become
plain CPU stores there (coherent with the game at once), reads get a `dcbst` over the range before the kernel
copies it. Cost: each request waits for the next pad read (<= 16 ms) besides the network (~44 ms measured).

## Other gaps
- Request count: TWW-style clients do many small sequential reads (~20 a loop). At one round trip each (plus a
  frame with the PPC helper) a loop takes ~1 s: fine for AP, better with a batched read request in the module.
- Branding / texts: "Animal Crossing AP" loader -> a generic name; the game picker is stock Nintendont already.
- Per-game Nintendont settings stay hardcoded (fine for most games, guess).

## Cheap first step
TWW on the Wii with a DME-named shim over today's server (no PPC helper): see whether items arrive and checks
register, which shows how much the cache matters in practice before building the helper.

## Prior art (searched 2026-11-22)
- [ConCDeCurioso/Nintendont-AP](https://github.com/ConCDeCurioso/Nintendont-AP), branch `ap-bridge` (6 commits,
  2026-10-15..17, nothing since; 0 stars; README is upstream's): `kernel/APBridge.c` (452 lines), a kernel thread
  (prio 0x78) answering **UDP**: HELLO, READ / WRITE of MEM1 up to 256 bytes, and WRTX = writes with a 64-bit
  transaction id kept in a 16-entry cache so a retried datagram isn't applied twice. Invalidates before writing
  (same fix as ours). No PPC-side cache handling, no client library (test scripts only), no game, loader screen,
  discovery or per-seed card. A proof of concept of the memory bridge, generic by design.
  Idea worth taking if we ever go UDP: idempotent writes by id make retries safe, and there is no connection to get
  stuck (our poll / newest-client-wins problem disappears).
- [odelot/wii-ra-adapter](https://github.com/odelot/wii-ra-adapter): RetroAchievements on Wii / GC hardware; for GC
  games a Nintendont fork's kernel `ra_module` serves memory to an ESP32 memory card with Wi-Fi. Same kernel-side
  idea, other transport.
- Nothing else found: USB Gecko (wired, EXI) is the classic real-hardware memory access; TCP Gecko is Wii U.

---
_Migrated from the legacy notes repository (research/generic_gc_loader.md; first committed 2026-11-22). Original content preserved; links and paths adapted to this records layout._
