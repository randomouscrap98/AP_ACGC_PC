# Nook store tiers gating catalog items (research, 2026-10-15)

plan.md "More logic gates" #1. Code read at commit 72029db5; nothing run, no sim. Script:
`/tmp/claude-1001/store_tiers/count.py` (scratch, not kept; reuses `pc/tools/ap/gen_catalog_data.py` parsing).

## Headline
**The premise doesn't hold in vanilla: no Catalogsanity pool item is tier-exclusive.** Every store level sells
from the same A/B/C lists; levels only change how many slots roll per day. A tier gate would have to be an
invented assignment (see "Proposed shape"), not vanilla data.

## Vanilla stock per level (`src/game/m_shop.c`)
- Slot counts per level: `l_zakka_goods` .. `l_dsuper_goods` (`:803-857`), picked by `l_goods_count_table[shop_level]`
  (`:859`) in `mSP_MakeRandomGoodsList` (`:861`). Table in [`research/catalog.md`](20261012_catalog.md) "Nook's daily stock by store level".
- Every category's roll uses `mSP_LISTTYPE_ABC` at every level (ftr `:882`, paper `:896`, clothes `:907`, carpet
  `:912`, wall `:917`). The ABC roll (`mSP_GetItemList` `:176`) depends only on goods power (feng shui + fortune),
  not on shop level. So the lists are not per level; "cumulative" doesn't apply: one shared set.
