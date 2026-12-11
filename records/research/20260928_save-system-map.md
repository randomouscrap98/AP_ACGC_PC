# Save/load system map (2026-09-28, updated after the mCD_LoadLand change)

Everything related to saving/loading, as found in the code. Tags:

- **[DECOMP]**: how the original game works / what it actually needs.
- **[PC]**: invented by the PC port (not in the original).
- **[PC-STUB]**: original feature the port stubbed out or faked.
- *(unverified)*: read but not traced or tested.

Main files: `pc/src/pc_m_card.c` (replaces `src/game/m_card.c`, which is NOT compiled on PC,
`pc/CMakeLists.txt:248`), `pc/src/pc_card.c` (fake Dolphin CARD API; `src/static/dolphin/card/`
is also excluded, `pc/CMakeLists.txt:167`), `pc/src/pc_save_bswap.c` (endian swap).

---

## 1. What the original game needs, and when  [DECOMP]

- **Nothing before Start.** `common_data_reinit()` (`m_common_data.c`, called from
  `m_trademark.c:341` on every title entry) bzero's all of `common_data`, save included.
  The title demo then runs on blank/random data (`m_trademark.c:121`: no valid save, so
  clear players; `mPr_RandomSetPlayerData_title_demo`, `set_npc_4_title_demo` fill it with
  demo junk).
- **The only home-save read is at Start**: `title_action_data_init_start_select`
  (`ac_animal_logo_misc.c:95`) calls `mCD_LoadLand()`. GC version (`m_card.c:3795`) reads
  card slot A then B, main copy then backup copy, validates `save_check`, checksum and
  version (5 or 6), copies into `common_data.save`, sets error info (e.g. "loaded backup").
- Right after, `decide_next_scene_no()` (`ac_animal_logo_misc.c`) uses `mFRm_CheckSaveData()`
  to pick new game (`SCENE_PLAYERSELECT`) vs existing town (`SCENE_PLAYERSELECT_2`).
- **Game start**: `mCD_InitGameStart_bg(player_no, card_private_idx, start_cond, &chan)` runs
  `mSDI_StartDataInit` (builds the town for new, or sets up the loaded one). Callers:
  - `ac_npc_p_sel_schedule.c_inc:8` KK Slider, new town (cond 0).
  - `ac_npc_p_sel2_talk.c_inc:610` player select on an existing town (cond from menu: 1
    existing player, 2 new player, 3 pak).
  - `ac_npc_mask_cat2_move.c_inc:427` cond 4 (travel return / foreigner landing).
  GC also writes the save back to the card at start (arms the reset code, see §4).
- **Saving**: the only normal save is `mCD_SaveHome_bg(param)` from the save/quit NPC
  (`ac_npc_restart_talk.c_inc:191`): param 0 = full save (Start menu), 1 = "door" save.
- **Mail / designs / diary are NOT in `Save_t`.** GC keeps them in ARAM ("aram blocks":
  `mCD_keep_mail_c`, `mCD_keep_original_c`, `mCD_keep_diary_c`), stored in the "others"
  part of the same card file. Allocated in `first_game.c:24` (`mCD_save_data_aram_malloc`),
  cleared at title logo-in (`ac_animal_logo.c:305`, `mCD_set_aram_save_data`), copied
  in/out with `mCD_save_data_aram_to_main/main_to_aram`.
- **Travel** (train to another town, `ac_station_clip.c_inc`): `mCD_CheckStation_bg` (is
  there another town on the other card?), `mCD_SaveStation_NextLand_bg` (save home with you
  marked away, load other town), `mCD_SaveStation_Passport_bg` (write passport file to the
  other card), then `mCD_toNextLand` (`m_play.c:390`) swaps `common_data` to the other town.
  Coming home: `mCD_ReCheckLoadLand` (`ac_npc_rtc_think.c.inc:52`) reloads home.
- **Player-select management** (`ac_npc_p_sel2_talk.c_inc`): erase town (`mCD_EraseLand_bg`
  :833), erase passport (:986), erase player then save (`mCD_SaveErasePlayer_bg` :1014),
  passport check (:681), player count (:690), names from card (:7).
- **Card errors/format**: `mCD_card_format_bg` (station, rtc, restart NPCs),
  `mCD_EraseBrokenLand_bg` (`ac_npc_rtc_talk.c.inc:70`).

Takeaway: the original game does not need a town in memory until the player presses
Start on the title screen. Anything before that is a PC-port choice.

---

## 2. Boot / title flow on PC  (CHANGED 2026-09-28, now GC-like)

