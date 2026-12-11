# Second render backend (Vulkan / SDL_GPU) research (2026-11-03)

Why: a player on Windows 11 (32 GB RAM) saw total system memory climb to 99% after 15 min to hours of play. Task
Manager showed the game itself small; closing the game freed it. The user also sees general OpenGL bugs in other
programs (Dolphin GL unusable on their machine, GL crashes across GPUs) and wants a non-GL fallback.

## Where things stand (2026-11-04; read this first)
- Decided: SDL3 + SDL_GPU second backend, GL 3.3 kept. Done: Phase 0, Phase 1 steps 1, 2, 3, 6a, SDL3 migration.
  Next: steps 5, 6b, then Phase 3. Open work list: plan.md "Second render backend".
- Code map after today's refactors:
  - `pc/shaders/default.{vert,frag}`: LOC / SAMPLER / BLOCK macros (GL 3.3 vs `#ifdef VULKAN`); std140 blocks
    GXVertex (binding 0), GXFragment (1), GXConfig (2, inside `#ifndef PC_SPECIALIZED`, uber shader only).
  - `pc/src/pc_gx.c`: GX state + draw path (still GL: 6b). Block C mirrors PCGX{Vertex,Fragment,Config}Block,
    pc_gx_check_block_layout (boot), uniform ring (pc_gx_upload_block / pc_gx_write_block, 1 MB, unsynchronized
    map, skip unchanged, rewrite all bound blocks on wrap), PCGXPipelineKey / pc_gx_pipeline_key.
  - `pc/src/pc_gx_tev.c`: shader variants (key -> `#define PC_SPECIALIZED` + consts), set_program_bindings
    (samplers + block bindings by name), uber program flag `PCGXShaderVariant.uber`.
  - `pc/include/pc_gpu.h` + `pc/src/pc_gpu_gl.c`: renderer calls outside the GX core (init, device info, textures
    with per-texture sampler state, draw_texture, read_pixels, set_draw_target). Users: texture cache
    (`pc_gx_texture.c`), texture pack, fixNES, screenshot, crash, AP UI glue, pc_main.
  - `pc/src/pc_render_target.c`: offscreen target / MSAA / blits (GL; counts as backend code).
  - GL calls left only in pc_gx.c, pc_gx_tev.c, pc_render_target.c, pc_gpu_gl.c (+ ImGui's backend in the DLL).
- Harness: `pc/src/pc_automated.c` scene table (20: title, town x7, house, nook, museum, pause, map, inventory,
  letter, nes, title/town/house/inventory_uber); `ignore/claude/tests/render/render_check.py` (compare: identical or
  close; stats; set-ref); `ignore/claude/tests/shaders/check.sh` (glslang strict Vulkan + GL). Reference: ~/ac_render_ref
  (= the SDL2 build of step 6a; SDL3 build compared identical against it).

## Memory report (unresolved)
- A 32-bit process can't hold that itself (2 GB, 4 GB large-address-aware). Memory charged elsewhere: driver/GPU
  allocations (shared GPU memory = system RAM, not in the Processes tab), kernel pool (drivers, handles). All of it
  is released on process exit, so "closing frees it" doesn't narrow it down.
- GL object audit (code reading only): every create has a delete, nothing grows.
  - texture cache `pc_gx_texture.c` tex_cache_insert: bounded, evicts the oldest half.
  - EFB copy textures `pc_gx.c` (glGenTextures per copy): `pc_gx_efb_capture_store` keeps at most 4, deletes the replaced one.
  - render target `pc_render_target.c`: destroy_buffers before create_buffers on every recreate.
  - NES (`pc_nes_fixnes.c`): GL init once (`if (!fixnes_shader)`); texture pack: loaded once at boot; ImGui fonts built once.
  - So no leak on our side; a driver-internal leak is still possible.
- Asked the player for (not answered yet): GPU + driver version; Task Manager Details columns Commit size / Shared GPU
  memory / Dedicated GPU memory / Handles / Threads; Performance > Memory paged / non-paged pool; what they did
  right before it started. Shared GPU memory climbing = driver; handles = our process; non-paged pool = some driver
  (poolmon / RAMMap for the tag).
- 2026-11-04: player has an RTX 4060. Since they stopped using fullscreen it hasn't happened again (released
  SDL2 build). It was borderless (SDL_WINDOW_FULLSCREEN_DESKTOP), not exclusive. Our path does nothing per frame
  for either: the render target only recreates when window size / scale / MSAA change
  (`pc_render_target_begin_frame`). Weak signal: may just not have recurred yet (it took 15 min to hours). A
  desktop-sized borderless GL window can still get the driver's fullscreen flip path (guess). Open: driver version,
  whether it comes back in windowed or with borderless on the SDL3 build (0.6.0).
- 2026-11-04, second player: RTX 3060, Windows 10. Had it in an old build ("v2.2") with fullscreen/borderless, so
  stopped using them; on 0.5.4 borderless + vsync on = no problem (so far). Both reports: NVIDIA RTX, desktop-sized
  window, vsync off (our default: `vsync = 0`, 60 fps limiter `max_fps = 60`, `pc_settings.c`). Pattern so far:
  NVIDIA + fullscreen-sized + vsync off. Guess: driver's fullscreen flip path with swap interval 0 leaks
  (driver-side, not ours). Not measured. Candidate fix: default vsync on (needs user decision). Same player:
  exclusive fullscreen minimizes + blanks both monitors on focus loss (SDL minimize-on-focus-loss "auto" + mode
  switch; normal for exclusive).
- First player (4060): no problem in windowed mode; their vsync setting unknown. Vsync default change parked
  (user, 2026-11-04).

## Current platform floor (measured 2026-11-03 on a fresh build)
- exe + ap_client.dll: PE OS/subsystem version 4.0; imports only SDL2, kernel32, user32, msvcrt, advapi32, crypt32,
  shell32, ws2_32. None of the Win8+ APIs checked (GetSystemTimePreciseAsFileTime, CreateFile2,
  SetThreadDescription, WaitOnAddress, DPI-awareness-context, PathCch, AddDllDirectory, ...).
  apclient compiles with `_WIN32_WINNT=0x0601` (Win7).
- SDL2.dll 2.30.10: PE version 6.0 (Vista). OpenSSL 3.5.8: Win7 should be fine (not checked).
- Real floor is the GPU: shaders are `#version 330 core` = OpenGL 3.3 (~2010+ GPUs).
- Never run on Windows 7 that we know of: Win7 support likely, unverified.

## GL surface (measured 2026-11-03, before Phase 1; now see "Where things stand")
~370 lines with gl* calls, 84 distinct functions, 10 files: pc_gx.c 176, pc_render_target.c 45, pc_nes_fixnes.c 45,
pc_texture_pack.c 35, pc_gx_tev.c 29, pc_gx_texture.c 25, pc_screenshot.c 5, pc_ap_ui.c 3, pc_crash.c 3,
pc_main.c 1. Plus ImGui's GL3 backend in the DLL (`apclient/src/ap_ui.cpp`).
SDL2 usage: 189 distinct SDL_ symbols, ~350 lines, 35 files.

## Options
A. Zink (Mesa GL-on-Vulkan) bundled as `opengl32.dll` in a subfolder, Settings "Renderer: OpenGL / OpenGL via
   Vulkan" picks which gets loaded. No renderer change, days of work. Unknown: maturity of Zink on Windows with our
   features (MSAA renderbuffers, blits). Cheap first test of "does avoiding the vendor GL fix it".
