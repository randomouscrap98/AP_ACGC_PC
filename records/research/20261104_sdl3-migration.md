# SDL2 -> SDL3 migration (research 2026-11-04)

Why: SDL_GPU (second render backend, [`render_backend.md`](20261103_render-backend.md) Phase 2 = SDL3 + SDL_GPU) only exists in SDL3. Plan: the
migration is its own GL-only step before Phase 1 steps 5 / 6b and Phase 3.

## Versions (checked 2026-11-04, GitHub releases)
- SDL3: release-3.4.20 (2026-11-03), 3.4.18 (2026-10-02), monthly 3.4.x patch releases. We use SDL2 2.30.10.
- sdl2-compat 2.32.74 exists (runs SDL2 apps on SDL3) but gives no SDL_GPU; not useful for us.
- SDL 3.4.20 `docs/README-windows.md`: "All desktop Windows versions, back to Windows XP, are still supported"
  (same in 3.2.26). SDL_gpu.h requirements unchanged from 3.2.26 (Vulkan 1.0 + extensions; D3D12 Win10+).

## SDL use in the tree (grep 2026-11-04)
~190 distinct SDL symbols, 35 files. Most: pc_keybindings.c 61, pc_main.c 53, pc_audio.c 33, pc_pad.c 28,
pc_ap_ui.c 26, pc_pause_menu.c 19, pc_texture_pack.c 14, pc_vi.c 13, pc_settings.c 13, jaudio_NES os.c 12,
pc_settings_menu.c 12, pc_window_size.c 9, pc_screenshot.c 9. apclient: none (ap_ui.h only mentions
SDL_GL_GetProcAddress in a comment). Decomp: `src/static/jaudio_NES/internal/os.c` (SDL_mutex / SDL_Delay, all
under `#ifdef TARGET_PC`, MWCC never sees it; the file is Matching in configure.py), `src/static/libc64/sleep.c`
(comment only).

By difficulty:
- Renames only (SDL's build-scripts/rename_api.py style): timers, perf counter, atomics (SDL_atomic_t ->
  SDL_AtomicInt, SDL_AtomicGet -> SDL_GetAtomicInt ...), mutex/thread types, SDL_free, strcasecmp, message box,
  clipboard, base path, keyboard state, scancode names, event type names (SDL_KEYDOWN -> SDL_EVENT_KEY_DOWN ...).
- Small API changes: event fields (key.keysym.scancode -> key.scancode; mouse coordinates float), text input
  takes the window (SDL_StartTextInput(window)), SDL_GL_GetDrawableSize -> SDL_GetWindowSizeInPixels,
  SDL_CreateRGBSurfaceWithFormatFrom -> SDL_CreateSurfaceFrom, SDL_FreeSurface -> SDL_DestroySurface,
  SDL_GL_DeleteContext -> SDL_GL_DestroyContext, bool returns (SDL3 functions return true on success, SDL2 0).
- Rewrites:
  - Audio (pc_audio.c): SDL_OpenAudioDevice + callback -> SDL_OpenAudioDeviceStream with a get-callback; ring
    buffer stays; dummy-driver fallback via SDL_HINT_AUDIO_DRIVER / SDL_InitSubSystem.
  - Gamepads (pc_pad.c, pc_keybindings.c, settings menu): SDL_GameController* -> SDL_Gamepad*, device indices
    gone (SDL_GetGamepads returns instance ids; SDL_EVENT_GAMEPAD_ADDED), rumble same shape.
  - Window / display (pc_main.c, pc_window_size.c, pc_vi.c): display index -> SDL_DisplayID, fullscreen modes
    (SDL_SetWindowFullscreenMode + SDL_SetWindowFullscreen(bool)), SDL_WINDOWEVENT -> SDL_EVENT_WINDOW_*,
    window flags, SDL_GetDesktopDisplayMode returns a pointer.
  - Startup: SDL_MAIN_HANDLED / SDL_SetMainReady -> SDL_main.h rules; SDL_INIT_TIMER gone.
- Build: Dockerfile (mingw SDL3 devel package or source build), Dockerfile.linux (static SDL3), CMake
  find_package(SDL3), build_mingw.sh copies SDL3.dll + LICENSE.txt -> bin/licenses/SDL3-LICENSE.txt, clangd
  include dir (ignore/sdl2-include). Claude can't build images: the user rebuilds + export_rootfs.sh.

## Compatibility with existing user files
- keybindings.ini stores SDL gamepad names: SDL3's map_StringForGamepadButton / Axis tables (3.2.26 and 3.4.20)
  are the same strings as SDL2 ("a", "b", "x", "y", "back", ..., "leftx", ..., "righttrigger"): files parse.
