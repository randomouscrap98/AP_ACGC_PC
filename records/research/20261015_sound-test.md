# Sound test (`--sound-test`), research + build 2026-10-15

User wanted a way to audition songs/effects and give me ids (first use: the drag-marking "ready" sound).

## Engine facts (code reading + one probe run)
- The port runs the decomp's `jaudio_NES` on the ROM's sequences/banks, so a standalone player isn't realistic;
  the sound test is a PC-only game state like `--model-viewer` (dlftbl slot 11, `graph.c` picks it at boot).
- Audio boots by itself from `Na_GameFrame` (called by `graph_main` every frame, any state):
  `sou_NeosBootCheck_ok` 1 -> 3. The SE sequence (seq 242 in SE_GROUP) only starts when the scene mode leaves 0
  (`Na_SceneMode`, `game64.c_inc`); the sound test calls `sAdo_SceneMode(1)` (field) once booted.
- `game.c` skips `mBGM_main` for the sound test (as for the model viewer): the BGM manager isn't constructed
  (`mBGM_ct` is in first_game).
- Trigger effect id (`Na_SysTrgStart` -> `Sou_TrgStart`): bits 12-15 flags (MONO 0x1000, distance reverb 0x2000,
  echo 0x4000, singleton 0x8000), bits 8-11 = hi, 0-7 = lo, sent to the SE sequence as ports 1 / 0. Some ids get
  +rand&1 or +rand&3 (variants). MONO ones go to subtrack 14, not the 6 trigger slots.
- End detection: trigger slot `sou_trg_se[i]` (global), the sequence sets sub-port 5 while sounding;
  `Sou_TrgEndCheck` frees the slot when it drops; the PC port force-frees slots never started after 30 frames.
  Accessors added (`#ifdef TARGET_PC`, end of game64.c_inc): `Na_PcBooted`, `Na_PcTrgStatus(busy, sounding)`.
- Songs: `Na_BgmStart(u8)` -> `SEQ_TABLE[Sou_BgmTenkiConv(id)]` (field songs swap by weather). Stop:
  `sAdo_BgmStop(fade)`. Loops: `Na_SysLevStart(u8)` / `Na_SysLevStop(u8)`.

## Probe (2026-10-15, wine + dummy audio, throwaway, reverted)
Effects 0x41B (axe hit) 1.0 s, 0x001 (cursor) 0.2 s, 0x177 0.7 s, 0x024 0.6 s: started + ended.
0x3FF, 0xFFE: "never started" (freed after ~0.5 s), no crash. So invalid ids are safe to try.

## Blank window (user, same day) -> fixed
- No viewport: scenes set one every frame (`showView`, POLY_OPA etc.); the font list runs after them in the
  same chain (`graph_draw_finish`), so with no scene nothing vertex-based drew (our text, pause menu, overlay).
  Fix: full-screen `Vp` into POLY_OPA (model viewer's numbers) + `GXSetCopyClear`. Screenshot then showed the
  Songs page (Xvfb captures alternate with blank frames: take a few, one at 30 s was all one colour).

## Not verified
- Songs / loops tabs not probed by me (user heard sounds). No status for MONO effects.

---
_Migrated from the legacy notes repository (research/sound_test.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
