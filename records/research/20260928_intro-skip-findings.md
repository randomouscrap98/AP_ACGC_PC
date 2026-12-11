# Skipping the intro (train) and Tom Nook's part-time job

Research notes, 2026-09-28. Nothing has been changed in the code yet. Line numbers are as of commit 79f9999.

## How a new game normally flows

1. **Title screen → player-select scene.** The KK Slider NPC here is `ac_npc_p_sel` (`src/actor/npc/ac_npc_p_sel_schedule.c_inc`). After you talk to him, `aNPS_setup_game_start()`:
   - calls `mCD_InitGameStart_bg(0, -1, 0, &chan)`. The PC version is at `pc/src/pc_m_card.c:810`; with start cond 0 it runs `mSDI_StartDataInit(..., mSDI_INIT_MODE_NEW)`.
   - `mSDI_StartInitNew` (`src/game/m_start_data_init.c`) generates the whole town and clears all players. It sets `player_no` and `now_private`, with gender defaulting to male, and gives the player 1000 bells.
   - then `goto_other_scene()` to `SCENE_START_DEMO`, which is the train.
2. **Train (`SCENE_START_DEMO`).** Rover is `ac_npc_guide` (`src/actor/npc/ac_npc_guide_move.c_inc`). In order:
   - **Time check.** Optionally opens the `mSM_OVL_TIMEIN` submenu.
   - **Player name.** `mSM_OVL_LEDIT` with `mLE_TYPE_PLAYER_NAME` writes into `Now_Private->player_ID.player_name` (`src/game/m_ledit_ovl.c:285`).
   - **Gender.** `aNGD_sex_select_wait2` sets `Now_Private->gender`.
   - **Town name.** `mSM_OVL_LEDIT` with `mLE_TYPE_COUNTRY_NAME` writes into `Save_Get(land_info).name`.
   - **Face.** `aNGD_set_pl_face_type` uses the answers to Rover's questions (`answer_flags`); if bit 0 wasn't set, the face is random.
   - **End.** `aNGD_scene_change_wait_init` (line ~768) finalises the new town. See "The finaliser" below.
3. **Arrival in town (`SCENE_FG`).** `src/game/m_actor.c:361`: while `mEv_CheckFirstJob()` is true, `mAc_PROFILE_INTRO_DEMO` is force-spawned every time a scene loads. That actor is `src/actor/ac_intro_demo_move.c_inc`, and it drives the rest of the sequence:
   - you get off the train and the station master talks;
   - Nook (`ac_npc_rcn_guide`) appears and walks you to the houses;
   - `aID_decide_house`: you pick a house (the talk lives in `ac_npc_rcn_guide_schedule.c_inc`);
   - **`aID_retire_rcn_guide_wait`** commits the house choice:
     ```c
     mHS_set_use(Common_Get(player_no), intro_demo->house_idx);  // assigns house + copies ownerID (m_house.c:83)
     mPr_SetItemCollectBit(Now_Private->cloth.item);
     mPr_SetItemCollectBit(FTR_START(FTR_SUM_CASSE01));
     mPr_SetItemCollectBit(ITM_CARPET_START + homes[idx].floors[0].wall_floor.flooring_idx);
     mPr_SetItemCollectBit(ITM_WALL_START  + homes[idx].floors[0].wall_floor.wallpaper_idx);
     mHm_SetNowHome();
     mPlib_Set_unable_wade(FALSE);
     mCoBG_ChangeBlockBgCheckMode(0);
     mEv_UnSetFirstIntro();
     Now_Private->inventory.loan = mPlayer_DEBT0;              // 17400
     mQst_SetFirstJobStart(mQst_GetFirstJobData());
     ```
   - The job itself is a chain of first-job errands (`mQst_ERRAND_FIRSTJOB_*` in `include/m_quest.h:131`): change clothes, plant flowers, deliver furniture, send a letter, deliver a carpet and an axe, post a notice, meet everyone. It is run by `ac_npc_rcn_guide2` and the quest code.
   - When the chain finishes, `aNRG2_all_job_end_init` sets `intro_demo->_1A8 = TRUE`, and **`aID_first_job`** ends it:
     ```c
     mQst_ClearErrand(mQst_GetFirstJobData(), 1);
     mEv_UnSetFirstJob();       // clears FIRSTJOB, sets HRAWAIT
     mTM_off_renew_time(1);
     Actor_delete(intro_demo);
     Common_Set(complete_payment_type, mPlayer_COMPLETE_PAYMENT_TYPE_ARBEIT);  // the "job done" player animation
     play->event.day = 0;
     ```
   - The next day, `mEv_RenewalDataEveryDay` (`src/game/m_event.c:308`) swaps `HRAWAIT` to `HRATALK`, and Nook then gives the Happy Room Academy talk (`ac_npc_shop_common.c:1741`).

