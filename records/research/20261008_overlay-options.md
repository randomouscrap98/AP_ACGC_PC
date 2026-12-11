# Overlay options (status, toasts, maybe more UI later)

Merged 2026-10-08 from [`imgui_notes.md`](../discussions/20260927_imgui-overlay-notes.md), [`microui_integration.md`](../discussions/20260927_microui-integration.md), [`cpu_text_overlay_idea.md`](../discussions/20260927_cpu-text-overlay-idea.md) (originals in
`archive/`) and the former `pc-overlay-text` memory. No decision yet: what the overlay should do beyond status + toasts is
open (log viewer? connection editor? debug tools?). That answer picks the option.

## Comparison

| Option | State | Where | Good at | Costs |
|---|---|---|---|---|
| A. Game-font display lists | **in use** (`pc_ap_overlay.c`) | graph hook | matches the game, no deps | ASCII only, no widgets, skipped on NES screens |
| B. fontstash + stb_truetype | built, local branch `fontstash` | swap point | Unicode, every screen, sharp | user couldn't rewrite it; GL state |
| C. CPU-rendered bitmap text | idea | swap point | ~150 lines, simplest new path | own plain font, window-pixel sizing |
| D. microui | idea | swap point, exe | widgets in plain C, no allocation | ~300-400 lines own glue; basic text boxes |
| E. ImGui in the DLL | idea | swap point, DLL bridge | richest UI (log viewer, forms) | C++, GL loader + input gating, ~1 day |

B, C, D, E can be combined with A (A keeps the game look for status/toasts). B's text layer can also replace the
atlas font in D.

## Shared facts

- **Graph hook** (A): `src/graph.c` calls `pc_pause_menu_draw(game)` then `pc_ap_overlay_draw(game)` every frame,
  inside the game's display lists. Uses the ROM font atlas (Nintendo charset, `pc_menu_fixtext`).
- **Swap point** (B-E): `pc_platform_swap_buffers` in `pc/src/pc_main.c`, between `pc_gx_draw_pending()` and
  `SDL_GL_SwapWindow`. The game draws straight to the default framebuffer (no `glBindFramebuffer` in `pc/src` when
  checked), so anything drawn there lands on top of the finished frame, NES screens included.
- **GL context**: 3.3 core (`pc_main.c`, `SDL_GL_SetAttribute`). The exe loads GL with glad (`pc/lib/glad`).
- **GL state risk** (all swap-point options): the GX layer leaves state set and not all of it is dirty-tracked
  (`pc_gx.c`: "glViewport is not dirty-tracked"). Call `pc_gx_draw_pending()` first, save/restore what you touch
  (program, VAO, VBO, texture, blend, depth, cull, scissor, viewport). The NES sets its own `glViewport`
  (`pc_nes_fixnes.c`); check composition there.
- **Input gating** (D, E, anything interactive): forward SDL events from the event loop in `pc_main.c` first and
  skip the game's handling when the UI consumed them; must cooperate with the pause menu, `pc_typing` and
  keybinding capture. Hidden = forward nothing.
- **Sizing**: swap-point UIs draw in window pixels; scale by `g_pc_window_h` or text is tiny at 4K.
- **Sandbox**: the game renders black under Xvfb ([`tooling.md`](../private/tooling.md)), so any overlay needs a visual check by the user.

## A. Game-font display lists (current)
- `pc_ap_overlay_draw(game)`: status/seed/version lines, toasts, mini tracker, screen cover. Own
  `apo_set_font_matrix` (never `mFont_SetMatrix`: CPU matrix stack is NULL in boot scenes). Colored text via
  `pc_spantext` + `AP_CTRL_*` codes. Details: [`reference.md`](../../docs/reference.md) "Text and overlay".
- Limits: ASCII only (bytes >= 0x80 -> '?'), no layout/widgets, awkward for a log viewer or form; scene wipes draw
  over font-list text.

## B. fontstash at the swap point (built, unused)
- `pc/src/pc_overlay_text.c` (+ header) on the user's local branch `fontstash` (never pushed); vendored
  fontstash/stb_truetype/fonts are on the main branches (`pc/lib/{fontstash,stb,fonts}`).