- Level-dependent only: rare furniture slot (RARE list, Nookway+, `:873`), diary slot (Nookway+, `:900`), grab bag
  +1 on sale days (Nookway+), saplings/tools/plant counts (`:1019-1084`). None of these add list items:
  - RARE = one of A/B/C (per-town shuffle `mSP_DecideUniqueCommonList` `:1570`, `RANDOM(6)` at town creation, so the
    apworld can't know which list is rare). The ABC slots already roll RARE 5-55% at every level, and many other
    sources ask for RARE (tree/balloon presents, grab bags, birthday cards, letter ranks; [`catalog.md`](20261012_catalog.md)).
  - Diaries (16) are the only truly Nookway+-only items, and they are excluded from the pools
    (`gen_catalog_data.py` header).
- On top of that, the AP picker ignores tiers completely: `pc_ap_catalogsanity_pick` merges lists 0-2 of the
  category into one candidate set (`pc_ap_catalogsanity.c:208-216`) for ABC/COMMON/UNCOMMON/RARE requests alike
  (`pc_ap_logic.c:634`). A RARE request only means "always new" for sources (`pc_ap_logic.c:647`).

## Counts (pool-eligible items, `catalog_data.py`, 575)
| category | pool items | in list A | in list B | in list C | tier-exclusive |
|---|---|---|---|---|---|
| furniture | 306 | 100/103 | 103/104 | 103/103 | 0 |
| clothes | 189 | 64/71 | 63/71 | 62/71 | 0 |
| carpet | 40 | 15/15 | 13/15 | 12/14 | 0 |
| wallpaper | 40 | 12/15 | 13/14 | 15/15 | 0 |
| total | 575 | 191 | 192 | 192 | **0** (Nook 'n' Go 0, Nookway 0, Nookington's 0) |

Other Catalog Sources (favors, trades, lost & found, dump, letters, trees, presents, grab bags, Wisp) also draw
pool items from the same A/B/C lists through the picker, so nothing is source- or tier-exclusive either.

## What tiers already do (no change)
Higher levels mean more slots per day (ftr 1/2/3+1 rare/5+1 rare, clothes 1/2/3/5, carpet+wall 2/2/4/6), so pool
items come faster: a soft throughput gate, invisible to logic. Nook is the only source logic counts
(`world.py:466-473`).

## Proposed shape (invented tiers)
Assign a tier 0-3 to each pool item at generation; the client hides tier > store level from every source.
- Assignment, pick one (open decision 1):
  - (a) per pool: pool k gets tier t(k) (e.g. spread over the pools). slot_data: N ints. Cheapest, but it only
    adds a second key to groups the Progressive Catalog Pool items already gate.
  - (b) per item, random (e.g. ~even over tiers 0-3, or weighted to 0). slot_data: one byte per item, parallel to
    `catalog_pool` (`ap_slotdata.h:131`, new `catalog_tier[AP_CATALOG_MAX]`). Cuts across pools: real new gates.
  - (c) by vanilla list (A/B/C -> tiers): needs the port to fix `priority_lists` at new game so "rare" lines up;
    gives vanilla flavor ("rare stuff at bigger stores"), 191/192/192 split; more code for little gain.
- Client (small): in `pc_ap_catalogsanity_kind` (`pc_ap_catalogsanity.c:150`) an unowned pool item is NEW only
  if pool open AND tier <= level, else SKIP; same test in the Wisp source loop (`:266`). That covers Nook and every
  source, since all pool hand-outs go through these two (passwords/favor leaks already block unregistered pool
  items, `pc_ap_catalogsanity_allowed`). Level = real `mSP_GetShopLevel()` (`m_shop.c:1359`): works in all three
  upgrade modes and matches what the store looks like; costs the 2-day renovation after the item (vanilla-like).
  Alternative: `ap_item_count(PROGRESSIVE_NOOK_STORE)` (instant, item mode only).
- Catalog page (`pc_ap_catalog_menu.c`): maybe mark items above the current tier (open decision 4).
- apworld:
  - `create_item` (`world.py:423`): Progressive Nook Store useful -> progression when the gate is on and some pool
    item has tier > 0.
  - Rule per catalog location (`world.py:468-473`): add `state.has(PROGRESSIVE_NOOK_STORE, player, tier)` for
    tier > 0.
  - Catalog goal (`world.py:538`): needs, besides `catalog_goal_pools`, the smallest store count t such that the
    goal pools hold >= `catalog_goal_count` items of tier <= t.
  - slot_data + UT restore (`world.py:331` pattern) for the tiers; DLL parse + sync test; offline: catalogsanity is
    forced off, nothing to do.
- Non-item upgrade modes: the store level then comes from sales / catalog count, never an AP item, so there's
  nothing for logic to require. Options: (i) gate only in Progressive mode (OptionError or silently off otherwise),
  (ii) keep the client gate as a grind gate with no rules (sales are always reachable by selling fruit, so logic
  stays sound). Catalog-count mode has a deadlock risk under (ii): with very large catalogs (pools x size near 575)
  the "everything else" bucket can be empty ([`catalog_zero_start.md`](20261014_catalog-zero-start.md)), so the count must rise from non-pool sources
  (gyroids, music, themed lists) to unlock the tier that holds the remaining pool items. Guess: rare with defaults.

## Sphere / depth effect (estimates, not simulated)
- +3 progression items (default seed: 135 -> 138 of 230 = ~60%). Small effect on the "progression %" target.
- (a) per pool: depth +0..3 (guess); the tail already is a 10-location run of pools, so if t(k) rises with k it
  mostly lengthens the existing chain rather than widening it.
- (b) per item: each pool splits into up to 4 sub-groups; early pools become partly unreachable until store items
  arrive, so mid spheres shrink and catalog checks spread over more spheres. Guess depth +1..4 and more
  fill-order freedom (3 small keys each gating ~25-50% of catalog checks with 100 default checks).
- Gameplay cost: each tier needs a renovation (2 days, skipped near sale/raffle days, [`items_and_shop.md`](20261008_items-and-shop.md) "Nook
  store upgrades"), so a received store item pays off a day or more later. With Timesanity the player needs date
  jumps (allowed within owned months; Normalized Time Travel already takes a day off a pending renovation).
- To verify: `tests/apworld/sphere_report.py` with an in-memory patch (tier rule on catalog locations + store
  item progression) for (a) and (b).

## Open decisions
1. Tier assignment: per pool (a), random per item (b), or by vanilla list (c)? Recommend (b), weighted toward
   tier 0 (e.g. 40/25/20/15), since (a) mostly duplicates pool keys and (c) needs extra port code.
2. Level source: real shop level (all modes, renovation delay; recommended) or received item count?
3. Non-item modes: gate off (recommended, simplest) or grind gate without rules?
4. Show tier-locked items on the Catalog pause page (e.g. "(Nookway)") or hide them?
5. Tier 1 (Nook 'n' Go) as a gate at all, or only Nookway/Nookington's (2 progression items, third stays useful)?

---
_Migrated from the legacy notes repository (research/store_tiers.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