- Scancode names: not compared yet (SDL_GetScancodeName table) - check before relying on it.
- Face buttons: SDL2 2.30.10 SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS defaults to "1" (Nintendo-layout pads
  report by label); SDL3 ignores the hint, buttons are positional (SOUTH/EAST/WEST/NORTH, still named
  "a"/"b"/"x"/"y" in strings), SDL_GetGamepadButtonLabel gives the label. So on Nintendo-layout pads (Switch
  Pro, maybe GC adapters) "a" may move to a different physical button. The GameCube adapter mapping string is
  identical in both versions (SDL_gamepad.c / SDL_gamecontroller.c, a:b0,b:b1,x:b2,y:b3); whether SDL2's label
  hint changed it there (HIDAPI GameCube driver) is not checked. Needs a runtime test with real pads.
- Linux: SDL3 prefers Wayland over X11 by default; SDL_VIDEO_X11_WMCLASS hint -> SDL_HINT_APP_ID. Desktop entry /
  icon behaviour needs a Linux test.

## Done 2026-11-04 (user decisions: 3.4.20; direct os.c edit; positional face buttons; SDL3's default video order)
- Wayland fallback checked in SDL_video.c (3.4.20): bootstrap list tries Wayland_preferred, then X11; a driver that
  fails to create (no Wayland session) is skipped, so X11-only systems get X11.
- Build: Dockerfile = MinGW devel package copied to /opt/SDL3-<v>/i686-w64-mingw32 (+ LICENSE.txt); Dockerfile.linux
  = static source build (SDL_SHARED=OFF, SDL_STATIC=ON, tests/examples/test lib off) + libxtst-dev:i386 (SDL3
  requires XTEST headers by default; SDL2 didn't). CMake: find_package(SDL3 REQUIRED CONFIG), SDL3::SDL3 (shared
  on Windows, static on Linux), SDL3.dll copied via $<TARGET_FILE:SDL3::SDL3-shared>. build scripts: SDL3_DIR /
  SDL3-LICENSE.txt / ignore/sdl3-include for clangd.
- Code: SDL's build-scripts rename_headers / rename_symbols --all-symbols / rename_macros on the 40 SDL files
  (zsh: pass the list via xargs; unsplit $FILES = no-op). Then by hand: event fields (key.scancode / key.key,
  gbutton / gaxis), keyboard state bool*, text input takes the window, float mouse state, window created hidden +
  centered + shown, pc_platform_set_fullscreen (exclusive = SDL_GetClosestFullscreenDisplayMode to the desktop
  mode, borderless = mode NULL; used at start and from Settings), SDL_GetWindowSizeInPixels,
  SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED, SDL_WINDOW_HIGH_PIXEL_DENSITY (Wayland), SDL_HINT_APP_ID (Linux only; on
  Windows it can affect taskbar grouping), SDL_main.h for SDL_SetMainReady, SDL_GetBasePath not freed (SDL owns it
  now: SDL_free would be a double free), gamepads via SDL_GetGamepads instance ids, audio =
  SDL_OpenAudioDeviceStream + get-callback filling exactly additional_amount (silence on underrun),
  SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES 512, dummy fallback via SDL_HINT_AUDIO_DRIVER + SDL_InitSubSystem,
  SDL_CreateSurfaceFrom (argument order changed; Linux-only icon code), <stddef.h> in pc_keybindings.c (SDL3's
  Linux headers don't pull it in). Return values audited: every SDL3 bool use reads true = success.
- Scancode names compared (SDL2 SDL_keyboard.c vs SDL3 SDL_keymap.c): identical for normal keys; 20 formerly NULL
  entries got names; indices 258+ (media / AC keys) renamed and reshuffled.
- Verified: Windows and Linux builds warning-free; render compare 20/20 identical vs the SDL2 reference; unit tests
  pass (window size / menu repeat stubs moved to SDL3 signatures); exe imports SDL3.dll only; normal boot under Wine
  to the title (no audio device -> dummy fallback -> stream opened, 512 frames, 32 kHz resampled to 44.1 kHz);
  native Linux build in linroot boots to the title (ALSA missing -> dummy, EGL).
- Not verified (user): real audio output, controllers incl. Mayflash 4-pad adapter and Nintendo-layout face
  buttons, rumble, fullscreen / borderless / window size restore, high DPI, AP client text input + clipboard,
  Wayland, desktop entry / icon / app id on Linux, the images themselves (rebuild + export_rootfs).
- 2026-11-04, after the user rebuilt + exported both images: clean Windows and Linux builds against /opt/SDL3-3.4.20
  warning-free (Linux SDL3 built with XTEST from the image's libxtst-dev); unit tests pass; compare 20/20 identical
  vs the SDL2 reference; native Linux boot reaches the title logo. Temporary ignore/sdl3 copies removed.

---
_Migrated from the legacy notes repository (research/sdl3_migration.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
