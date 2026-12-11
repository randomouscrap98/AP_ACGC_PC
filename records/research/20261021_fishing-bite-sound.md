# Fishing bite sound (research 2026-10-21, code reading only)

BUILT 2026-10-22 (plan.md): Settings > Gameplay > Bite sound, default off: bite NA_SE_TUMBLE_WAVE, nibble NA_SE_11A.

Goal: an audible cue when the bobber goes under (the moment to press A).

## Where the bite happens
- Fish side: `aGTT_` touch logic in `src/actor/ac_gyo_test.c:~600` sets `uki->gyo_command = 2` (+ trash swap,
  `aGTT_ACTION_BITE`).
- Bobber side: `aUKI_touch` (`src/actor/ac_uki_move.c_inc:650`) sees `gyo_command == 2` -> `aUKI_touch_vib_proc` +
  `aUKI_set_proc(..., aUKI_PROC_BITE)` -> `aUKI_set_proc_bite` (`:872`): splash effect (`eEC_EFFECT_TURI_MIZU`),
  hook window timer, `gyo_status = 3`. This is the one-shot "bobber goes under" moment. Hook hook point: here.
- After the player presses A in the window (`uki->command == 6` in `aUKI_bite`), `gyo_status = 4` and the fish's
  struggle loop `NA_SE_24` starts (`ac_gyo_test.c:652/665`); a miss goes to `aUKI_set_proc_hit` (`NA_SE_10C`).

## Vanilla cue at the bite
- No sound: `aUKI_set_proc_bite` and `ef_turi_mizu.c` play nothing. The cue is visual (splash) + rumble only.
- Rumble on PC: `PADControlMotor` -> `SDL_GameControllerRumble` (`pc/src/pc_pad.c:177`); keyboard players get
  nothing, so a sound would help them most.

## Candidate sounds (not listened to yet; use `--sound-test`)
- `NA_SE_10B`: bobber lands in water on cast (`aUKI_cast`, `:598`) - a plop; likely the most natural choice.
- `NA_SE_10C`: bobber yanked out of water (hit/force, `:535`, `:858`).
- `NA_SE_24`: hooked-fish struggle splash (positional loop via `sAdo_OngenPos`, needs a call per frame).
- Others: whatever sounds right in the sound test.

## Implementation shape (if wanted)
- One `#ifdef TARGET_PC` line in `aUKI_set_proc_bite` calling a pc glue fn (e.g. `pc_fishing_bite_sound(pos)`)
  that does `sAdo_OngenTrgStart(<SE>, pos)` when enabled. Trash (can/boot/tire) bites go through the same path.
- Open decisions: 1) which SE; 2) always on vs Settings toggle (Gameplay tab, like Plant vision) vs AP QoL
  (easier critter catch); 3) skip it when rumble is active?

---
_Migrated from the legacy notes repository (research/fishing_bite_sound.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
