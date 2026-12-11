# Spheres with the default yaml (2026-10-15)

Solo seeds, AP's own fill, 20 seeds, all defaults (`tests/apworld/yamls/default.yaml`). Tool:
`tests/apworld/sphere_report.py [yaml]` (run via ap_env.sh). Solo spheres only: in a multiworld other players'
items interleave, so these are the "alone" shape. Defaults now: Catalogsanity 5 pools x 15 with 0 pools open at
start, Fish/Bug/Fossil Availability progressive (with Single Fossils), Favor Pools 5 x 3, Shellsanity 3/month,
Museum Goal Percent 70, Shops Always Open, no starting tool.

## Pool
- 246 locations: Catch 80 (bugs/fish), Catalog 75 (5 x 15), Beach 36 (shells 3 x 12), Dig 25, Favor 15, Loan 15.
- 246 items: 117 progression (48%), 39 useful (16%: 36 museum items past the goal + 3 Progressive Nook Store),
  90 filler (Bell Credits: Modest 47, Small 35, Large 8).
  Progression = 69 museum items, 11 months + 3 time slots, 5 Progressive Catalog Pool, 4 Progressive Favor Pool,
  4 Progressive House, 3 tools, 5 fish items (Small/Medium/Large River, Pond, Sea), 5 bug items (Tree, Beetles,
  Flower, Ground, Flying), 8 fossil items (7 dinosaur series + Single Fossils).
- Start inventory: 1 month + 1 random time slot.

## Spheres
- Sphere 1: always 8 = 3 favors (pool 1) + 3 shells (start month) + 2 starting loan, any start slot (shops open).
  No catalog checks in sphere 1 any more (0 pools open), and still no museum checks (every one needs a tool plus
  now its fish/bug/fossil item).
- Sphere 2: 3-21 (avg 10): 15 when sphere 1 holds a Progressive Catalog Pool (pool 1), else 3-6 (another month's
  shells, the next favor pool).
- Depth 9-23 (avg 17.1). Long and flat: 100 of 334 spheres are <= 6 locations (a month's 3 shells, a favor pool's
  3, a single fish/bug/fossil item); largest sphere 51. Half the locations are reachable only by sphere 5-14
  (median 10). Big spheres (>= 30) come late (sphere 3-17) or never (5 of 20 seeds).

Per seed (start slot, then locations/progression items per sphere):
```
Night H 8/2 15/10 21/14 15/6 7/3 13/6 12/3 16/9 18/9 9/5 21/9 26/12 27/11 21/10 10/4 7/4
Evening 8/5 15/6 21/10 18/13 6/3 22/8 8/5 15/7 11/5 22/10 37/17 21/7 21/9 3/3 11/4 5/3 2/2
Morning 8/4 21/12 9/5 3/1 3/1 3/2 15/6 22/11 37/18 44/18 35/17 14/7 9/4 7/4 3/3 13/4
Morning 8/4 6/5 21/11 7/4 3/2 15/6 12/6 15/7 13/7 29/12 20/12 32/10 31/17 30/12 4/2
Morning 8/6 3/1 4/3 4/1 3/2 15/7 7/5 15/9 11/6 18/7 23/11 25/11 18/9 8/4 7/2 3/2 4/2 21/7 6/5 8/5 10/4 22/7 3/1
Night H 8/3 15/9 15/8 38/18 6/4 10/6 12/8 30/11 20/5 40/20 17/7 3/1 15/10 13/6 4/1
Evening 8/4 15/6 6/2 12/6 3/1 4/3 15/9 19/11 14/4 18/12 13/8 7/2 6/4 6/2 5/3 18/11 19/3 27/14 24/10 7/2
Day Hou 8/6 3/2 3/2 6/4 6/3 15/5 13/6 5/3 7/6 19/7 7/3 27/12 41/18 51/26 19/9 14/4 2/1
Evening 8/3 8/2 4/4 18/11 9/4 18/9 16/8 18/11 9/4 15/5 8/5 3/1 3/2 15/8 28/14 12/6 16/7 11/4 19/6 8/3
Evening 8/7 6/3 21/12 49/22 37/17 35/17 36/18 36/15 18/6
Night H 8/4 18/11 30/19 18/5 26/11 36/14 28/13 30/13 6/3 11/7 15/8 5/2 7/4 8/3
Evening 8/1 3/1 15/9 15/8 3/2 2/2 8/3 6/3 2/1 4/1 3/3 15/9 24/12 22/11 20/8 18/5 12/5 43/24 12/5 5/1 3/2 3/1
Day Hou 8/5 3/3 4/4 3/2 15/11 23/9 15/5 5/3 17/9 27/10 42/19 33/15 17/9 18/7 13/3 3/3
Night H 8/2 15/6 9/5 3/2 6/3 6/2 4/1 15/6 3/2 17/11 19/10 34/18 13/8 36/15 42/20 12/5 4/1
Day Hou 8/5 3/3 15/8 13/5 6/3 10/4 5/3 4/2 3/2 15/11 39/17 45/25 40/16 23/5 14/7 3/1
Night H 8/3 3/2 3/2 3/1 3/2 2/1 15/6 18/11 21/15 25/9 34/16 9/5 6/3 5/4 3/3 44/22 34/9 8/3 2/0
Evening 8/7 3/1 3/1 15/10 9/4 10/3 10/4 6/4 8/2 10/4 17/9 28/13 29/13 19/7 24/13 18/8 23/10 6/4
Night H 8/7 3/3 3/3 3/2 15/5 6/4 30/14 27/9 24/14 25/11 3/2 11/4 6/3 6/6 18/9 50/17 8/4
Day Hou 8/2 18/11 18/7 3/2 5/2 15/6 19/11 25/11 19/7 26/17 36/13 17/8 18/11 10/7 5/1 4/1
Night H 8/5 21/10 6/4 3/2 6/2 3/2 5/2 4/1 3/1 15/6 7/4 27/14 43/18 18/7 34/19 19/7 10/5 3/2 3/2 8/4
```

