# Fish last row rounding (angelfish never spawns)

2026-11-09, player report: October nights, Museumsanity fish Both, Medium River open, Small / Large / Pond locked,
dynamic odds; lots of crucian carp / small bass / goby, never an angelfish, about half the rolls empty.

## Cause (reproduced; fixed 2026-11-09)
- `aSOG_gyoei_get_idx_sub` (`src/actor/ac_set_ovl_gyoei.c`) starts `now_weight` at the total, subtracts each
  row's weight and checks `now_weight < 0.0f -> break` *before* `selected >= now_weight`. The last row only wins
  if the final subtraction lands on >= 0.
- Vanilla weights are integers: exact, lands on 0. Our scaled weights (`pc_ap_museumsanity_fish_spawns`,
  `_habitat`: 100/18 = 5.5555553 etc.) round in float32 (the game builds with `-msse2 -mfpmath=sse`).
- October night table `r_m10_t2`, angelfish last row, that state: final `now_weight` = -1.9e-05 -> the angelfish
  roll is an empty roll. Angelfish 0% instead of 33%, empty 83% instead of 50%.
- Depends on the exact weights: the same table with Small River open lands >= 0 (angelfish 26%, fine).
- Any table's last row can hit it under normalized / dynamic odds. Bugs: `ac_set_ovl_insect.c` subtracts from the
  roll instead (`selected_weight < 0 -> pick`), not the same failure.
- x87 builds hide it (excess precision): `test_pc_ap_fish_odds` only reproduces with `test_pc_ap_fish_odds.flags`
  (`-msse2 -mfpmath=sse`, as the game).

## Fix (2026-11-09)
- `pc_ap_museumsanity_fish_round` (last step of `pc_ap_fish_spawns`, normalized / dynamic only): every row x100
  (`PC_AP_FISH_WEIGHT_SCALE`), nearest whole number, at least 1 if above 0. Whole-number floats sum and subtract
  exactly (totals far below 2^24; town rating rates 0.5 / 0.75 / 0.875 are exact binary fractions). Odds change by
  under 1/100 of a row. `test_pc_ap_fish_odds` (SSE flags): angelfish 0% -> 33.3%, empty 83% -> 50%.
- Vanilla odds left alone (user, 2026-11-09 asked; my recommendation). Vanilla has the same cut-off in the 5-day
  half-month changeover (next term's rows x 1/6 .. 5/6; the changeover also lets next month's fish appear early,
  see [fish term changeover](20261202_fish-term-changeover.md)): the appended table's last row (goby, popeyed goldfish,
  killifish, angelfish, arapaima) can't spawn on some changeover days; those fish are nearly always in the current
  term's table too, so only a sliver is lost. Probably the same on the GameCube (single precision; not verified).

---
_Migrated from the legacy notes repository (research/fish_last_row_rounding.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
