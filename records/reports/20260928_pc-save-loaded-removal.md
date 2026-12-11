# Removing `pc_save_loaded` (GC-style save loading)

## Bug
No save at boot -> finish tutorial -> save -> return to title (same session) -> title still treats it as a new game. Restarting fixes it.

Cause: `pc_save_loaded` is only assigned once, at boot (`src/second_game.c:101`). Nothing sets it after `pc_save_write_gci()`, so every reload path gated on it is skipped for the rest of the session.

(Current uncommitted edit in `pc/src/pc_m_card.c`: `pc_save_write_gci()` sets `pc_save_loaded = TRUE` on success. Minimal fix; this plan replaces it.)

## How the original GC game does it
- `common_data_reinit` only wipes memory. No save read.
- Title demo runs on wiped data (`m_trademark.c:121` blanks private data when no valid save). Nothing needs preserving.
- The only card read is `mCD_LoadLand()`, called on Start via `data_init_proc` (`m_play.c:280`). It copies the card save into memory if valid.
- Afterwards `decide_next_scene_no` uses `mFRm_CheckSaveData()` to choose new game vs continue.

## What the PC port changed
- `mCD_LoadLand` is an empty stub (`pc_m_card.c:914`).
- Save is read once at boot and cached in `pc_save_loaded`.
- `common_data_reinit` wipes that boot load, so the port added workarounds: reload in `common_data_reinit`, demo backup/restore in `m_trademark.c`, reload in `ac_animal_logo.c:157`.

## Plan
1. Make `mCD_LoadLand` do the disk read (body of `pc_save_reload()`, no flag gate).
2. Remove the reload branch from `common_data_reinit` (just clear, like GC).
3. Remove the reload in `aAL_title_game_data_init_start_select` (redundant; `mCD_LoadLand` runs right after).
4. Remove the demo backup/restore in `m_trademark.c`.
5. In `mCD_InitGameStart_bg`, replace `pc_save_loaded` with `mFRm_CheckSaveData()`.
6. Delete `pc_save_loaded`. Keep boot-time `pc_save_check_and_load()` for migration/recovery; ignore its return value.

Do in order, test after step 1.

## Risks / checks
- Boot-time load gets wiped by the title reinit and redone at Start (redundant, same result).
- Check `pc_settings_menu.c` / `g_pc_title_main_menu_visible` for anything reading save contents before Start (grep found no other flag users).
- `mCD_InitGameStart_bg`: start cond 2 maps to `NEW_PLAYER` with a save, `NEW` without. `mFRm_CheckSaveData()` preserves both.
- `save_error_type`: GC sets it in `mCD_LoadLand`; leave at 0 as the stub effectively does.

## Test cases
- No save -> tutorial -> save -> title -> continue (the original bug)
- Restart with a save
- Delete save file mid-session, return to title

## Status (2026-09-28): DONE by Claude, builds clean, NOT runtime-tested
- Boot load removed (`second_game.c`), reloads removed (`m_common_data.c`, `ac_animal_logo.c`),
  demo backup/restore removed (`m_trademark.c`): those decomp files are back to the original code.
- `pc_save_loaded` and `pc_save_reload` deleted (also the externs in `m_card.h`, `pc_platform.h`).
- `mCD_LoadLand` now reads the save (`pc_save_check_and_load`, now static; migration was already
  gone), restores `copy_protect`, sets `save_error_type` 0 / `memcard_slot` A, and copies
  `saved_auto_nwrite_time` for version 5 saves, like GC.
- `mCD_ReCheckLoadLand` calls `mCD_LoadLand` (GC does the same).
- `mCD_InitGameStart_bg` uses `mFRm_CheckSaveData()`. The `static init_done` guard is kept as-is:
  it only resets when a save exists, so "new town, back to title without saving, Start again"
  may skip init on the 2nd try (was already like this before). Extra test case.

---
_Migrated from the legacy notes repository (archive/pc_save_loaded_removal_plan.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
