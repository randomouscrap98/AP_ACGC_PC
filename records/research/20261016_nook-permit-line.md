# Nook "waiting on a permit" line (Loansanity) (2026-10-16; code reading + msg_dump only)

BUILT 2026-10-16: approach A, the draft text, no stage word; decisions 4 and 5: no toast, Pelly unchanged.

Idea: loan paid off but the next Progressive House not received -> Nook says he's waiting on a permit instead of
his plain greeting. Line numbers = current master (`6535ebc8`).

## What happens today (verified in code)
- Nook's entry greeting is the shop actor's first process, `aNSC_start_wait` (`src/actor/npc/ac_npc_shop_common.c:1755`,
  process table `:3289`). It runs on every shop entry (mDemo SPEAK: Nook calls out to you).
- Wait type (`:1761-1777`): foreigner -> TYPE_3; HRA talk event / balloon first; else DONE_REHOUSE (upgrade offer) when
  `loan == 0 && !renew && size < 3 && size == next_size && !basement_ordered && pc_ap_house_offer_allowed()`
  (port gate at `:1771-1774`), otherwise REHOUSE.
- Gate: `pc_ap_house_offer_allowed` (`pc/src/pc_ap_logic.c:331`) -> `pc_ap_loansanity_offer_allowed`
  (`pc/src/pc_ap_loansanity.c:40`): Loansanity off = always 1, else `Progressive House count > stage`
  (stage from `pc_ap_stage_from`, `pc_ap_logic.c:288`: small 0, medium 1, medium+basement 2, large 3, upper/statue 4).
