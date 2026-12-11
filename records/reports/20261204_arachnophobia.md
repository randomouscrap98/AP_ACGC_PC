# Arachnophobia option

_Report date: 2026-12-04._

## Summary

Arachnophobia removes spiders from the game and from AP logic when enabled. Bug Availability keeps the other tree bugs, and the museum/Bugs page no longer exposes a spider row.

## Implementation

- Apworld: Museumsanity skips the spider (no Catch/Donate location, no "Museum: spider"); the museum goal count follows the smaller item set.
- Client: spider availability and wanting are disabled everywhere, including the island; the Bugs page hides the row; checked/available counts skip it.
- Default off; slot_data version 8.

## Verification

Museumsanity and critter-menu tests, slot_data parse/compat fixtures, apworld yaml and sphere checks, PC/GC builds. In-game testing was still open.

## Links

- [0.7.0 work report](20261204_v070-gamecube-wii-work.md)
