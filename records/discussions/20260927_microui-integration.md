# microui integration plan

Status: idea only, nothing implemented. All microui facts below are from memory of the microui repo (rxi/microui); confirm each point when vendoring. See also [`imgui_notes.md`](20260927_imgui-overlay-notes.md) and [`cpu_text_overlay_idea.md`](20260927_cpu-text-overlay-idea.md).

## Vendor

- `microui.c` and `microui.h` (MIT).
- The demo's `atlas.inl`: a pre-baked bitmap atlas with a small ASCII font and the built-in icons. Works as the text layer, so no font library is needed at first. The font is small and plain; to get a nicer one later, swap in `fontstash` and only the text width and draw code changes.

## Where it lives

microui is plain C and allocates nothing (fixed-size stacks in its context struct), so it can live in the exe as `pc/src/pc_ui.c`. The JKRHeap `operator new` problem and the DLL bridge are moot, and it can use the exe's glad directly. Putting it in the apclient DLL would need a GL loader there, so keep it in the exe.

## Steps

1. **Init:** `mu_init(&ctx)`, set `ctx.text_width` and `ctx.text_height` (callbacks that measure a string with the atlas font).
2. **Input:** in the event loop (`pc/src/pc_main.c:185+`), forward SDL events to `mu_input_mousemove`, `mu_input_mousedown/up`, `mu_input_scroll`, `mu_input_keydown/up`, `mu_input_text`. A hotkey toggles the overlay. While it's open, swallow the events so the game doesn't see them; while hidden, forward nothing. Same gating problem as ImGui: it must cooperate with the pause menu, `pc_typing` and keybinding capture.
3. **Frame:** at the swap point, `mu_begin`, call the UI functions, `mu_end`. The AP window: labels for slot, host and status, a coloured status line via `mu_draw_control_text` with a per-frame colour, maybe a log list from `ap_log_get`.
4. **Renderer (the glue):** after `mu_end`, loop `mu_next_command` and handle four types:
   - `MU_COMMAND_RECT`: coloured quad.
   - `MU_COMMAND_TEXT`: a textured quad per character from the atlas.
   - `MU_COMMAND_ICON`: atlas quad.
   - `MU_COMMAND_CLIP`: `glScissor`, flushing the batch first.

   All quads go into one dynamic vertex buffer (x, y, u, v, colour) and one `glDrawArrays`. The demo's `renderer.c` does this with the OpenGL 2 fixed-function pipeline; porting to the 3.3 core context needs a small vertex and fragment shader, a VAO and VBO, an orthographic projection in window pixels, and the atlas as one `GL_R8` texture (shader multiplies vertex colour by atlas alpha).
5. **GL state:** the game's GX layer leaves state set and `pc_gx.c` notes some of it isn't dirty-tracked (`glViewport`, ~line 1359). Call `pc_gx_draw_pending()` first, save what you change (program, VAO, VBO, texture binding, blend, depth test, cull, scissor, viewport) and restore it afterwards. Most likely place for a bug.
6. **AP glue:** `ap_get_status()`, `ap_get_slot()`, `ap_get_host()` and a log getter feed the labels. Never show the password. A connection form would be `mu_textbox` fields, but microui's text boxes are basic (typing and backspace only, no cursor movement or clipboard).
7. **Build:** add `microui.c` and `pc_ui.c` to `pc/CMakeLists.txt`; `atlas.inl` is just an include.
8. **Test:** wine under Xvfb software GL can run it, but the screen can't be seen in the Claude sandbox, so check it visually.

## Effort and order

About 300-400 lines of own code: renderer (~150), input glue (~50), the UI (~50-100), GL state save and restore.

Order: first draw one coloured rectangle and one string at the swap point with the shader, before microui exists. That proves the GL path and state handling in isolation. Then add microui on top.

Swap point: `pc_platform_swap_buffers` in `pc/src/pc_main.c:161`, between `pc_gx_draw_pending()` and `SDL_GL_SwapWindow`.

---
_Migrated from the legacy notes repository (archive/microui_integration.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
