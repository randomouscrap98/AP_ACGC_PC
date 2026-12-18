# Widescreen overlay edges

Date: 2026-12-17

## Request and behavior

The supplied widescreen pause-menu screenshot showed the AP overlay clustered around the centered 4:3 pause menu rather than the actual window edges. The requested scope was the mini tracker, version, connection status, seed, and toasts; the pause menu itself was not to change.

On PC render targets wider than 4:3, the overlay now uses the real horizontal window bounds:

- Toasts remain stacked from the top-left.
- The mini tracker remains at the top-right.
- Connection status and seed remain stacked at the bottom-left.
- Version remains at the bottom-right, with Runtime above it on the pause menu.
- Existing fixed padding, the configurable screen margin, toast behavior, and the version-aware status marquee are preserved.

A 4:3 render target retains the original coordinates. GameCube code is unchanged. No pause-menu layout code was modified.

## Implementation

- `pc/src/pc_ap_overlay.c`
  - Added a PC-only horizontal offset derived from `g_pc_render_w` and `g_pc_render_h`, using the same 4:3 aspect ratio and 0.01 activation threshold as the renderer's aspect correction in `pc_gx.c`.
  - Applied the offset symmetrically to the overlay's left and right bounds. This compensates for the centered, aspect-corrected font projection and places boxes against the physical window edges.
  - Applied the expanded right bound to the in-game status marquee and the initial version/status layout bound as well as the individual boxes.
- Second pass, after the first screenshot showed boxes cut off or pushed past the right edge (text had moved but boxes and clipping had not):
  - `pc/src/pc_spantext.c`: `maxx`, the point where each line is clipped, was fixed at 320 - 5 (the 4:3 right edge). Right-aligned overlay text on a widescreen window lies past it, so every character was dropped, the measured width became 0 and only a padding-sized box sliver was drawn. It is now 320 + the wide offset - 5.
  - `pc/src/pc_menu_util.c`/`.h`: new `pc_menu_set_wide_offset` / `pc_menu_wide_offset`. While set, `pc_menu_fill_rect` and `pc_menu_dim_box` draw in full-window space (bracketed by the existing `PC_NOOP_WIDESCREEN_STRETCH` tags): x is shifted by the offset and scaled by 320 / (320 + 2 * offset), and corner insets are scaled the same way. Rectangle coordinates are unsigned, so a negative x could not be expressed in 4:3 space, and the stretch-off projection otherwise draws boxes in a different x space than the aspect-corrected text.
  - `pc/src/pc_ap_overlay.c`: `pc_ap_overlay_draw` sets the offset after setting the font matrix and clears it at the end.
- `tests/test_pc_ap_overlay.c`
  - Added render-target dimensions to the recording stubs.
  - Added a 1000x419 widescreen layout check with a 5% screen margin, covering all five requested elements and their vertical placement.
  - Added a 640x480 check confirming the original 4:3 bounds.
- `docs/CHANGELOG.md`
  - Documented the widescreen PC behavior.

## Verification

- `tests/run.sh test_pc_ap_overlay`
  - `test_pc_ap_overlay`: **80/80 passed**.
  - All printed apworld synchronization comparisons passed.
  - The wrapper's aggregate result remained nonzero only because its final sync step attempted to fetch Pillow from PyPI and the environment has no DNS/network access. This is unrelated to the overlay changes.
- `scripts/chroot_build.sh`
  - PC/MinGW build completed successfully, including recompiling `pc_ap_overlay.c` and relinking the game.

## Visual check

The tracker screenshot harness cannot run here (no network for `uv`, no `Xlib`). Instead the native Linux build (`build_linux.sh` in the linroot chroot) was run under Xvfb with the Vulkan renderer at a 1601x768 window, and F12 captured the title screen (render target 2001x960). Result: the connection-status box at the bottom left and the version box at the bottom right are against the real window edges, each box wraps its text with rounded corners, and nothing is clipped. Not seen: tracker, seed, Runtime and toasts (no server connection or save in that run). They use the same box and clip code, but they were not captured.

Tests added in `tests/test_pc_spantext.c` (`test_clip_edge`): text past the 4:3 edge is dropped without a wide offset and kept, with a full-width box, with one.

## Prior-report review

The recent connection-status marquee report and code-review record were checked. Their bottom-corner and dynamic-gap descriptions remain accurate; no correction patches were needed.
