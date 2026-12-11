# House upgrades, post office, custom text

Split out of the old `apworld.md` (2026-10-08). **Line numbers** (`file.c:123`) refer to the main repo at
commit **`9920d6f`** unless a section says otherwise; re-check against current code before relying on them.
Reference AP source: `ignore/Archipelago` (tag 0.6.7).

## Q14: House upgrades as progressive items (loans stay sequential)

**User direction (2026-10-01):** paying off a loan is a check (any time). Nook only offers the next upgrade (and the
house only grows) once the matching "Progressive House" item has arrived. Loans can't be skipped: the next loan
only exists after the next upgrade is built, so payoffs happen in order by themselves.

### How the vanilla offer works (all in `src/actor/npc/ac_npc_shop_common.c`)
- Entering the shop, `aNSC_start_wait` (`:1748`) picks "offer an upgrade" (`aNSC_WAIT_TYPE_DONE_REHOUSE`) when
  `loan == 0 && renew == FALSE && size < UPPER && size == next_size && basement_ordered == FALSE`.
  **This one condition is the gate:** add `&& <received enough Progressive House>` (TARGET_PC hook; decomp edit).
- The offer text is picked in `aNSC_set_talk_info_start_wait1` (`:1679`), the action in `aNSC_start_wait` (`:1770`):
  | Size | Basement | Message | Action |
  |---|---|---|---|
  | small | – | 4219 "remodel?" (yes/no, both lead to roof colour) | roof colour -> `next_size += 1` |
  | medium | no | 4223 "enlarge or basement?" (choice) | `aNSC_check_col_chg_or_make_basement` (`:1863`) |
  | medium | yes | `BASEMENT_PAID` (11955) | roof colour |
  | large | no | 11958 basement, no choice | `aNSC_set_make_basement_info` directly (forced) |
  | large | yes | 11959 "build upward?" (yes/no) | roof colour |
  Message numbers = `aNSC_get_msg_no` (`:997`), text checked with `tools/msg_dump`.
- Ordering: roof colour choice does `next_size += 1` + order date (`aNSC_check_roof_col_order` `:1885`, `..2` `:1917`);
  basement: `aNSC_set_make_basement_info` (`:467`).
- Statue: no offer gate; ordered silently in `aNSC_set_talk_info_start_wait` (`:1650`) when loan 0 at UPPER.
  Needs its own gate (or becomes the goal).
- Build: `mHm_CheckRehouseOrder` (`src/game/m_home.c:449`), only called at game session start
  (`m_start_data_init.c:588`); builds if today != order date (`CHECK_ORDER_DATE`, `:441`). So: order today, built
  after the next load on a later day. **Frozen time (Idea 1) needs our own call or a date change.**
- New loan: set when you next talk to Nook after the build (`aNSC_set_talk_info_start_wait` `:1629`, `renew`
  branch; `pad_1` = "last build was the basement").

### Recommended item order: Medium -> Basement -> Large -> Upper (-> Statue)
"Progressive House" x4 (+1 if the statue is an item, else the statue is the goal).
- Basement second, because then every step reuses a vanilla message with no choice to undo:
  medium+no basement -> use the large-size forced path (11958 + `aNSC_set_make_basement_info`) instead of the
  choice; medium+basement -> `BASEMENT_PAID` -> roof colour (vanilla); large+basement -> 11959 (vanilla).
  Only mismatch: 11958 says "a house that big" at medium size (cosmetic; custom text possible, Q11).
- Medium -> Large -> Basement would need a "large only" offer at medium; no vanilla message fits.
- A separate Basement item means branching at medium (4 cases, 2 with no fitting message). Possible, not worth it.

### Checks: loan payoffs
- Payment UI writes the loan in `m_repay_ovl.c:78` (only writer besides Nook / intro / debug `m_select.c:1086`).
  Hook there: loan went to 0 -> send "Pay off loan k" (k from a save counter, or from size + `has_basement`).
- Logic: loan k exists only after House x k is built, so `Pay off loan k` needs `Progressive House` x k.
  4 checks (medium 148,000, basement 49,800, large 398,000, upper 798,000; amounts in [`archive/loans.md`](20260925_house-loans.md)).
  Starting loan (17,400) is still owed after the job/skip (corrected 2026-10-01): its payoff is a sphere-0 check.
- Real gating (not all sphere 0): items unlock checks in a chain. Too few checks alone; pair with favors etc.

### Side finding: post office savings
The bank account only opens at `loan == 0 && size >= UPPER && !renew` (`ac_npc_post_girl.c:62`), i.e. after the
last loan. So "Bells filler into savings" is not usable early; bells filler must go to the wallet/mail instead.

