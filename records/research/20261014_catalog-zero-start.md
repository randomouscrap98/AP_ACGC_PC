# Catalogsanity: start with 0 pools open (proposed, 2026-10-14)

User wants no catalog pool open at start: Progressive Catalog Pool #1 opens pool 1 (players can force a start
with start_inventory). Research only (code read, nothing run).

## Changes
- Client: pc_ap_catalogsanity.c:46 `1 + count` -> `count` (keep the count == 0 guard). Comments .h:2, :54.
- apworld world.py: :302 catalog_pool_items = len(pools) (pool items :355 and balance :324 follow); :405-406 drop
  `if k > 0`, need k+1; :457-458 goal rule needs catalog_goal_pools (no -1/max); comments :291, :307, :400.
  Always a free location (size >= 1). With catalog_pools 1: 1 item, all checks locked.
- Docstrings: options.py:643-644, :652-653; catalog.py:2; docs/game_info_en.md:25-26; ap_slotdata.h:112.
- Tests: check_spheres.py :90/:94 (k+1), :170-171 (n), :236 (ceil(want/m)); yaml comments catalog_one_pool:3,
  goal_catalog:3. test_pc_ap_logic.c: test_catalog (:556-602), test_catalog_pick (:633-684), clothes block
  (~:702-710), test_catalog_sources (:735, :765-770), test_catalog_allowed (:846), test_goal_catalog (:921-926).
- Docs: reference.md:63, archive/v3_plan.md:59/:64/:147, spheres_defaults.md (sphere numbers stale).

## Behaviour with 0 open (verified by reading)
- Checks: none until item 1, then registered pool-1 items all send at once (existing design).
- Nook picker still intercepts: no pool item is new, unowned pool items skipped -> non-pool items only. Very large
  catalogs (pools x size near 575) can leave a category with no non-pool items: EMPTY_NO slots until item 1.
- Hand-overs/passwords/Wisp: unchanged (allowed() never looked at open pools).
- Catalog page: "< Catalog Pool 1 / N >" + "Locked", stepping works; pause entry shows (checks total). Tracker
  "Catalog Pools: 0 / N", no division. Goal: registered 0 < goal. Store upgrades (catalog mode): counts all entries.
- Offline: catalogsanity forced off, unaffected.

## Risks
- Generation: if catalog checks are the only checks (loansanity off, favorsanity 0, museum/shells off), sphere 1
  is empty -> FillError. world.py:317 only rejects 0 total locations; would need to exclude catalog locations.
- Old seeds on a new client lose their last pool (no save compat needed before release).
- Sphere 1 loses the pool-1 checks (10-15 by default).

---
_Migrated from the legacy notes repository (research/catalog_zero_start.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
