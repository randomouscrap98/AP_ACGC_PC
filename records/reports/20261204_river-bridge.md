# River Bridge item

_Report date: 2026-12-04._

## Summary

The River Bridge option adds an AP item that gates Tortimer's third river bridge. Without the item he never offers; with it he can offer once per day and the player chooses the spot.

## Implementation

- `pc_ap_bridge_mode()` has three states: vanilla, option-on-without-item, and item-owned daily offer.
- The offer skips Gulliver's day and pauses while a bridge is pending; each offer walks upstream through the reserved bridge spots.
- One bridge only; multi-bridge would need additional FG writes and a footstep-sound global.
- The item is useful and takes the first filler slot.

## Verification

`test_bridge_mode`, slot_data/compat parse cases, apworld yaml/sphere checks and PC/GC builds. User in-game testing was still open.

## Links

- [../research/20261204_river-bridge.md](../research/20261204_river-bridge.md)
- [0.7.0 work report](20261204_v070-gamecube-wii-work.md)
