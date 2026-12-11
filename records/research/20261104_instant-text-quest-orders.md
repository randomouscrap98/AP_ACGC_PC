# Instant text vs quest orders (2026-11-04)

Report: birthday quest (msg 2132) showed 16 "i" per month/day/sign (screenshot `ignore/claude/media/20261103_174941.jpg`).

- The "i" is CHAR_INVERT_EXCLAMATION (0): the item strings were still zeros.
- Strings come from `aQMgr_order_set_string_4` (quest order idx 9 val 4) at the page start; the quest manager only
  takes an order in `aQMgr_TALK_SUB_STATE_DEMO_ORDER_WAIT` (clears the value, runs it via talk_init the same call).
- Frame order (`m_play.c`): actors before `mMsg_Main`, so an order set in frame N runs at the start of N+1.
- Vanilla never skips that page (no ABLE_CANCEL); our Instant text fills any page in one frame, so the fill
  copied `<PUT_STRING_ITEM3>` before the order ran.
- ROM strings fine (probe with a town loaded: Aries/1st/January/Rat; before ARAM init the loader returns junk).
- 1517 of 17500 messages have a quest order (idx counts: 0:44 1:24 2:375 3:628 4:79 5:743 6:6 7:2 8:20 9:181).
- Fix (`m_msg.c` `pc_msg_instant_paused`, `m_msg_cursol.c_inc`): an Instant-text-only fill stops at a quest order,
  types normally, and resumes by itself once no QUEST order value is pending (A/B ignored meanwhile); flag cleared
  per page and on window init. Vanilla-cancelable pages unchanged.

---
_Migrated from the legacy notes repository (research/instant_text_quest_orders.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
