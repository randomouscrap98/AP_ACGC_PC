# CPU-rendered text overlay at the swap point

Status: idea only, nothing implemented. Alternative to hooking into the game's display-list overlay (`graph.c:389`, see [`imgui_notes.md`](20260927_imgui-overlay-notes.md)).

SDL can't hand out a CPU buffer for this window: it's a GL window, and `SDL_GetWindowSurface` can't be mixed with a GL context. So render text on the CPU and upload it as a GL texture.

## Where to hook

`pc_platform_swap_buffers` in `pc/src/pc_main.c:161` is the single place the frame is presented:

    pc_gx_draw_pending();
    SDL_GL_SwapWindow(g_pc_window);

No offscreen framebuffer bindings were found in `pc/src` (grepped `glBindFramebuffer`/`glBlitFramebuffer`; none), so the game seems to draw straight to the window's default framebuffer. Anything drawn between those two calls lands on top of the finished frame, with no display lists or graph heap involved.

## Approach

1. **Font:** embed a small 8x8 bitmap font as a `static const` array (public-domain ones are about 100 lines). Render the status string into an RGBA byte array, 1 pixel per font pixel, scaled up by an integer.
2. **Upload:** only when the string changes (not every frame), `glTexSubImage2D` into a small texture.
3. **Draw:** either a tiny shader and a quad, or, without a shader, an FBO with the texture attached and `glBlitFramebuffer` into the corner. The blit is the least code, but check alpha and MSAA behaviour: the game enables `msaa`, and blitting into a multisampled default framebuffer has restrictions.
4. **State:** save and restore any GL state touched. `pc_gx.c` (~line 1359) notes that `glViewport` is not dirty-tracked, which is the kind of thing that would bite. Call `pc_gx_draw_pending()` first, as the existing code does.

## Effort

About 150 lines in one new file, with an isolated `ap_status_overlay_draw()` called just before the swap. No display lists, no font atlas limits, and it works on every screen including the NES, so no `g_pc_nes_active` check is needed. The NES sets its own `glViewport` (`pc_nes_fixnes.c:420`), so check that the overlay composes with it.

## Downsides

- Separate font, so it won't match the game's look.
- Fixed size in window pixels, not game pixels. Scale by `g_pc_window_h` or it will be tiny at 4K.
- Same GL-state risk as ImGui, on a smaller surface.

## Compared with the graph hook

Pick this if you want the status on every screen with the least coupling. The graph-hook version (`pc_ap_overlay_draw` next to `pc_pause_menu_draw`) matches the game's font but must skip the NES and lives inside the display-list system. If ImGui is added later it uses the same swap point.

## Related options at the same swap point

See the chat summary: `stb_easy_font`, `stb_truetype`/`fontstash`, `SDL_ttf`, `microui`, Nuklear, NanoVG. All share the same integration point and GL-state caveat.

---
_Migrated from the legacy notes repository (archive/cpu_text_overlay_idea.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
