# ImGui text client in the apclient DLL (research 2026-10-19)

User request (0.5.1): an ImGui AP text client inside ap_client.dll, usable by any consumer of the DLL; collapsed =
tiny clickable box, expanded = usable text client on the existing connection; only while the PC pause menu is open
(mouse always then, keyboard only when expanded); closing the menu stops input but keeps the window state.
Earlier exploration: [`archive/imgui_notes.md`](../discussions/20260927_imgui-overlay-notes.md), [`research/overlay_options.md`](20261008_overlay-options.md) "E". No ImGui code ever existed in the
repo (git history checked).

## Findings
- SDL2 linkage: Windows exe uses `SDL2.dll` (dynamic), **Linux build links SDL2 statically** (CLAUDE.local.md,
  `Dockerfile.linux`). So the DLL can't use `imgui_impl_sdl2` with the exe's window on Linux (two SDL copies).
  -> DLL takes input through a plain C API (mouse pos/buttons/wheel, keys in its own enum, UTF-8 text); the exe
  maps SDL events. Bonus: the DLL needs no SDL at all, any consumer can feed it.
- GL: game context is 3.3 core (`pc_main.c:73-75`). `imgui_impl_opengl3` + its own loader
  (`imgui_impl_opengl3_loader.h`) works on the current context; it saves/restores GL state.
- Draw point: `pc_platform_swap_buffers` (`pc_main.c`), after `pc_render_target_present()` (default framebuffer,
  window drawable size), before `SDL_GL_SwapWindow`. Same thread as `ap_poll` (main loop), so no locking.
- Input: `pc_platform_poll_events` (`pc_main.c:208+`). While paused every key goes to `pc_pause_menu_handle_event`;
  mouse is only used by keybinding capture (`SDL_MOUSEBUTTONDOWN`). No `SDL_ShowCursor` calls (cursor visible).
  Text input is off except while the game's typing is active (`pc_typing.c` Start/StopTextInput): the glue must
  start it while ImGui wants text.
- Pause menu: `g_pc_paused` (`pc_pause_menu.c`); toggle refused on the title main menu and in NES games; drawn by
  the game (display lists at internal res), ImGui would draw over it at window res.
- Messages: `set_print_json_handler` (`ap_archipelago.cpp:457`) only builds short toasts (filters to own items/hints
  + goals). A text client needs every PrintJSON, kept as coloured segments from the json parts. Sending: apclientpp
  `Say` (chat and `!commands`).
- ImGui default font (ProggyClean) is ASCII only; other games' item/player names can be non-ASCII.
- Docking needs the ImGui docking branch; with one window, docking only means snapping to a dockspace over the
  game screen.

## Built 2026-10-19 (decisions: user picked the plan; scale -/+ in the window and 3000 lines were theirs)
- ImGui v1.92.9b (1.93.0 was 5 days old), Noto Sans v2.015 subset with Greek + Cyrillic: 71 KB TTF (layout
  tables dropped). DLL 11.82 MB -> 12.76 MB (measured). The DLL imports no GL library.
- GL lookup: the backend's bundled gl3w has `imgl3wInit2(proc)`; called with the caller's lookup before
  `ImGui_ImplOpenGL3_Init`, its own `opengl32`/`libGL` loading never runs (at shutdown it frees a NULL handle: a no-op failure on Windows, checked on Linux).
- Pitfalls hit: (1) `pc_render_target_present` rebinds the offscreen FBO after the blit, so a draw after it is
  invisible: bind framebuffer 0 around the UI. (2) `io.WantTextInput` reports the previous frame; use
  `IsItemActive()` on the text line. (3) `ImGui::CalcTextSize` rounds widths up; summing words for a wrapped
  multi-colour line drifts: use `ImFont::CalcTextSizeA`. (4) Harness only: Win32 GL entry points are `__stdcall`.
- python-xlib (`uv run --with python-xlib`) drives Xvfb through XTEST from the Alpine sandbox (no xdotool needed),
  for both Wine and the linroot native build.
- Fonts, later the same day (user): full Noto Sans (250 KB stripped; Vietnamese, IPA, currency...) + symbols, which
  Noto splits over three fonts: Symbols 2 U+25A0-27BF (68 KB: ★ ♥ ✓ ☀ ▲), Symbols for what Symbols 2 lacks in
  U+2600-26FF (26 KB: ♀♂ ♪), Math U+2190-22FF (40 KB: arrows, ≤ ≥ ∞). Box drawing is in none (Noto Sans Mono).
  Merged glyphs came out small: ImGui sizes by ascent - descent (`stbtt_ScaleForPixelHeight`) and these fonts
  have taller line metrics; `ExtraSizeScale` = their (ascent - descent) / Noto Sans' 1362 fixes it (1.247 / 1.505
  / 1.095), baseline fine. DLL 12.76 -> 13.07 MB.
- Part A (log): apclientpp creates a disk data package cache (`DefaultDataPackageStore`, Windows
  `%LOCALAPPDATA%/Archipelago/Cache/datapackage/<game>/<checksum>.json`) when none is passed; a current cache is only
  loaded ("Data package up to date"), so `set_data_package_changed_handler` never fires then. Our store subclass
  takes the names on load and on save (both checked: cache present, cache deleted). The server echoes `!commands` as
  chat ("Slot: !hint x"), so no local echo. XTEST: "!" needs Shift (keysym "1" + Shift_L).
- Part B (tabs): hints via data storage `_read_hints_<team>_<slot>` (SetNotify + Get; retrieved and set_reply
  handlers), checked live (4 hints after a free `!hint`, server `--hint_cost 0`). Found while testing: the remembered
  tab was overwritten by the loop before it was reached; search boxes got no keys in the game (wants_text only
  tracked the command line); a combo in a table row makes it taller (slim its FramePadding). `%zu` in a DLL log
  line: mingw's msvcrt printf doesn't know it (-Wformat caught it; the DLL target isn't built with -Wall).

---
_Migrated from the legacy notes repository (research/imgui_text_client.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