Read in code only; nothing tested in game. Not checked: Nook's other store sizes (`aNSC_MAMEDANUKI` builds) use
the same path; what happens if the player owns a 2nd/3rd house in the town (per-player `homes[]`, likely fine).

### Post office: savings from the start, AP bells -> loan or savings
- The post office menu (`aPG_ask_for_business`, `ac_npc_post_girl.c_inc:108`) has 4 slots: mail, **repay OR
  deposit**, save card, quit. Slot 2 is repay when `loan != 0`, else deposit if `has_bank_account`
  (`aPG_set_post_status` `:40`). Both at once would need a 5th choice: not worth it.
- Easy version: open the account whenever `loan == 0` (drop `size >= UPPER` from `ac_npc_post_girl.c:62`, one
  condition). Then: debt -> repay, debt-free -> deposit/withdraw. The texts already exist for both states.
- AP bells: pay the loan if `loan > 0` (overflow to savings), else savings. Savings are reachable whenever the
  loan is 0 (with the change above).
- **Catch:** AP bells can now pay a loan off outside the repay UI, so the payoff check can't only hook
  `m_repay_ovl.c:78`. Detect it where loans change (repay hook + our bells apply), or compare `loan == 0` against a
  save counter of paid loans at a safe point.
- Not checked: savings cap and the monthly balance letter (`m_mail.c:347`, `required_balance`) with large
  AP-sent amounts.

## Q11: Custom dialogue text and animal voices

Read in code, not tested.
- All dialogue is ROM message data, loaded by id in `mMsg_LoadMsgData` (`m_msg_main.c_inc:325`): table lookup,
  copy into `msg_data->text_buf` (max `mMsg_MSG_BUF_MAX` 1536 bytes), then `msg_len` is computed from the bytes.
  The PC port already patches text there (`TARGET_PC` block truncating Kapp'n msg 12410/12620).
- Custom text: in the same place, for our own ids copy our bytes instead of the ROM ones. Ids are checked
  `< MSG_MAX` (0x3F91) in `mMsg_ChangeMsgData` and others, so either reuse unused ROM ids or widen those checks
  (PC-only). Text must be in the game charset (`m_font.h`, `pc_menu_fixtext` maps ASCII) with the control codes
  (0x7F-prefixed: page break, end, free strings, etc.; `ignore/claude/tools/msg_dump` already parses them).
- Dynamic parts: 20 free strings x 16 chars (`mMsg_Set_free_str`, `m_msg.h:56/199`) + item strings, filled before
  the message shows. E.g. a fixed message with free strings for the AP item name and sender.
- Voices are automatic: the "animalese" sound is picked per displayed character (`mMsg_sound_voice_get`,
  `m_msg_sound.c_inc:1`, a table over the charset), so any custom text gets voiced like normal text.

## Q17: Replacing hardcoded loan amounts in Nook's text (for non-vanilla loan amounts)

Searched all 16,001 ROM messages (`tools/msg_dump`, 0-16000) for the loan amounts. Only 6 messages, amount
always contiguous plain text (no control codes inside):

| Msg | Amount | Text | Who/when |
|---|---|---|---|
| 2078 | 19,800 | "19,800 Bells!!!" | intro: house price (non-skip intro only) |
| 2107 | 17,400 | "So you have 17,400 Bells left" | intro: after the down payment (non-skip only) |
| 4222 | 148,000 | "total of 148,000 Bells!" | Nook: medium built |
| 4226 | 398,000 | "398,000 Bells!" | Nook: large built |
| 11954 | 49,800 | "It comes to 49,800 Bells!" | Nook: basement built |
| 11963 | 798,000 | "So that'll be 798,000 Bells!" | Nook: upper built |

Pelly's loan balance is a free string from `inventory.loan` (`ac_npc_post_girl.c_inc:26`), already correct.

**Easy:** `mMsg_LoadMsgData` (`src/game/m_msg_main.c_inc:325`) already has a `TARGET_PC` block that patches the
loaded bytes by message index (Kapp'n, `:356`). Add a glue call there, before `msg_len` is computed:
`pc_ap_msg_patch(index, buf, size, mMsg_MSG_BUF_MAX)` -> for these ids, find the ASCII amount ("148,000"; digits
and comma are ASCII codes in the game font, `CHAR_ZERO` 48, `CHAR_COMMA` 44) and replace it with the scaled
amount, shifting the rest of the buffer (lengths may differ; buffer is 1536 bytes). `msg_len` is recounted
right after by `mMsg_Count_MsgData`. Both callers (`m_msg_main.c_inc:381`, `m_msg_appear.c_inc:34`) go through
this function. Not tested.

---
_Migrated from the legacy notes repository (research/house_and_text.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
