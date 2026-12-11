# General "out of logic" option: AP gates on vanilla sources (2026-10-20)

Code reading only (agent sweep of ~110 `pc_ap_*` call sites in src/ + the gate helpers in pc/src/; the fossil
fallback and catalog pool gate re-checked by hand). Idea (plan.md): one option that puts gated vanilla sources back
as out-of-logic luck, unless that's truly game breaking.

Classes: **A** safe (items/luck early, checks still follow logic or just come early), **B** lifting makes progression
items pointless or sends checks / goals out of logic, **C** must stay.

| # | Gate | Where | Option | If lifted | Class |
|---|---|---|---|---|---|
| 1 | Catalog: non-source rollers (letters, birthday, Redd, Gracie, mom, Chip, Nook job, island trades via `mSP_SelectRandomItem_New`) never give unregistered pool items | `pc_ap_catalogsanity.c:229-238`, `is_source :107`, `pc_ap_logic.c:807-810` | Catalogsanity + Catalog Sources | pool items from anywhere; registration = check, sent early | A |
| 2 | Catalog: locked-pool items skipped by everyone (Nook too) | `pc_ap_catalogsanity.c:167`, wisp `:281` | Catalogsanity | registered early, but checks wait for the pool (`next_check`/`registered` scan open pools only, `pc_ap_logic.c:708`, `catalogsanity.c:97`); pool items then just release earned checks | A (weakens pool items) |
| 3 | Catalog: favor reward / trade that is an unregistered pool item is swapped | `pc_ap_logic.c:834`; `ac_quest_talk_init.c:1210`, `ac_quest_talk_normal_init.c:993` | Catalogsanity | vanilla reward, check early | A |
| 4 | Catalog: Wisp only gives new pool items if a source | `pc_ap_logic.c:853`, `catalogsanity.c:250-296` | Catalogsanity | as 1 | A |
| 5 | Passwords for unregistered pool items / set pieces invalid | `m_mail_password_check.c:1199`, `pc_ap_logic.c:823` | Catalogsanity / set goals | any item on demand from an outside generator: a cheat, not luck | C (keep) |
| 6 | Furniture/Chess Set pieces blocked everywhere until received | `pc_ap_furniture.c:62`; `m_shop.c:2170,2204,555`; `catalogsanity.c:159,251`; `pc_ap_logic.c:824` | Set/Chess goal | goal scans the house (`pc_ap_logic.c:466`): goal completes without the items | B |
| 7 | Tools in Pool: Nook doesn't sell net/rod/shovel | `pc_ap_logic.c:671`, `m_shop.c:973`, `pc_ap_tools.c:39` | Tools in Pool | tool items pointless, every fish/bug/fossil/shell check opens | B |
| 8 | Tools: lost & found gives a sapling instead | `pc_ap_logic.c:681`, `m_police_box.c:234` | Tools in Pool | random tool (1 in 6 per roll): luck version of 7 | B |
| 9 | Tools: fishing/bug contests need rod/net | `ac_quest_talk_init.c:432-446` | Tools in Pool | favor offered but not doable without the tool | A (harmless) |
| 10 | Fish Availability: locked rows don't spawn (town only) | `pc_ap_museumsanity.c:569` via `pc_ap_logic.c:1300` | Fish Availability progressive | find checks fire on catch with no pass test (`pc_ap_logic.c:1206`); pass items stop gating | B (A if low odds instead of 0) |
| 11 | Bug Availability: same + no bee trees before Tree Bugs | `museumsanity.c:691` via `logic.c:1319`; bees `logic.c:1342`, `m_all_grow_ovl.c:996` | Bug Availability progressive | as 10 | B (A if low odds) |
| 12 | Fossils progressive: nothing buried before the first series | `museumsanity.c:313`, `m_museum.c:570` | Fossil Availability progressive | closed series weight 0 (`museumsanity.c:368`) and an all-zero total falls back to ANY fossil (`:374-379`): lifting only the bury gate gives any fossil; needs a small weight for closed series instead | B (A if low weight) |
| 13 | Fossils season locked: other seasons weight 0 | `museumsanity.c:365` | Fossil Availability season locked | as 12 | B (A if low weight) |
| 14 | Island closed (Kapp'n refuses; open offline) | `pc_ap_logic.c:312`, `ac_npc_sendo_move.c_inc:1238` | always (AP) | island fish/bugs ignore passes and Timesanity (time change is town-only, `logic.c:961`): their checks go out of logic; island trades still use the picker | A for luck, but bypasses 10/11/16; island design open |
| 15 | Nook store tier: progressive / sales / catalog count, +1 per renovation, sales clamped | `pc_ap_store.c:14`; `m_shop.c:1383, 1326` | Nook Store Upgrades | max(vanilla, AP) makes store items pointless; higher-tier logic items early | B |
| 16 | Timesanity: frozen clock, owned months/slots only, Set clock removed, guide time question skipped | `pc_ap_timesanity.c:38,348,366`; `logic.c:958`; `ac_npc_p_sel2_talk.c_inc:819`; `ac_npc_guide_move.c_inc:311,333` | Timesanity | time items pointless, all seasonal checks open; turnip/normalize bookkeeping (`timesanity.c:218-298`) assumes AP-controlled jumps | B / C |
| 17 | Loansanity: no house upgrade offer without Progressive House | `pc_ap_loansanity.c:40`, `ac_npc_shop_common.c:1773` | Loansanity | loan checks early, Statue goal without items | B |
| 18 | Favor pools: favors past open pools banked | `pc_ap_favorsanity.c:40` | Favor Pools | not a vanilla source; only makes pool items pointless | B (not an item gate) |
| 19 | Museum goal: donations never fill the museum; Blathers takes an item only while its check is unsent | `pc_ap_logic.c:1172,1186`; `m_museum_display.c:179` | Museumsanity + Museum goal | display is synced from AP state (`logic.c:1151`); real donations would fight it | C |
| 20 | Shellsanity: 20% of shells become AP items | `pc_ap_shellsanity.c:38`; `logic.c:751,763` | Shellsanity | a swap, nothing to give back | n/a |
| 21 | Continue screen skipped; Start blocked until slot_data | `ac_npc_p_sel2_talk.c_inc:735`; `logic.c:284`; `ac_animal_logo.c:362,443,848` | always | save/player correctness | C |

Instant fossils (`logic.c:1239`) aren't a gate.

## How checks relate to gates
- Catalog: check = catalog bit, scanned each tick, open pools only. Lifting source gates sends checks early, never
  ahead of pool logic.
- Fish / bugs / fossils: find checks fire on catch/dig with no pass test, so lifting a spawn gate sends checks out of
  logic.
- Loans follow the house stage; goals (Set/Chess, Statue, Froggy) are read from game state: lifting gates can finish
  them out of logic.

## Leaks that already exist (no gate)
Tool passwords (`m_mail_password_check.c:1027`; AP filter covers catalog items and set pieces only), Card B town
visits (`pc_m_card.c`), foreign fruit ([`fruit_sources.md`](20261020_fruit-sources.md)).

## Natural scope
Class A only = the Catalogsanity source gates (1-4) and the Treesanity fruit gates if they're added: "everything
that rolls a random item may roll a pool item". Rows 10-13 could join as low odds (e.g. 5-10% of vanilla weight)
instead of 0, which keeps pass items meaningful.

## Open decisions
1. Low-odds spawning for locked fish / bugs / fossils (10-13) inside this option, or leave them out?
2. Rows 6, 7, 15, 16, 17: exclude outright, or rare luck (e.g. lost & found tool at low odds)?
3. Island: its own option? Opening it currently skips passes and Timesanity entirely.
4. Password filter (5): keep (outside generator, not luck)?
5. Unverified: can tools be ordered from Nook's catalog once registered? (tools set furniture catalog bits,
   `FTR_TOOL0` range, `m_room_type.c:1946`; no AP hook in `m_catalog_ovl.c`)

---
_Migrated from the legacy notes repository (research/out_of_logic.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