B. Hand-written Vulkan on SDL2. First a render API layer over all GL use, then Vulkan under it. Hard parts:
   pipeline objects per TEV variant x blend/depth/cull state (GL changes these per draw; needs a pipeline cache or
   extended dynamic state), swapchain/sync/command buffers/descriptors, staging uploads on texture cache misses,
   mid-frame EFB copies (render pass breaks + barriers), MSAA resolve, screenshot readback, ImGui Vulkan backend in
   the DLL (DLL today takes GL through the caller's loader). Weeks, thousands of lines.
C. SDL3 + SDL_GPU (one API over Vulkan / D3D12 / Metal). Less hand-written plumbing than B and D3D12 for free.
   Costs: SDL2 -> SDL3 migration, GLSL -> SPIR-V/DXIL build step (SDL_shadercross or glslang), ImGui SDL_GPU backend,
   static SDL3 in the Linux image. Same render-API layer as B if GL stays.

## SDL3 notes
- OS floor CHECKED 2026-11-04 against SDL 3.2.26 docs/README-windows.md: "All desktop Windows versions, back to
  Windows XP, are still supported" (only WinRT / Windows Phone / UWP dropped). My earlier note "min Windows 7,
  dropped XP/Vista" was wrong. So SDL3 lowers nothing for us: the floor stays GL 3.3 (+ Win7-ish, never tested).
- SDL_GPU requirements (SDL_gpu.h "System Requirements", 3.2.26): Vulkan 1.0 + VK_KHR_swapchain,
  VK_KHR_maintenance1, independentBlend, imageCubeArray, depthClamp, shaderClipDistance,
  drawIndirectFirstInstance (Windows / Linux); D3D12 on Windows 10+, feature level 11_0 + resource binding tier 2.
  Only the new backend needs these; GL stays for everything else.
- SDL2 is maintenance-only. SDL3 pluses: gamepad API, high-DPI/fullscreen handling, stream audio, `rename_api.py`
  does most renames. Real rewrites: audio (stream model), events/controllers, window/GL setup.
- SDL_GPU has no GL backend. Vulkan needs a Vulkan driver (Windows: ~AMD GCN 2012+, NVIDIA Kepler 2012+, Intel
  Skylake 2015+); D3D12 needs Win10. Older GPUs stay on GL.

## SDL_GPU viability check (2026-11-03, against SDL 3.2.26 `include/SDL3/SDL_gpu.h`)
Verdict: viable. Nothing we use is missing; three things need a different shape than GL.

What we use (GL in pc/src) -> SDL_GPU:
- EFB copy (`pc_render_target_copy_to_texture`: MSAA resolve of the rect, then flipped blit into a new RGB8
  texture, mid-frame) -> end the render pass with `SDL_GPU_STOREOP_RESOLVE_AND_STORE` into a resolve texture
  (keeps the MSAA contents so drawing can continue; header calls it bandwidth-heavy, fine for a few copies a frame),
  `SDL_BlitGPUTexture` (must be outside any pass; has region, `flip_mode`, filter), new render pass with LOAD.
  Without MSAA: plain STORE + blit. Ending/restarting passes mid-frame is normal and allowed.
- Present / Render scale (glBlitFramebuffer to the window, linear or nearest, centred) -> `SDL_BlitGPUTexture` to
  the swapchain texture.
- Screenshot readback (glReadPixels) -> copy pass `SDL_DownloadFromGPUTexture` into a transfer buffer + fence wait.
- Formats: color target RGBA8 guaranteed. No 3-channel formats: the EFB copy texture's RGB8 (alpha reads as 1, like
  GC RGB565) becomes RGBA8, so the copy must force alpha = 1 (copy with a fullscreen-quad draw instead of a blit, or
  a shader flag); no sampler swizzles in SDL_GPU. B5G6R5 exists but isn't a guaranteed target, not needed.
- Depth: we use D24S8 but no stencil (no GL_STENCIL_TEST). Guaranteed: D16, and either D24_UNORM or D32_FLOAT ->
  query with `SDL_GPUTextureSupportsFormat`. D32F vs D24 may shift z-fighting slightly (guess).
- Texture pack DDS (BC1/DXT1, BC3/DXT5, BC7, RGBA): BC1/BC3/BC7 formats exist; not in the "universal" list but every
  desktop GPU has BC (query + decode fallback if ever needed).
- MSAA 2/4/8x: `SDL_GPU_SAMPLECOUNT_*` + `SDL_GPUTextureSupportsSampleCount`. Depth can't be resolved (we don't need it).
- Blend incl. GX_BM_SUBTRACT (GL_FUNC_REVERSE_SUBTRACT): BLENDOP_REVERSE_SUBTRACT. Color write mask, depth bias,
  viewport min/max depth (glDepthRange), scissor: all there.
- Primitives: no triangle fans (D3D12 has none) -> convert GX_TRIANGLEFAN to an index list on the CPU (small).
  Lines: no width; GL core already drops widths > 1 on most drivers, so about the same. Points: need gl_PointSize
  in the shader; D3D12 ignores sizes other than 1 (does the game draw points at all? not checked).
- Uniforms: 4 push slots per stage, kept for the command buffer; fits our TEV uniforms (small).

Shape changes vs GL:
1. Uploads (texture cache misses, texture pack, per-draw vertex data) only in a copy pass, never inside a render
   pass. Plan: per frame, collect vertex data into one big buffer and texture uploads into a transfer buffer, record
   them in a separate upload command buffer submitted before the frame's draw command buffer (same queue = runs
   first). Draws reference buffer offsets. Cycle transfer buffers per frame.
2. Pipelines: blend/depth/cull/color mask/primitive type/TEV shader are baked into `SDL_GPUGraphicsPipeline` ->
   pipeline cache keyed by the pipeline key (below). Viewport, scissor, blend constants stay dynamic.