### Which flags drive the sequence

These are saved, per-player event bits (`mEv_EventON/OFF`, enum in `include/m_event.h`):

| Flag | Set by | Cleared by | What it means |
|---|---|---|---|
| `mEv_SAVED_FIRSTINTRO_PLR0+n` | Rover's finaliser (`mEv_SetFirstIntro`) | `aID_retire_rcn_guide_wait` | Still in the station walk and house choice. Many systems check this (BGM, map, submenu, field make). |
| `mEv_SAVED_FIRSTJOB_PLR0+n` | Rover's finaliser (`mEv_SetFirstJob`) | `aID_first_job` (`mEv_UnSetFirstJob`) | Doing the job. Forces the intro-demo actor to spawn. |
| `mEv_SAVED_HRAWAIT_PLR0+n` | `mEv_UnSetFirstJob` | Next day, becomes HRATALK | Job just ended. |
| `mEv_SAVED_HRATALK_PLR0+n` | Daily renewal | Nook, after the HRA talk | Nook's HRA speech is pending. |

**Key point:** if `mEv_SetFirstJob()` and `mEv_SetFirstIntro()` are never called, the intro-demo actor never spawns and no Nook sequence runs. The house and loan setup just has to be done by hand.

## The finaliser (what the train does that we still need)

`aNGD_scene_change_wait_init` (`ac_npc_guide_move.c_inc:768`). Everything below except the lines marked SKIP must still run when the intro is skipped:

```c
goto_next_scene(play, 0, 1);                   // SKIP: the train scene's exit; we use our own door
Save_Set(all_grow_renew_time, mTM_rtcTime_clear_code);
mLd_CopyLandName(Now_Private->player_ID.land_name, Save_Get(land_info).name);
bcopy(&land_info, &island.landinfo, ...); mNpc_DecideIslandNpc(&island.animal);
lbRTC_TimeCopy(last_grow_time, rtc); mTM_set_renew_time(renew_time, rtc); mTM_set_season();
Kabu_decide_price_schedule();
mPO_post_office_init();
insect_term / gyoei_term (+ random offsets), town_day
mSP_ShopGameStartCt(NULL);
mNtc_SetInitData();
mPr_SetNowPrivateCloth();
mEv_SetFirstJob();                              // SKIP when skipping the job
mEv_SetFirstIntro();                            // SKIP when skipping the job
mEnv_DecideWeather_FirstGameStart();
mCD_calendar_clear(-1); mCD_calendar_wellcome_on();
mNpc_SetParentNameAllAnimal();
aNGD_set_pl_face_type(guide);                   // face; answer_flags==0 -> random
Common_Set(submenu_disabled, TRUE);             // probably SKIP / FALSE: that was for the train
mRmTp_SetDefaultLightSwitchData(1);
mBGMPsComp_*                                     // SKIP: train music
```

This is a static function inside the actor, so the clean way is to copy it into a PC-side function (for example in a new `pc_ap_newgame.c`) without the actor-specific parts.

## Proposed skip

It hooks in one place, `aNPS_setup_game_start` in `ac_npc_p_sel_schedule.c_inc`, as a `TARGET_PC` block guarded by an "AP skip intro" flag:

1. Call `mCD_InitGameStart_bg(0, -1, 0, &chan)` as normal. This builds the town.
2. Fill in what the train would have asked:
   - `Now_Private->player_ID.player_name`: `PLAYER_NAME_LEN` = 8 bytes, game charset, padded with `CHAR_SPACE`.
   - `Save_Get(land_info).name`: `LAND_NAME_SIZE` = 8, same format.
   - `Now_Private->gender`: `mPr_SEX_MALE` / `mPr_SEX_FEMALE`.
   - face: random, or taken from an option (`mPr_FACE_TYPE0..7`).
   - These come from slot_data. They need ASCII → game-charset conversion like `pc_menu_fixtext`, but writing game codes, and truncation to 8.
