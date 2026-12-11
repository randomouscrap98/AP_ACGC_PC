# GameCube / Dolphin port

_Report date: 2026-11-19._

## Summary

The AP code was brought to the matching GameCube decomp so the same apworld and slot_data can drive a patched ISO in Dolphin or on real hardware. The GC build keeps the PC item/location ids and logic, replaces the DLL connection with a memory-card mailbox, and ships as an ISO patch from the apworld.

## Implementation

- A new GC target compiles the shared AP modules; the PC-only port plumbing is isolated under `TARGET_PC` where possible.
- AP state lives in a separate memory-card file next to the town save; the title refuses Start when the card's town is not this slot's.
- The GameCube client connects through Dolphin memory or the Wii loader and exposes Items/Checks tabs, diagnostics, sync batching and connection state.
- The patcher builds a patched ISO (about 28 MB) from a user-supplied USA disc image and is available from the launcher and command line.

## Verification

Dolphin end-to-end harnesses cover new town, checks, pause menu, Save/Date & Time, settings, traps and DeathLink; a user full-seed Dolphin run and a Wii play session followed. The 0.7.0 report lists the remaining unseen cases.

## Links

- [../research/20261119_gamecube-port.md](../research/20261119_gamecube-port.md)
- [../research/20261120_gamecube-client-tabs.md](../research/20261120_gamecube-client-tabs.md)
- [../research/20261120_gamecube-playtest.md](../research/20261120_gamecube-playtest.md)
- [0.7.0 work report](20261204_v070-gamecube-wii-work.md)
