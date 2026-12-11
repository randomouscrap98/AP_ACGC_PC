# Purple butterfly height (2026-10-17)

Reports: purple butterflies "stuck on top of trees, uncatchable", "not like the original".

Findings (code reading; not measured in game):
- Spawn: ON_TREE, at the tree unit's centre (`ac_set_ovl_insect.c` ~1975-1980, 2072-2076); home = that point
  (`ac_ins_chou.c` aICH_fly_init). Purple skips live-condition, flower search and rest, so it only circles home
  (+-10 x/z, ~14 units out; aICH_loop_move_ctrl).
- Height: aICH_jump_ctrl keeps y >= ground - base (fly -50, avoid -100; others -30/-60, tiger -40/-80).
  Ground = mCoBG_GetBgY_AngleS_FromWpos = max(normal, column, move bg) (`m_collision_bg_info.c_inc` ~21-44).
  Tree units have a column of +30/40/60/80 (small/med/large/full), radius 19 (`m_collision_bg_column.c_inc`
  ~155-205). The 14-unit circle stays inside it: full tree -> ~ground +130 (others +30..51).
- Net: purple/tiger catch radius 8, common/yellow 24 (`ac_insect_move.c_inc` ~304-337); net catches within
  15 + radius (gold 21 + radius) of the net point (`m_player_main_swing_net.c_inc` ~124-133).
- Port: dt changes don't move the hover height (impulse resets velocity, decel dt-scaled; dt = 1 at 60 Hz).
  Collision/spawn/net code unchanged vs the decomp (only an unrelated hole-matching fix). So: vanilla.
- Community (Neoseeker, Nookipedia): GC purple flies high around trees, rises out of reach when spooked,
  "exceedingly difficult" to catch.
- [`research/hidden_critter_hints.md`](20261015_hidden-critter-hints.md) says the purple "sits visibly on trunks": wrong, it never rests.

Change (user, 2026-10-17): Easier Critter Catch -> `pc_ap_qol_purple_butterfly_low`, hooked in aICH_jump_ctrl:
ground without the column (mCoBG_GetBgY_OnlyCenter_FromWpos) and base x0.6 (-30 / -60, the common heights).
Over water (water height branch) it's unchanged. Not run in game; whether +30..51 with radius 8 is reliably
in reach is an estimate (net point height not worked out).

## Stuck tight circle (all butterflies, vanilla state too; user 2026-10-17)
User: sometimes a butterfly stops roaming and spins in a tight circle in one spot (purple: very top centre of its
tree; others: above the player's head). Seen without borderless acres; vsync on at 165 Hz (game loop = Max FPS
setting `g_frame_limiter`, dt = real frame time in 60 Hz frames; 60 -> dt 1). Not explained by code reading.
TEMP probe (remove by hand, not git): end of `src/actor/ac_ins_chou.c` (`aICH_probe*`, hook at the end of
aICH_actor_move): FLY/AVOID butterfly within 15 units xz for 5 s -> `butterfly_probe.txt` next to the exe, STUCK line
+ 90 trace lines (idx/latch/home/waypoint/pos/heights/speed/angles/patience/blocks/dt/wall), MOVED when it leaves.

### Probe result + fix (2026-10-17)
User's capture: tiger butterfly (type 2), FLY, dt 1.000, idx 0 with latch (s32_work3) 1 the whole trace, waypoint
(830,1550) = home (820,1540) + (10,10). Orbit ~10 units across (0x800 turn/frame, ~1 unit/frame, ~32 frames per
lap) that passes exactly through the waypoint each lap (z min 1550.0, heading west). aICH_loop_move_ctrl: advance
when (x*chkX < 0) || (z*chkZ < 0) and latch 0; the latch only clears when neither holds (the waypoint's near
quadrant, here x <= 0 && z <= 0). The orbit only touches z = 1550 (+0.0), so it never clears: stuck forever.
Steering seems to settle on a circle through the target. Logic identical to vanilla at dt 1; guess (unverified):
GC float rounding lands below the line and escapes. Purple never re-picks home, so it can't escape at all.
Fix: `#ifdef TARGET_PC` in aICH_loop_move_ctrl: sq < 2 clears the latch (passing through = reached). All
butterflies, not a QoL toggle. Builds; not run in game. The TEMP probe stays until confirmed.

---
_Migrated from the legacy notes repository (research/purple_butterfly.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
