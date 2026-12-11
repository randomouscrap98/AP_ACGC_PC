# Wii kernel networking rules

Hard-won rules for `nintendont/kernel/ap_server.c` (the AP RAM server inside the Nintendont kernel) and anything
else that talks to IOS from that kernel. Each one cost at least one hardware round on 2026-11-21/22; the story is in
[nintendont_fork](20261121_nintendont-fork.md) ("Kernel server, final hardware findings"). Read this before changing the
kernel server, the start screen's network code (`loader/source/ap_wait.c`) or `gc_wii.py`.

## Threads
- IOS `thread_create` takes the stack **top** (stacks grow down). Use `do_thread_create(entry, base + size, size,
  prio)` like the kernel's own threads. Passing the array start silently overwrites kernel data below it: random
  socket errors, "flaky" boots, freezes.
- Priority: the kernel main loop is 0x50. A thread below it starves once the game runs (replies stalled for seconds).
  0x70 works; long CPU loops (the 24 MB mailbox search) must pause (`udelay`) between chunks.

## Buffers and caches
- Static kernel memory is fine for IOS buffers; `IOS_Open`'s path must be in kernel memory (from `soHeap` it gave -6).
- **Flush** (`sync_after_write`) buffers before an IOS call. **Never invalidate** (`sync_before_read`) buffers the net
  module wrote: it runs on the same ARM and writes through the same cache, so invalidating discards fresh data.
- Invalidate only memory written by the game's CPU (MEM1 reads), flush only what the game must see (MEM1 writes).
- MEM1 writes: **invalidate the range first**, then write, then flush. A read leaves MEM1 lines in the ARM cache; a
  write into such a stale line writes the whole (half-)line back on the flush and reverts words the game changed
  meanwhile (`goal` / `toast_tail` share a line with `client_tick`). From code reading, not seen on hardware yet.
- Receive and send buffers must start 32-byte aligned on *every* call: receive into an aligned scratch and copy;
  after a partial send, move the rest to the buffer start. Continuing at `buf + n` desyncs the stream.

## Sockets
- IOS58 is reloaded **before** the start screen, so the loader's network is the game's. The start screen must not
  `net_deinit()` before boot (it left the kernel unable to create sockets).
- `/dev/net/kd/request` takes one opener (sock.c holds it, -10 for a second open): borrow `SOCKGetNwcFd()`. Always run
  the NWC startup and `so_startinterface` (0x1F) before `socket()`, then poll `gethostid` (0x10).
- `socket()` may still refuse right after boot: retry (1 s, up to a minute).
- Reply in **one** send: two small sends in a row cost ~2 s per request (delayed acknowledgements).
- Never block on one client: a PC that vanishes without closing would hold the server forever. The server polls
  the client + listen socket (`so_poll` 0x0B: in `{u32 0, s32 timeout ms}`, out `{s32 socket, u32 events,
  u32 revents}[]`, from libogc's `net_poll` disassembly): a newcomer replaces the client, 30 s quiet drops it.
  Unverified on hardware; if poll fails the server logs it and falls back to blocking, one client at a time.
- Retry forever (network up, listen), logging the first failure and every 60th; never give up for the session.
- Start screen (libogc): `net_accept` refuses a NULL address buffer (-EINVAL). After the last reply, wait for the
  client to close (~1 s) before closing, or the reply is lost in a reset (`ApFinishClient`).

## Debugging without the SD card
- During play: the GC client's connection tab ("Wii") shows every 30 s the new kernel log lines and a sync timing
  line; they also go to the client's log file `logs/AnimalCrossingGCClient_<date>.txt` (Archipelago's `FileLog`
  logger, file only) in the user's Archipelago folder. Fetched over the game connection: a separate tool
  connecting would replace the client (one client at a time, newest wins).
- Kernel log: 4 KB ring, `L` command while the game runs (`tools/wii_ram.py IP log`); written to
  `/acap_kernel.log` from the main loop; the start screen serves the last session's file (`tools/wii_card.py IP --log`).
- Remote control: `tools/wiiload.py IP` (HBC menu), `tools/wii_card.py IP [--exit]`, `tools/wii_iso.py IP PATH`, `tools/wii_ram.py IP quit`
  (game -> HBC in ~10 s). Whole round: `scripts/wii/wii_round.sh IP`.
- Claude's container reports every TCP failure as "refused" (its network goes through the host): ask the user for
  ping / host-side checks before drawing conclusions.

## The user's network (2026-11-22)
- Wii joins only the router's 2.4 GHz guest network with the full legacy set (b rates, WMM off, ...).
- PC <-> Wii directly on that Wi-Fi fails (ARP gets no answer; unexplained). Working path: PC on the LAN cable, the
  router routes to the guest subnet (firewall zone lan -> guest forwarding). Wii IP was 192.168.3.185.
- Discovery broadcasts don't cross subnets: the client gets the address via `/wii IP` or the last one it carded.

---
_Migrated from the legacy notes repository (research/wii_kernel_networking.md; first committed 2026-11-22). Original content preserved; links and paths adapted to this records layout._