- API: `pc_overlay_text(x, y, size, utf8, 0xRRGGBBAA)` queues (32 lines, 256 bytes each), `pc_overlay_flush()`
  draws, `pc_overlay_shutdown()`. Virtual 320x240 space scaled by `min(w/320, h/240)` and centered; glyphs
  rasterized at native size; shadow colour from luminance. Invalid UTF-8 just stops the string (safe for network text).
- Font `fonts/MPLUS1p-Regular.ttf` (copied to `bin/fonts/`): Latin/Greek/Cyrillic/Vietnamese + kana + ~5k kanji;
  no Arabic/Thai/Hangul/emoji, no shaping/RTL.
- GL: viewport/scissor restored exactly (GX caches them), the rest via `pc_gx_restore_after_nes()`.
  Has TEMP test lines under `--verbose`.
- Verified only the overlay itself (Xvfb screenshot, 2026-09-27); the game's own rendering underneath was not checked.
- User (2026-09-27): can explain it at a high level but couldn't rewrite it, and wants to be able to.
  Their alternative: own software renderer into an RGBA buffer, uploaded as one GL texture quad (= option C).

## C. CPU-rendered bitmap text
- SDL can't give a CPU surface for a GL window, so render on the CPU and upload: embed an 8x8 public-domain bitmap
  font (~100 lines), render the string into RGBA scaled by an integer, `glTexSubImage2D` only when it changes.
- Draw with a tiny shader + quad, or an FBO + `glBlitFramebuffer` (least code; check alpha and MSAA: the game
  enables MSAA and blitting into a multisampled default framebuffer has restrictions).
- ~150 lines in one file; works on every screen without an NES check.

## D. microui
- rxi/microui (MIT): `microui.c/.h` + the demo's `atlas.inl` (small ASCII font + icons). Facts from memory of the
  repo; confirm when vendoring.
- Plain C, no allocation (fixed stacks), so it lives in the exe (`pc/src/pc_ui.c`) and uses glad directly; no DLL
  bridge or JKRHeap issue.
- Steps: `mu_init` + `text_width/text_height` callbacks; forward SDL input (`mu_input_*`); per frame
  `mu_begin` ... `mu_end` at the swap point; renderer loops `mu_next_command` for RECT / TEXT / ICON / CLIP
  (quads into one dynamic VBO, one draw; CLIP = `glScissor` after flushing). The demo renderer is GL2
  fixed-function: port to 3.3 core (small shader, VAO/VBO, ortho in window pixels, atlas as `GL_R8`).
- Text boxes are basic (typing + backspace; no cursor movement or clipboard).
- ~300-400 lines own code. Order: first one rect + one string with the shader at the swap point (proves GL path +
  state), then microui on top.

## E. ImGui in the DLL
- Needs two backends: `imgui_impl_sdl2` (input, size, time) + `imgui_impl_opengl3` on the existing context.
  `imgui_impl_sdlrenderer2` doesn't fit (the game owns the GL context).
- In the DLL behind a C bridge (exe never sees C++; DLL has its own allocator; sits next to `ap_log` and connection
  state): `ap_ui_init(void* window, void* gl_ctx)`, `ap_ui_event(const void* ev)` (1 = consumed),
  `ap_ui_render()` before the swap, `ap_ui_shutdown()`.
- Check: the DLL must link the same dynamic `SDL2.dll`; GL loader (the DLL can't share glad; ImGui's
  `imgui_impl_opengl3_loader.h` resolves via the current context, verify on 3.3 core); GL state; input gating;
  hotkey toggle (free while hidden); build adds ~5 vendored files + SDL2 + OpenGL to `apclient/CMakeLists.txt`;
  DPI is on us.
- ~1 day; fiddly parts are GL state and input gating.

## Other libraries considered (same swap point, same GL caveat)
stb_easy_font (dropped: unsafe with network strings), SDL_ttf, Nuklear, NanoVG.

---
_Migrated from the legacy notes repository (research/overlay_options.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