History: the port used to read the save at boot (`second_game.c`), which the title wipe then
erased, so it reloaded in `common_data_reinit`, backed up/restored around the title demo
(`m_trademark.c`), reloaded again at Start (`ac_animal_logo.c`), all gated on a
`pc_save_loaded` flag, while `mCD_LoadLand` was an empty stub. All of that is gone
([`archive/pc_save_loaded_removal_plan.md`](../reports/20260928_pc-save-loaded-removal.md), Status section). Those decomp files are back to original code.

Now:
1. `main.c:46` → `mCD_init_card()` → `CARDInit()` → just `mkdir save/, card_a/, card_b/`.
2. `first_game.c:15` `common_data_init()`; `first_game.c:24` allocates the aram blocks
   with `malloc` (not ARAM).
3. Title: `common_data_reinit()` wipes everything, demo runs on junk data (as GC).
   Logo-in clears the aram blocks (`ac_animal_logo.c`, `mCD_set_aram_save_data`).
4. Start → `mCD_LoadLand()` (**[PC] implementation of [DECOMP] entry point**) →
   `pc_save_check_and_load()` (static): `pc_ensure_save_dirs()` → `card_a/DobutsunomoriP_MURA.gci`
   → any GCI in card_a (`pc_save_scan_gci_dir`: fixed names incl. Dolphin's `8P-GAFE-...`,
   then any `.gci`) → orphaned `.tmp` → `.bak1..3`. Reads aram blocks too. Then like GC:
   restore `copy_protect`, `save_error_type` = 0, `memcard_slot` = A, version-5
   `saved_auto_nwrite_time` copy.
5. `decide_next_scene_no` → `mFRm_CheckSaveData()` → new town or player select.

## 3. Flags  [PC]

- `pc_save_loaded`: DELETED. Replaced by `mFRm_CheckSaveData()` (as GC).
- `pc_save_ready`: set once `mSDI_StartDataInit` has run; **`pc_save_write_gci_to`
  silently returns TRUE (no write) until then**.
- `mCD_InitGameStart_bg` has a `static init_done` guard with a reset hack for re-entry (resets
  only when a save exists; "new town, back to title unsaved, Start again" may skip init; untested).

## 4. Writing  [DECOMP behavior, PC implementation]

- `mCD_SaveHome_bg` (:876) → `pc_save_pre_write_side_effects(param)` then write GCI.
  Side effects mirror GC: roach play time, param 0 clears reset code + removes Wisp lamps
  from pockets + clears money rock/shine spot; param 1 arms reset code; new copy-protect
  code; travel hard time. **[DECOMP]** semantics.
- **Writes also happen at game start** (:813-824, cond 1 only) to persist the armed reset
  code, like GC's `bg_write_main/bg_write_bk`. Resetti depends on this. **[DECOMP]**
- Also written when landing home from travel (:840) and when leaving for travel (:1062).
- File format (`pc_save_write_gci_to`, :301) **[PC]**, Dolphin-compatible GCI:
  64-byte CARDDir header + 0x72000 data: others block (comment "DobutsunomoriP (AC PC
  Port)" + town name, aram blocks mail/original/diary each byteswapped to BE with a BE
  checksum; land id stamped into the mail block), main `Save_t` at 0x26000 (BE, checksum),
  backup copy of main at 0x4C000.
- Crash safety **[PC]**: write `.tmp`, rotate `.bak1..3`, rename. Every write rotates, so
  the start-of-game write also burns a backup slot.
- Header says `GAFE`, file `DobutsunomoriP_MURA`, so it can be dropped into Dolphin.

## 5. Reading  [PC]

- `pc_save_read_gci`: checks gameName starts `GAF`, reads main `Save_t` + aram blocks,
  byteswaps into `common_data`. Detects old-PC vs GC aram block order via the land id stamp
  (legacy compat, removable in a diverging port).
