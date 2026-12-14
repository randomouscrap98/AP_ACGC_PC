# Code review: connection-status marquee (commit 331de151)

Date: 2026-12-14

Review of the commit "marquee" (feature report: [Connection-status marquee box](../reports/20261214_connection-status-marquee.md)).
The user had already tested it in game and was happy with it. No bugs were found, and no changes were made. The notes are kept here
in case they matter later.

## Findings

1. **The animation phase comes from the global clock** (`pc_span_marquee_offset` in `pc/src/pc_spantext.c`): `now_ms % cycle`.
   When the status text changes (e.g. WAITING -> RETRYING) or the available width changes (version box shown or hidden), the new
   text can start mid-scroll or in the end hold instead of with the 1 s start hold. This affects only the first cycle.
   Fixing it needs a remembered text/start time per caller. Not worth it unless it looks wrong in game.
2. **Sub-pixel clip offset** (`pc_text_draw_internal` in `pc/src/pc_text_draw.c`): the clip fraction is computed over the full glyph
   cell (`cur_x .. cur_x + char_w`) but applied to the quad, which is inset by half a texel on each side. The clipped edge can land up
   to `0.5 * scale` units either side of the clip line (under a pixel at `_APO_SCALE`). This is invisible here; it matters only if
   the clipping is reused somewhere that needs a pixel-exact edge.
3. **Hidden glyphs still use pool space**: glyphs fully outside the clip become zero-width quads but are still emitted, so long
   scrolling text uses its full length of the per-frame text vertex/display-list pool. This is harmless for the short status string.
4. **Edge case with a pause submenu open**: `menu_screen && submenu` means the version isn't drawn, but the status still subtracts the
   4-unit gap from the screen edge (`version_box_left` defaults to the edge). Harmless but inconsistent.
5. **The seed line is still unlimited** (`pc_ap_overlay.c`, the line above the status). It can still meet the session box above the
   version on the right. This predates the commit and is the next likely place for the same overlap.
6. **Tests compare floats exactly** (`tests/test_pc_ap_overlay.c` gap checks). This works because both sides use identical
   expressions, but it is fragile under refactoring. A small tolerance would be sturdier.

## Checked and fine

- The clip bounds go through the same `pc_menu_page_x` transform as the text (screen margin / page scale stay consistent).
- Overflow is measured without the screen-edge clip, and the marquee drawing also uses `clip=0`, so the two agree.
- Zero and negative widths are guarded both in `pc_span_boxtext_marquee` and in `pc_text_draw_clipped`.
- `u32` wrap-around of `pc_ap_plat_ms` only causes one phase jump about every 49 days.
- The status strings are stable per state, so the animation doesn't jitter.
- All changes are under `pc/`. The GameCube build only had to keep compiling.

## Decision

Accepted as is. Only #1 might be worth acting on, and only if the mid-scroll start shows up in game.

## Wrap-up test run (same day, after the commit)

All suites pass: `tests/run.sh` (full: C tests, sync check, apworld suite incl. AP general, 0 failed), `tests/ap_config.sh`
(0 failed), `tests/ap_rig.sh` (0 failed), `tests/apworld/run_ut_real.sh` (0 real UT checks failed). The PyPI/Pillow
problem from the feature report did not occur this time. Added a changelog line for the marquee (`docs/CHANGELOG.md`, 0.7.0 PC).
