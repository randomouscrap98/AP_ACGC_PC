# House loans

5 loans. The basement is mandatory: at the large size without a basement, Nook orders it on his own.
Amounts: `include/m_player.h:14` (`mPlayer_DEBT*`), `include/ac_npc_shop_common.h:20` (`aNSC_LOAN_*`).
Logic: `src/actor/npc/ac_npc_shop_common.c`.

| # | Loan | Amount (bells) | Unlocked by |
|---|---|---|---|
| 0 | Starting house | 17,400 | Intro: set after Nook's part-time job (`ac_intro_demo_move.c_inc:183`, also the intro skip `pc_ap_newgame.c:141`); the player still owes it |
| 1 | Medium main floor | 148,000 | Paying off loan 0 |
| 2 | Large main floor | 398,000 | Paying off loan 1 |
| 3 | Basement | 49,800 | Paying off loan 1 (offered at medium, forced at large if you haven't ordered it, `:1770`) |
| 4 | Upper floor | 798,000 | Paying off loans 2 and 3 |
| – | Gold statue | 0 | Paying off loan 4 (`statue_ordered`, `:1650`); no loan, just the reward |

Total 1,411,200 bells, all owed by the player (the starting loan is not paid by the job; corrected 2026-10-01).

## Flow
- Pay off (`inventory.loan == 0`), then talk to Nook to order the upgrade (`next_size += 1`, plus a roof color
  choice) or the basement (`aNSC_set_make_basement_info`).
- The upgrade is built on a later day (`CHECK_ORDER_DATE`, `src/game/m_home.c:~465`, sets `size_info.renew`).
- The next loan is set when Nook tells you the room is done (`aNSC_set_talk_info_start_wait`, `:1612`,
  `rehouse_loan[]`).

## Hook points (for checks / goal)
- Loan set or paid off: `inventory.loan` (per player, `m_private.h:204`); payment UI `m_repay_ovl.c`
  (post office).
- Upgrade finished: `aNSC_set_talk_info_start_wait` (`renew == TRUE` branch); statue built in the same function.

Read in code only; nothing checked in game.

---
_Migrated from the legacy notes repository (archive/loans.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