## Compared with other games (2026-10-15, 10 solo seeds each)
Tool: `tests/apworld/sphere_compare.py "<game>" [yaml]` (any installed world; event locations left out).
FRLG = vyneras/Archipelago release 1.1.5 (pokemon_frlg.apworld in the clone's gitignored custom_worlds/;
needs `setuptools<81` for pkg_resources, installed in .venv-musl). OoT = core AP 0.6.7. OoT and FRLG unchanged.

| game | locations | progression | useful | sphere 1 | spheres 1+2 | depth avg (range) |
|---|---|---|---|---|---|---|
| Animal Crossing (defaults now) | 246 | 48% | 16% | 8 (3%) | 19 (8%) | 16.8 (9-23) |
| Animal Crossing (2026-10-13 defaults) | 205 | 63% | 1% | 27 (13%) | 60 (29%) | 7.9 (5-12) |
| Ocarina of Time | 263 | 39% | 23% | 22 (8%) | 37 (14%) | 23.8 (14-35) |
| Pokemon FRLG | 239 | 23% | 28% | 4 (2%) | 6 (3%) | 14.6 (12-18) |

FRLG: 4, 2, 8, 21 is the same fixed opening every seed. OoT: steady 10-25 per sphere, long tail of 1-5 location
spheres. AC is now OoT-like in depth, with smaller spheres (OoT's sphere 1 is still ~3x AC's).

## What changed since 2026-10-13
| | 2026-10-13 | now |
|---|---|---|
| locations | 205 | 246 (+36 shells, +5 favors; catalog 75 both) |
| progression | 130 (63%) | 117 (48%; museum now 70% goal, rest useful; + availability/favor pool items) |
| sphere 1 | 10-27 (avg 22; 27 with shops open) | 8 every seed |
| spheres 1+2 | avg 50-60 | avg 18 (11-29) |
| depth | 5-12 (avg 7.8) | 9-23 (avg 17.1) |
| rank in all-games depth table below | 48th of 76 (7.2) | ~14th of 76 (16.8, between Kingdom Hearts 2 and The Wind Waker) |
Causes: sphere 1 lost catalog pool 1 (15; 0 pools at start) and favors shrank to the 3 of pool 1; shells add 3.
Depth doubled because museum checks now also need their fish/bug/fossil availability item, the favor and
catalog pools open one at a time, and shells open one month at a time.

## Previous (2026-10-13 defaults: 5 x 15 with pool 1 open, favors 10, all fish/bugs/fossils available)
- 205 locations; 130 progression (63%), 3 useful, 72 filler. Sphere 1 27 (favors 10 + pool 1 15 + starting loan 2;
  10 for a Morning start before Shops Always Open). Depth 5-12, mostly 6-9.
