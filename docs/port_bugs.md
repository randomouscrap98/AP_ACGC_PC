# PC port bugs (upstream candidates)

Bugs in the upstream PC port (FlyingMeta's ACGC-PC; our base is `4099d24`, 0.9.3) that we found and fixed on our
branches. Collected so they can become pull requests upstream someday. Not for AP-only code or our own bugs.

Per entry: where, symptom, cause, fix, our commit(s), how it was verified. "Commit: pending" = fixed in the working
tree, the user commits it.

## GC build: stereo left/right swapped (`rspsim.c` A_INTERLEAVE)
- Where: `src/static/jaudio_NES/internal/rspsim.c`, `A_CMD_INTERLEAVE` -> `Jac_Resample16`.
- Symptom: every sound swapped left/right on a GC build (Dolphin 2606; vanilla ISO correct). PC unaffected.
- Cause: the port passes (pInL, pInR) without a guard; vanilla (upstream ac-decomp, now Matching) passes
  (pInR, pInL), which the GC-only `Jac_imixcopy` in `aictrl.c` expects. PC bcopies the L,R output to SDL instead.
- Fix: `#ifdef TARGET_PC` keeps L, R; GC uses vanilla R, L. Commit: pending.
- Verified: PC + GC build; GC listen test pending (user, Dolphin / Wii).

## Shrine actor bigger than a structure slot (`SHRINE_ACTOR.texture_frame`)
- Where: `include/ac_shrine.h` (delta time added `f32 texture_frame`), `src/actor/ac_structure.c` slot pool.
- Symptom: upstream PC already avoided it (TARGET_PC 0x300 slots, "TOUDAI_ACTOR" comment). Any non-PC build
  (our GC port) keeps vanilla `sizeof(STRUCTURE_ACTOR)` = 0x2E0 slots; the shrine is 0x2E4, so its move writes
  the float over the next structure's `id` / `part` every frame. Deleting that structure on an acre change unlinks it
  from the wrong actor list: list cycle, the game hangs in the next list walk (music keeps playing).
- Fix: the 0x300 slot union on all builds + compile-time size checks for SHRINE / TOUDAI. Commit: pending.
- Verified: savestate of a real freeze ([gc_acre_freeze](../records/research/20261127_gc-acre-freeze.md)); GC e2e PASS after the fix.

## Date compare wrong on little-endian (`lbRTC_IsEqualDate`)
- Where: `src/lb_rtc.c` `lbRTC_IsEqualDate`.
- Symptom: whenever the month changes and the day number goes down (Jan 31 -> Feb 1, Jul 31 -> Aug 1), dates
  compare in the wrong order. Equality still works. About 10 vanilla callers use the order: morning aerobics
  radio card (`m_soncho.c` `mSC_Radio_time_check`: Jul 31 stamp -> Aug 1 looks like going back, card taken),
  bridge build (`mEv_bridge_time_check`: build cancelled if the build day is skipped across a month end),
  ex-villager return / mask cat (`m_event.c:2905/2938/3014`), soncho events (`m_soncho.c:863-875`), fish tourney
  records (`m_fishrecord.c:26/90/390`), backward-jump turnip penalty (`m_all_grow_ovl.c` `mAGrw_ZuruSpoilKabu`).
  Effects of each caller not traced in game.
- Cause: packs y/m/d into an `int` through a union (`u16 year, u8 month, u8 day`) and subtracts. On big-endian
  the year is on top; on x86 the day is the most significant byte.
- Fix: `#ifdef TARGET_PC` compares year, then month, then day. Non-PC path unchanged (declaration order kept).
- Verified: probe exe (old: Mar 5 vs Feb 20 -> LESS); unit tests in `ignore/claude/tests/test_pc_ap_time.c` use the real
  `lb_rtc.c` (radio card Nov 2 vs Oct 4, turnips Mar 2 -> Feb 20 fail with the old code). Not run in game.
- Commit: pending (found 2026-10-05).

## Struct alignment: GCC doesn't pad `sizeof` for `} T ATTRIBUTE_ALIGN(32);`
- Where: `include/m_card.h` (x4), `include/graph.h`, `src/actor/ac_gyoei.c`.
- Symptom: `memcpy` out-of-bounds warnings in `pc_m_card.c` (633/639/169); copies use `ALIGN_NEXT` sizes that are
  larger than GCC's `sizeof` (e.g. `mCD_keep_mail_c` 47780 under GCC vs 47808).
- Cause: after the closing brace the attribute applies to the typedef name, so GCC doesn't round `sizeof` up
  (MWCC does).
- Fix: move the attribute so it applies to the struct.
- Verified: warnings gone, build clean. Not checked with MWCC.
- Commit: `60ab792` "alignment scary" (2026-09-26).

## Texture pack palette math (`pc_texture_pack.c`)
- Where: `pc/src/pc_texture_pack.c` (~1190, tlut size/offset).
- Symptom: build warning about a ~2GB `malloc`; a latent over-read when palette indices point past the palette
  (fallback set bytes = whole palette but kept the offset).
- Fix: size/offset math in `size_t`, no negative intermediates, offset reset in the fallback.
- Verified: build clean. Not runtime-tested with a texture pack.
- Commits: `7786199` "Don't use integers for malloc sizes!", `8d4287c` "Texture/palette mismatch".

## Compiler warnings in port code
- Where: `pc/src/pc_disc.c` (`strncpy` truncation, `%u`/`%X` vs `u32`), `pc/src/pc_text_draw.c:214`
  (uninitialized `idx`).
- Fix: see commit. Low risk, mostly correctness of format strings.
- Commit: `63205db` "Compiler warnings cleanup".

## Game-font text squeezed toward the center (pause/settings menus)
- Where: `pc/src/pc_text_draw.c` (upstream pause menu text), cause in the font ortho matrix (`pc_mtx.c`).
- Symptom: text drifts relative to its boxes, ~2.3% horizontally (0.4% vertically); measured 89 -> 84px start vs
  box at 80 from screenshots.
- Cause: x scale 2/5120*65536 = 25.6 is truncated to 25 by `FTOFIX32`; texrect boxes bypass the matrix.
  Unclear whether real hardware truncates the same way (then it's original behavior for game text, and only the
  port's own menus are off).
- Fix: `pc_text_fix_scale` in `pc_text_draw.c` compensates.
- Verified: user screenshots.
- Commit: `eaf8df0` "rather ridiculous text drift".

## Port text drawing shares the game's font list
- Where: `pc/src/pc_text_draw.c`, hook in `src/graph.c`.
- Symptom: lots of text (overlays) overflows the shared font list (`FONT_SIZE` 1792 Gfx) / takes vertices from
  `poly_opa`, which sets the graph error; `if (!vtx)` could never fire. Upstream's own menus may never hit it.
- Fix: port-owned static pools (4096 Vtx, 2048 Gfx) reset per frame by `pc_text_begin_frame()`.
- Commit: `d316359`.

## MSAA wraps texcoords at quad edges (lines beside title copyright)
- Where: `pc/shaders/default.vert`, `pc/shaders/default.frag` (texcoord varyings).
- Symptom: 1px lines on the outer left/right of the US title-screen copyright strip
  (`ac_animal_logo.c` `aAL_copyright_draw`: 3 texrects, `G_TX_WRAP`, point sampled). Gone with `msaa = 0`.
- Cause: with MSAA, partially covered edge pixels run the fragment shader at the pixel center, outside the quad, so
  s/t land just outside 0..1 and wrap to the opposite texture edge (tex1 col 63 / tex3 col 0 are opaque because the
  text continues into the neighbouring piece). Real hardware has no MSAA here.
- Fix: `centroid` on `v_texcoord0/1` in both shaders (no derivative use in the shader, so no LOD side effects).
- Verified: user confirmed `msaa = 0` removes it, and the centroid fix removes it with MSAA on.
- Related build fix: shaders were copied by a `POST_BUILD` step on `ac_pc`, so a shader-only edit never reached
  `bin/shaders/` (exe didn't relink). Now an `add_custom_command(OUTPUT ...)` + `ac_pc_shaders` ALL target in
  `pc/CMakeLists.txt` (plain `copy`, so mtimes update and it doesn't rerun every build). Verified: touch -> one copy,
  next build no-op. Side effect: cmake `clean` removes the two copies (rebuilt immediately).

## Igloo crash: candle textures NULL before first move
- Where: `src/actor/ac_kamakura_indoor.c` (`Kamakura_Indoor_Actor_ct`), resolution in `emu64_utility.c` `seg2k0`.
- Symptom: entering an igloo crashed: page fault reading `0x0A000000` in `pc_gx_load_tex_obj_impl`
  (`tex_content_hash`), backtrace through emu64 from graph.c.
- Cause: the BG draw binds `candle_fire[0/1].tex_p` to `ANIME_2/3_TXT_SEG`; only `move` sets them, `ct` doesn't.
  Drawn before the first move -> segment base 0 -> PC `seg2k0` returns the raw segment address (GC resolves to
  address 0 = RAM, one frame of garbage, no crash). Draw-before-move is inferred, not traced; seg 0x09 presumably
  didn't fault because `0x09000000` happened to be mapped.
- Fix: `#ifdef TARGET_PC` in `ct` sets both to `rom_kamakura_fire2_rgb_i4` (first frame of the fire anim).
- Verified: user confirmed the igloo loads without crashing.

## Borderless acres: can't creep across acre borders with the net out
- Upstream issue: flyngmt/ACGC-PC-Port#124 (open as of 2026-10-07; upstream master still has the bug).
- Where: `src/game/m_player_main_ready_walk_net.c_inc`, `src/game/m_player_main_turn_dash.c_inc` (BGcheck funcs).
- Symptom: with `borderless_acres = 1`, creeping with the net (`ready_walk_net`) stops ~18 units before the acre line.
- Cause: upstream's borderless commit `91e34b4` added the acre-change hook (`Player_actor_Set_ScrollDemo_forWade`) to
  ready_walk_net and turn_dash, but only switched walk/run/dash from `BGcheck_common_type1` to `type2`. Type1 also
  runs `Player_actor_CorrectWadeBlockBorder` -> `mCoBG_UniqueWallCheck`, which clamps a moving player 18 units inside
  the current acre (vanilla's wall before the scroll demo).
- Fix: same `g_mPlib_wade_disabled && mEv_CheckTitleDemo() <= 0 ? type2 : type1` switch in both BGcheck funcs.
  Turn_dash had the same latent clamp (snap back if a dash turn starts within 18 units of a border).
- Verified: builds warning-free. Not yet runtime-tested.

## Vanilla out-of-bounds bugs fixed under `BUGFIXES` (found chasing a rain + acre-crossing crash)
Original game bugs, not port bugs; the PC build defines `BUGFIXES`, MWCC builds keep the original code. None is a
confirmed cause of that crash (no crash log yet). Found 2026-10-12, commit: pending. Build-verified only.
- Looping sound slots: `src/static/jaudio_NES/game/game64.c_inc` `Na_SysLevStart`. With both slots busy, the
  aging loop uses `i` (== 2) instead of `j`: two increments of a stray byte past `sou_sys_lev[2]`. Fix: `j`.
- Insect spawn list: `include/ac_set_manager.h` `aSetMgr_INSECT_SPAWN_INFO_COUNT` 43. During the July -> August
  term transition (first ~5 days of August), 8AM-4PM, `aSOI_ins_make_range_data` merges 21 + 21 entries + 3 extras
  = 45: overwrites `now_month/now_term/info_num` and the start of `gyoei_keep`. Every other month/term <= 41
  (counted from `l_insect_month`). Fix: count 45 (runtime-only struct, cleared with `sizeof`).
- Fish water check: `src/actor/ac_set_ovl_gyoei.c` `aSOG_gyoei_check_water_unit_in_block` loops
  `mFI_UT_WORLDSIZE_X/Z` (40, a unit's world size) instead of `UT_X_NUM/UT_Z_NUM` (16): reads 1600 units of a
  256-unit block, so a dry acre can count as wet from the next blocks' collision. Fix: `UT_*_NUM`. Changes fish
  spawning vs vanilla in that case.
- Sapling neighbour, bottom row (2026-10-20, not OOB): `src/game/m_all_grow_ovl.c` `mAGrw_SetAroundBlockInfo`
  takes the acre below as `fg[block_z + 1][block_z]` instead of `[block_x]`: a sapling on an acre's bottom row is
  checked against a square of another acre (and dies if a tree is there). Fix: `block_x`. Build-verified only.
- Tree bugs stuck in lights / fruit trees (2026-11-17, not OOB): `src/bg_item/bg_item_common.c_inc`
  `bg_item_tree_fruit_drop` only tells the insects about a shake for plain `TREE` / `CEDAR_TREE` / `GOLD_TREE`, but
  tree bugs spawn on fruit, money, furniture, Bells and lights trees too (`ac_set_ovl_insect.c` tree list). Bells /
  furniture / money trees turn plain after one shake; lights and fruit trees (any stage) never do, so a
  bagworm/spider there never comes out (seen via the Hidden Bug Hints wiggle, December lights tree). Fix: notify
  for every non-bee tree. Commit fba674f7 (user). Build-verified only.

## No audio device = black screen forever
- Where: `pc/src/pc_audio.c` `AIInit`.
- Symptom: if SDL can't open an audio output (no sound card / endpoint, broken Wine audio, headless), the game
  never leaves boot: black window at 60 fps, 0 draws, no error.
- Cause: only the SDL audio callback drains the ring buffer. With no device it stays at the producer threshold,
  so the producer thread never calls `pc_audio_process_frame` and boot waits on the audio side forever.
- Fix: when `SDL_OpenAudioDevice` fails, `SDL_AudioInit("dummy")` and open again: SDL's dummy driver runs the
  callback in real time, so the ring drains (silent) and VI pacing is unchanged.
- Verified (2026-10-13): Wine + Xvfb with no sound card: before = black, 0 draws; after = "using silent dummy
  audio", title screen, ~60 fps. Not tested on a real Windows PC without audio.
- Commit: pending (found 2026-10-13).

## Garbage on screen during boot
- Where: `pc/src/pc_main.c` `pc_platform_swap_buffers` / window setup, `pc/src/pc_gx.c` `pc_gx_begin_frame`.
- Symptom: on some GPUs (user's Windows PC) the window shows random garbage from launch until the title screen.
- Cause: the screen is only cleared in `pc_gx_begin_frame` (from `JW_BeginFrame`), but boot already swaps from
  `VIWaitForRetrace` (JW_Init, `sound_initial2`, ...) before any frame began: uncleared back buffers get shown.
  Mesa zero-fills, so it looks black there.
- Fix: `g_pc_gx_frame_begun` (set by the first `pc_gx_begin_frame`); until then `pc_platform_swap_buffers` clears
  to black first (`pc_gx_clear_black`). Also clear + swap both buffers right after `pc_gx_init`. Only boot is
  affected (the NES screen swaps without a game frame, so no clear after the first frame).
- Verified (2026-10-13): build warning-free; Wine/llvmpipe still reaches the title (draws normal). Garbage itself
  can't be reproduced in the sandbox; user: boot is black on their PC (2026-10-13).
- Commit: pending (found 2026-10-13).

## No Nintendo logo / voice on first boot (2.5 s silent black instead)
- Where: `src/game/m_trademark.c` (`mTR_first_flag`), `src/static/boot.c` `sound_initial`.
- Symptom: first boot waits ~2.5 s on black, no red logo, no "Nintendo" voice. Idling at the title later shows
  both (trademark scene).
- Cause (vanilla flow, checked against ACreTeam/ac-decomp): `sound_initial` queues the voice (`BootSound` ->
  `DVDT_CheckPass(..., __OK)` -> `NIN_SEQ`) and sleeps 2.5 s; `initial_menu_init` then starts a thread that
  draws the logo during loading; the trademark scene skips its own logo on first boot (`mTR_first_flag`). The
  port is single-threaded: `osStartThread` (`pc/src/pc_os.c`) never runs the logo thread, and the jaudio DVD task
  queue is only drained once (`pc_neos_init_sync`, before `BootSound`), so `__OK` never runs (gdb: `BootSound`
  hit, `__OK`/`dummy_callback` never).
- Fix (option A, 2026-10-13): `#ifdef TARGET_PC` `mTR_first_flag = FALSE` (first boot uses the trademark logo +
  sound, the same path as the title idle loop) and no `msleep(2500)`. The queued boot voice task still never
  runs (on purpose, else two voices). Option B (not done): drain the queue after `BootSound` + draw the
  initial_menu logo synchronously (vanilla holds it >= 5 s).
- Verified: build warning-free; Wine: logo on screen ~2 s after launch, fades by ~3 s, title ~4 s; SDL disk audio
  shows a ~0.75 s sound burst while the logo is up, then title music. User confirmed logo + voice in game (2026-10-13).
- Commit: pending (found 2026-10-13).

## Main memory arena only 16-byte aligned on glibc (boot crash on native Linux)
- Where: `pc/src/pc_os.c` `OSInit`.
- Symptom: native Linux build segfaults at boot in `JKRHeap::alloc` from `JFWSystem::init` (`systemHeap` NULL).
- Cause: the arena is a plain `malloc`; glibc returns 16-byte-aligned blocks (`...110`). `JW_Init` sizes the system
  heap as the whole arena minus 0xD0, which only fits if `JKRHeap::initArena`'s `OSRoundUp32B` loses nothing, so the
  root heap ends up a few bytes short and `JKRExpHeap::create` returns NULL. mingw's malloc of 24 MB happened to come
  back 32-aligned. Not a high-address problem: a page-aligned arena at 0xc5c58000 boots fine.
- Fix: allocate 31 extra bytes and round `arena_memory` up to 32 (never freed). All platforms.
- Verified: Linux boot to title and into town (Xvfb, llvmpipe); Windows build still boots in Wine.
- Commit: pending (found 2026-10-14).

## Game clock overflows after 455 s on Linux (12.6 h on Windows)
- Where: `pc/src/pc_os.c` `osGetTime`.
- Symptom (Linux): in-game clock jumps back ~7.6 min every 455 s of uptime, plus a one-frame dt hitch. Suspected
  for the user's "flying actors" report, but probe runs across 3 wraps showed no actor jumps
  (research/linux_flying_actors.md), so probably unrelated.
- Cause: `(now - start) * GC_TIMER_CLOCK / freq` in u64. SDL's counter is 1 GHz on Linux, so `d * 40.5e6` wraps
  every 2^64/40.5e6 ns = 455 s and the game clock jumps back ~7.6 min (anything holding an older timestamp then sees a
  huge/negative interval). Windows' 10 MHz counter wraps after 12.6 h.
- Fix: `(d / freq) * clock + (d % freq) * clock / freq` (exact; checked against big-int math at 0 s..30 days).
- Verified: exact vs big-int math; probe build with the clock started 320 s in: old code goes back at the wrap,
  fixed code doesn't.
- Commit: pending (found 2026-10-14).

## Linux i386: 64-bit struct members 4-aligned, save layout differs from Windows/GC
- Where: `include/dolphin/types.h`, `include/types.h` (`s64`/`u64`/`f64` typedefs).
- Symptom: Windows saves crash the Linux build on load (before "who are you?"); Linux saves are not GC/Windows layout.
- Cause: i386 SysV GCC aligns `long long`/`double` struct members to 4; MS ABI and PPC use 8. `Anmmem_c` loses tail
  padding (0x134 vs 0x138), so `Animal_c` is 0x96c vs 0x988 and `Save_t` 0x24100 vs 0x242a0; everything after
  `animals` shifts. Saves are raw `Save_t` dumps.
- Fix: `PC_ALIGN8` (`__attribute__((aligned(8)))`, only `TARGET_PC && __linux__`) on the 64-bit typedefs. Not
  `-malign-double`, which would also change glibc/SDL struct layouts.
- Verified: probe exe (mingw with `-mno-ms-bitfields -mno-align-double -D__linux__`) prints the Windows sizes and
  offsets; without the fix it prints the shifted ones. Same probe with the real i686-linux-gnu-gcc (~/linroot):
  Windows sizes. Linux build warning-free; user loaded a Windows save on Linux (2026-10-14).
- Commit: pending (found 2026-10-14).

## Pause menu draws through mFont_SetMatrix (CPU matrix stack missing in boot scenes)
- Where: `pc/src/pc_pause_menu.c` `pc_pause_menu_draw`.
- Symptom (expected, not reproduced): pausing in a scene without a CPU matrix stack (first_game/second_game boot
  scenes, possibly a frame between scenes) crashes in `Matrix_push`. Same fault as the AP overlay's 2026-09-28
  page fault. `pc_pause_menu_toggle` only blocks the title menu and NES.
- Cause: `mFont_SetMatrix` pushes/clears the CPU matrix stack, which only scenes that call `new_Matrix` have
  (play, trademark, player select, save menu). Nothing in the menu drawing uses that stack.
- Fix: `pc_menu_set_font_matrix` (`pc_menu_util.c`): the two gSPMatrix commands only (font ortho projection +
  `Mtx_clear` on the font list); `mFont_UnSetMatrix` call dropped. The overlay uses the same helper.
- Verified: builds warning-free, unit tests pass. Not run in game (Esc on the boot/logo screens).
- Commit: pending (found 2026-10-15). Probably also why upstream blocks pausing during NES (famicom_emu has no
  `new_Matrix`), unverified; the NES block stays.

## Bugs and fish pop in next to the player with borderless acres
- Where: `src/actor/ac_set_ovl_insect.c` / `ac_set_ovl_gyoei.c` (spot pick for a new bug / fish); trigger in `m_player_common.c_inc`
  `Player_actor_Set_ScrollDemo_forWade` (borderless fake wade start).
- Symptom: bugs appear out of nowhere right in front of the player (ground bugs, tree bugs), then flee.
- Cause: bugs (and fish) are placed in an acre when the player starts entering it. Vanilla hides it behind the
  acre scroll; borderless acres has no scroll and fires the "wade start" when the player is already inside the
  acre, so the bug is made in view, at a random unit that can be next to the player. The borderless commit
  (91e34b4) fills villagers ahead but not bugs/fish. Detail: [`research/borderless_bug_popin.md`](../records/research/20261015_borderless-bug-popin.md).
- Fix: `#ifdef TARGET_PC` `aSOI_pc_drop_near_player` drops units within 5 units of the player from the bug's
  candidate spots, borderless only (`mPlib_IsWadeDisabled`). Bugs still pop in further away (filling acres
  ahead was judged too risky: despawn rule, actor block = player's acre, 9 insect slots). Fish (added same day, user saw them spawn in front of them walking the river):
  `aSOG_pc_drop_near_player` filters `aSOG_gyoei_set_gyoei_data`'s candidate list the same way.
- Verified: builds warning-free. Not run in game.
- REMOVED 2026-10-17 (both filters): user suspected it made bugs spawn very rarely (unmeasured). Pop-in is back;
  open in [`plan.md`](../records/todo.md).

## 2D elements uneven / single-pixel holes at non-integer window scales
- Where: `pc/src/pc_gx.c` (viewport, scissor, EFB copy), `pc/src/pc_main.c` (swap).
- Symptom: with texture filtering off, 2D elements (text boxes, menus) have texels of different widths (2 and 3
  pixels at 1080p) and single-pixel gaps between pieces. With filtering on it's hidden as blur.
- Cause: the port draws straight into the window, scaling the 640x480 GC layout by window/640 (2.25 at 1080p);
  viewport/scissor coordinates truncate at fractional scales and nearest sampling lands on texel edges.
  Cause from reading the code; the 960/1440-line comparison was not run.
- Fix: new `pc/src/pc_render_target.c`: the game draws into an offscreen buffer at a whole multiple of 480 lines
  (Auto = rounded up, capped 6x, also 1x-6x or the window size), blitted to the window with linear filtering at
  the swap. MSAA moved into the buffer (window has none; changes apply live). EFB copies (`GXCopyTex`) are a GPU
  blit into the capture texture (resolve + flip) instead of `glReadPixels` + CPU flip; capture textures are RGB8
  (the game copies to RGB565, alpha 1). Setting `render_scale`, Settings > Video > Render scale. Detail:
  [`research/render_target.md`](../records/research/20261017_render-target.md).
- Verified: builds warning-free; render-size unit test (`tests/test_pc_render_target.c`). User ran it on native
  Linux: an exact 2x window gives even pixels; Auto at non-integer windows trades unevenness for soft edges.
- Commit: user, "new render setup" (1fe96a27, 2026-10-17).

## Rain splashes drawn as other models (float weather timer)
- Where: `src/actor/ac_weather_rain.c` `aWeatherRain_draw` (`aWeather_rain_picha_disp[(8 - timer) >> 1]`); the
  timer is `aWeather_Priv.timer`, made `float` and counted down by dt in `ac_weather.c` by the delta-time commit.
- Symptom: in rain, for a frame, splashes on the ground are drawn as some other model (native Linux -O2: Nook's fruit
  stall, the "flying actors" of the rain title demo); a UBSan build crashed on it (display list at 0x0000ffff).
- Cause: a splash lives while timer > 0. With dt not exactly 1 (1.000111 seen), eight subtractions from 8 can leave
  a tiny positive timer (~1e-7): still alive, and 8.0f - 1e-7f rounds to 8.0f, so the index is 4, one past the
  4-entry table. Vanilla's s16 timer can't. What sits after the table decides what's drawn (nothing visible in
  most builds).
- Fix: `#ifdef TARGET_PC` clamp of the index to 3 in aWeatherRain_draw. Only weather effect that indexes by timer.
- Verified: UBSan sandbox build (title rain demo, 3 min): before, index-4 report + crash every run; after, 2 clamps
  logged, no report, no crash. User's capture (3 frames, splashes as stalls) matches. Windows build warning-free.
- Commit: pending (2026-10-17).

## Only the first controller is read (`pc_pad.c`)
- Where: `pc/src/pc_pad.c` `PADInit` / `PADRead`.
- Symptom: a player's Mayflash GameCube adapter (Windows 11, PC mode) was seen by SDL but gave no input in game.
- Cause: only the first device with `SDL_IsGameController` was opened, and never switched while it stayed attached.
  The adapter in PC mode is 4 controllers (one per port, empty ones too; SDL 2.30.10 HIDAPI GameCube driver for
  0079:1843/1846, DInput mapping for 0079:1844), and virtual pads can come first too.
- Fix: open every game controller (up to 8), combine: buttons ORed, each axis/trigger from the one pushed furthest.
- Commit: pending. Verified: builds warning-free; not run with a controller, not confirmed by the player.

## UBSan reports: misaligned card blocks, NULL memcpy, u64 punning in emu64 (+ two original-game OOBs)
- Where: `pc/src/pc_m_card.c` `mCD_save_data_aram_malloc`, `pc/src/pc_aram.c` `ARStartDMA`,
  `src/static/libforest/emu64/emu64.c` (both `dl_G_SETCOMBINE*`, `dl_G_TEXTURE`); also `src/game/m_actor.c`
  `Actor_ct` and `src/game/m_player.c` `Player_actor_ct` (original game code, behaviour unchanged).
- Symptom: none seen; UBSan reports in a native Linux -O2 run. The card blocks are a latent crash risk (SSE2 aligned
  moves on 32-aligned types in 8/16-aligned malloc memory).
- Cause / fix (detail: [flyby-rain rain research](../records/research/20261017_flyby-rain/README.md) "Root causes"):
  - `mCD_keep_*` are `ATTRIBUTE_ALIGN(32)`, blocks came from plain malloc: over-allocate 31 bytes, round up.
  - Audio init passes length 0 with a NULL source: `ARStartDMA` returns on length 0.
  - `Gfx`/`Gtexture_internal` (4-aligned on i386) read/written as `u64`: `#ifdef TARGET_PC` memcmp/memcpy.
  - `banks[-1].num_exist++` for the player / unregistered NPC texture banks (wrote into
    `play->current_scene_data`): `>= 0` guards under `BUGFIXES`.
  - `item_shape_type[2/3]` = `item_animation_idx[0/1]`: `#ifdef TARGET_PC` writes the real field.
  - Left as is: `m_event.c` forms `&event_today[0xFF]` before the 0xFF check (nothing read; 12 sites).
- Commit: pending.
- Verified: Windows build warning-free, unit tests pass; UBSan Linux copy (current tree + `patches/ubsan_build_*`),
  ~3 min rain title demo: only the two `m_event.c` reports left (`logs/ubsan_after_ub_fixes_2026-10-24.log`).

## Fog switches off during normal camera moves (bright flash at dusk)
- Where: `src/game/m_kankyo.c` `mEnv_SetFog`, PC_ENHANCEMENTS block from upstream 53b56a43 ("Can control the camera
  outdoors as well").
- Symptom: outdoors, the scene briefly gets brighter on camera moves (e.g. reeling in at the waterfall at 6 PM:
  ~0.35 s flash), most visible at dusk with its dark blue fog; fog also off during the fishing zoom.
- Cause: meant to drop fog while the C-stick camera is rotated, but tests `camera.focus_distance != 620.0`; the
  normal camera's distance leaves 620 on its own (fishing zoom, moving back), and near = far = 1000 means no fog.
- Fix: test the C-stick state instead (`indoor_distance_addition_idx != 1 || indoor_direction_addition_idx != 1`).
- Commit: pending.
- Verified: fog probe log (`--debug`, `logs/fog_probe.txt`): every 3D draw fog-off exactly during the flash frames
  and the fishing camera spans; user's video. Fix user-tested 2026-10-24: flash gone.

## NES games: the game's own NES screen drawn as a white quad, hidden only by leaked GL state
- Where: `src/static/Famicom/famicom.cpp` (`famicom_draw()` after the emulator frame), `pc/src/pc_nes_fixnes.c`
  `pc_fixnes_render_frame` (upstream's fixNES replacement).
- Symptom: none on GL by luck. With GL state handled properly (or on the Vulkan renderer) a 256x228 white quad
  covers the top-left of every NES game.
- Cause: fixNES replaced the GC emulator but `famicom_draw()` still draws `result_bufp` (never filled on PC,
  decodes white) after the fixNES picture. On GL `pc_gpu_draw_texture` leaves its own program bound and the GX
  shader cache doesn't know, so that quad goes through the wrong program and lands off-screen.
- Fix: `#ifndef TARGET_PC` around the `famicom_draw()` call; `pc_gx_restore_after_nes()` after the fixNES draw.
- Commit: pending.
- Verified: throwaway build with only the state restore showed the white quad on GL too, matching Vulkan; with
  the fix GL compare 20/20 identical vs HEAD and Vulkan nes identical to GL; radv validation 0 errors.

## Crash without OpenGL 3.3 (`pc_gpu_init` / `pc_platform_init`)
- Where: `pc/src/pc_gpu_gl.c` `pc_gpu_init` (upstream: the `gladLoadGL` check in `pc_platform_init`), `pc/src/pc_main.c`.
- Symptom: on a machine with only Windows' GDI GL 1.1 (no GPU driver, VM) the game crashes at startup (access
  violation calling address 0 in `pc_gx_init`). Other startup failures exit silently (stderr goes to NUL).
- Cause: `SDL_GL_CreateContext` succeeds with a 1.1 context; `gladLoadGL` returns the version (10001), which is only
  checked for 0, so the 3.3 function pointers stay NULL.
- Fix: require `GLAD_MAKE_VERSION(3, 3)`; SDL_Init / window / context / version failures go through
  `pc_fatal_error` (message box) with the found GL version and a `settings.ini renderer = 1` hint.
- Commit: 727ee7e8 (b0.6.0). Verified 2026-11-07 in the Windows 10 VM: crash before, box after (OpenGL and `--renderer vulkan`
  paths), llvmpipe still runs.

## ROM search gives up on the first disc image, and any GameCube disc passes
- Where: `pc/src/pc_disc.c` `find_disc_image` / `pc_disc_init`, `pc/src/pc_main.c` "Missing ROM" box.
- Symptom: a bad or other image sorted before the real one (e.g. a junk .iso next to the .ciso) = "No game data
  found", same text as no file; reason only printed with `--verbose`. Other GameCube games and PAL / JP Animal
  Crossing pass the check (only the GC magic was tested) and fail later. Dolphin .rvz files are silently ignored.
- Fix: try every candidate, require game id GAFE01, collect a reason per file and show them in the box; .rvz /
  .wia / .gcz / .nkit.iso get a convert hint.
- Commit: pending. Verified in Wine (junk / fake PAL / .rvz list; junk + real .ciso boots).

## Menus ignore keybindings (fixed Nintendo layout)
- Where: `pc/src/pc_pause_menu.c` `translate_key` / `translate_pad_button` (upstream a9e9d384, "Gamepad navigation
  for the pause menu"); every PC menu (pause menu, title menu, Settings) reads input there.
- Symptom: with A / B rebound (e.g. Xbox layout, A bottom), menus still confirm on the right button and cancel on
  the bottom one; rebound keyboard A / B / movement keys do nothing in menus. Gameplay uses the bindings.
- Cause: hardcoded keys and pad buttons; `g_pc_keybindings` / `g_pc_padbindings` never consulted.
- Fix: `pc/src/pc_menu_input.c`: bound A confirms, bound B cancels, bound stick / D-pad keys and D-pad buttons
  move, checked before the old fixed keys (arrows / WASD / Enter / Space / Esc, D-pad, Back / Start cancel); the
  fixed face buttons are gone so a swapped layout can't fight them.
- Commit: pending. Verified: unit test `test_pc_menu_input` (default, swapped, rebound keys); not run in game.

## MWCC (GameCube) build broken by the port (found 2026-11-19, 0.7.0 phase 1)
- Where: ~90 units under `src/`, `include/types.h`, jaudio `stdbool.h` includes; 71 of them already broken on the
  upstream snapshot 5fb5dee9 (detail: [research/gamecube_port.md](../records/research/20261119_gamecube-port.md) "Probe log").
- Symptom: `configure.py && ninja` (the decomp's own GC build) no longer compiles or links.
- Causes: `nullptr` only defined for C, `<stdbool.h>` (MSL has none), C99 mixed declarations / designated and
  non-constant initializers in the dt work, `PC_DIAG` outside `TARGET_PC`, `powf` (no MSL powf) in `DTCONV_*` and
  effects, a stray `{` in `ksNesReset`'s non-PC branch, `= {}` producing `.sbss2`, a missing cast in jsyswrapper.
- Fix: C89 rewrites in place + GC-only macro branches (list in the research page "phase 1"). Commit: 11fb74b5 (user).
- Verified: GC build boots to the title in Dolphin; PC build warning-free, unit tests pass, render_check identical.

## Audio command queue drops commands on GC (`sub_sys.c`)
- Where: `src/static/jaudio_NES/internal/sub_sys.c` `Nap_PortSet`, `Nap_SendStart`, `Nap_AudioPortProcess`.
- Symptom (GC build only): every time the game -> audio command queue wraps (255 -> 0), the rest of that frame's
  commands are silently dropped, and the audio thread loops ~65k times over the ring. PC unaffected.
- Cause: the port rewrote the queue for 16-bit positions without a `TARGET_PC` guard; `audiostruct.h` keeps the
  positions `u8` off PC, so `(u16)(next - read) > 256` reads a wrap as "full".
- Fix: GC (`#ifndef TARGET_PC`) gets the vanilla queue back (ac-decomp 7030f2ee); also vanilla `Nap_CheckSpecChange`
  (the port's reset_status wait) and no underrun `printf` in `cpubuf.c`. PC code unchanged.
- Verified: `scripts/gc/gc_bgm_fade_check.py` (Dolphin 2603a): queue wraps per run vanilla 662 / old 561 / fixed 628.
- Commit: pending (2026-11-21).
