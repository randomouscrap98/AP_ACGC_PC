# GC Date & Time reload and the daily renewals

Found 2026-11-28 from the user's GC diagnostics log (Timesanity seed, "always sunny, a thunderstorm day loads sunny").

## Cause
- The game records the day it last renewed in `Save renew_time`; `mTM_renewal_renew_time` (`src/game/m_time.c`, run
  by `mTM_time` every frame and by `mSDI_StartInitAfter` at load) compares it with the clock and, on a new day,
  writes it and sets every renew flag (`mTM_set_renew_is`): weather roll, `mEv_RenewalDataEveryDay`, villagers...
- The pause Date & Time reload sets the new date, then saves. PC saves in one frame inside trademark_init, so the
  saved `renew_time` is the old day and the load renews. GC's card save (`mCD_SaveHome_bg`) steps over play frames
  (its work area is the play arena), `mTM_time` runs in them and saves the new day as already renewed: the load
  renewed nothing. The old fix (`pc_ap_weather_take_date_change`) only forced the weather roll.
- Visible effect: the intro skip leaves `mEv_SAVED_HRAWAIT_PLRn` on (the state after Nook's job); only
  `mEv_RenewalDataEveryDay` clears it. While on, `mEv_CheckRealArbeit` is TRUE and `mEnv_DecideWeather_GameStart`
  turns rain / thunderstorms into clear (intensity NONE, save byte `00`): every rainy day loaded sunny, while the
  Date & Time page's forecast (`mEnv_RandomWeather` without the job check) said rain. With Timesanity every day
  change is such a reload, so GC never left that state.

## Fix
- `mTM_renewal_renew_time` returns early while `pc_ap_time_reload_saving()` (reload step SAVING, GC only; one
  `AP_HOOKS` block in `m_time.c`). The save keeps the old `renew_time`, the load renews like PC. Weather-only hook
  in `m_kankyo_weather.c_inc` and `l_reload_date_change` removed. Existing saves heal at the next date change.
- Dolphin proof (`scripts/gc/gc_reload_debug.py --samples 0 --steps "Z+START,w:1,D_DOWN*2,A,w:1,D_DOWN*2,D_RIGHT,D_DOWN*2,A,w:1,D_RIGHT,A,w:45"`,
  temporary diag line in `mEnv_DecideWeather_NormalGameStart`): guard off -> load logs `renew weather 0 daily 0`;
  guard on -> `renew weather 1 daily 1`.
- Alternative not taken (user agreed): leave the town before saving on GC too (carve a card-save arena in the
  title scene and step the save there). Cleaner ordering, bigger rework of the reload path.

---
_Migrated from the legacy notes repository (research/gc_reload_renewal.md; first committed 2026-11-28). Original content preserved; links and paths adapted to this records layout._
