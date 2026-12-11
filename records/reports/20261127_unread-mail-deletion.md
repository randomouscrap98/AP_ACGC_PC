# Unread mail deletion

_Report date: 2026-11-27._

## Summary

Unread letters can now be thrown away, with one hard rule: a letter containing a present is never deleted. The change is a shared decomp enhancement (not a GC-only patch), always on, with the vanilla Yes/Quit confirmation.

## Implementation

- The X-mark bulk delete and the single-letter "Throw Away" row no longer require a read letter.
- Present letters and the player's own unsent letter are kept; the post-office saved-letter path is covered too.
- The single-letter menu works indoors as well as outdoors.

## Verification

Decomp build and tests; user tested X-marking unread letters and Throw All Away. It was not run in game for every menu/letter type at the time.

## Links

- [../research/20261127_unread-mail.md](../research/20261127_unread-mail.md)
- [0.7.0 work report](20261204_v070-gamecube-wii-work.md)
