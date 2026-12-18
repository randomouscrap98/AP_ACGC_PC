# Resetti turns to look at the player while the PC pause menu is open

Question: opening the PC pause menu (screen dimmed) while Mr. Resetti is on
screen makes him turn his head to look at the player. Easter egg in the PC
port, or a bug?

## Answer

Unintentional bug (emergent, not coded in the port). No PC code special-cases
Resetti or his head. It is vanilla draw-time head tracking leaking through a
pause that only freezes the move side.

## Mechanism

- Pause freezes move only. `pc_ap_play_hold` returns 1 while `g_pc_paused`
  (`pc/src/pc_ap_logic.c:645`), so `Game_play_move` returns at once
  (`src/game/m_play.c:563`). Talk, animation and body rotation (all move-side)
  stop.
- Draw is not gated. `Game_play_draw` still runs every frame after the early
  return (`src/game/m_play.c:906`) — that is what renders the dimmed scene
  behind the menu (`pc_menu_dim_rect(game, 180)`, `pc/src/pc_pause_menu.c:709`).
- Vanilla NPC look-at lives in draw. Skeleton draw passes
  `aNPC_actor_draw_before` (`src/actor/npc/ac_npc_draw.c_inc:315`); its head
  joint (index 21) entry is `aNPC_set_head_angl`
  (`src/actor/npc/ac_npc_draw.c_inc:86`), which calls
  `aNPC_search_eye_target` and mutates `head.angle_x/y` every draw frame via
  `chase_angle` (`src/actor/npc/ac_npc_head.c_inc:144`).
- During Resetti's lecture he is in forced talk with talk-turn on
  (`mDemo_Set_talk_turn(TRUE)`, e.g. `src/actor/npc/ac_npc_majin4_talk.c_inc:18`),
  so `aNPC_look_target` picks the talk partner — the player — at priority 4
  (`src/actor/npc/ac_npc_head.c_inc:90`). The head keeps stepping toward the
  player's eye position (clamped to ±67.5°, `src/actor/npc/ac_npc_head.c_inc:137`)
  until it arrives, then holds the stare.
- Unpaused, move and draw run together so the split is invisible. The PC pause
  menu is the only thing that separates them.

Not Resetti-specific in principle: any NPC in talk, or near the player inside
the look cone (`aNPC_check_look_player`, `src/actor/npc/ac_npc_head.c_inc:19`),
should turn its head the same way while paused. Resetti is just the most
noticeable case — long forced lecture, camera parked on his face.

## Decision

Left in as-is (user, 2026-12-17): funny, harmless, no fix.

If a fix is ever wanted: gate the `chase_angle` calls in
`aNPC_search_eye_target_sub` on `!g_pc_paused` (head angles integrate in draw,
so returning the current angles while paused freezes the stare).
