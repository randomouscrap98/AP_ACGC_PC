# Render target (render scale, sharp downscale, GPU EFB copies)

2026-10-17. Code in `pc/src/pc_render_target.c`; bug entry in [`port_bugs.md`](../../docs/port_bugs.md).

## Before
- Everything drew straight into the window. `GXSetViewport` / `GXSetScissor` scaled GC coords by
  `g_pc_window_w / 640` (`(int)` truncation), so at 1080p every 2D element was 2.25x: uneven texels with
  filtering off, single-pixel gaps.
- Texture filtering setting (`pc_gx_texture.c:614`) only forces nearest on game textures. There was no screen
  filter, because there was no final scaling pass.
- MSAA was the window's own framebuffer (SDL attributes before window creation), so it needed a restart.
- EFB copies: `pc_gx_copy_tex_execute_impl` did `glReadPixels` (synchronous stall) + byte-by-byte CPU row flip,
  then uploaded a GL texture (`pc_gx_efb_capture_store`, substituted in `GXLoadTexObj`). The CPU pixels never
  reach the game under `PC_ENHANCEMENTS`.
- Only live `GXCopyTex` caller: `m_play.c` `copy_efb_to_texture` (RGB565), on submenu prerender
  (`mSM_MODE_PRERENDER_INIT`: inventory/map/letters background) and fbdemo create (screen transitions). Not per
  frame. `GXCopyDisp` only flushes. NES uses fixNES (`ks_nes_draw.cpp` copies believed unused, not checked).

## Now
- Offscreen FBO: RGBA8 (the game blends with destination alpha: emu64 sets `GX_PF_RGBA6_Z24`) +
  DEPTH24_STENCIL8, multisampled when MSAA > 0 (clamped to `GL_MAX_SAMPLES`), plus a single-sample resolve FBO.
- Render size: Auto = ceil(window_h / 480) x 480 lines (capped 6x), width = that x window aspect (so widescreen UI
  mode's 4:3 content is exactly N x 640). Fixed 1x-6x, or Window (= window size, presented 1:1 with nearest).
  Clamped to min(MAX_RENDERBUFFER_SIZE, MAX_TEXTURE_SIZE, MAX_VIEWPORT_DIMS), aspect kept.
- Rounding up and scaling down: texel size on screen is set by the window either way; downscale (factor 0.5-1,
  bilinear is fine there) also supersamples 3D. Cost: ~1.8x pixels at 1080p (2560x1440), not measured.
- Present (before `SDL_GL_SwapWindow`): resolve if MSAA, `glBlitFramebuffer` linear into window FB 0, rebind
  the FBO. Blits are clipped by the scissor box, so scissor is turned off around them and restored.
- EFB copy: empty RGB8 texture, resolve the rectangle if MSAA (a multisampled read can't scale or flip, and resolve
  needs identical formats), then a flipped blit (dst y h -> 0) into the texture via a copy FBO. RGB8 because the
  game copies to RGB565 (alpha 1 on GC); before, alpha came from the window's buffer.
- FBO create failure: retry without MSAA, then draw straight into the window (old path). Not retried every frame.
- Window no longer requests MSAA. `m_actor.c` / `emu64.c` read `g_pc_window_w/h` only as an aspect ratio (same).

## To check in game
- Menu background (prerender) and transitions look as before (capture alpha now 1).
- Resizing the window, switching scale / MSAA live in Settings.
- NES games (fixNES viewport now uses the render size).
- `--profile` EFB_COPY time vs before.

## Later the same day (2026-10-17)
- Resolution setting removed: Settings > Video has no Resolution row and no keep-resolution prompt.
  `pc_settings.c` `apply_display_mode` only acts on a display-mode change (re-applying used to resize/recenter the
  window on any settings Apply): 1 = exclusive fullscreen at `SDL_GetDesktopDisplayMode`, 2 =
  `SDL_WINDOW_FULLSCREEN_DESKTOP`, 0 = windowed at the remembered size. `pc_platform_init` creates exclusive
  fullscreen at the desktop size. Windowed size: `pc_settings_note_window_size` on SIZE_CHANGED (skipped when
  fullscreen / maximized / minimized), saved at exit by `pc_settings_save_window_size` (`pc_platform_shutdown`).
  Menu's s_pending copies the live window size before Apply. ini keys unchanged (old files load).
- `--verbose` prints `[PC] window WxH, render target WxH msaa=N` whenever the buffer is (re)created.
- User feedback (filtering off, native Linux, 1920x1200 desktop): Auto at 2.25x looks soft; a 1-texel rim turns into
  dashes. A 1D simulation (0.75 downscale of 3x texels) showed area averaging ~= bilinear (one blended pixel per
  edge either way), so a better filter doesn't help. At an exact 2x window (1280x960) pixels are clean; the title
  logo and 3D still step unevenly because the game scales/rotates them (true at any scale, also on GC).
- Correction: I first blamed destination alpha (RGBA8 buffer) for the see-through logo outline; wrong, the only
  DSTALPHA blend (emu64.c:2290) is already remapped to SRC_ALPHA in pc_gx.c:1135. The outline looked the same.
- Open decisions in plan.md ("Render target / render scale").

---
_Migrated from the legacy notes repository (research/render_target.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
