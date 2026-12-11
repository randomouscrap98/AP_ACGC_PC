# Radiosanity and the Music goal

_Report date: 2026-11-26._

## Summary

K.K. songs became AP items. A received song goes straight into the house's music list; playing it for two seconds on a stereo at home sends its Aircheck check. A random subset of the 55 songs is chosen per seed, and the Music goal asks the player to listen to a percentage of that subset.

## Implementation

- Options: Radiosanity, Radiosanity Song Count, Radiosanity Aircheck (out-of-logic villager-house playback), Music Goal Percent.
- Item names are "Radio: <song>", checks "Aircheck: <song>"; the stereo grid shows the AP logo on owned, unlistened songs.
- K.K. does not give subset songs, and seed songs cannot be taken out of the stereo.
- The subset and goal count are stored in slot_data so Universal Tracker regenerates the same song set.

## Verification

PC and GC builds, unit tests for the module and menus, a render-test stereo scene, and a user listen test on GC. Remaining open cases are in the 0.7.0 report and todo.

## Links

- [0.7.0 work report](20261204_v070-gamecube-wii-work.md)
