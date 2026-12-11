# Universal Tracker (UT) support (2026-10-14)

Players report wrong logic in UT. UT has no logic of its own: it regenerates our world and runs our rules.
Source read: github.com/FarisTheAncient/Archipelago, branch `tracker`, `worlds/tracker/`, release Tracker_v0.3.5
(2026-10-11). Docs there: `docs/apworld-integration.md`, `docs/re-gen-passthrough.md`.

## How UT regenerates
- On connect: calls `world.interpret_slot_data(slot_data)` if present (TrackerCore.py:220-231); truthy return ->
  `multiworld.re_gen_passthrough = {game: value}` and a fresh generation. `multiworld.generation_is_fake = True`.
- Runs only generate_early, create_regions, create_items, set_rules, connect_entrances, generate_basic
  (TrackerCore.py:380-417). No fill, no fill_slot_data.
- `ut_can_gen_without_yaml = True` (class bool): UT generates from an empty yaml (all defaults). With a static/class
  `interpret_slot_data` it regens with its return value; else passes raw slot_data. Options are NOT applied by UT:
  the world must copy them from `re_gen_passthrough[game]` in generate_early.
- Precollected (push_precollected) non-event items are DROPPED (TrackerCore.py:365-369): start inventory comes from
  the server's received items. State = server items (+ manual items); classification = regen world's create_item
  OR the server's flags (TrackerCore.py:449-453); only `.advancement` items count.
- Other hooks: glitches_item_name, disable_ut, location_id_to_alias, deferred entrances, tracker_world (maps),
  explain_* commands, custom_ut_sort. Needs AP 0.6.2+.
- Minimal example: core AP `worlds/marioland2/__init__.py` (ut_can_gen_without_yaml line 59, generate_early
  passthrough 102-109, static interpret_slot_data 468-470). Bigger: TUNIC, Witness (`universal_tracker.py`).

## What breaks for us (no UT hooks at all)
- Catalog pools rolled again: different pool membership -> wrong catalog gating.
- Without the yaml: defaults for every option. Random options in the yaml are rolled again.
- Museum goal: regen picks its own progression set; OR with server flags over-counts (goal in logic early). Minor.
- NOT a problem (precollected ignored): starting month/slot/tool.

## Slot data size (measured, default-ish seed)
- 1,713 bytes compact JSON; catalog_pools 396 (75 items; ~3 KB at the 575 max).
- Museum progression (74 items): ~220 bytes as indices, ~450 as item ids. starting_tool ~20.

## slot_data size vs other games (measured 2026-10-14)
Default options, one player, compact JSON (`json.dumps(..., separators=(",", ":"))`), via
`setup_solo_multiworld` + fill + `fill_slot_data` in our Archipelago clone. No slot_data limit as such; the client's
max packet is 16 MB (`CommonClient.py:311`).

| Game | slot_data |
|---|---|
| The Legend of Zelda | 61 B |
| A Link to the Past | 663 B |
| Pokemon Emerald | 957 B |
| Animal Crossing (before UT keys) | 1,716 B |
| Animal Crossing (with UT keys) | 2,205 B |
| Pokemon Red and Blue | 2,699 B |
| The Wind Waker | 4,104 B |
| Links Awakening DX | 4,208 B |
| Pokemon FireRed and LeafGreen | 28,448 B |

Ocarina of Time: no number (slot_data seems to need the output step). Super Metroid: not in our clone.

## Built (2026-10-14)
- world.py: `ut_can_gen_without_yaml`, static `interpret_slot_data` (returns slot_data), `ut_restore_options`
  (every option with a slot_data key of its name, except UT_NOT_OPTIONS), then generate_early replaces its rolls
  with the stored `starting_tool`, `museum_progression` (item ids), `museum_goal_count`, `loans`, `loan_checks`,
  `catalog_pools`, `catalog_goal_count`. Tolerant: missing keys keep the default / the roll (user: forever).
- Test: `ignore/claude/tests/apworld/check_ut.py` (in apworld/run.sh): real seed vs UT-style regen with a different seed
  and wrong options (empty yaml, next yaml); compares locations, non-filler pool + classes, rolls, reachability
  for 40 random item sets. Verified it fails with the passthrough disabled.
- Real UT check (2026-10-14): UT v0.3.5 copied into the gitignored clone as `ignore/Archipelago/worlds/tracker`
  (from github.com/FarisTheAncient/Archipelago, tag Tracker_v0.3.5, folder worlds/tracker). Re-copy after recreating
  the clone. `ignore/claude/tests/apworld/run_ut_real.sh`: AP Generate + Main seed, slot_data json round trip into UT's
  TrackerCore (yamlless path, as for us always), then sphere by sphere like UT's fuzzer_hook.py: UT in-logic set
  must equal each sphere. All 21 yamls pass. With our passthrough disabled it fails at sphere 0 (wrong catalog
  items in logic): the player-reported bug. Not in run.sh (needs UT installed).

---
_Migrated from the legacy notes repository (research/universal_tracker.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
