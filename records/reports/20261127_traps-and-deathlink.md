# Traps and DeathLink

_Report date: 2026-11-27._

## Summary

Trap Percent turns filler items into traps (Bee, Gyroid Face, Resetti, Pitfall, Weed, Cockroach, Color), with per-kind weights and a cap so Bell Credits keep at least a quarter of the free filler slots. DeathLink sends on a bee sting and applies a weighted trap when a death is received.

## Implementation

- One trap list for seed traps and DeathLink; traps bypass QoL safeguards and show a red sender/trap toast.
- Bee traps spawn a swarm near the player; Gyroid Face clears after a reload; Resetti is postponed on a birthday; Pitfall only works on diggable ground; weeds last 2-3 days; Color tints the screen for ten minutes.
- DeathLink uses AP's option plus Death Link Trap Weights; received deaths queue at most three.
- Trap counts are stored in slot_data for Universal Tracker; Resetti traps also disable Instant text while active.

## Verification

PC and GC builds; `test_pc_ap_traps`, slot_data/compat tests, Wine trap and DeathLink harnesses, and Dolphin GC DeathLink end-to-end. Several visual cases remained unseen in game at the time (Color during the house-exit fade, second Color Trap ending on real colours, Pitfall ground check, face-edit during a Face trap).

## Links

- [../research/20261127_traps.md](../research/20261127_traps.md)
- [../research/20261127_trap-mechanics.md](../research/20261127_trap-mechanics.md)
- [0.7.0 work report](20261204_v070-gamecube-wii-work.md)