- **Differences from GC `mCD_LoadLand`**: no checksum check, no version check, **never
  falls back to the backup copy inside the file** (it's written but never read); falls
  back to `.tmp`/`.bak` files instead. `pc_save_bswap_verify_roundtrip*` is a debug self-check.
- Legacy flat-layout migration: removed (by the user).
- Folder creation: load and write both call `pc_ensure_save_dirs()`; `pc_card.c` only at boot.

## 6. Paths / redirecting saves (e.g. per AP room)  [PC]

All relative to the working directory (no `chdir`/base path). **Four** independent places,
no shared define:

1. `pc/src/pc_m_card.c:47-52`: `PC_CARD_A_DIR`, `PC_CARD_B_DIR`, `PC_SAVE_DIR`, `PC_GCI_PATH`,
   `PC_GCI_TMP_PATH` (compile-time strings, ~20 uses: load chain, scan list, all writes,
   travel, `.bak` names) + `pc_ensure_save_dirs()` mkdirs.
2. `pc/src/pc_card.c:81`: `card_dir[2] = { "save/card_a", "save/card_b" }` via `get_card_dir()`
   (fake CARD API: open/create/delete/rename/scan).
3. `pc/src/pc_card.c:98-108`: `ensure_dirs()` hardcodes the mkdirs again; only runs in
   `CARDInit()` at boot, `CARDCreate`/`CARDOpen` just `fopen`.
4. `src/static/Famicom/famicom.cpp:28` (TARGET_PC block): `pc_nes_save_dir()` returns
   `"save/card_b"`/`"save/card_a"` by `mCD_GetThisLandSlotNo()`; NES saves write
   `<dir>/DobutsunomoriP_F_SAVE.sav` directly (lines ~2923, ~2976), bypassing the CARD API.

Plan for a runtime root (single-threaded, a plain global is fine; only the audio thread
exists and it never touches saves):
- One shared function, e.g. `const char* pc_save_card_dir(int chan)` (+ root setter) in a
  small header; all four places build paths from it (`snprintf`), and turn the path macros
  into runtime strings.
- Create folders when the root changes (or in `get_card_dir`/before create), since
  `pc_card.c` otherwise only mkdirs at boot.
- Set the root **before Start** (`mCD_LoadLand` is the only home read). For AP: key on
  `seed_name` + slot; block Start until connected.
- Decide: per-room vs shared for NES saves and Card B travel.

## 7. Fake CARD API (`pc_card.c`)  [PC]

- Each channel is a folder (`card_a`, `card_b`); each card "file" is a plain file in it
  (`<dir>/<fileName>`), no GCI header. Mostly always-success stubs (`CARDCheck`, `Probe`...).
- Used by **`famicom.cpp`** (NES), not by the town save (which uses fopen in `pc_m_card.c`).
- `pc_card_scan_for_gci(chan, ...)` helper is used by `pc_m_card.c` for the GCI scan and
  Card B detection.

## 8. Travel / Card B  [DECOMP flow, PC-STUB storage]

- Card B = `save/card_b/`: drop any AC GCI there to visit it (`pc_card_b_find_town`).
- `mCD_SaveStation_NextLand_bg` (:979): builds passport in memory, marks you away
  (`exists = FALSE`, quitting mid-visit = gyroid punishment on next load, **[DECOMP]**),
  saves home, loads the other town into `l_keepSave` + `l_keep*` aram copies.
- `mCD_SaveStation_Passport_bg` (:1100) **[PC-STUB]**: GC writes a passport file to card B;
  PC keeps it only in memory. *(unverified)* consequence: quit while visiting and the
  passport is gone, unlike GC.
- `mCD_toNextLand` (:1112): faithful port of `m_card.c:7188` (wipe common_data, keep a few
  fields, load other town, you become `mPr_FOREIGNER`).
- Visiting-town saves go to the Card B GCI (`mCD_SaveHome_bg` slot B branch).
- `mCD_ReCheckLoadLand`: reloads home via `mCD_LoadLand()` (as GC).

## 9. Stubs / fakes  [PC-STUB]

- `mCD_EraseLand_bg` (:1288): returns success, **deletes nothing** *(unverified in-game)*.
- `mCD_SaveErasePlayer_bg` (:1300): returns success **without writing**; the erase only
  sticks if something saves later *(unverified)*.
- `mCD_EraseBrokenLand_bg`, `mCD_card_format_bg`, `mCD_CheckBrokenPassportFile`,
  `mCD_PrintErrInfo`: no-ops.
- `mCD_GetPlayerNum` returns 1, `mCD_GetCardPrivateNameCopy` returns 0 (GC reads other
  players/names from card files for the player-select menu).
- `mCD_CheckPassportFile`: "passport exists" = in-memory checksum nonzero.
- `mCD_GetThisLandSlotNo`: B if you're a foreigner, else A.

## 10. Other persisted stuff (not the town)

- ARAM blocks (mail/designs/diary): inside the town GCI (§4). **[DECOMP]** that they're
  separate from `Save_t`.
- NES saves: `DobutsunomoriP_F_SAVE.sav` + fake CARD files in `card_a`/`card_b` (§6, §7).
- Port settings: `pc_settings` (separate file, not part of the game save; includes
  `disable_resetti`, checked at :804).

## 11. Notes for a redesign

- DONE: load only at Start in `mCD_LoadLand`, `pc_save_loaded` gone (§2, §3).
- Next: runtime save root (§6), set from AP `seed_name` + slot before Start.
- Keep: reset-code write at start, save side effects, aram blocks in the file,
  `.tmp` + rename. Consider: read the in-file backup copy + checksum like GC.
- Removable as legacy: old aram block order detection, maybe the "any GCI in card_a" scan
  (could load an unrelated town into a room).
- Line numbers in `pc_m_card.c` above are approximate (file has been edited since).

---
_Migrated from the legacy notes repository (research/save_system_map.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
