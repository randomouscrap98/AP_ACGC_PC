# Goal ideas (2026-10-20, nothing decided; linked from plan.md "More goals")

A goal = apworld `Goal` option key + rule in `goal.py` + an `AP_GOAL_*` bit (`apclient/include/ap_slotdata.h`) + a
check in `pc_ap_goals_done` (`pc/src/pc_ap_logic.c`). Froggy Chair is 4 client lines. New goal names are append-only;
seeds using a new goal need a `slot_data_version` bump (an old client doesn't know the bit). Old seeds unaffected.

1. **Orchard**: a grown tree of all 5 fruits in town. Client: scan fg for the 5 fruit tree types. Logic: the 4
   non-town fruit items; clean with Treesanity (progression there), without it they're only useful (Fruit Filler),
   so require Treesanity or make them progression. Fits Treesanity + Plant vision. (Recommended.)
2. **Gyroids**: N gyroids in the catalog (Froggy-style catalog check over the gyroid range). Dug daily, no AP gate:
   logic True. Unchecked: whether Catalogsanity's picker ever blocks gyroids. (Recommended.)
3. **K.K. songs**: N songs in the catalog. One per Saturday, the goal already needs a Saturday night: logic = the
   existing kk rule. Slow without time travel; needs a sane default count (maybe 10).
4. **Savings**: N Bells in the post office. Trivial to read, but filler Bell Credits go to savings after the loans,
   so it's "receive enough filler": logic would count Bell items. Probably skip.
5. **All checks of one kind** (all tree / beach checks): trivial client, low value (AP tracks it already).
- Avoid for now: NES games collection (some only from passwords / gifts, which Catalogsanity's picker blocks).

---
_Migrated from the legacy notes repository (research/goal_ideas.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
