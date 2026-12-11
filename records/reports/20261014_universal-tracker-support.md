# Universal Tracker support

_Report date: 2026-10-14; refreshed 2026-12-11._

## Summary

Universal Tracker (UT) can regenerate the Animal Crossing world from the real seed's slot_data instead of requiring a YAML. The apworld implements the full UT "generating without a YAML" pattern: `ut_can_gen_without_yaml = True`, a static `interpret_slot_data`, and `generate_early` reading `multiworld.re_gen_passthrough`. Random results that do not follow from options are stored as resolved slot_data and restored before feature setup runs.

## Implementation

- `AnimalCrossingWorld.ut_can_gen_without_yaml = True`.
- `interpret_slot_data(slot_data)` upgrades old seeds to the current slot_data format and returns it, which makes UT regenerate after connecting.
- `ut_slot_data()` exposes `multiworld.re_gen_passthrough[game]`; `ut_restore_options()` restores any option whose name is a slot_data key.
- Options that hold resolved values rather than option values are excluded from option restoration (`UT_NOT_OPTIONS`) and consumed by the owning feature instead.
- Old seeds keep working through `slot_data_upgrade.py` and the shared `slot_data_upgrades.json` steps.

## Verification

`tests/apworld/check_ut.py` compares a real seed against UT-style regeneration with empty and wrong options. A real Universal Tracker run (`run_ut_real.sh`) is also available when UT is installed. On 2026-12-11 the default test YAML passed both the regeneration comparison and the seed-table check with zero failures.

## Links

- [../research/20261014_universal-tracker.md](../research/20261014_universal-tracker.md)
- [0.7.0 release work](20261204_v070-gamecube-wii-work.md)
