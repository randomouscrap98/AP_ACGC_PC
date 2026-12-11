# Shared C slot_data parser

_Report date: 2026-11-23._

## Summary

PC and GameCube now use one C parser for the raw slot_data JSON instead of a Python sidecar plus separate C readers. The parser feeds a plain struct used by the PC DLL and by the GC game, which removes a class of PC/GC disagreement.

## Implementation

- `pc_ap_slotdata_parse.c` parses the raw JSON in one pass; the GC client places the JSON in the mailbox and the game parses it.
- Missing keys keep the client's safe defaults; offline JSON goes through the same parser.
- The parser includes the slot_data upgrade step table so old seeds reach the current format before the feature code reads them.
- A one-pass key lookup replaced repeated scans; GC parse time measured about 0.8 ms typical and 2.7 ms largest in Dolphin.

## Verification

Parser tests on PC, GC mailbox/Dolphin tests, slot_data parse fixtures, and the compatibility suite. The one-pass change fixed a NUL-suffixed key edge case found in review.

## Links

- [0.7.0 work report](20261204_v070-gamecube-wii-work.md)
- [Universal Tracker support](20261014_universal-tracker-support.md)
