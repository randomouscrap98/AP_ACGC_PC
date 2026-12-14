# Connection-status marquee box

Date: 2026-12-14

## Request and behavior

Long AP connection errors could make the bottom-left status box crowd the bottom-right version box on the title and pause screens. The requested behavior was an opt-in, single-line marquee rather than word wrap, with the width parameter explicitly named `marquee_width`.

Implemented behavior:

- `pc_span_boxtext_marquee` is a per-call variant of the existing span box; there is no global marquee setting and existing boxes are unchanged.
- `marquee_width` is the maximum **outer box width**, including horizontal padding. Text that fits keeps the ordinary natural-width box.
- Overflowing text holds for 1 second, scrolls left at 12 scaled screen units per second, holds at the end for 1 second, then restarts.
- Text is clipped to the area inside `PC_SPAN_PAD_X`, including partially visible glyphs, so it never enters the horizontal padding while moving.
- A nonpositive available width draws no invalid box or text.

## Implementation

- `pc/include/pc_spantext.h`, `pc/src/pc_spantext.c`
  - Added the opt-in marquee API and deterministic `now_ms`-driven animation.
  - Extended the internal span walker with optional horizontal draw clipping. Measurement remains unclipped, so the full text width determines overflow.
- `pc/include/pc_text_draw.h`, `pc/src/pc_text_draw.c`
  - Added `pc_text_draw_clipped` for horizontal clipping in 320x240 coordinates.
  - Partial glyphs interpolate both quad vertices and texture UVs. Fully hidden glyphs collapse to degenerate quads. The ordinary `pc_text_draw` path remains unclipped.
  - Clip bounds go through the same screen-margin/page-scale transformation as text coordinates.
- `pc/src/pc_ap_overlay.c`
  - The connection status uses the marquee variant.
  - The version box is formatted, measured and drawn first. Its actual outer left edge, including long compatible/seed versions and the PC debug suffix, determines the status marquee width.
  - A 4-unit gap separates the outer boxes. When the version is not shown, status can extend to the normal overlay right edge.
- `tests/test_pc_spantext.c`
  - Covers exact-fit/non-scrolling text, outer width and padding, initial hold, mid-scroll position, end hold, restart, clip bounds and zero available width.
- `tests/test_pc_ap_overlay.c`
  - Records box positions and marquee widths, measures visible text rather than returning a fixed width, and checks the status/version gap with a normal version and with a version over three times as wide.

## Verification

- `tests/run.sh test_pc_spantext test_pc_ap_overlay`
  - `test_pc_spantext`: **40/40 passed**.
  - `test_pc_ap_overlay`: **66/66 passed**.
  - The command's final aggregate status is nonzero because its always-run `check_apworld_sync` step attempts to fetch Pillow from PyPI and the sandbox has no DNS/network access. The C tests and the sync comparisons shown before that lookup pass; this is unrelated to the marquee changes.
- `scripts/chroot_build.sh`: PC/MinGW build completed cleanly.
- `scripts/gc/gc_build.sh`: GameCube MWCC build and REL link/compression completed cleanly.
- `git diff --check`: clean for the edited files.

Not run in Wine or Dolphin by the agent, per the sandbox rule.

## Visual acceptance and final state

The user asked to make the effect easy to see, so `pc_ap_draw_status` was temporarily forced to `_APO_WIDTH / 10.0f` (32 virtual units). Both PC and GameCube built cleanly with that override. The user saw the marquee in action, said it "looks fantastic", and accepted the feature.

The temporary override was then removed. The focused tests were rerun (**40/40** and **66/66**), and both PC and GameCube rebuilt cleanly again. The final code uses the dynamic version-aware width, not the fixed visual-test width. The test wrapper's final status remains nonzero only for the unrelated offline Pillow lookup described above.

## Prior-report review

The earlier overlay/version sections in `20261002_v1-house-loans-favors.md` and the GC overlay entries in `20261204_v070-gamecube-wii-work.md` were checked for contradictions. The old generic screen-edge clipping statement still describes the ordinary span path; no correction patch was needed.
