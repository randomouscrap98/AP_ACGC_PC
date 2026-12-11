# Fish term changeover (next month's fish spawn early)

2026-12-02, player report: arapaima caught on June 29. The wiki and the in-game Fish page both say July-September.
Setup: Dynamic Critter Odds, Fish Availability Progressive with only Large River Fish received.

## Short version
- Vanilla: ACGC seasons are half-month terms, and the game blends in the next term's table for up to 5 days before
  the boundary. July's arapaima row is therefore in the river list on June 26-30.
- The spawn table is not wrong. Vanilla only makes it rare: the next-term row keeps its 1/6 .. 5/6 term weight
  (arapaima is weight 1 of 100).
- Dynamic odds is what makes it common: normalization runs on the already-merged list, so a next-term-only species
  gets a full equal species share, then x6 for being wanted. The term discount disappears.
- Progressive Large River does not cause it. It only leaves the arapaima row open; without the pass,
  `pc_ap_museumsanity_fish_lock` would turn its row into "spawn nothing".

## Vanilla mechanics
`aSOG_gyoei_chk_term_info` (`src/actor/ac_set_ovl_gyoei.c`) uses half-month terms:

```c
now_term = (month - 1) * 2;
if (day > 15) now_term++;                 // second half of the month
next_term = now_term == 23 ? 0 : now_term + 1;
```

`aSOG_gyoei_make_range_data` then appends the current term's list and, if the transition is active, the next term's
list scaled by the inverse rate. `aSOG_TERM_TRANSITION_MAX_DAYS` is 5 (`include/ac_set_ovl_gyoei.h`), and
`aSOG_gyoei_renew_term_info` picks a saved offset 0-5 days:

- transition starts at the next term's start (the 1st or 15th) minus 0-5 days,
- the current-term rate array is `5/6, 4/6, 3/6, 2/6, 1/6` for 0-4 days after that start,
- the next term gets `1 - current rate`, so its rows run 1/6 .. 5/6.

For June 16-30 the current term is 11 (June second half) and the next is 12 (July first half):

- `r_begining_june` (`r_m6_t0/t1/t2`) has no arapaima.
- `r_begining_july` has it in `r_m7_t0` and `r_m7_t2`, weight 1 of a 100-weight list. `r_m7_t1` (9 AM-3:59 PM)
  has no arapaima, so it can only show in morning / evening / night.
- With offset 2-5 the transition is already running on June 29 (6/26-6/30 overall), so the July row is in the
  merged list. On June 29 its next-term share is 1/6 .. 4/6 of 1%; on June 30 it can reach 5/6 of 1%.

Most months repeat the same tables for both half-month terms, so the visible effect is at month boundaries like
June/July where the two month tables differ.

## Dynamic odds makes it common
The AP hook (`pc_ap_fish_spawns`, `pc/src/pc_ap_logic_museum.c`) runs after `aSOG_gyoei_set_with_list` has merged
the two term lists. It sees rows, not where they came from.

`pc_ap_museumsanity_fish_spawns` (`pc/src/pc_ap_museumsanity.c`) sums each species' rows, then
`pc_ap_spawn_factors` gives every present species an equal share, with `PC_AP_SPAWN_BOOST` (6) for a wanted one.
That per-species total replaces the row weights, so a next-term-only species is no longer reduced by the term rate:
the arapaima July row gets the same share as a June fish. `pc_ap_museumsanity_fish_unwant_locked` does not clear it
because the row is open (Large River received), and it is wanted while its catch/donate check is unsent.

The progressive pass makes the actual share among successful spawns larger: locked species still count as one
share each while wanted open species count as six. `pc_ap_museumsanity_fish_habitat` only redistributes lake and
waterfall rows, not normal river rows.

## Measurement (throwaway simulation, 2026-12-02)
Parsed `r_begining_june` / `r_begining_july` from the C source, applied the dynamic algorithm and a copy of the
`aSOG_gyoei_get_idx_sub` picker (including the place-check reroll for pool/waterfall rows and the lock = empty
roll), 200k rolls. Assumptions: June 29 night river acre, only Large River Fish received, dynamic odds.

| State | Arapaima per roll | Per successful spawn |
| --- | --- | --- |
| No Large River checks sent yet | ~10% | ~12% |
| All Large River fish checked except arapaima | ~25% | ~46% |
| Vanilla, same window | <= 0.83% of table weight | - |

The dynamic result is almost identical for every next-term fraction (1/6 .. 5/6): normalization erases the term
rate. The second row is the "last wanted fish" case; dynamic wanted fish dilute each other.

## Tracker / wiki
`apworld/animal_crossing/museum_data.py` (generated from the game tables) stores months and time slots only. The
pause Fish page and the wiki therefore say "not catchable in June"; neither models the term changeover, so they
are right for a normal month day and wrong during the 5-day lead-in.

## If we want to change it
- Accept it as vanilla and point players here (no code change). The vanilla quirk is small by itself.
- If "Normalized/Dynamic" should preserve the changeover, normalization has to know the term split. The hook only
  gets the merged rows; row weight alone cannot identify a term (a species can be in both lists). It would need
  the hook moved before the merge, or term-tagged rows (a decomp change), then normalize each term's species
  totals separately before combining.
- The tracker/wiki would need the same term data if it is meant to match spawns exactly. A cheaper option is a
  note on month pages: next month's fish can appear in the last 5 days.

## See also
- [Fish last row rounding](20261109_fish-last-row-rounding.md): the same 5-day changeover and the picker's floating point
  cut-off.
- [Fish passes](20261014_fish-passes.md): what Progressive opens and how locked rows spawn nothing.
- [Museum](20261008_museum.md): fish/bug spawn and tracker facts.

---
_Migrated from the legacy notes repository (research/fish_term_changeover.md; first committed 2026-12-02). Original content preserved; links and paths adapted to this records layout._