3. Shaders as SPIR-V (Vulkan) and DXIL (D3D12) built offline: glslang -> SPIR-V, SDL_shadercross (needs DXC) ->
   DXIL. Both have to run in the Docker build images.
   TEV variants (checked): `pc_gx_tev.c` specializes `shaders/default.frag` at runtime by folding the TEV uniforms
   into `const` declarations per PCGXShaderKey (combinatorial, can't be built offline). The unspecialized
   default.frag (uniforms) is already the fallback program. SDL_GPU has no specialization constants (3.2 header:
   none found), so for SDL_GPU: start with the uber shader only (one SPIR-V/DXIL, perf cost unmeasured; GC-era load,
   likely fine), later optionally runtime glslang -> SPIR-V for Vulkan variants (D3D12 variants would need
   runtime shadercross + DXC dlls, ~tens of MB, guess). Raw Vulkan has specialization constants: a real plus for B.

Not checked yet: 32-bit (i686) SDL_GPU on Windows D3D12/Vulkan (should exist, unverified); Linux i686 needs 32-bit
Vulkan drivers installed (Steam users usually have them); SDL_GPU minimum hardware (D3D12 feature level / Vulkan
features) vs our users.

## Render API conversion plan (target-independent prep, 2026-11-03; became Phase 1, see "Phase 1 progress")
Vulkan and SDL_GPU share a model (pipelines, passes, uniform buffers, explicit uploads, SPIR-V), so this prep fits
either; GL keeps working the whole time.
1. Pipeline key: one struct per draw with everything a pipeline bakes (TEV variant, blend + op, depth test/write/
   func, cull, color mask, primitive type). GL sets state from it; new backend looks up its pipeline cache with it.
2. Uniforms into one std140 uniform block (GL UBO), not loose glUniform* calls.
3. Vulkan-ready GLSL: explicit `layout(location=)` / `layout(binding=)`, no default-block uniforms, so glslang can
   compile the same source to SPIR-V.
4. Fewer GL call sites: NES, screenshot, texture pack, AP UI glue, crash handler behind a few renderer calls
   (upload texture, copy render target rect to texture, fullscreen quad, read back pixels).
5. Deferred uploads (from the SDL_GPU check): vertex data and texture uploads go through a per-frame upload list
   even on GL, so the GL path already has the shape copy passes need.
6. Screenshot comparison harness (fixed scenes, reference PNGs, game_run.py drives it) to check a backend against GL.
Start with 3 and 1. Waits for the decision: ImGui backend in the DLL, build deps (glslang/shadercross/SDL3), backend.

## Phases (agreed 2026-11-03; GL stays the only backend until phase 3)
Goal (user): the game looks and feels the same to a layperson; no must-be-identical scene list.
- Phase 0, safety net: screenshot comparison harness on game_run.py (fixed scenes: title, town day/night/rain,
  indoors, a menu, map, pause background, MSAA on/off, render scales) with reference PNGs + tolerance diff;
  frame-time check; measure point sizes > 1, fans / lines / EFB copies per frame.
- Phase 1, GL prep (pixel-identical, one build + harness run each): 1 Vulkan-ready GLSL, 2 uniform block,
  3 pipeline key, 4 fans -> lists (low priority: no fans seen, Phase 0 counters), 5 deferred uploads, 6 fewer GL
  call sites.
- Phase 2, decide raw Vulkan vs SDL_GPU; if SDL_GPU, SDL3 migration as its own GL-only phase.
- Phase 3, backend: clear+present, uber shader, textures, EFB copies, MSAA + render scale, texture pack,
  screenshot, NES, ImGui in the DLL; specialized shaders if perf needs; Settings "Renderer" (restart).

## Phase 0 progress
- Design (user, 2026-11-03): scenes set up directly instead of input scripts. `--render-test <scene> [frame]`;
  later `--generate-save <dir>` and `--render-test ... --save <dir>` (load only, never written); without --save a
  fresh town each run. No json: `ap_start_offline(json_text)` (DLL, exported 2026-11-03) with built-in
  `{"seed": "render_test"}`. Scene list as in "Phases".
- Step 1 BUILT 2026-11-03 (`pc_automated.c`): clock = start time + frames x 1/60 s (`osGetTime` in
  `pc_os.c`; start defaults 2026-06-15 12:00:00, --date/--time override; every unset part fixed), so the seed
  (`sys_math.c` seeds from `osGetCount`) and the main loop timestep (`graph.c` reads OSGetTime) repeat; no frame
  limit; offline built-in json; at the frame: `render_test/<scene>.png` (sync `pc_screenshot_write`) and quit.
  Only scene so far: `title`.
- Found: the clock alone wasn't enough (title camera differed). The audio producer thread runs on wall time and
  the game reads sound state. Render test: no audio device, no producer thread; frame-driven audio mode (`pc_audio_set_frame_driven` + `pc_audio_frame_tick`, no render-test checks in the audio code)
  (called in VIWaitForRetrace after the frame counter) runs `pc_audio_process_frame` until exactly 1/60 s of
  stereo samples per frame exist (counted in AIInitDMA, discarded). Then title frame 600 and 2400: two runs
  pixel-identical (~220 fps under Wine/llvmpipe, 2400 frames in 11 s).
- Busy-waits on the clock that a frame clock would hang: `ks_nes_core.cpp:2430` ksNesQDSoundSync (16 ms spin; NES
  disk sound?) and `JFWDisplay.cpp:316` waitForTick (probably unused on PC). Check when the NES scene comes.
- Wall-clock left in port code that a scene might show: pause "Runtime" box (`pc_ap_logic.c` session_start,
  SDL_GetTicks), overlay toasts (`pc_ap_overlay.c`), menu repeat (input only). Fix when those scenes come.
- Harness: `tests/render/render_check.py repeat <scene> [frame] [--save DIR]` (two runs, pixel compare) and
  `generate DIR`; out/ gitignored. Fixture: `tests/render/fixture_save/` (480 KB, made by generate 2026-11-03).
- Step 2 BUILT 2026-11-03: `--generate-save <dir>` (refuses a dir with card_a/) and `--render-save <dir>`
  (copied to render_test/save, a throwaway; without it a new town there each run). Save root forced with
  `pc_card_dir_force_root` (pc_dirs.c; set_root_ap is called at every Start, so the override lives inside it).
  Hooks: title Start Game pressed by itself (`ac_animal_logo.c`, pc_automated_autostart), new-town P_SEL talk
  skipped (`ac_npc_p_sel_schedule.c_inc` schedule init: talk_end_flag + strum_timer 0), loading takes player 0 in
  `pc_ap_time_reload_take_player` (port side; reuses the Date & Time reload's no-talk path). Arrival =
  `pc_ap_time_change_allowed_now`; town scene frame counts from there. Generate saves like the pause menu Save
  (`pc_ap_save_request`: leave the field, save in the trademark scene; saving in the live scene loses the houses,
  [`research/midplay_save.md`](20261014_midplay-save.md)) and quits in `pc_ap_time_reload_save` (pc_automated_saved). Resetti forced off.
  Results: generate 5 s (town at frame ~877); town from a save and fresh both pixel-identical over two runs; two
  generates: ap_state.ini identical, .gci differs only at offset 43 (GCI modification time from time(NULL),
  pc_m_card.c; harmless).
- Step 3 BUILT 2026-11-03: scene list only in `pc_automated.c` (`s_scenes`), printed by `--render-list`;
  render_check.py (Pillow via `uv run -q --with pillow`) reads it: `scenes`, `repeat <scene|all>`, `set-ref`
  (~/ac_build32/bin -> ~/ac_render_ref), `compare [scene...]` (ref vs build, out/compare/*_{ref,new,diff}.png +
  sheet.png), `generate DIR`. Town scenes always load fixture_save. Shots = the window image just before
  SDL_GL_SwapWindow (pc_platform_swap_buffers), so upscale / bars / ImGui are in it (was the render target).
  15 scenes (letter added later): title, town (+ evening 18h, night 22h, rain, snow 2027-01-20, msaa4, scale1), house (MY_ROOM_S),
  nook (SHOP0), museum (entrance), pause, map, inventory, letter (pc_ap_mail_build letter, mSM_OVL_BOARD READ opened straight from the field; works without the inventory under it). Doors / menus 30 frames after arriving
  (`pc_automated_play` from pc_ap_tick; door data like the buildings' own; map/inventory via mSM_open_submenu).
  All repeat exactly; compare of all 14 = ~3 min. `pc_ticks_ms` (pc_os.c): frame ms in automated runs, used by
  toasts + Runtime box (pause scene repeats).
  NES scene added 2026-11-03 (Phase 1 step 6 prep): `nes` = goto_emu_game(game, 1) from the town (positive rom
  number = built-in game, Clu Clu Land), shot at frame 600 = its title screen through fixNES's GL quad; repeats
  exactly; no spin-wait hang (ksNesQDSoundSync is only in the original emulator, fixNES is used).
- Step 4 BUILT 2026-11-03 (Phase 0 done): `pc_gx_frame_counts` / `pc_gx_run_counts` (pc_gx.c: fans, lines,
  wide_lines (> 1 px), points, big_points (> 1 px), efb_copies; frame reset next to pc_gx_draw_call_count) +
  wall ms/frame, logged on the shot frame; `render_check.py stats` table, compare prints ref -> new ms/frame and
  "SLOWER" over 1.5x (run-to-run spread ~3%).
- Harness speed (2026-11-03): one run ~6.3 s (1.5 s Xvfb start, ~3.5 s boot to town, ~1.2 s to the shot). Xvfb
  now started once per command; `-j N` (default 2) runs on N displays, each with its own Wine prefix copy in
  out/wine/<n> (one wineserver can't serve processes on different X displays: BadWindow). compare (30 runs):
  190 s -> 153 s at -j 1 -> 111 s at -j 2 (default) -> 98 s at -j 3 -> ~90 s at -j 4 (only 1.6x; ms/frame 3.9 -> 8.9 under load, so ms/frame is only
  comparable within one command; LP_NUM_THREADS 3 or 6 changed nothing). A -j 1 compare used ~17% CPU: runs
  wait on something (guess: Wine/X round trips), not measured.
  Measurement trap: reading the game's stdout through a pipe adds ~4 s at exit (Wine's explorer.exe keeps the
  pipe open); the harness logs to a file.
  Findings (all 15 scenes, whole runs incl. boot/loading): fans 0, lines 0, points 0 -> fan conversion and point
  size / line width (D3D12, SDL_GPU, core GL) don't matter for anything we've seen; emitters exist only in
  GXDraw.c debug shapes, the original NES emulator (ks_nes_draw.cpp; we use fixNES), emu64 debug line strips.
  EFB copies: 1 per opened menu (map / inventory / letter), none in normal frames. Draws per frame 7 (letter) to
  263 (title). ms/frame (Wine + llvmpipe, 1280x960): ~3.9, msaa4 ~6.5, scale1 ~3.0.
- Fixed: the start time was an hour off (12:00 showed 11:00): mktime applied June daylight saving with
  November's timezone offset. Render test now counts seconds since 2000-01-01 from the fields
  (pc_automated_start_seconds). The same skew likely hits normal --time/--date users across DST (not fixed).

## Phase 1 progress
- Step 1 DONE 2026-11-03 (Vulkan-ready GLSL): `pc/shaders/default.{vert,frag}` start with `LOC(n)` / `SAMPLER(n)`
  macros: empty for GL (byte-identical tokens, GLSL 3.30 can't put layout() on varyings / samplers), under
  `#ifdef VULKAN` (glslang -V predefines it; -DVULKAN is a redefinition error) they are layout(location) /
  layout(binding) plus `#extension GL_ARB_separate_shader_objects` / `GL_ARB_shading_language_420pack` (glslang
  enforces 3.30 rules even for Vulkan). Varyings 0-4 (v_color, v_texcoord0/1 centroid, v_normal, v_fog_z),
  samplers u_texture0-2 = 0-2, u_ind_tex0/1 = 3/4 (same as GL units in set_sampler_uniforms), fragColor
  layout(location = 0) directly (legal in 3.30). Specialized variants (pc_gx_tev.c) keep the macro block (only
  #version and folded uniform lines are stripped). Checked: `tests/shaders/check.sh` (glslang 16.2 from Alpine's
  apk, unpacked; GL compile, -V -R --amb SPIR-V, spirv-val, link) all ok; compare all 15 identical. Loose uniforms
  needed -R (relaxed: default uniform block) until step 2 (now strict). Not checked: the runtime-specialized sources with
  glslang (only the base files).
  For SDL_GPU the SAMPLER macro would need set = 2 (its fragment sampler set); one place to change.
- Step 3 DONE 2026-11-03 (pipeline key): `PCGXPipelineKey` (pc_gx_internal.h, GX terms): shader variant pointer,
  prim, depth test/func/write, color/alpha write, cull, blend mode/src/dst. `pc_gx_pipeline_key()` (pc_gx.c)
  builds it per flushed draw; the GC "DST_ALPHA/INVDSTALPHA -> SRC_ALPHA/INVSRCALPHA" swap moved into it (every
  backend needs it). GL's depth / color mask / cull / blend blocks read the key; still applied under the same
  dirty flags, so GL calls happen exactly as before. Viewport / scissor / depth range / blend constants stay
  dynamic (not in the key). Other GL state outside GX draws (frame start, clears, NES) = step 6.
  compare: 15/15 identical. Distinct keys per run (pc_automated_note_pipeline, render_check stats "pipelines"):
  18 (title) to 39 (museum), boot and loading included -> a pipeline cache stays tiny.
- Step 2 DONE 2026-11-03 (uniform blocks): three std140 blocks, no instance name (members keep their u_ names):
  GXVertex (binding 0: projection, modelview, normal mtx column-major, texmtx, texgen), GXFragment (1: fog, TEV
  regs, konst, channel/light colors + positions, indirect scale/matrices, alpha refs), GXConfig (2: the 19
  folded config values; inside `#ifndef PC_SPECIALIZED`, variants define it and emit the same names as consts,
  so the line-matching uniform stripper is gone). GL 3.3: BLOCK(n) macro = layout(std140) for GL,
  layout(std140, binding = n) under VULKAN; GL binds blocks + samplers by name once per program
  (set_program_bindings, pc_gx_tev.c). C mirrors PCGX{Vertex,Fragment,Config}Block (pc_gx.c): every member on
  16 bytes (scalars / int arrays a vec4 slot each; no two small members in a row in the shader);
  pc_gx_check_block_layout compares offsets with the driver at boot (WARNING on mismatch). Gone: PCGXUloc, per-
  program uploaded_seq / group_seq stale tracking (blocks are shared by all programs), glUniform macros.
  GXConfig uploaded only when the uber program draws after a config change (s_config_stale).
  Findings (Wine + llvmpipe, -j 1 ms/frame):
  - Plain glBufferSubData into one buffer per block: ~2.5x slower (town 4.8 -> 12). Orphaning (glBufferData
    each upload) no better. Town does ~140 block uploads a frame; guess: llvmpipe flushes when a buffer queued
    draws read is rewritten.
  - Ring (one 1 MB UBO, each upload at the next GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT offset, map
    UNSYNCHRONIZED | INVALIDATE_RANGE, glBindBufferRange; wrap = orphan + rewrite every bound block, since the
    new storage is undefined): ~7% slower (3.99 -> 4.26). Plus skipping a block whose bytes equal what its
    range holds (memcmp vs s_block_last; town skips ~20%, nook ~60%): ~1% (3.93 -> 3.96), within noise.
  - Pixels: 7 scenes identical, 8 differ in 1-4 isolated pixels by 1 in one channel (same spots across scenes).
    Same data; column-major vs row_major matrices made no difference -> driver rounding of block loads vs loose
    uniforms (guess). User accepted: compare now passes "close" = every channel within 1 and <= 0.1% of the
    pixels (CLOSE_MAX / CLOSE_SHARE in render_check.py; repeat stays exact). --uber-shader: matches the ref
    (identical / close) and equals the specialized shaders on town + nook.
  - Uber scenes (user OK'd): title_uber, town_uber, house_uber, inventory_uber (RTScene .uber sets
    g_pc_uber_shader_only), since normal scenes never draw with the uber shader / GXConfig (every config is
    precompiled). All repeat; vs the old build's --uber-shader identical / close; vs their specialized scene
    identical. Reference reset to the step 2 build (19 scenes).
  - Reference build: ~/ac_render_ref was gone (sandbox reset); rebuilt from `git archive 5829bda4` in the
    scratchpad with the chroot (CB_REPO / CB_OUT pointed there) and copied over.
- Step 5 DONE 2026-11-05 (deferred uploads):
  - Vertices: vertex ring like the uniform ring (`pc_gx_upload_vertices`, pc_gx.c): one VBO of
    PC_GX_VBO_RING_VERTS (4 x PC_GX_MAX_VERTS), each draw maps its range UNSYNCHRONIZED | INVALIDATE_RANGE at the
    next free vertex, wrap = orphan (glBufferData NULL); draws address it by index (glDrawArrays first,
    glDrawElementsBaseVertex for quads with the shared quad index buffer). Was glBufferData of the whole batch
    per draw. Draw = (first, count) in one per-frame arena: SDL_GPU fills a transfer buffer during the pass and
    copies it before. compare: 20/20 identical, ms/frame unchanged (-j 2, e.g. town 6.01 -> 6.01).
  - Textures: no GL change. Callers (cache miss, texture pack, fixNES) free their data right after create/upload
    and only fixNES re-uploads (once a frame, before its draw), so a backend can stage the copy and run it
    before the pass. Contract written in pc_gpu.h. Needs draws recorded per pass (6b) for SDL_GPU anyway.
- Step 6a DONE 2026-11-03 (fewer GL call sites; 6b = GX core, later, maybe with Phase 3): `pc_gpu.h` (no GL
  types) + `pc_gpu_gl.c`: init (glad + MSAA enable + extension/max-size query), device info, format support,
  textures (create / upload / set_sampler / destroy; RGBA8, RGB565_REV, DXT1, DXT5, BC7; PCGpuTexture = GL
  name), set_draw_target, draw_texture (clear + textured quad, fixNES's former shader), read_pixels. Callers
  moved: texture cache, texture pack (4 copies of create -> tp_create_texture; texture_cache.bin keeps GL
  format numbers, mapped on load), fixNES, screenshot (PCGpuTarget), crash info, AP UI glue, pc_main. GL left in
  pc_gx.c (109 calls), pc_gx_tev.c (29), pc_render_target.c (45, backend already), pc_gpu_gl.c (65).
  Decisions: sampler state per texture (user; revisit in 6b / Phase 3); create refuses > GL_MAX_TEXTURE_SIZE
  and checks glGetError only for compressed data (no per-miss glGetError: threaded-driver stalls; the pack's
  old RGBA error check -> size check). "Other programs' loose uniforms" was wrong: fixNES has only a sampler,
  the render target has no shader, ImGui's are in its vendored backend.
  compare 20/20 identical (nes scene added first for this), unit tests pass. Not exercised: texture packs
  (no pack in the tests), F12 screenshot thread (same read call as the render shots), crash report text.
- render_check SLOWER flags under -j 2 were start-up noise (title 4.3 -> 7.0 with -j 2, 4.17 -> 4.16 at -j 1).

## Conclusion (user, 2026-11-03; decided 2026-11-04)
- Keeping current hardware support means GL stays, so any native non-GL path = two renderers.
- DECIDED 2026-11-04: C (SDL3 + SDL_GPU). SDL3 doesn't raise the OS floor (XP+ per SDL's README, see "SDL3
  notes"); SDL_GPU's Vulkan/D3D12 requirements only apply to the new renderer. SDL3 migration done first as a
  GL-only step (research/sdl3_migration.md), then Phase 1 steps 5 / 6b against the real SDL_GPU API, then Phase 3.
- Zink (A) stays the no-second-renderer fallback test.

## Open decisions
1. ~~B or C~~: C (2026-11-04).
2. Windows only or Linux too (Mesa GL on Linux is usually fine).
3. Renderer switch needs a restart (recommended) vs live.
4. Try Zink first as a cheap data point?

## SDL_GPU in the sandbox (probe 2026-11-05)
- Sandbox (Alpine): no /dev/dri, no Vulkan loader or ICDs, so Wine has no Vulkan (Wine's D3D12 = vkd3d on Vulkan too).
- linroot (Debian i386): `mesa-vulkan-drivers:i386 libvulkan1:i386` (now in linroot_setup.sh) give lavapipe.
  `tools/gpu_probe/gpu_probe.c` (static SDL3 3.4.20, built in linroot): SDL_CreateGPUDevice(SPIRV) -> "vulkan",
  window claimed on Xvfb, 3 frames clear + present OK. So the SDL_GPU backend can be run + compared natively on
  Linux with lavapipe (CPU, deterministic-ish), like llvmpipe for GL.
- Not available yet: Windows SDL_GPU under Wine (needs host Vulkan in the sandbox: Alpine `vulkan-loader` +
  `mesa-vulkan-swrast`, plus 32-bit for WoW64? unknown) and real GPUs (needs /dev/dri passed through + radv).
- Container GPU access (2026-11-05, after restart): /dev/dri render nodes world-rw (amdgpu 1002:744C + 1002:13C0).
  linroot radv: needs /sys in the chroot (chroot_build.sh binds it now) -> SDL_GPU device on the real GPU; no present
  (Xvfb has no DRI3; SDL offscreen driver: "VK_EXT_headless_surface not enabled"). Real GPU = offscreen + readback.
- Wine 11 (Windows SDL3 3.4.20 build of gpu_probe, ~/gpu_probe_win): lavapipe x86_64 ICD -> "vulkan", window claim
  + 3 presents OK. radv under Wine: device refused (SDL's presentation check, same DRI3 reason). direct3d12:
  "unsupported" on both ICDs (not dug into; D3D12 is tested on the user's Windows anyway).
- Tools: SDL_shadercross has no releases (GitHub API, 2026-11-05). glslang: Alpine sandbox has 16.2; neither build
  image has it (Debian package glslang-tools). No Khronos validation layer in linroot (vulkan-validationlayers:i386).

## Phase 3 step 1 proposal (2026-11-05)
Goal: `renderer=vulkan` boots the game with an SDL_GPU device that clears + presents each frame; the game runs but
draws nothing. GL path byte-identical (render compare 20/20).
- Switch: settings.ini `renderer=opengl|vulkan` (hidden at first, Settings > Video row later), plus `--renderer`
  flag for tests. Restart to change (live would mean tearing down every GL object).
- pc_main.c: vulkan = no SDL_WINDOW_OPENGL / GL context; SDL_CreateGPUDevice(SPIRV) + claim window; failure = fall
  back to GL with a log line (not fatal).
- New `pc/src/pc_gpu_sdl.c`: device, frame begin (acquire swapchain) / end (clear pass, submit).
- GL entry points skipped in vulkan mode by an early return at a few chokepoints: pc_gx draw flush, tev program
  build, render target, EFB copies, texture create/upload, screenshot (F12 off), ImGui text client hidden.
  Remaining GL call sites today: pc_gx.c 111, pc_gpu_gl.c 65, pc_render_target.c 45, pc_gx_tev.c 29.
- Test: render harness scene in vulkan mode on lavapipe = solid clear colour; Wine run on lavapipe too.
Open decisions (recommendation first):
1. Vulkan only, Windows + Linux; D3D12 later or never (needs DXC/DXIL; Vulkan drivers near-universal on
   SDL_GPU-capable hardware; Wine here can't test D3D12). vs Vulkan + D3D12 from the start.
2. Restart switch (settings.ini + flag) vs live.
3. Shaders: glslang at build time (glslang-tools in both Dockerfiles, user rebuilds + re-exports images) vs
   committed .spv regenerated by a script (no image change, drift risk; check.sh could verify).
   Only needed from step 2 on; step 1 has no shaders.
4. Uber shader only first (already decided-ish in "SDL_GPU viability check"), variants later.
Decided (user, 2026-11-05): 1 Vulkan only (Windows + Linux). 2 restart switch: visible Settings > Video "Renderer"
row; applying a change asks "Requires a restart. Restart now? / Later" on the title screen (now = relaunch the exe),
pause menu says it takes effect next launch. 3 glslang at build time (glslang-tools in both images). 4 uber only.

## Phase 3 step 1 BUILT (2026-11-05)
- `g_pc_renderer` (pc_main.c; settings.ini `renderer` 0/1, `--renderer opengl|vulkan` wins for the run),
  `pc_gpu_is_gl()` in pc_gpu.h. `pc/src/pc_gpu_sdl.c`: SDL_CreateGPUDevice(SPIRV, "vulkan") + claim, present mode
  from vsync (immediate, else mailbox), per frame clear to g_gx.clear_color (black before the first frame) + present.
- Vulkan init fails -> window destroyed + recreated with SDL_WINDOW_OPENGL, GL as before (tested: no ICD under Wine
  -> GL title screen fine).
- GL skipped on Vulkan at: pc_gx_init (texture init only), begin_frame (after the counters), clear_black,
  flush_vertices (verts dropped, before the tev variant compile), viewport/scissor (state kept), line/point width,
  GXFlush, EFB copy, restore_after_nes, shutdown; pc_gpu_gl.c: texture create returns fake unique handles (caches
  keep working), upload/sampler/destroy/draw_texture/set_draw_target/read_pixels no-ops, device_info "SDL_GPU
  vulkan"; render target only on GL; AP text client hidden (ImGui GL); F12 toast "Screenshots need OpenGL for now".
- Settings > Video "Renderer" row (restart item, help line); applying a change opens SUB_CONFIRM_RESTART: title
  screen "Restart now / Later" (now = g_pc_restart_requested + g_pc_running = 0, pc_platform_shutdown relaunches:
  CreateProcessW(GetCommandLineW) / execv /proc/self/exe); pause menu (pc_settings_menu_enter_paused) "next time
  you start the game" + OK.
- Tests: Windows + Linux builds warning-free; render compare 20/20 identical vs a reference built from HEAD
  (git archive into ~/ref_src, own chroot_build copy); Wine + lavapipe `--renderer vulkan --render-test town`
  reaches the town (frame 1177), readback FAILED as expected. Not seen: the Settings row / restart page (no
  harness run), relaunch, a non-black clear (the game's copy clear is black), real GPU, Windows.
- Next (step 2): glslang-tools in Dockerfile + Dockerfile.linux (user rebuilds/exports), SPIR-V of the uber
  shader at build time, vertex/uniform path, first real draws; readback for render_check on Vulkan.

## Phase 3 step 2 proposal (2026-11-05): untextured geometry on SDL_GPU
- Images rebuilt + exported by the user with glslang-tools (debroot glslang + glslangValidator, linroot
  glslangValidator); linroot has the Khronos validation layer (step 1 run: clean).
- SDL_GPU SPIR-V binding rule: vertex set 0 = textures, set 1 = uniform buffers; fragment set 2 = textures, set 3 =
  uniform buffers; binding = slot. So the VULKAN branch of the LOC/SAMPLER/BLOCK macros gets set numbers, and the
  fragment blocks become slots 0 (GXFragment) / 1 (GXConfig); GL branch untouched (byte-identical GLSL for GL).
- Clip space: SDL_GPU uses z 0..1 (GL -1..1): fix in the vertex shader under #ifdef VULKAN. Y/readback orientation
  to check against GL output once readback exists.
Plan:
a. CMake: glslangValidator -V default.vert/.frag (uber: no PC_SPECIALIZED) -> bin/shaders/*.spv, next to the GLSL copy.
b. New pc/src/pc_gx_sdl.c (GX core on SDL_GPU); pc_gx_flush_vertices on Vulkan hands it the run instead of dropping
   it. Frame recording: vertices appended to a CPU frame array, each draw = pipeline key + first/count/quads +
   viewport + scissor + uniform block snapshots (copied only when changed). End of frame: one copy pass (vertices +
   quad indices via a transfer buffer), one render pass into an offscreen colour + depth target at render size,
   replay, blit to the swapchain (letterbox like GL). Needed because SDL_GPU can't upload inside a render pass.
c. Pipeline cache: PCGXPipelineKey -> SDL_GPUGraphicsPipeline (blend, depth, cull, colour mask, primitive).
d. Every sampler = one 1x1 white texture (real textures = step 3).
e. pc_gpu_read_pixels on Vulkan downloads the offscreen target, so render_check runs (differs from GL until
   textures).
f. Still skipped: EFB copies, render scale options/MSAA, NES, ImGui, F12 (F12 works once e is in).
Open decisions: 1 record + replay at frame end (rec.) vs a new render pass per upload; 2 white textures first (rec.)
vs with textures; 3 own file pc_gx_sdl.c (rec.) vs ifs inside pc_gx.c.
- Relaunch on Windows/Wine (user test 2026-11-05): CreateProcessW starts a new process and the old one exits, so a
  terminal / launcher (Steam, Lutris) sees the game end at the restart (prompt returns under the new game's output).
  Fix offered (old process waits for the child, returns its exit code); user declined: doesn't want the idle
  process holding memory. Linux execv keeps the pid, no issue. User saw Vulkan black window + audio under Wine.
Decided (user, 2026-11-05): 1 record + replay at frame end, 2 white textures first, 3 own file pc_gx_sdl.c.
- Step 2a DONE 2026-11-05: shaders' VULKAN macros carry SDL_GPU sets (vert: textures set 0, blocks set 1; frag:
  textures set 2, blocks set 3; frag blocks renumbered BLOCK(0) GXFragment / BLOCK(1) GXConfig, GL ignores the
  number). pc/CMakeLists.txt: find_program(glslangValidator REQUIRED), -V --target-env vulkan1.0 ->
  bin/shaders/default.{vert,frag}.spv in ac_pc_shaders. Checked: shaders/check.sh ok, spirv-dis sets/bindings,
  both builds warning-free, GL render compare 20/20 identical. Not touched: the install(DIRECTORY) rule only
  matches *.vert/*.frag (unused by the release script, which zips bin/). Z range fix (GL -1..1 vs SDL_GPU 0..1)
  left for 2b, where it can be seen.

## Phase 3 step 2b BUILT (2026-11-06): untextured geometry on SDL_GPU
- `pc/src/pc_gx_sdl.c` (new): records each draw during the frame (vertices into one CPU array, pipeline, uniform
  block snapshots, GL-style viewport / depth range / scissor); `pc_gx_sdl_render` at present: one copy pass
  (vertices through a cycled transfer buffer into a grown GPU vertex buffer), one render pass into an offscreen
  RGBA8 + D24S8 (D32F fallback) target at window size, replay. Consecutive list draws with identical state are
  merged (quads up to PC_GX_MAX_VERTS for the 16-bit quad index buffer). Fans become triangle lists; GX_CULL_ALL
  skips triangle draws (GL culls front and back; SDL_GPU has no such mode); points write gl_PointSize 1.
- Pipelines: linear cache (256) keyed by PCGXPipelineKey (shader NULL on Vulkan: uber only), same blend / depth /
  cull / mask mapping as the GL state code; front face CCW, depth clip on. Every sampler = 1x1 white + nearest clamp.
- Frame semantics copied from GL: `pc_gx_sdl_begin_frame` (from pc_gx_begin_frame) drops what was recorded and
  sets "clear on next render"; draws after a present without a new frame load the old image (GL keeps drawing into
  the same buffer); a present with nothing new re-blits the target.
- Coordinates: SDL_GPU's NDC is +Y up like GL (SDL_gpu.h "Coordinate System"; SDL flips for Vulkan), so the GL
  projection is used as is. Viewport / scissor are flipped from GL's bottom-left origin at replay; vertex shader
  `z = (z + w) / 2` under VULKAN gives the same window depth and clipping as GL's -1..1.
- pc_gx.c: uniform block filling moved out of pc_gx_flush_vertices into `pc_gx_update_blocks` (shared);
  `pc_gx_upload_block` hands blocks to pc_gx_sdl on Vulkan; flush / begin_frame / viewport / scissor have Vulkan
  branches. pc_gpu_sdl.c: device init also inits pc_gx_sdl (failure = GL fallback), present = render + blit to the
  swapchain. `pc_gpu_read_pixels` on Vulkan downloads the offscreen target (fence wait), so render tests and F12 work.
- Tests: Windows + Linux builds warning-free; shaders/check.sh ok; GL render compare 20/20 identical vs HEAD;
  new `render_check.py vulkan` (same build, GL vs `--renderer vulkan`): all 20 scenes render, geometry / depth /
  culling / fog tint / UI boxes look right with white textures, deterministic across runs. Wine + lavapipe:
  Vulkan ~21 ms/frame vs GL specialized ~13 and GL uber ~30 (coarse, -j 4); memory flat (2.2 GB virtual / 395 MB
  resident over 20 s).
- linroot (native i686, Debian 12 Mesa 22.3 lavapipe in-process): address space runs out after ~8 s of drawing
  ("LLVM ERROR: Unable to allocate section memory"). Measured: +~400 MB/s, new mappings are JIT code (12 KB r-x)
  and ~1 MB compiler heaps, i.e. lavapipe keeps compiling while only 28 pipelines exist. Not the blit, not
  buffer cycling, not per-draw uniform pushes (each switched off in turn: still grows); draws off = no growth.
  Wine's 64-bit Mesa 26.1 lavapipe doesn't do it, so treated as an old-lavapipe issue; unproven on real 32-bit
  drivers. Validation layer: 0 errors in the ~3 s it ran.
- Real GPU (2026-11-06): automated runs now continue headless when the window claim fails (pc_gpu_sdl.c, not for
  normal play). linroot + radv (user's AMD GFX1100, Mesa 22.3.6, 32-bit) via SDL's offscreen video driver: town
  run 40846 frames at 0.36 ms/frame, VmSize flat at 465 MB from frame 4.7k to 37k. So the leak is old lavapipe's,
  not ours. Title vs Wine lavapipe: 4.75% pixels differ (max 108), not looked into yet (edge rasterization?).
- Not done (later steps): real textures (step 3), EFB copies, render scale / MSAA, TEV variants (each pipeline
  compiles the full uber shader: first-use hitches likely on real drivers), NES, ImGui, F12 not tried by hand.


## Phase 3 step 3 BUILT (2026-11-06): real textures on SDL_GPU
- Texture table in `pc/src/pc_gpu_sdl.c` (pc_gpu_texture_* forward there on Vulkan): handle = slot + 1, free
  list; each slot = SDL texture, size, format, sampler. Samplers: 18 made on first use (filter x wrap s x wrap t),
  a texture just points at one (GL keeps sampler state per texture too).
- Uploads: copied into a CPU staging area (offsets 16-aligned), copied to the GPU by `pc_gpu_sdl_flush_textures`
  in its own copy pass at the start of `pc_gx_sdl_render` (same command buffer, before the render pass), cycled.
  Past 32 MB staged (texture pack preloads) it flushes early in a command buffer of its own. Upload with a new
  size / format = new SDL texture under the same handle, old one released later.
- Destroys: slot freed at once, SDL texture released after the next replay (recorded draws hold the pointer);
  `pc_gx_sdl_texture_destroyed` empties units holding the handle (GL unbinds a deleted texture).
- Formats: RGBA8; RGB565_REV converted to RGBA8 when staged (fixNES only, no 565 format support needed);
  DXT1/DXT5/BC7 = BC1/BC3/BC7 if `SDL_GPUTextureSupportsFormat` says so (`pc_gpu_format_supported` asks it).
- Binding: pc_gx.c's unit loop is now `pc_gx_bind_textures` (both backends; TEV stages on units 0-2, indirect on
  3-6). pc_gx_sdl.c keeps GL-style unit state across frames; each draw resolves its 5 units to (texture,
  sampler) when recorded, so later sampler/upload changes in the frame don't reach it. Unit with nothing =
  1x1 opaque black (GL's incomplete texture), replacing step 2's white. Draw merging also compares textures.
- Tests: Windows + Linux warning-free; GL render compare 20/20 identical vs HEAD (bind loop refactor).
  `render_check.py vulkan` (Wine lavapipe): town x5, house, nook, pause, town_uber, house_uber close (<= 0.04%,
  max 1); title, title_uber, museum: 6-9 pixels at 2 (filtering rounding). Still DIFF as expected: map /
  inventory / inventory_uber / letter (menu background = EFB copy, black), town_msaa4 / town_scale1 (no render
  scale / MSAA), nes. Validation layer on radv: 0 messages (town, inventory, house).
- Texture cache eviction stress (throwaway build, TEX_CACHE_SIZE 32 = ~70 textures made + destroyed per frame):
  same compare results; live textures stay <= 33. Memory: radv flat at 156 MB RSS over 60k frames; Wine 64-bit
  lavapipe grows 1.4 -> 2.2 GB and then holds (driver side; normal build flat at 430 MB).
- CORRECTED same day (see "Hardware vs software rounding" below): I first wrote that SDL's offscreen video driver
  changes the game state (player / camera shifted). Wrong: I misread a side-by-side image. The scene is the same;
  the offscreen runs use the hardware GPU, and hardware vs software rendering differ by rounding.
- Not verified: texture packs on Vulkan (BC formats, preload flush), fixNES texture (not drawn on Vulkan yet).

## EFB copies BUILT (2026-11-06)
- Decided (user): shader copy, not SDL_BlitGPUTexture (a blit would carry the frame's alpha; GL's RGB8 copy and the
  GC's RGB565 read alpha 1), written general now (source rectangle + sampler) for the render-scale downscale / NES.
- `pc/shaders/copy.{vert,frag}` (Vulkan-only GLSL 450): fullscreen triangle from gl_VertexIndex, vertex uniform
  = source rectangle in texture coordinates, fragment = rgb of the source, alpha 1. Built to SPIR-V by the same
  CMake loop; `ignore/claude/tests/shaders/check.sh` checks them too.
- pc_gx.c `pc_gx_copy_tex_execute_impl`: same rectangle on both backends; Vulkan makes the destination with
  `pc_gpu_sdl_texture_create_target` (handle in the texture table, SAMPLER | COLOR_TARGET) and records
  `pc_gx_sdl_copy`. Capture table holds PCGpuTexture and frees with pc_gpu_texture_destroy (GL: same call); also
  cleaned up on Vulkan shutdown. Non-PC_ENHANCEMENTS CPU readback stays GL only.
- pc_gx_sdl.c: a copy is a Draw entry (copy_dst + GL-style rect). Replay ends the render pass, draws the region
  into the copy texture with nearest sampling (same size = exact, like GL's GL_NEAREST blit), restarts the pass
  with LOAD and rebinds everything (pipeline, buffers, viewport, scissor, samplers, uniform pushes: the copy
  overwrote vertex slot 0). Stencil cleared each pass (unused). Frames with copies but no vertices skip the upload.
- Tests: Windows + Linux warning-free; shaders check ok; GL compare 20/20 identical. Vulkan vs GL (Wine lavapipe):
  inventory, inventory_uber, letter now close; map 260 pixels (one 36-pixel row on a row-label glyph's top
  edge, max 78: texel-boundary sampling tie, not the copied background); rest as in step 3. radv + validation
  layer: map / inventory / letter / pause 0 errors, one EFB copy each, menus over the town look right.

## NES BUILT (2026-11-06)
- `pc_gpu_draw_texture` on Vulkan = a DRAW_TEXTURE entry in the frame's list (pc_gx_sdl.c, next to EFB copies:
  both are `kind` entries that split the render pass and use copy.vert/frag): frame cleared to black, texture into
  the rectangle with its own sampler (fixNES: nearest). RGB565 frames reach it converted to RGBA8 (step 3).
- Found a hidden upstream bug (port_bugs.md "NES games: ... white quad"): `famicom_draw()` draws the unfilled GC
  emulator buffer after the fixNES picture; GL hid it with leaked program state. Fixed with an `#ifndef
  TARGET_PC` in famicom.cpp (user approved) + `pc_gx_restore_after_nes()` after the fixNES draw.
- Tests: Windows + Linux warning-free; GL compare 20/20 identical; Vulkan nes identical to GL; radv validation
  0 errors. Remaining Vulkan DIFFs: town_scale1 / town_msaa4 (render scale / MSAA).

## Pipeline cost measured (2026-11-06, radv, user's GPUs)
- Throwaway build timing `SDL_CreateGPUGraphicsPipeline` (linroot, SDL offscreen driver, Mesa 22.3 radv 32-bit).
- Pipelines per scene: 10-13 (key = blend / depth / cull / masks / primitive; uber shader only). Cold (Mesa disk
  cache off): 2 take ~25 ms (shader compile), the rest ~0.01 ms (radv reuses the compiled shader across pipeline
  states). Both slow ones at frames 45 and 168 (boot / logo) in all 13 scenes tried; nothing during play. Warm
  disk cache: 0.3 ms total. iGPU (GFX1036) and dGPU (GFX1100) the same. So first-use hitches are a non-issue on
  radv; Windows drivers may compile per pipeline (guess, unmeasured).
- GPU time is the real cost of the uber shader (town, 3000 frames, 1280x960, ms/frame wall, offscreen):
  GL iGPU specialized 0.75, GL iGPU uber (town_uber) 4.93, Vulkan iGPU (uber) 4.29, Vulkan dGPU 0.38.
  GL under the offscreen driver runs on the iGPU (radeonsi via EGL; DRI_PRIME changed nothing). The uber shader
  costs ~6x on the iGPU and scales with pixels (render scale), so TEV variants on Vulkan matter for weak GPUs.
- TEV variants on Vulkan need SPIR-V per variant, but variants are made at runtime (GLSL + #defines,
  pc_gx_tev.c). Options for the user: (a) ship a GLSL -> SPIR-V compiler in the game (glslang / shaderc: size,
  licence, build); (b) precompile the variants seen in practice at build time (key list from a harness sweep;
  unknown keys fall back to the uber shader); (c) Vulkan specialization constants: not possible, SDL_GPU 3.4.20's SDL_gpu.h has no
  specialization-constant API (checked; shader create props only have a name); (d) cheaper uber shader (branch-light, fewer stages). Not decided.
- Existing pieces for (b): upstream already ships `pc/include/pc_shader_seed.h` (139 known variant keys, made
  by `pc/tools/gen_shader_seed.py` from play sessions' `shader_cache.bin`), and the game appends newly seen keys
  to `shader_cache.bin` (user's Windows bin: 57 beyond the seed, Linux bin: ~88). GL precompiles seed + cache at
  boot. A Vulkan version: dump each seed key's variant source (the #define header pc_gx_tev.c builds), compile
  to SPIR-V at build time with glslangValidator, ship them keyed by key hash; keys without SPIR-V use the uber
  shader. (b) needs no new runtime dependency; (a) also covers keys found later.

## Hardware vs software rounding (2026-11-06; corrects the "offscreen driver game state" claim)
- Linux GL under Xvfb = llvmpipe (software); under `SDL_VIDEO_DRIVER=offscreen` = radeonsi on the iGPU (EGL).
  Vulkan: Wine = lavapipe, linroot offscreen = radv. Same build, town at frame 1146:
  - radeonsi GL vs Windows llvmpipe GL ref: 371k pixels (30%) off by exactly 1, 433 by 2, ~50 edge pixels more
    (max 149). radv vs the same ref: the same picture. Xvfb llvmpipe GL vs Windows GL: 9667 by 1, nothing more.
  - radv vs radeonsi: 10757 pixels (0.9%) by 1, 4 edge pixels more.
- So hardware vs software is a rounding difference, no state change; render_check's "close" rule (<= 0.1% of
  pixels) is for same-rasterizer-family comparisons. The old "title 4.75% radv vs lavapipe" is this too.

## Render scale / MSAA on Vulkan: proposal (2026-11-06; go 2026-11-14 as proposed, BUILT below)
- GL today (`pc/src/pc_render_target.c`): size from `pc_render_target_size(window, render_scale, max_dim)`
  (pure function, reusable); RGBA8 + D24S8 target, multisampled with MSAA plus a single-sample resolve buffer;
  EFB copies resolve their rectangle first; present = resolve, then linear blit to the window (nearest if same
  size), Integer mode = black window + centred 1:1; F12 / render tests read the resolved target; on create
  failure: without MSAA, then straight into the window. Max size from GL limits.
- Vulkan today: frame = window size (pc_gx.c begin_frame Vulkan branch sets g_pc_render_w/h to the window), no
  MSAA, so town_scale1 / town_msaa4 fail the compare.
- SDL_GPU facts (SDL_gpu.h 3.4.20): a multisampled texture can't be sampled or blitted; it's resolved only at the
  end of a render pass (store op RESOLVE / RESOLVE_AND_STORE into a 1-sample resolve_texture, colour only);
  pipelines carry their sample count (multisample_state); `SDL_GPUTextureSupportsSampleCount` says what works;
  no max texture size query.
- Proposal:
  1. Size: Vulkan begin_frame uses pc_render_target_size like GL (max_dim: 16384, see 4).
  2. MSAA: colour + depth targets at the sample count, plus a 1-sample resolve texture. Wherever the frame's pass
     ends (EFB copy / NES entries, frame end) the colour store op is RESOLVE_AND_STORE (MSAA contents kept for
     the rest of the frame); EFB copies, present and read_pixels read the resolve texture. Whole-target resolve
     per copy (GL resolves only the rectangle; copies are rare: once per menu open).
  3. Pipelines: sample count joins the cache key (MSAA can change live like on GL; old pipelines stay cached).
     The copy pipeline gets one variant per sample count for NES (it draws into the frame target).
  4. Create failure: same fallback chain as GL (no MSAA, then window size); 16384 as the size cap since SDL_GPU
     can't report the real limit.
  5. Present: SDL_BlitGPUTexture from the resolved frame to the swapchain, linear (nearest when same size) =
     glBlitFramebuffer; Integer mode: clear pass on the swapchain, then a centred 1:1 nearest blit.
- Open decisions: (a) whole-target resolve per EFB copy, as above, vs only the rectangle (needs an extra pass);
  (b) blit vs copy shader for the present scale (blit = same filter as GL's; the shader only if blit
  misbehaves); (c) size cap / fallback as in 4.
- Verify: render_check vulkan town_scale1 + town_msaa4 vs GL (MSAA sample positions are standard, so maybe close),
  the rest unchanged, radv validation, F12 at a scaled size.

## Render scale / MSAA on Vulkan BUILT (2026-11-14)
- `pc_gx.c` Vulkan begin_frame: `pc_render_target_size(window, render_scale, pc_gx_sdl_max_dim() = 16384)` then
  `pc_gx_sdl_prepare_target(win, msaa, scaled, &g_pc_render_w/h)`: makes the target right away (not at replay) so
  the frame size is known while recording. Fallbacks like GL: without MSAA, then window size (capped); remembers
  the request so a failure isn't retried per frame.
- MSAA (`pick_samples`: highest of 8/4/2 up to the setting that `SDL_GPUTextureSupportsSampleCount` allows for
  RGBA8 and the depth format): colour + depth multisampled, `s_resolve` single-sample. Every pass on the frame
  target stores RESOLVE_AND_STORE into s_resolve (also the fixNES draw_texture pass); EFB copies, present and
  read_pixels read `readable_target()` (s_resolve or s_color). Whole-target resolve per pass (decision a).
- Pipelines carry the sample count: `Pipeline.samples` joins the cache lookup (old ones stay cached when MSAA
  changes live); copy pipeline per sample count (`s_copy_pipeline[4]`, made on first use).
- Present: `pc_gpu_sdl_blit_frame` (SDL_BlitGPUTexture, linear / nearest when same size; decision b); Integer =
  centred 1:1 nearest with load_op CLEAR (checked SDL 3.4.0 source: VULKAN_Blit clears the whole destination with
  a render pass before vkCmdBlitImage). read_pixels for a size other than the target (render tests read the window
  size) blits through a temporary texture with the same function, so tests see what the window shows.
- New scenes: `inventory_msaa4` (EFB copy with MSAA), `town_integer` (same as town at 1280x960; render_check's new
  `RC_WINDOW=1100x800` gives bars).
- Results (Wine lavapipe vs GL llvmpipe): town_scale1 close (484 px, max 1; 1100x800: 297); town_integer close at
  both sizes (bars black); town_msaa4 DIFF 1.03% max 128, inventory_msaa4 0.85% max 109: all on triangle edges,
  both sides antialiased (zoomed crops) = different MSAA coverage / resolve rounding between lavapipe and
  llvmpipe, not missing MSAA. Everything else as on 2026-11-06 (title/museum/flower_bugs a few px at 2, map 260).
- radv (iGPU host, offscreen driver, 1100x800) + Khronos validation (loader confirmed it loads): 0 messages on
  town_msaa4 (1320x960 x4), inventory_msaa4, town_scale1 (660x480), town_integer (640x480), nes with msaa = 4.
- Not done: MSAA compare within one rasterizer family (radv vs radeonsi GL) to show the edge diff is only rounding.

## TEV variants on Vulkan BUILT (2026-11-14; user picked option b)
- Build time: `pc/tools/gen_tev_variants.py` reads `pc_shader_seed.h` (139 keys), writes each variant's source like
  `build_specialized_source` (`#version 330 core`, `#define PC_SPECIALIZED`, const block, default.frag minus its
  #version), compiles with glslangValidator -V, packs `bin/shaders/tev_variants.bin` ("ACTV", v1, key size, count,
  {key, offset, size}..., SPIR-V). 5.1 MB (1.6 MB gzipped; `-Os` would halve it but runs spirv-opt over the code:
  not used, rounding vs GL unchecked). ~3 s, sequential (python3-minimal has no concurrent.futures).
  CMake skips it without python3 (status message; Vulkan = uber only). python3-minimal added to both Dockerfiles;
  sandbox debroot got it by hand (apt in the chroot) until the next export.
- Const block moved to `pc/src/pc_gx_tev_source.c` (`pc_gx_tev_const_block`, no GL calls); the Python copy must
  match it: `ignore/claude/tests/test_pc_gx_tev_source.c` writes the C text, run.sh compares with `--print-consts`
  (sabotage check: a changed format string fails).
- Runtime (`pc_gx_sdl.c`): `load_variants` keeps the file in memory; `pc_gx_sdl_variant(key)` = linear memcmp, makes
  the SDL_GPUShader on first use (5 samplers, 1 uniform buffer), -1 = uber (miss, failed create, --uber-shader).
  pc_gx.c's Vulkan flush rebuilds the key only on `PC_GX_SHADER_CONFIG_DIRTY` (macro moved to pc_gx_internal.h),
  `PCGXPipelineKey.sdl_variant` picks the fragment shader, `pc_gx_update_blocks(dirty, uber)` keeps GL's config
  staleness logic, `Draw.uber`: only uber draws push fragment slot 1 (GXConfig). Verbose logs: each missing key
  once, pipelines that take > 2 ms.
- Results: Wine compare pixel numbers identical to the uber-only run on every scene (variants match the uber
  shader); misses: 1 key in nook, none elsewhere. radv town, 3000 frames, 1280x960: iGPU 4.27 -> 0.73 ms/frame
  (GL specialized was 0.75); dGPU 0.39 -> 0.38 (warm cache; the first cold run read 0.46).
- Hitch cost: cold (MESA_SHADER_CACHE_DISABLE) each new variant pipeline 12.5-15.5 ms on the iGPU; town boot makes
  ~23, a building adds 5-7 at once (~90 ms once). Mesa's disk cache keeps them across runs. Pipelines per run
  28-38 (was 11-13). Windows lavapipe: 7-10 ms each. Open: warm up at boot like GL (one pipeline per variant,
  ~2 s cold on the iGPU), or leave it to driver caches.
- Windows VM (lavapipe, 1024x768, MSAA 4, Auto = 1280x960 x4): title, Kitty, town, town map (EFB copy) all
  right; F12 1280x960; 139 variants loaded, no misses, no errors.

## Precompile shaders setting BUILT (2026-11-14; user: default on, one toggle for both renderers, shipped list too)
- `settings.ini precompile_shaders` (default 1), Settings > Video "Precompile" (restart flag; help "Shaders at
  startup: no stutter on new effects"; the long label hit the value column). GL: off skips the seed + shader_cache.bin
  boot compile and stops appending to shader_cache.bin (it isn't read then, so known keys would pile up).
- Vulkan (`pc_gx_sdl.c`): a pipeline = 134-byte record (uber flag, variant's PCGXShaderKey, SDL prim + the
  PCGXPipelineKey fields, all bytes). `s_known` = `pc/include/pc_vk_pipeline_seed.h` + `vulkan_pipelines.bin`
  (header ACVP + record size; other size = discarded); new pipelines made in play are appended (setting on, not
  known). Precompile runs in `pc_gx_sdl_prepare_target` once per sample count (not for init's MSAA-off target;
  also when the first frame keeps that target: first version missed this at 1280x960). Pipeline cache 256 -> 1024,
  precompile stops at 3/4.
- Seed: `pc/tools/gen_vk_pipeline_seed.py <vulkan_pipelines.bin...>` merges into the header. First seed = every
  non-uber render scene on radv in one game folder: 59 pipelines (title 18, town 28, ... nook 44, menus 52-57).
  Regenerate after renderer changes or new kinds of drawing; misses just compile on first use.
- Measured (iGPU, MESA_SHADER_CACHE_DISABLE): startup +0.64 s for 59, then no compiles in play (house, nook);
  MSAA 4 precompiles for 4 samples (0.65 s); off = compiles in play again, no file; --uber-shader run recorded 10
  new pipelines, the next start precompiled 69 and appended nothing.

## AP text client on Vulkan BUILT (2026-11-14; user: one generic interface for both renderers)
- Decisions (user): the DLL keeps ImGui and the UI but makes no graphics calls; callers pull one DLL-owned struct
  (`ap_ui_frame` returns `const ap_ui_draw_data*`, valid until the next frame) rather than the DLL calling out or
  getter functions, because SDL_GPU needs uploads in a copy pass before the render pass and the caller picks that
  order. GL moved to the same path (no special case). This is the user's sign-off on the layer change: the DLL UI is
  renderer-free, any program using it renders `ap_ui_draw_data` itself.
- DLL (`ap_ui.cpp`): `RendererHasTextures | RendererHasVtxOffset`; after `ImGui::Render` each ImGui texture request
  becomes a tex op (create = whole image, update = one per `Updates[]` rect, destroy when `UnusedFrames > 0`) and is
  answered at once (`SetTexID(id)`, `SetStatus(OK/Destroyed)`); ids count up from 1. Vertices are `ImDrawVert`
  as-is (static_asserts), commands copied into `ap_ui_cmd` (clip, texture id, offsets). Vendored
  `imgui_impl_opengl3*` deleted; the DLL lost its GL loader and the "GL context current" rule.
- GL (`pc_ap_ui_gl.c`, glad only so `ignore/claude/tests/ui_shot` builds it): ImGui's backend minus the state
  save/restore; `pc_ap_ui.c` calls `pc_gx_restore_after_nes` after it (now declared in `pc_gx_internal.h`).
- Vulkan (`pc_ap_ui_sdl.c`): own RGBA8 textures (16 slots), one pipeline per swapchain format, linear clamp
  sampler, per-frame vertex/index buffers grown by doubling, one cycled transfer buffer for texture rects (rows
  packed) + vertices + indices. `pc_ap_ui_draw` (before `pc_gpu_sdl_present`) queues; present draws after the frame
  blit with LOAD onto the swapchain at window resolution (sharp at any render scale, no MSAA). Swapchain NULL
  (minimized / headless) still applies the texture ops so ids stay in step.
- Verified: `ignore/claude/tests/ui_shot/run.sh` vs `run.sh --ref` (HEAD's ap_ui.cpp + ImGui GL backend): all 18 shots
  pixel-identical, incl. scale 200% (atlas updates). Real game (`game_run.py` / `--vulkan`, Wine, lavapipe): box,
  expand, typing, `!hint` completion, server chat, tabs, scale 125% on both; GL game draws correctly after the UI.
- Not verified: Vulkan validation layer with the UI open (sandbox host has no layer, linroot lavapipe can't run that
  long and radv can't present under Xvfb), real GPU window, Windows VM. Not in Vulkan F12 / render-test images (they
  read the render target, the UI is drawn on the swapchain; GL render tests read the window).

---
_Migrated from the legacy notes repository (research/render_backend.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