- Gated -> REHOUSE -> `aNSC_set_talk_info_start_wait` (`:1617`): not renew, not statue -> `aNSC_get_start_call_msg_no`
  (`:1603`, called `:1687`) -> **4241** (START_CALL_NORMAL), or the sale greeting on event days (4256, or 4235 at
  Nookington's). So today: the plain greeting, no hint at all.
  - 4241: "Welcome! Do come in! / Have a look around, hm? / Feel free to browse, but try / not to carouse! Ho ho!"
    One page, no DEMO_ORDER codes, raw ends `CD 7F 00` (111 bytes).
- Once the item arrives: the next shop entry offers the upgrade (vanilla text 4219 / 11958 / 11959, see
  [`house_and_text.md`](20261008_house-and-text.md) Q14). Nothing tells the player in between.
- All four Nook stores share this (`shop_master_move.c_inc:79`, `conv_master :113`, `super_master :232`,
  `depart_master :113` include shop_common). Twins (`aNSC_MAMEDANUKI`) have their own start_wait (`:1574`) with no
  house logic: not relevant. Nook at events (`ac_npc_shop_mastersp*`) has no loan/rehouse code.
- No other place offers upgrades: Pelly after repay says 2263 "Looks like you've paid back all of your loan!"
  (`ac_npc_post_girl.c_inc:243-258`), no Nook mention. No vanilla mail about upgrades. The port's "loan ready" letter
  (`pc_ap_logic.c:460`) is about Bell Credits reaching 100 owed, unrelated.

## Where the line can go
**A. Patch 4241 port-side, no decomp edit (recommended).** In `pc_ap_msg_patch` (`pc/src/pc_ap_strings.c:172`, called
from `mMsg_LoadMsgData`, `src/game/m_msg_main.c_inc:371`): `if (index == 4241 && pc_ap_house_permit_pending())`
replace the whole buffer with our bytes, return the new length.
- 4241 is only used by `aNSC_get_start_call_msg_no` (REHOUSE fallback + TYPE_3 foreigner greeting). The foreigner
  case is excluded by the condition itself (`pc_ap_my_home()` is NULL for foreigners, `pc_ap_logic.c:307`).
- New `pc_ap_house_permit_pending()` in pc_ap_logic.c: Loansanity on, home exists, the same five save conditions as
  `:1769` and `!pc_ap_house_offer_allowed()`. Pure helper over (size, next_size, renew, basement_ordered, loan,
  houses) is unit-testable.
- Sale days (event greeting) keep the sale text: no permit line then.

**B. Plus one decomp line** if the permit line should win on sale days: in `aNSC_get_start_call_msg_no`
(`:1603`) `#ifdef TARGET_PC if (pc_ap_house_permit_pending()) return aNSC_MSG_START_CALL_NORMAL; #endif`.
Decomp change (MWCC unaffected, inside TARGET_PC).

A new message id isn't needed (ids are checked `< MSG_MAX`, [`house_and_text.md`](20261008_house-and-text.md) Q11; reuse is simpler).

## Text format (verified by decoding draft bytes with msg_dump)
- Plain ASCII works for letters, digits and `!"%&'(),-.:<=>?@_` (same codes in the game charset; existing patches
  use ASCII strings). Not `;` `#` `~` (other codes). No `pc_menu_fixtext` needed for these.
- Newline `0xCD`; codes are `0x7F` + id (`include/m_font.h:286`): end `7F 00`, clear `7F 02`, pause `7F 03 <n>`,
  button `7F 04`, player name `7F 1A`. End like vanilla: `... CD 7F 00`.
- Max 4 lines per page (`mMsg_MAX_LINE`, `include/m_msg.h:19`), no auto wrap. Vanilla Nook lines reach ~28-30
  chars (proportional font); keep to <= 28. Player name up to 8 chars. Buffer 1536 bytes.
- No DEMO_ORDER needed (4241 has none; an idx 0 code would only change Nook's animation).

## Draft (one page, since he says it on every entry)
```
Welcome!<PAUSE 8> Ah, <PLAYER>!
Your remodel, hm?<PAUSE 8> I'm still
waiting on the building
permit,<PAUSE 4> yes?<PAUSE 8> Any day now!
```
Bytes (109, decoded back with msg_dump to the above):
`"Welcome!\x7F\x03\x08 Ah, \x7F\x1A!\xCDYour remodel, hm?\x7F\x03\x08 I'm still\xCDwaiting on the building\xCD"
"permit,\x7F\x03\x04 yes?\x7F\x03\x08 Any day now!\xCD\x7F\x00"`
Per-stage word option (built in C, no free strings): remodel (stage 0), basement (1), expansion (2), second floor (3),
e.g. "Your basement, hm?".

## Edge cases
- Upper / statue: `size < 3` fails at upper, so the permit line can never show there. Statue is ordered on loan 0
  at upper with no gate (`:1667-1683`); apworld has 4 Progressive House (`apworld/animal_crossing/loansanity.py:63`),
  none for the statue. Fine as is.
- Starting loan paid (intro skip, stage 0, 0 houses): permit line from the first payoff on. Intended.
- Renew pending / order placed (`next_size != size`, `basement_ordered`): condition false, vanilla text. Correct.
- Timesanity: loan payoff and the greeting don't depend on the clock; a locked slot only matters for whether the
  shop is open (shops-always-open QoL or not). The build after ordering still needs a date change (existing
  behavior, [`house_and_text.md`](20261008_house-and-text.md) Q14), untouched.
- Offline: Loansanity forced off -> `offer_allowed` = 1 -> condition false -> vanilla 4241. Nothing to add to the
  offline json (no new option).
- Item arrives while inside the shop: greeting already shown; offer on the next entry (same as today).
- HRA talk / balloon take priority over the greeting (`:1762-1765`): no permit line that visit, fine.
- Other residents of the same town: the condition uses the current player's home; Progressive House count is
  per slot. Same as the existing gate.

## Effort (guess, not measured)
A: ~30 lines (helper + 4241 case + bytes) in pc_ap_logic.c / pc_ap_strings.c, plus a small unit test for the helper:
about an hour. B adds one TARGET_PC line in shop_common. Needs an in-game check by the user (greeting fits the
window, name code renders).

## Open decisions
1. Approach A only (sale days keep the sale greeting) or A + B (permit line wins on sale days)?
2. One generic line, or a per-stage word (remodel / basement / expansion / second floor)?
3. Text: the draft above, or another wording (two pages with a "red tape" joke is possible but repeats every entry)?
4. Also tell the player when the item arrives (toast "Permit received: see Nook" or a Nook letter)? Not required.
5. Pelly's 2263 "paid back all of your loan!": leave as is (recommended) or add a Nook/permit hint?

## Does the permit wait block the store upgrade? (2026-11-15, player report)
No (code read, not run in game). The permit line only swaps msg 4241 text (`pc_ap_strings.c:227`), and the
`pc_ap_house_offer_allowed` gate (`ac_npc_shop_common.c:1773`) only makes Nook skip the offer, the same path as
an unpaid loan. The store renovation is `aSL_JudgeRenewShop` (`ac_shop_level.c:288`, every frame outdoors): store
level < real level plus calendar blocks. No `mEv_SAVED_RENEWSHOP` user (ac_shop_level.c, m_shop.c, m_event.c)
reads the loan or `size_info`. "Loan 0, no offer" exists in vanilla too (renew night, top floor paid, other resident).
Likely real causes: sale day / last day of the month / day after Thanksgiving in the next 2 days, the 2-day wait
(date change under Timesanity), one level per renovation, sales/catalog mode thresholds. Asked for a save if it recurs.

---
_Migrated from the legacy notes repository (research/nook_permit_line.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