- Variants then (40 seeds, favors 10, 5 x 15): random starting tool sphere 1 avg 41 (shops open: 46), depth 6.6;
  shovel was the strongest tool (all 25 fossils), net the weakest (depends on the month's bugs).
- Catalogsanity off then: 130 locations, 97% progression, sphere 1 10-12, depth 5-10.
- Museum Goal Percent 85 vs 70: progression 56% vs 48%, sphere 1 and depth unchanged (fill noise only).
- Season locked vs dynamic fossils: same overall; season locked spreads some fossil checks 2-5 spheres later.

## Not measured
Real-time cost per sphere (e.g. how many in-game days a catalog pool or a month's shells take, favors per day).

## All installed games (2026-10-14, 5 solo seeds each, default options)
Tool: `tests/apworld/sphere_compare_all.sh` (sphere_compare.py per game, TIMEOUT 180 s). Clone = AP 0.6.7 core
worlds + FRLG custom. No ROMs needed (output step skipped). Final Fantasy failed (not looked into).
Depth median 9.4 (mean 11.5); games with >= 150 locations: median 11.7. Animal Crossing 7.2: 48th of 76.
The Animal Crossing row is the 2026-10-13 defaults; current defaults give 16.8 (~14th), see above. The table
was not rerun.

| game | locations | progression | sphere 1 | spheres 1+2 | depth avg (range) |
|---|---|---|---|---|---|
| Hollow Knight | 203 | 66% | 1% | 2% | 46.2 (40-51) |
| Stardew Valley | 472 | 74% | 6% | 12% | 41.4 (31-56) |
| Heretic | 502 | 24% | 3% | 4% | 26.8 (24-30) |
| A Link to the Past | 259 | 47% | 12% | 17% | 25.8 (22-30) |
| Yacht Dice | 94 | 72% | 6% | 18% | 22.4 (18-26) |
| Ocarina of Time | 263 | 39% | 8% | 14% | 20.6 (14-32) |
| Yu-Gi-Oh! 2006 | 84 | 90% | 8% | 16% | 19.8 (16-22) |
| Satisfactory | 378 | 46% | 11% | 21% | 19.6 (17-23) |
| DOOM II | 453 | 27% | 2% | 4% | 19.0 (17-22) |
| DOOM 1993 | 348 | 30% | 3% | 5% | 18.8 (16-21) |
| Overcooked! 2 | 43 | 65% | 7% | 13% | 18.2 (15-21) |
| Links Awakening DX | 220 | 71% | 0% | 3% | 17.2 (16-19) |
| Kingdom Hearts 2 | 643 | 32% | 4% | 8% | 17.0 (13-19) |
| The Wind Waker | 108 | 60% | 7% | 13% | 16.4 (15-19) |
| Pokemon Emerald | 194 | 17% | 7% | 14% | 16.4 (14-21) |
| Yoshi's Island | 191 | 20% | 5% | 11% | 16.2 (14-20) |
| Mega Man 3 | 64 | 34% | 4% | 10% | 16.2 (15-18) |
| Jak and Daxter | 239 | 82% | 21% | 41% | 15.4 (12-18) |
| Celeste (Open World) | 233 | 45% | 3% | 8% | 15.4 (14-17) |
| SMZ3 | 316 | 38% | 12% | 21% | 15.0 (11-18) |
| Pokemon FireRed and LeafGreen | 239 | 23% | 2% | 3% | 14.6 (12-18) |
| Starcraft 2 | 232 | 46% | 2% | 4% | 14.2 (11-18) |
| EarthBound | 251 | 19% | 5% | 10% | 13.2 (12-16) |
| Muse Dash | 90 | 54% | 11% | 22% | 13.0 (10-17) |
| Kingdom Hearts | 511 | 36% | 17% | 28% | 13.0 (8-19) |
| Shivers | 76 | 54% | 13% | 26% | 12.8 (11-16) |
| Paint | 130 | 20% | 8% | 12% | 12.4 (10-14) |
| Kirby's Dream Land 3 | 65 | 45% | 14% | 17% | 12.4 (11-15) |
| Raft | 154 | 23% | 8% | 17% | 12.0 (11-13) |
| Pokemon Red and Blue | 161 | 23% | 2% | 7% | 11.4 (10-13) |
| Super Mario World | 108 | 27% | 5% | 6% | 11.2 (9-15) |
| Bumper Stickers | 100 | 63% | 12% | 17% | 11.2 (10-14) |
| Blasphemous | 304 | 74% | 26% | 41% | 11.2 (8-14) |
| Mega Man 2 | 44 | 41% | 5% | 13% | 10.8 (8-13) |
| Landstalker - The Treasures of King Nole | 291 | 15% | 10% | 21% | 10.2 (8-12) |
| Faxanadu | 110 | 22% | 1% | 5% | 10.0 (9-11) |
| Mario & Luigi Superstar Saga | 556 | 7% | 10% | 21% | 9.8 (7-13) |
| Inscryption | 100 | 30% | 8% | 22% | 9.6 (8-11) |
| Bomb Rush Cyberfunk | 247 | 73% | 4% | 11% | 9.2 (8-11) |
| Civilization VI | 148 | 36% | 19% | 29% | 9.0 (9-9) |
| Sonic Adventure 2 Battle | 206 | 58% | 14% | 30% | 8.8 (7-10) |
| The Witness | 132 | 11% | 20% | 35% | 8.6 (7-10) |
| Dark Souls III | 1190 | 7% | 6% | 15% | 8.4 (8-9) |
| Super Mario Land 2 | 53 | 53% | 23% | 38% | 8.2 (5-10) |
| Timespinner | 180 | 14% | 3% | 11% | 8.0 (6-10) |
| The Legend of Zelda | 155 | 26% | 2% | 16% | 7.8 (7-9) |
| Risk of Rain 2 | 187 | 14% | 9% | 22% | 7.8 (7-9) |
| Wargroove | 38 | 50% | 26% | 36% | 7.2 (6-9) |
| Animal Crossing | 205 | 46% | 13% | 34% | 7.2 (5-9) |
| Hylics 2 | 133 | 17% | 14% | 26% | 7.0 (5-9) |
| A Hat in Time | 227 | 48% | 30% | 40% | 7.0 (5-10) |
| Meritous | 104 | 9% | 24% | 25% | 6.8 (6-7) |
| Lingo | 155 | 6% | 12% | 23% | 6.8 (5-9) |
| Terraria | 63 | 16% | 63% | 69% | 6.6 (5-10) |
| Saving Princess | 36 | 47% | 19% | 39% | 6.6 (6-8) |
| Super Mario 64 | 149 | 81% | 3% | 17% | 6.4 (5-8) |
| Castlevania 64 | 213 | 11% | 14% | 37% | 6.4 (5-7) |
| TUNIC | 302 | 21% | 35% | 67% | 6.2 (5-8) |
| Subnautica | 131 | 53% | 8% | 24% | 6.2 (6-7) |
| MegaMan Battle Network 3 | 263 | 16% | 16% | 30% | 6.2 (5-7) |
| Factorio | 179 | 32% | 18% | 39% | 5.8 (5-6) |
| Castlevania - Circle of the Moon | 124 | 10% | 8% | 30% | 5.8 (5-8) |
| shapez | 139 | 22% | 13% | 21% | 5.6 (4-7) |
| DLCQuest | 29 | 28% | 3% | 21% | 5.6 (5-6) |
| Aquaria | 219 | 12% | 7% | 41% | 5.4 (4-7) |
| Undertale | 48 | 27% | 19% | 42% | 5.2 (5-6) |
| Celeste 64 | 40 | 85% | 22% | 49% | 5.2 (4-6) |
| Lufia II Ancient Cave | 35 | 29% | 14% | 29% | 5.0 (5-5) |
| ChecksFinder | 25 | 100% | 20% | 40% | 5.0 (5-5) |
| Adventure | 24 | 33% | 42% | 63% | 4.8 (3-7) |
| VVVVVV | 20 | 60% | 30% | 55% | 4.6 (4-5) |
| Donkey Kong Country 3 | 180 | 75% | 25% | 65% | 4.6 (4-5) |
| Choo-Choo Charles | 691 | 5% | 81% | 96% | 3.6 (3-5) |
| A Short Hike | 131 | 50% | 63% | 92% | 3.4 (3-4) |
| APQuest | 6 | 50% | 33% | 70% | 3.0 (3-3) |
| Noita | 109 | 6% | 100% | 100% | 1.0 (1-1) |

---
_Migrated from the legacy notes repository (research/spheres_defaults.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