3. Run the finaliser copy above, without the FirstJob/FirstIntro calls.
4. Commit the house. Do the `aID_retire_rcn_guide_wait` block above, with `house_idx` from slot_data (0–3: top-left, top-right, bottom-left, bottom-right; see the `l_mHm_player_room_default_data` comments in `m_home.c:312`), minus `mEv_UnSetFirstIntro` and `mQst_SetFirstJobStart`. `mHS_set_use` fails if that house already has an owner; not a concern for a brand-new town.
5. Loan: `mPlayer_DEBT0` (17400) is what the game uses. You could make this an option too, for example 0.
6. Optional flavour: `mEv_EventON(mEv_SAVED_HRAWAIT_PLR0 + player_no)` so Nook still gives the HRA talk the next day, as if the job had happened.
7. Leave through a door straight to the house. Reuse the "home" door data from `aNPS2_make_door_data` (`ac_npc_p_sel2_talk.c_inc:486`): `SCENE_FG`, position from `homeX/homeZ[arrange_idx]`, `door_actor_name = HOUSE0 + arrange_idx`. Or use the station door (`{SCENE_FG, SOUTH, 0, 0, 1979, 760}`), which is where "continue" drops you after travelling.

Skipping the intro but *not* the job doesn't really work: the job starts from the house choice inside the intro-demo actor. So there are two sensible option combinations:
- skip both, as above;
- skip only the train: run the finaliser *with* `mEv_SetFirstJob/SetFirstIntro`, then door to wherever the train normally exits (the train scene's `goto_next_scene(play, 0, 1)` exit, which isn't looked up yet). The intro-demo actor then takes over at the station.

## Things the job does that a skip loses (check these)

- **Villager "met" state and memories.** The job makes you deliver to villagers and meet all of them (`mQst_ERRAND_FIRSTJOB_INTRODUCTIONS`, `first_job.used_ids`). After a skip, villagers treat you as a stranger the first time. Probably harmless.
- **Clothing.** `mQst_SetFirstJobChangeCloth` / `FIRSTJOB_CHANGE_CLOTH`: Nook gives you the work uniform, and your shirt comes back at the end. `mPr_SetNowPrivateCloth()` in the finaliser should already set the starting shirt; worth checking in game.
- **Flowers.** Flowers you'd plant for the job won't exist. Cosmetic.
- **Notice board.** The job's notice (`mNT_finish_notice_first_job`) won't be posted.
- `mTM_off_renew_time(1)` and `play->event.day = 0` at job end are in-session housekeeping; probably not needed on a fresh start, but keep in mind if daily events misbehave on day one.
- **The time menu.** The PC reads the real clock (`lbRTC_GetTime`), so skipping it should be fine.

## Other paths to remember

- **New player in an existing town:** `ac_npc_p_sel2` → `SCENE_START_DEMO2` → `ac_npc_guide2` (finaliser at `ac_npc_guide2_move.c_inc:~746`, same `mEv_SetFirstJob/Intro` calls). Same technique, but no town name, and `mSDI_StartInitNewPlayer` instead of `...New`. `mHS_set_use` matters more here, because some houses are already taken.
- **Debug path:** `src/player_select.c` / `m_select.c` jump straight to `SCENE_START_DEMO*` too; ignore them.
- **Saving:** a brand-new town isn't written to disk until the player saves (or a start-cond-1 load). Nothing extra is needed for the skip. You may still want to store the AP seed/slot in the save at this point (see the earlier slot_data discussion).
- `ignore/just_after_parttime.tar.gz` holds a save from right after the job. Diffing it against a save made with the skip is a good way to catch missed state.

## Open questions

- Where exactly does the train scene exit (`goto_next_scene(play, 0, 1)` uses the scene's exit table)? Only needed for the "skip train, keep job" variant.
- Does anything else read `mEv_CheckRealArbeit()` / `mEv_CheckArbeit()` in a way that matters on day one?
- Does slot_data arrive before the player talks to KK? If not connected, fall back to the normal intro, or block starting.

---
_Migrated from the legacy notes repository (archive/intro_skip_findings.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
