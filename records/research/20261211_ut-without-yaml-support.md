# Universal Tracker: "Generating without a YAML" support

Question: does the Animal Crossing apworld already support the UT feature described in
`apworld-integration.md` under "Generating without a YAML"?

## Answer

Yes. The apworld implements the full pattern:

- `ut_can_gen_without_yaml = True` on `AnimalCrossingWorld` (`apworld/animal_crossing/world.py`).
- A static `interpret_slot_data(slot_data)` that returns the upgraded slot data. The return value tells UT to
  regenerate after connecting instead of generating immediately.
- `generate_early` reads `multiworld.re_gen_passthrough` through `ut_slot_data()`, then restores options with
  `ut_restore_options()` before any feature's `setup()` runs.
- `ut_restore_options` restores every option whose name is a slot_data key, excluding `UT_NOT_OPTIONS`
  (`villager_blacklist`, `starting_villagers`, `catalog_pools`, `starting_tool`, `death_link_trap_weights`),
  because those keys hold resolved values rather than option values.
- Random rolls that do not follow from options are stored as resolved slot_data and read back during regeneration:
  loans and loan checks, ball/fish/fossil tables, museum/catalog/radio goal data, catalog pools, starting tool,
  trap counts, beach hint count/letter, fossil seasons/series, and hourly music.
- Old seeds are upgraded to the current slot_data format before regeneration by `slot_data_upgrade.py`, using the
  same version steps as the client.

The apworld does not put options in a nested `"options"` dict like the documentation's minimal example. Instead,
each feature contributes its own slot_data keys, and the values that affect logic are either restored by matching
option name or consumed as resolved data by that feature's `setup()`.

## Test

Ran the existing UT-style regeneration checker against the default test YAML:

```
cd <repo>
source ignore/claude/scripts/ap_env.sh
python "$(readlink -f ignore/claude/tests/apworld/check_ut.py)" \
       "$(readlink -f ignore/claude/tests/apworld/yamls/default.yaml)"
```

The paths are made absolute before `ap_env.sh` changes directory to `ignore/Archipelago`. The checker prints
`ok default.yaml` and `ok seed tables (UT reads them from slot_data)`.

Result: `== 0 UT regen(s) failed`. The checker regenerates with `re_gen_passthrough = fill_slot_data()` and
incorrect/empty options, then compares location names, non-filler item pool and classifications, selected world
attributes, and reachability plus the completion condition for random received-item sets.

## Notes

Several options are intentionally not round-tripped by name because they only affect slot_data/client behavior,
not logic (for example `hourly_music`, villager index lists, `town_day`, bell credit amounts, Nook store thresholds,
beach hint percentage). During UT regeneration those slot_data-only values may be recomputed differently, but they do
not change locations, rules or the item pool. Options whose resolved result does affect logic are read back from
`world.ut` in the owning feature's `setup()`.
