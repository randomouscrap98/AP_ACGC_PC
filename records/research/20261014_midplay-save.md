# Saving mid-play without a reload (pause-menu quicksave)

Researched 2026-10-14. Answer: NOT safe. First conclusion ("mCD_SaveHome_bg(1) alone") was wrong: tested in
game it wiped the houses from the save (see "What broke"). The pause menu Save now uses the Date & Time reload
without the date step (save & quit mode 0, then load again), like vanilla's leave-scene-then-save.

## What broke (user's linux32 save, .bak2 good vs .bak1 after a live mode-1 save)
- 12 structures (0x50xx/0x58xx) -> RSV_NO 0xFFFF or dummies (0xF0F3.., 0xF102); the player house tiles
  0xA000-0xA007 -> mailbox/house dummies 0xF001-0xF004 / 0xF0FB-0xF0FE; 27 more empty tiles -> 0xFFFF.
- So while a scene runs, structure footprints in Save_t.fg are dummy/reserved markers; scene teardown converts
  them back. restore_fgdata_all only writes actor->npc_id at the home tile, so it would not have fixed this.
  Where the full reverse happens (structure sv_proc / dt?) was not traced.

## Modes of mCD_SaveHome_bg
- GC `src/game/m_card.c:3629` (state machine), work in `set_data` 3316-3364; PC `pc/src/pc_m_card.c:916-944` (sync),
  side effects in `pc_save_pre_write_side_effects` 264-293.
- Mode 0 = save & quit: clears reset_code (no Resetti), money rock -> plain stone + shine removed
  (`mAGrw_ClearMoneyStoneShineGround`, m_all_grow_ovl.c:115), deletes Wisp items from pockets.
- Mode 1 = save & continue (restart NPC): arms reset_code if not armed.
- Both: save_exist, copy_protect, travel_hard_time, `mFRm_SetSaveCheckData` (land id + clock into save_check.time),
  `mCkRh_SavePlayTime` (goki.time, idempotent).

## Vanilla callers
- Restart NPC (ac_npc_restart_talk.c_inc:191): only in SCENE_PLAYERSELECT_SAVE (field already torn down).
  Calls Actor_info_save_actor + aNRST_before_save (mNtc_set_auto_nwrite_data; clears cheated_flag/npc_force_go_home
  only for quit). Continue -> goto_other_scene(SCENE_FG): a fresh field load.
- Station saves (ac_station_clip.c_inc:248-272): different functions, set exists=FALSE, then leave by train.
- No vanilla path saves and keeps playing in the same live scene.

## In-play state
- Field items point straight into Save_t (m_field_make.c:175); homes/mailboxes/animals live in Save_t too.
- Only at scene end: restore_fgdata_all (m_actor.c:783-799), actor sv_procs (villager clothes/mood, pitfall
  removal; quest manager contest progress), mEv_finish removes event structures (m_event.c:2078).
- Villager positions go to npclist in common_data (not Save_t): never saved anyway.

## Don't, when play continues
- `Actor_info_save_actor`: sets sv_proc = NULL (m_actor.c:851), so those actors never save again this scene;
  also the "airplane dupe" write-back while actors are alive (m_actor.c:793).
- `mNtc_set_auto_nwrite_data`: one-shot fishing mail + buried_treasure_flag (m_notice.c:785-791). Optional.
- Leave cheated_flag/npc_force_go_home alone (continue path does).

## Next load
- Mode 1: reset_code armed -> crash/quit without saving later = Resetti (vanilla save & continue behaviour).
- Player always spawns via player select (outside house). AP sidecar rotates with GCI backups (pc_m_card.c:445).

---
_Migrated from the legacy notes repository (research/midplay_save.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
