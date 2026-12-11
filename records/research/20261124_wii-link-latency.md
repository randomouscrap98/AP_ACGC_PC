# Wii link latency (check send delay)

2026-11-24. User on a Wii: AP tree checks took 3-5 s to show as sent (the lost-check half of that report was a GC
backend bug, fixed the same day, see [history](../history.md)).

## Measured
- User's client timing lines (Wii, playing): ~23 syncs / 30 s, sync median 230-430 ms, worst up to 1.9 s.
- An idle `sync()` is 2 requests (header read + tick/state write), as planned in the
  [Wii link review](20261122_wii-link-review.md) item 4; the kernel already sends each reply in one send.
- TCP connect to a closed port on the Wii (RST, no kernel involved), from Claude's sandbox (on Wi-Fi itself;
  router 1-20 ms): median 91 ms, 20-1085 ms.
- `wii_latency.py` on the kernel connection, 172-byte header reads, game running:

  | pattern | median | p90 | worst | best |
  |---|---|---|---|---|
  | 1 read, back to back | 173 | 205 | 587 | 32 |
  | 1 read, 0.3 s apart | 160 | 724 | 999 | 43 |
  | 1 read, 1 s apart | 175 | 638 | 639 | 46 |
  | 2 pipelined | 372 | 639 | 843 | 124 |
  | 4 pipelined | 383 | 655 | 718 | 161 |
  | 8 pipelined | 384 | 705 | 843 | 169 |

## Reading
- ~175 ms per request, mostly the radio (the RST test alone is ~90 ms; power save on the Wii is the guess from the
  review, not proven). Gaps between requests don't change it.
- Pipelining: 2, 4 and 8 requests all cost ~2 single requests. Fits Nagle on the Wii's socket (the first reply goes
  out, the rest wait for its ACK and leave together) - a guess, not proven. So a batch of any size ~ 380 ms.
- One check today (estimate from these numbers): wait for the next sync (avg ~0.65 s with the 1 s pause) + sync
  with the check (header, tick, ring read, tail write = 4 requests, ~0.7 s) + sync after the server's answer
  (header, tick, toasts + head, checked + count, hint_eligible ~ 7 requests, ~1.2 s) = ~2.5 s median, spikes to 3-5 s.

## Options
1. Client: after the header read, send all of a sync's writes / reads as one pipelined batch (2 round trips per
   sync whatever it does). Dolphin: same calls, no batching needed.
2. Client: shorter pause between syncs (1 s -> ~0.3 s).
3. Kernel: TCP_NODELAY on the client socket (if IOS takes it) would make a batch ~1 round trip. Needs a loader
   rebuild; not tried.

## Done (2026-11-24)
Options 1 + 2 with a 0.5 s pause (user worried about Wi-Fi load on an 802.11b setup; estimate: idle ~1 KB/s at 1 s,
~1.5-2 KB/s at 0.5 s, a few % airtime at most). `gc_client.Mailbox.begin()/end()` queues every write after the header
read (a read in between flushes first), the send ring read + send_tail write go last (goal StatusUpdate only when the batch body reached the connected part); `NintendontRAM.batch` sends
them all, then reads the replies; Dolphin and test fakes run the queue one by one. Expected check time ~1.7 s typical
(estimate, not measured on the Wii yet). Option 3 (kernel TCP_NODELAY) not tried.

---
_Migrated from the legacy notes repository (research/wii_link_latency.md; first committed 2026-11-24). Original content preserved; links and paths adapted to this records layout._

_Code, test and tool paths mentioned above still live in the legacy notes repository; see the migration report for the pending code move._
