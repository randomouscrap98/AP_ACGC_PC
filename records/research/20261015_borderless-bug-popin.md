# Bugs popping in next to the player (borderless acres), 2026-10-15

User report: bugs (ground and tree) appear out of nowhere right in front of the player, then flee.

## How spawning works (vanilla)
- `ac_set_manager.c`: insects and fish are placed only when the player starts an acre transition ("wade start",
  `aSetMgr_move_check_set`). next_bx/bz = the acre being entered (`Get_WadeEndPos_proc`). After
  `aSetMgr_WAIT_TIME` (5) frames it runs `aSOI_insect_set`, then `aSOG_gyoei_set`, for that one acre.
- Spot: `aSOI_get_live_ut` (`ac_set_ovl_insect.c:1017`) picks a random valid unit of that acre (units 2..13), no
  check against the player's position.
- Vanilla hides this: the wade is a camera scroll, the new acre slides into view while the bugs are made.

## Borderless acres (port setting, default on; `g_mPlib_wade_disabled`, commit 91e34b4)
- No scroll. `Player_actor_Set_ScrollDemo_forWade` (`m_player_common.c_inc:~3679`) fakes a wade start the frame the
  player's position crosses into a new acre; `l_wade_end_pos` = the player's position, just inside the border.
- So the acre gets its bugs (and fish) when the player is already standing in it with the whole acre on screen:
  they pop in visibly, anywhere including next to the player (who is at the acre's edge).
- The borderless commit handled villagers (set NPC manager `appear_range = 1` / wider scope: neighbours of the
  player's acre are filled ahead) and actor keep range (m_actor.c `keep_range = 1`), but not insects or fish.

## Option 2 (fill acres ahead) risks, checked in code
- Despawn: an uncaught insect is destroyed when culled (off camera) AND > 600 units (15 units of an acre's 16) from
  the player AND not in the player's acre (`ac_insect_move.c_inc:~280`); fish the same (`ac_gyoei_move.c_inc:40`).
  A bug placed ahead of the player, off screen, in the next acre is deleted on the next frame. The rule would have
  to change too, which keeps more bugs alive than vanilla.
- Bug's acre: the insect/fish actor gets `play->block_table` (the acre the PLAYER is in) as its block at spawn
  (`ac_insect_clip.c_inc:233`, `ac_gyoei_clip.c_inc:78`), never updated (`Actor_init_actor_class`, m_actor.c:725).
  The game uses that block for: chk_live_insect (one bug per acre), the despawn rule, actor keep range
  (m_actor.c:338), and species home areas (dragonflies circle their block's center, ac_ins_tonbo.c:117; grasshopper,
  pill bug, mole cricket, hitodama use it too). Spawning ahead needs the spawn acre passed in (more decomp edits).
- Slots: 9 insect actors total (`aINS_ACTOR_NUM`); more acres filled = slots used up sooner.
- Rolls: one roll per acre entry in vanilla; rolling ahead and again on entry (if the first roll made nothing)
  raises bug density unless acres are marked as rolled.
- Open: whether today's borderless trigger already spawns with the old acre in `play->block_table` (trigger fires
  when the player's position block != block_table; the set runs 5 frames later). If so, current borderless bugs
  are labelled with the acre the player came from. Needs a runtime probe.

---
_Migrated from the legacy notes repository (research/borderless_bug_popin.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
