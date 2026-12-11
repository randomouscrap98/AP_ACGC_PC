# Instruments as a Furniture Set goal option (research 2026-10-22, code reading only)

BUILT 2026-10-22 (plan.md): no Jingle piano, in random, option key `instruments`.

Question (user): does an "Instruments" set fit as just another `FurnitureSet` choice? Short answer: yes, with one
client limit raised and a slot_data version bump. Legend: [V] read in code/tables, [G] guess.

## The pieces [V]
Ids from `game_items.py`, enum names from `include/m_ftr_def.h` (id = 0x1000 + index*4), source lists from
`src/data/item/ftr_list.c`:

| item | id | enum | list |
|---|---|---|---|
| folk guitar | 0x10d8 | FTR_SUM_GUITAR01 | A |
| country guitar | 0x10dc | FTR_SUM_GUITAR02 | B |
| rock guitar | 0x10e0 | FTR_SUM_GUITAR03 | C |
| taiko drum | 0x114c | FTR_SUM_TAIKO01 | C |
| ivory piano | 0x1168 | FTR_SUM_LICCAPIANO | Lottery |
| vibraphone | 0x11c8 | FTR_SUM_TEKIN01 | A |
| biwa lute | 0x11cc | FTR_SUM_BIWA01 | B |
| conga drum | 0x11d0 | FTR_SUM_CONGA01 | A |
| timpano drum | 0x11f4 | FTR_SUM_TIMPANI01 | Event |
| harp | 0x1300 | FTR_SUM_HARP | C |
| djimbe drum | 0x133c | FTR_SUM_ASI_TAIKO | C |
| violin | 0x1480 | FTR_SUM_VIOLA01 | A |
| bass (instrument) | 0x1484 | FTR_SUM_BASS01 | Event |
| cello | 0x1488 | FTR_SUM_CELLO01 | B |
| ebony piano | 0x148c | FTR_SUM_PIANO01 | Event |
| Jingle piano | 0x1e34 | FTR_SUM_X_PIANO | Christmas |

- Each id is in exactly one list; no other code hands them out (only `aMR_GetAlphaEdge` in `ac_my_room.c`, drawing).
- None overlaps the 11 base series or chess.
- 15 are in A/B/C/Event/Lottery = priced = orderable once registered ([`furniture_set_goal.md`](20261016_furniture-set-goal.md) "Orderability"),
  the same source mix as the existing sets (7 A/B/C + Event + Lottery). The 11 A/B/C ones leave the Catalogsanity
  pool like the other sets' pieces (generic, via `goal_pieces`).
- Jingle piano: Christmas list, "Not for Sale" ([`catalog.md`](20261012_catalog.md) not-for-sale list) -> can't be re-ordered if lost,
  which the goal's rule assumes. Recommend leaving it out: 15 pieces.

## What already fits [V]
- apworld: `FURNITURE_SETS` entry + `option_instruments = 11` in `FurnitureSet`; items/classify/rules/catalog
  exclusion/slot_data are all generic over the piece list (`furniture_sets.py`).
- Client: generic over `furniture_set_items` ids: mailing, blocking (`pc_ap_furniture_is_piece` /
  `pc_ap_ftr_blocked`, all list types), house scan (`pc_ap_furniture_set_done`, base id), pause page
  (`pc_ap_ftr_menu.c`, scrolling list, 12 rows visible). No per-series data in the client.

## What has to change [V]
- `AP_FURNITURE_SET_MAX` is 10 (`apclient/include/ap_slotdata.h:24`; sizes `pc_ap_furniture.h:29`,
  `PC_AP_FTR_MENU_MAX`). An instruments seed on today's client keeps the first 10 pieces (warning, rest dropped)
  and the goal completes early. -> raise to 15 (or 16).
- New option value of a slot_data key (`furniture_set`) -> bump `SLOT_DATA_VERSION` (check_compat rule,
  [`reference.md`](../../docs/reference.md) "Versions"), so old clients refuse instruments seeds instead of misreading them.
- Wording: `FurnitureSet` docstring ("10 pieces each"), `furniture_sets.py` header ("base series", "10 pieces"),
  `ap_slotdata.h` comment.
- Tests: a sphere yaml for the set, client unit test with 15 pieces (`test_pc_ap_furniture.c`).

## Open decisions
1. Include Jingle piano? Recommend no (not orderable; Christmas-only).
2. Part of `random`? Today random picks among the 11 base series; instruments would be 1/12. Recommend yes (or
   keep random = base series only).
3. Option name/key: `instruments`.

---
_Migrated from the legacy notes repository (research/instruments_set.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
