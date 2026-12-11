# Wii link review

Review (2026-11-22) of the Wii path after the hardware debugging rounds: kernel server
`nintendont/kernel/ap_server.c`, start screen `nintendont/loader/source/ap_wait.c`, client `gc_wii.py` /
`gc_client.py`, game side `gc/gc_ap_backend.c`.

**Status (2026-11-22): all fixed** (user go after Q&A), built, tested off-hardware (wii_check incl. a new sync
test, Dolphin gc_ap_e2e PASS). Not run on a Wii yet: items 1-3 and 7 need a hardware round. Answers from the Q&A:
one invalidate (before `W`) is enough; restart detection uses `gset_client_gen` (the game zeroes it at boot, a
savestate brings an old one back), not `slotdata_ready`, so it also works before the AP slot is known.
Rules found on hardware: [wii_kernel_networking](20261121_wii-kernel-networking.md); story: [nintendont_fork](20261121_nintendont-fork.md).

## Timers and delays found
| Where | What | Verdict |
|---|---|---|
| kernel `ApNetworkUp` | NWC startup retry 10 x 500 ms on -29; IP poll 60 s | retry is fine; **giving up after 60 s is not** (server dead until reboot) |
| kernel `ApServerThread` | listen retry 60 x 1 s | the -5/-28 it works around were probably the old stack bug; harmless, but should never give up |
| kernel accept loop | 1 s sleep after a failed accept | never re-listens: a broken listen socket loops forever |
| kernel `ApFind` | `udelay(100)` per 32 KB | real sleep (IOS timer + queue, `common.c:115`), lets the main loop run: fine |
| start screen | `ApFinishClient` waits <= 1 s for the client's close; boot waits 30 frames | linger is a cap, not a race; the 30 frames are redundant after it, harmless |
| client `game_sync_task` | 0.1 s between syncs, woken early by server events | fine |
| client socket | 10 s timeout | longer than the game's 5 s "client alive" window: hiccups show CONNECTING before the client notices |

None of the client/start-screen timers is load-bearing for correctness; the kernel's give-ups are the real flakiness.

## Findings, worst first
1. **Lost updates from the ARM cache (verified in code, effect unverified on hardware).** `R` invalidates then
   memcpy's MEM1, which leaves those lines in the ARM D-cache. A later `W` to the same line writes into the stale
   cached copy and `sync_after_write` writes back the dirty line (ARM926: dirty per half-line, from memory), so
   game-owned words next to the written field revert to the values of the last read. Header neighbours
   (16-byte halves): `client_tick` (+120) shares with `goal` (+112) and `toast_tail` (+116);
   `gset_client_gen` (+168) with `gset_game_gen` (+164). Effects: a goal set between a read and the tick write is
   lost until the next K.K. Saturday; a popped toast comes back; an in-game settings Apply isn't saved.
   Fix: invalidate before the `W` memcpy (and after `R` / `F` reads), so MEM1 lines never sit in the cache and
   writes go straight out (ARM926 doesn't allocate on write misses). Hardware probe, safe: read the header, write
   `name_len` (+100) back unchanged, read `game_tick` (+104): going backwards = the clobber exists.
2. **A client that vanishes without closing blocks the server forever (verified in code).** One client at a time,
   blocking `recvfrom`, no timeout or keepalive: PC sleep, Wi-Fi drop, cable pull or crash leave the server in
   `ApServe`; the new client sits in the backlog and never gets an answer until the Wii reboots. Fix: newest
   client wins: poll the client and the listen socket together (`so_poll` 0x0B, as sock.c proxies it), accept the
   newcomer and drop the old one; optional idle limit (the client talks every ~0.2 s).
3. **Kernel gives up for good**: network not up in 60 s, or 60 failed listens -> no server for the session. Make
   both loops endless (sleeping, logging every N tries), and re-listen after repeated accept failures.
4. **Round trips (measured ~44 ms each on hardware).** One idle `sync()` = 13 requests (~570 ms): `valid`, tick,
   2 gset gens, host, slot name, state, item count, checked count, send head, send tail, send ring, goal. Read the
   header once (172 bytes, magic included = `valid`), write tick + state as one 8-byte write, host / slot name only
   when changed, the send ring only when head != tail: **2 requests (~90 ms)**. Client-only, helps Dolphin too, no
   protocol change; a kernel multi-op command isn't needed after it.
5. **Game restart not noticed unless the mailbox vanished long enough** (client): `mbox_slot_key` is only reset
   when `valid()` fails. With the header read every sync, `slotdata_ready == 0` while we think it's written =
   rewrite (gset already detects restarts through `gset_client_gen`).
6. **Timeouts out of step**: socket 10 s vs game alive 5 s. Suggest client socket 5 s (reconnect is cheap with the
   address hint), game window 10 s.
7. **sock.c's own thread gets its stack base, not its top** (upstream bug, `sock.c:234`): its first frame lands
   below `so_stack` in soHeap, where our buffers also live. One-line fix (`so_stack + 0x400/4`, `// AP:`).
8. **Stale comments in ap_server.c**: the soHeap comment says static buffers fail (the research says that was the
   stack bug), `ApNetworkUp` still mentions the loader's `net_deinit`, "flushes / invalidates" (no invalidate now).
9. Minor: the game re-queues a check every tick until the server confirms it, so the client re-sends
   `LocationChecks` once per sync until then. Skipping ids already in `locations_checked` is safe: CommonClient
   re-sends all of them on reconnect (`CommonClient.py:1020`).

Checked and fine: kernel `memcpy` copies words when aligned (`utils_asm.S`), so aligned u32 fields don't tear;
item / checked / toast writes put entries before counts in separate requests (ordered); game side uses the
uncached mirror only.

## Latency cause (guess, not measured)
~44 ms median per request is close to half a 100 ms beacon interval, which would fit Wi-Fi power save on the Wii
(the router holds frames for a dozing station until the next beacon). Cheap check: `ping` the Wii from the PC; if
ping is also ~40-50 ms, it's the radio and only fewer round trips help; if ping is a few ms, look at the IOS
socket path.

---
_Migrated from the legacy notes repository (research/wii_link_review.md; first committed 2026-11-22). Original content preserved; links and paths adapted to this records layout._
