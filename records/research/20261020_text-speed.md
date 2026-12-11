# Text speed / A to advance (research 2026-10-20)

Code: `src/game/m_msg_cursol.c_inc` `mMsg_Main_Cursol_ControlCursol` (~1100), `mMsg_Check_CancelOrder` (top),
`m_msg_normal.c_inc` (page end wait, clears `cancel_flag`).

- Base cadence: 1 char per 2 frames (`cursor_timer += 2` per char, drained by dt), i.e. 30 chars/s.
  `<PAUSE n>` sets `cursor_timer = n`; `<CLEAR>` sets 20.
- Fast text (`mMsg_STATUS_FLAG_FAST_TEXT`): timer drains 2x (chars and pauses). Voice speed via
  `mMsg_sound_MessageSpeedClear(1)` vs 2.
  - Vanilla: only while B held. Upstream port (`PC_ENHANCEMENTS`): B trigger latches it, L/R/DPAD held set it.
  - Flag cleared when the cursol state ends (`mMsg_Main_Cursol`), i.e. per page, not per message.
  - A is not in the list: A does nothing during scroll.
- Cancel (instant page): `cancel_flag` -> timer 0, loop runs to the page end, `<PAUSE>` skipped, no voice,
  control codes (demo orders, choices) still processed. Set by A or B trigger only when `cancelable_flag`
  (control codes `ABLE_CANCEL`/`UNABLE_CANCEL`) and not `CURSOL_JUST`. Cleared at page end (normal state setup).
  ROM use: only 6 messages (1134, 1148 phone-ish greetings, 1911 police intro, 2077, 10960, 10974).
- Page advance: `mMsg_Check_ScrollOrder` A/B (+DPAD in PC_ENHANCEMENTS).

---
_Migrated from the legacy notes repository (research/text_speed.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
