# Nook store never renovates under Timesanity (2026-10-17, fixed)

Report: 2 Progressive Nook Store received (server check, Tracker-tag read only), Progressive mode, Timesanity on,
5+ normalized date changes, no renovation leaflet ever.

Cause: `aSL_JudgeRenewShop` (`src/actor/ac_shop_level.c`) sets the renovation due at the opening hour two days
later (`renewal_time` = now + 2 d at mSP_GetShopOpenTime, 9 for Nook's Cranny), then in the same call cancels it if
`lbRTC_IsOverTime(&now, &renewal - 2 d) == OVER` (= renewal - 2 d >= now: at or before the opening hour of the day
it was set). Vanilla's clock moves past 9:00 and it sticks; Timesanity's frozen whole-hour clock in Morning (4-8) or
at 9:00 never does, so it's set and cancelled every frame forever.
lbRTC_IsOverTime(t0, t1) = OVER iff t1 >= t0 (`src/lb_rtc.c:449`).

Fix: `#ifdef TARGET_PC` in that cancel: compare dates only (hms zeroed), cancel iff now's date < the day it was set.
Same due date as vanilla on a moving clock. Applying (aSL_RenewShop) already compares by day; the Normalized Time
Travel shift (`pc_ap_timesanity_shift_renewal`) is unaffected. Builds; not run in game.

---
_Migrated from the legacy notes repository (research/nook_renovation_timesanity.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
