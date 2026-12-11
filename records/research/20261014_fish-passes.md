# Fish passes (what-if, 2026-10-14)

Idea (user): passes that don't block access, they just stop fish spawning in a water area until received.

## Code
- Hook exists: `pc_ap_fish_spawns(rows, n)` (`pc/src/pc_ap_logic.c:889`, called from `aSOG_gyoei_set_with_list`
  `src/actor/ac_set_ovl_gyoei.c:1745`) gets the candidate rows (type, spawn_area, weight) right before the roll.
- Catch: the picker (`aSOG_gyoei_get_idx_sub`, `ac_set_ovl_gyoei.c:1342-1380`) picks the FIRST row when every weight
  is 0 (selected 0 >= now 0). So a locked row needs weight 0 AND an invalid area (`aSOG_SPAWN_AREA_NUM`): the pick
  then fails `spawn_area < aSOG_SPAWN_AREA_NUM` (`:1601`) and nothing spawns. A few lines in the existing hook.
- Unchecked: whether the fishing tourney (`aSOG_RANGE_PROC_FISHING_EVENT`) goes through the same hook (a locked
  river could break the contest), and the coelacanth/whale extras' area values in the shared buffer.

## Fish per area (FISH_SPAWN tables)
River 29 (Killifish also Pond), Sea 4 + Coelacanth (rain extra), Pool 3 (Brook Trout, Giant Catfish, Giant
Snakehead), Pond 3 (Crawfish, Frog, Killifish), Waterfall 1 (Large Char), River mouth 1 (Salmon, also River).
OFFING is in the enum but unused by the tables.

## Depth (tool: `sim_fish_passes.py`, removed 2026-10-15 once built, in ignore/ git history; 20 solo seeds, default yaml)
Passes replace filler; a fish's checks need a pass of any of its areas.
```
today                              depth avg  7.4 (5-10),  sphere 1 27.0, biggest 49.5, progression 45.9%
2 passes (fresh/sea)               depth avg  7.5 (6-9),   sphere 1 27.0, biggest 51.9, progression 46.8%
3 passes (river/pond+pool/sea)     depth avg  8.0 (7-10),  sphere 1 27.0, biggest 50.8, progression 47.3%
4 passes (river/pond/upriver/sea)  depth avg  8.4 (6-12),  sphere 1 27.0, biggest 46.9, progression 47.8%
```
- Small gain: +0.1 / +0.6 / +1.0 spheres. Fish are already gated by the rod, months and time slots, so a pass
  mostly lands where those already were. The River Pass (29 of 40 fish) acts like a second rod.
- Catalog off: no filler to replace (1 Bell Credit), so passes would need more locations. Not simulated.

## Why so little: what our items gate (default yaml, seed 1, 205 locations)
- 94 progression items, but 69 are museum donation items: goal-only, they gate 0 locations. 25 items gate anything.
- Locations lost when an item group is removed (everything else owned): Catalog Pools (4) 60, rod 40, net 40,
  time slots (3) 31, shovel 25, months (11) 19, Progressive House (4) 13. One month alone (July): 0, since most
  critters appear in several months (OR logic).
- Random arrival order of the 25 gating items (30 orders): 0% -> 13% of locations, 30% -> 36%, 50% -> 48%,
  70% -> 75%, 100% -> 100%. Roughly linear: not "a few items open everything".
- Conclusion: few real gates, and they're parallel (tools, slots, months open their own groups in any order).
  Only Progressive House and Catalog Pool are chains. Depth needs chains or stacked gates (e.g. store tier AND pool),
  not more parallel gates like fish passes.

## River split by shadow size (2026-10-15, user idea; 0.4 defaults)
Only 2 river fish live elsewhere too (Killifish: river + small ponds; Salmon: river + mouth): 27 are river-only.
Sizes from `gyoei_type[]` (`src/actor/ac_gyoei_type.c_inc`), river-only: XXS 6, XS 9, S 1 (Eel), M 4, L 5,
XL 1 (Stringfish), XXL 1 (Arapaima). Split used: Small = XXS, Medium = XS + S, Large = M and up; the waterfall
(Large Char, L) and river mouth count as river.

`SEEDS=20`, default yaml at 0.4 (Favor Pools, Shellsanity 3, fossil series): the baseline changed a lot from the
0.3 run above (depth 7.4 -> 13.2, sphere 1 27 -> 8).
```
today                              depth avg 13.2 (10-17), sphere 1 8.0, biggest 50.2, progression 43.1%
2 passes (fresh/sea)               depth avg 14.3 (9-19),  sphere 1 8.0, biggest 46.4, progression 43.9%
3 passes (river/pond+pool/sea)     depth avg 14.0 (9-20),  sphere 1 8.0, biggest 48.9, progression 44.3%
4 passes (river/pond/upriver/sea)  depth avg 14.4 (11-20), sphere 1 8.0, biggest 47.0, progression 44.7%
5 passes (river S/M/L, pond, sea)  depth avg 15.8 (11-23), sphere 1 8.0, biggest 42.1, progression 45.1%
```
Fish per pass (5 passes): Small River 7, Medium River 10, Large River 13, Pond 6 (incl. Killifish), Sea 5.
- 5 passes: +2.6 spheres and the biggest sphere 8 smaller; area-only passes +0.8 to +1.2. Splitting the one big
  gate is what helps. 20 seeds, wide min/max: treat differences under ~1 sphere as noise.

## Tourney, locked spots, "Pool" (2026-10-15, code reading)
- "POOL" spawn area = the lake on the river (`aSOG_SPAWN_AREA_POOL` /* river pool */, needs block kind POOL, the
  tourney acre), NOT a pond. Pool fish: Brook Trout (S), Giant Catfish (XL), Giant Snakehead (XL). Ponds
  (`aSOG_RANGE_PROC_POOL`, "pool here refers to ponds" in the decomp) = POND area: Crawfish, Frog, Killifish.
  The tables earlier in this file call the lake "Pool" and the ponds "Pond"; the 5-pass sim put the lake under the
  Pond Pass.
- Fishing tourney: in river acres with the lake, a bridge or the waterfall, 75% of spawns use the tourney list
  (`f_event`: Small Bass 10 / Bass 70 / Large Bass 20, all RIVER area), else the normal river list
  (`aSOG_gyoei_check_fishing_event`, `ac_set_ovl_gyoei.c:1901`). It goes through the same `pc_ap_fish_spawns`
  hook. The judge (`ac_ev_angler_move.c_inc:307`) only measures basses handed to him (others: "give me"/refuse
  talk). Nothing waits for a fish to exist: with the basses locked the contest just can't be entered with a fish.
- Spawning is one attempt per acre entry (set manager runs `aSOG_gyoei_set` on the acre transition): a failed pick
  = no fish from that roll. Keeping a locked row's weight and only making its spawn area invalid keeps vanilla
  odds and leaves that roll empty ("the spot doesn't spawn"); weight 0 instead would hand its share to the others
  (and all-zero picks the first row, see above). [U] whether one roll = one fish or several per acre: read
  `aSOG_gyoei_set` callers only, not the whole set manager loop.

---
_Migrated from the legacy notes repository (research/fish_passes.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
