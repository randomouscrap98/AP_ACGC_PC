# Backwards-compat fixtures

One folder per release, written once by `freeze.sh <release>` at release time and **never regenerated**
(`--force` only for a release that isn't out yet). Rules and the version bump policy: [`docs/reference.md`](../../docs/reference.md) "Versions".

Per release:
- `yamls/`: the apworld test yamls that generated then. [`tests/apworld/check_compat.py`](../apworld/check_compat.py): they must still load, with no
  unknown option keys.
- `ids.json`: every item / location name -> id.
- `option_values.json`: every option's possible values (`option_values.py`). [`tests/apworld/check_compat.py`](../apworld/check_compat.py): for an
  option whose key is in slot_data, a change while slot_data_version is unchanged fails "bump it". [`tests/apworld/check_compat.py`](../apworld/check_compat.py): all still there, same ids.
- `slot_data/*.json` + `expected/*.txt`: slot_data of one seed per yaml, and what that release's client parsed
  (`key=value`). `test_compat_slotdata.cpp`: upgrade + parse, compare the listed keys only.
- `tables.json` (0.5.0 only, hand-made, not written by `freeze.sh`: keep it when re-freezing): the client's
  built-in pass / fossil series tables before they moved into slot_data (fish there: per fish passes + the old river
  table; slot_data now has per-area entries, `test_compat_slotdata` checks they mean the same). `test_compat_slotdata.cpp`: every blob of
  the release parses to exactly these. `tests/tables_0_5_0.h` is the same data for the C unit tests.
- `ap_state.ini`, `ap_settings.ini`: sidecars with non-default values. `test_pc_ap_logic.c` (`test_compat_sidecars`):
  load + save, every old key=value still there.

A failure is a bug, or a deliberate change: then edit that one expected file (slot_data) or add the key to
`t_compat_changed` (sidecars), never re-freeze an old release.

Bump reminder: while the current version equals a frozen release's, a new item/location id or slot_data key
(`check_compat.py`, newest release) or a new sidecar key (`test_pc_ap_logic.c`) fails with "bump it". Bump once per
release ([`docs/reference.md`](../../docs/reference.md) "Versions").
