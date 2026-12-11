# Bug passes (research, 2026-10-15)

Idea (user): Bug Availability like Fish Availability, passes split by where bugs live.

## Spawn areas per bug (INSECT_SPAWN tables, `src/actor/ac_set_ovl_insect.c`)
```
ON_TREE        Bagworm, Brown/Evening/Robust/Walker Cicada, Cockroach, Drone/Dynastid/Giant/Jewel/Longhorn/
               Mountain Beetle, Flat/Saw Stag Beetle, Purple Butterfly, Spider
ON_FLOWER      Cockroach, Ladybug, Mantis, Spotted Ladybug
RAINING_ON_FLOWER  Snail
FLYING_NEAR_FLOWERS_OR_AROUND  Common/Tiger/Yellow Butterfly (turned into ON_FLOWER or FLYING at :1842)
FLYING         Banded/Common/Darner/Red Dragonfly, Mosquito (+ Spirit, not a bug)
FLYING_NEAR_WATER  Firefly
ON_WATER       Pond Skater
IN_BUSH        Bell Cricket, Cricket, Grasshopper, Pine Cricket
ON_GROUND      Long Locust, Migratory Locust
UNDERGROUND    Mole Cricket
UNDER_ROCK     Pill Bug
ON_CANDY       Ant
ON_TRASH       Ant, Cockroach
```
- **Bee is not in the tables**: it comes out of bee trees (TREE_BEES / CEDAR_TREE_BEES / GOLD_TREE_BEES), placed by
  the daily grow (`mAGrw_SetTreeBlockLine(i, l_magrw_bee_table)`, `src/game/m_all_grow_ovl.c:999`) and spawned on
  shake (`bg_item_common.c_inc:1132`, mAc_PROFILE_BEE).
- Cockroach is an outdoor museum bug (trees, flowers, trash); No Cockroaches only removes the house ones.
- Island: `aSOI_ins_make_insect_island_range_data` (:1218) builds the island list; same hook runs there.

## Hook
- `pc_ap_insect_spawns(rows, n)` (`pc_ap_logic.c`, called at `ac_set_ovl_insect.c:2051`) already sees the rows
  (type, spawn_area, weight) right before the pick, after candy/trash limiting. Today it returns early with Vanilla
  odds; locking must run regardless.
- Picker `aSOI_ins_get_idx` (:1678): rolls over max(total, 100), so a weight-0 row is never picked (unlike fish,
  where all-zero picked row 0). After the pick, `spawn_area < FLYING_NEAR_FLOWERS_OR_AROUND` (:2059) else nothing
  spawns. So a locked row can keep its weight and get `spawn_area = aSOI_SPAWN_AREA_NOTHING`: that roll spawns
  nothing, the rest keep vanilla odds (same as fish passes).
- Bee: `mAGrw_SetHoneycombTree` (`m_all_grow_ovl.c:990`) tops up one bee tree per acre column that has none
  (record of existing ones, :841); standing bee trees stay. Early return there while the pass is locked: a new
  town gets no bee trees until the pass, after that they appear on the next daily grow.

## Depth (tool: `sim_bug_passes.py`, removed 2026-10-15 once built, in ignore/ git history; 20 solo seeds, default 0.4 yaml)
Passes replace filler; each bug's checks need its pass.
```
today          depth avg 15.4 (11-22), sphere 1 8.0, biggest sphere 42.9, progression 45.5%
5 bug passes   depth avg 16.9 (13-23), sphere 1 8.0, biggest sphere 36.0, progression 47.6%
```
+1.5 spheres, biggest sphere -7: a bit less than fish passes (+2.6 / -8), as expected (net + months already gate).

## Edge hours: 8 AM and 4 PM (player report, 2026-11-14)
Player: "4 o'clock appears as evening but I can catch day bugs (purple butterfly, longhorn beetle, common dragonfly)".
Not a bug. The game's bug tables use 6 bands of its own (`aSOI_TERM*`, include/ac_set_ovl_insect.h): 23-3, 4-7,
**8-15**, **16**, 17-18, 19-22. Our slots: Mn 4-8, Dy 9-15, Ev 16-20, Ni 21-3. A species counts for a slot only with
>= 2 spawn hours there (user rule 2026-10-06, dump_museum.py `MIN_HOURS`), so 8 AM (Mn, one hour of the 8-15 band)
and 4 PM (Ev, the 16 band alone) aren't on the Bugs page. June's 16 band (`l_insect_m6_t4`) is mostly day bugs:
exactly the reported three plus butterflies, darner dragonfly, ladybugs. Under Timesanity, entering Evening puts the
clock at its first hour, 4 PM (`l_slot_first_hour`), so the first hour of Evening always has these; evening bugs
(17-18 band) start at 5 PM. Fish are unaffected (fish `time_no` = our 4 slots).
Purple butterfly is a Tree Bugs bug (`ON_TREE` in the tables), so Tree Bugs alone opens it.

Fixed 2026-11-14 (user: both edges): under Timesanity `aSOI_hour_to_term` gets `pc_ap_insect_hour(hour)`
(hook in src/actor/ac_set_ovl_insect.c; mapping `pc_ap_timesanity_insect_hour`: 8 -> 7, 16 -> 17), so 8 AM uses the
4-7 band and 4 PM the 17-18 band. Checked: no bug in any month spawns only in the 16 band (each also in 8-15 or 17-18),
so nothing loses its only time; logic unchanged. test_pc_ap_timesanity `test_insect_hour`: at every hour the band
used has >= 2 hours in that hour's slot (fails without the mapping). Without Timesanity nothing changes (vanilla).
Not run in game: render tests are offline, which forces Timesanity off.

---
_Migrated from the legacy notes repository (research/bug_passes.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
