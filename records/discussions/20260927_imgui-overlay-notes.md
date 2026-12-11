# ImGui / overlay notes

Status: exploration only, nothing implemented. Nothing ImGui-related exists in the repo yet.

## Existing game overlay system (no dependencies)

- **Pause menu:** `pc_pause_menu_draw(game)` in `pc/src/pc_pause_menu.c`, called from `src/graph.c:389` every frame after `game_main`. `draw_main_page` uses `pc_menu_draw_centered` (each call takes its own RGBA).
- **Title screen:** `aAL_pc_menu_draw` in `src/actor/ac_animal_logo.c`, inside `#ifdef PC_ENHANCEMENTS`. Only draws when a pad is connected and the action is one of the game-start states. Colours vary by `titledemo_no`.
- **Another always-on overlay:** copy the `graph.c:389` pattern, e.g. `pc_ap_overlay_draw(game)`. Needs `mFont_SetMatrix`/`mFont_UnSetMatrix` and `pc_text_draw`/`pc_menu_*` helpers.
- **Limits:** uses the game's font atlas and display lists. ASCII only, no layout or widgets, awkward for a log viewer or editable form. Fine for a status line.

Plan: do the AP status line with this system first (API: `ap_get_status()` enum plus `ap_get_slot()`/`ap_get_host()`; set the status from the currently-empty handlers). Watch out for: long URLs (about 320px screen, truncate or show host only), non-ASCII slot names, never show the password, "Reconnecting..." vs error, "Not configured" when `ap_config.ini` is missing.

## ImGui: what it needs

ImGui itself knows nothing about SDL2 or OpenGL; it emits vertex/index buffers plus draw commands. Two backends are needed:

- **Platform backend `imgui_impl_sdl2`:** input (mouse, keyboard, gamepad), window size, time. Draws nothing.
- **Renderer backend `imgui_impl_opengl3`:** draws the buffers with GL. SDL2 alone cannot put ImGui on screen.
- `imgui_impl_sdlrenderer2` (SDL-only) is NOT suitable: the game owns the window and its own GL context, and `SDL_Renderer` would conflict.

The game already has a GL 3.3 core context (`pc_main.c:54-56`), so `imgui_impl_opengl3` on the existing context is the fit.

## Putting ImGui in the apclient DLL behind a C bridge

Better than putting it in the exe: the exe never sees ImGui or C++, and the DLL keeps its own allocator (no JKRHeap `operator new` problem, no `ImGui::SetAllocatorFunctions` needed). The DLL already holds `ap_log` and the connection state, so the log viewer and connection form sit next to their data.

Bridge API (C, e.g. in `pc_archipelago.h`), `void*` so SDL headers stay out of the API:

- `ap_ui_init(void* sdl_window, void* gl_context)`
- `ap_ui_event(const void* sdl_event)` returns 1 if ImGui consumed it
- `ap_ui_render(void)`, called just before `SDL_GL_SwapWindow` (`pc/src/pc_main.c:165`)
- `ap_ui_shutdown(void)`

Exe hook points: init, the event loop (`pc_main.c:185+`), pre-swap, shutdown.

### Things to check

1. **SDL2 linkage:** the DLL must link the same `SDL2.dll` as the exe (dynamic, not a static copy), so the `SDL_Window*` and GL context passed in are valid there.
2. **GL loader:** the exe uses glad (`pc/lib/glad`) and the DLL can't share it. ImGui's GL3 backend has its own loader (`imgui_impl_opengl3_loader.h`) that resolves functions via the current context. Verify against a 3.3 core context.
3. **GL state:** the GX-to-GL layer leaves its own state set (blend, depth, program, VAO). The backend saves/restores most of it; test that the next frame isn't corrupted.
4. **Input gating:** call `ap_ui_event` first in the event loop and skip the game's handling when it returns 1. Must interact sensibly with pause, typing and keybinding capture.
5. **Toggle:** draw nothing unless a hotkey enables it; `ap_ui_event` returns 0 for everything while hidden, so it's free by default.
6. **Build:** `apclient/CMakeLists.txt` gains about 5 vendored ImGui files, SDL2 headers/lib, and an OpenGL link.
7. **Scaling:** renders at window resolution, not the game's internal resolution, so it stays sharp; DPI is on us.

Estimated effort: about a day. The fiddly parts are GL state and input gating.

## Recommendation

Status line via the game overlay now; add ImGui later (log viewer for `ap_log_get`, connection editor instead of hand-editing `ap_config.ini`, debug tools). They're not exclusive.

---
_Migrated from the legacy notes repository (archive/imgui_notes.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
