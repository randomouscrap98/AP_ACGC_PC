# Simpler default seed for new players (2026-10-18)

**DONE 2026-10-19:** the saved candidate below is the option defaults; the old defaults are
`docs/example_yamls/expert.yaml`; test yamls got the old values explicitly (5 frozen 0.5.0 ones too).

A player suggested fewer sanities/goals in the default seed. User wants to keep good sphere depth. Nothing decided:
"might want to simplify default seed for new players".

Tool: `tests/apworld/sphere_compare.py "Animal Crossing" <yaml>` (via `ap_env.sh`), 10 solo seeds each. Option
values not listed = defaults. "Base" below = Museum goal only; Timesanity, Catalogsanity, Loansanity, Tools in Pool,
Shellsanity off; fish/bug/fossil availability progressive (default).

## Results
| variant | checks | sphere 1 | spheres 1+2 | depth avg (range) |
|---|---|---|---|---|
| defaults (Statue + Museum) | 246 | 8 | 23 | 15.8 (12-21) |
| Museum goal only (rest default) | 246 | 8 | 23 | 15.8 (12-21) |
| Museum, no Timesanity | 246 | 41 | 71 | 11.1 (9-17) |
| Museum, no Catalogsanity | 171 | 8 | 12 | 18.6 (14-23) |
| Museum, no Timesanity, no Catalogsanity | 171 | 41 | 62 | 9.0 (6-11) |
| Museum, no Time/Favor/Shellsanity (Catalog + Loan on) | 195 | 2 | 16 | 12.0 (9-16) |
| Base (also Favorsanity off) | - | - | - | fails: 105 checks < 126 items |
| Base + Favorsanity 5x3 | - | - | - | fails: 120 < 130 |
| Base + Loansanity | - | - | - | fails: 120 < 130 |
| Base + Shellsanity 3/month | 141 | 36 | 55 | 7.7 (5-11) |
| Base, bug/fish checks both, fossils instant_donate | - | - | - | fails: no sphere-1 check |
| same + fossil availability all (or season_locked, same without Timesanity) | 210 | 50 | 90 | 5.9 (4-9) |
| same + Favorsanity 5x3 | 225 | 3 | 16 | 11.1 (8-14) |
| **Base + Favorsanity 5x5** | 130 | 5 | 15 | 11.2 (7-16) |

Notes:
- Statue goal changes nothing in the fill (logic-only end condition); dropping it only shortens play time.
- Timesanity is what keeps sphere 1 small (8 vs 41).
- Base + Favorsanity 5x5 is the last one tried: 105 museum + 25 favor checks, 130 items, so **0 filler** (no Bell
  Credits / Extra Bells; any option adding an item without a check breaks generation). 5x6 favors gives 5 spare.
  Typical seed: `5 8 8 16 35 32 21 5`.
- Nook Store Upgrades can't be turned off (progressive/sales/catalog), always 3 items.
- With the Museum goal every museum check carries a donation item, so museum checks alone can't hold the
  availability (18) + store (3) items; something else must add checks.
- Progressive everything + no non-museum check source = no sphere-1 check (apworld refuses to generate).

## Trimmed feature set (2026-10-19)
User asked: no Catalogsanity (+ Catalog goal), no Museum goal (Museumsanity stays), no Shellsanity, no Tools in Pool.
Measured as yaml `goal: [Statue]`, `catalogsanity/shellsanity/tools_in_pool: false`, rest default, 10 solo seeds:
| variant | checks | prog / useful | sphere 1 | spheres 1+2 | depth avg (range) |
|---|---|---|---|---|---|
| defaults (this branch, Fruit Filler on) | 246 | 48% / 17% | 8 | 16 | 16.8 (12-23) |
| trimmed | 135 | 30% / 5% | 5 | 10 | 15.6 (14-18) |
| trimmed, no Timesanity | 135 | 19% / 5% | 5 | 12 | 12.2 (8-18) |
| trimmed, no Timesanity, Favors 3x5 | 135 | 18% / 5% | 7 | 16 | 12.3 (9-17) |
Trimmed = 15 loan + 15 favor + 105 museum checks (default modes: journal bugs/fish, instant fossils, so catch/dig
sends, not donating); ~88 filler (~103 without Timesanity). Without Timesanity sphere 1 stays 5: the progressive
availability items gate every museum check, so only loan/favor checks are open at the start
(verified: Starting Loan 1-2 + the first favor pool). Typical 3x5 seed: `7 15 23 18 18 23 13 14 4`. Depth kept (Timesanity carries it), seeds more even.
Removing the features (not just defaulting off) would break 0.5.0 yamls/seeds unless the client keeps them.

**Saved candidate (user, 2026-10-19):** trimmed, no Timesanity, Favors 3x5, Shops Always Open off
(same spheres measured), as
`docs/example_yamls/simple.yaml` in the main repo (moved 2026-10-19 by the user, Fossil Loans off; sphere/UT-checked with the test yamls). Not shipped yet: options are
a player example in `docs/example_yamls/` or new option defaults. User strongly leaning to new defaults (current
defaults -> example yaml "haloopdy's pick"), after testing it in game; status in [`plan.md`](../todo.md).

**Default-change compat (measured 2026-10-19):** frozen 0.5.0 yamls (`tests/compat/0.5.0/yamls`) with the candidate
filled in for unset keys: 34/39 still generate, 5 fail. 3 Catalog-goal yamls that never set `catalogsanity`
("The Catalog goal needs Catalogsanity on"); 2 that set Museum goal + small favors and relied on Catalogsanity/
Shellsanity checks ("Total checks at 113/125, must be at least 129/130"). Full yamls from the options page /
template list every option, so they're unaffected; minimal hand-written yamls are what changes. check_compat.py
runs these yamls, so it would flag the change.

## Net checks per source (checks minus items it adds)
| source | checks | items | net |
|---|---|---|---|
| Shellsanity | 12 x Beach Checks per Month (1-20) | 0 | +12..+240 (default +36) |
| Museum check mode "both" (bugs/fish), fossils instant_donate | doubles that category | still 1 donation item each | +80 critters, +25 fossils |
| Favorsanity | pools x per pool | pools - 1 | 5x3 = +11, 5x5 = +21 |
| Catalogsanity | pools x pool size | pools | 5x15 = +70 |
| Loansanity | Total Loan Checks (15) | 4 Progressive House | +11 |
| Museumsanity without the Museum goal | 105 | 0 | +105 |
Items only: Timesanity, Tools in Pool, availability options, Store Upgrades, Furniture/Chess Set goals.
Filler (Bell Credits, Extra Bells) fills what's left. Code: `world.py` `seed_locations` / `seed_pool_items`.

## Open decisions
1. Change the default seed at all, or ship a "beginner" yaml / preset instead?
2. If changing: which variant (Museum + Favorsanity 5x5 / 5x6, or Museum + no Timesanity)?

---
_Migrated from the legacy notes repository (research/simpler_default_seed.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
