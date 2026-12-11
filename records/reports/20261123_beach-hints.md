# Beach hints

_Report date: 2026-11-23._

## Summary

An AP hint can now wash up on the town beach. Picking it up asks the server for a real hint on one of the player's own unchecked, unhinted locations. The feature is controlled by Beach Hint Percentage and optionally a letter with the hint text.

## Implementation

- Per-seed hint count = percentage of the player's own locations, fixed at generation and stored in slot_data.
- The item replaces a shell draw slot; pickup sends a LocationScouts request with `create_as_hint=2`.
- Targets are uniform random among the player's own unchecked, unhinted locations; when the count is exhausted or no target remains, spawning stops.
- Pickup is refused when disconnected, or when the letter option is on and pocket letters are full.

## Verification

PC and GC builds; Wine/harness pickup tests; user-tested on Wii (spawn, pickup, server hint, letter). Open cases are refusal with full letters/disconnected and the option-off path.

## Links

- [../research/20261123_beach-hints.md](../research/20261123_beach-hints.md)
- [0.7.0 work report](20261204_v070-gamecube-wii-work.md)
