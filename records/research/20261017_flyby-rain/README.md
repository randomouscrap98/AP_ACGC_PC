# Linux -O2 "flying actors" in the rain title demo: solved 2026-10-17

The long hunt is in [`../linux_flying_actors.md`](../20261014_linux-flying-actors.md) (bisect history, hypotheses, the probe). This folder is the end
of the rain part: what it was, how it was found, every step, and all the evidence. The indoor furniture leaf is
NOT explained by this and stays open ([`../../plan.md`](../../todo.md)).

## What it was
Not actors. In rain, rain *splashes* on the ground were drawn as another model for a frame. On the user's native
Linux -O2 build that model is Nook's fruit stall (`capture_rain_splashes_as_stalls.gif`: frame 1 normal, frame 2
splashes are fruit stalls, frame 3 normal; captured by the user with OBS).

- `src/actor/ac_weather_rain.c` `aWeatherRain_draw`: a splash picks its animation frame with
  `aWeather_rain_picha_disp[(8 - priv->timer) >> 1]`, a 4-entry `Gfx*` table.
- A splash is created with timer 8; `ac_weather.c` `aWeather_MoveWeatherPrv` subtracts dt each frame and removes it
  at `timer <= 0`.
- Vanilla's timer is `s16`: alive splashes have timer 8..1, index 0..3. The upstream delta-time commit made
  `aWeather_Priv.timer` a `float` and subtracts `dt_num_60fps_frames`. dt isn't exactly 1 (1.000111 logged), so
  after eight steps the timer can be a tiny positive number (~1e-7): still alive, and `8.0f - 1e-7f` rounds to
  exactly `8.0f`, so the index is 4: one past the table.
- What's drawn is whatever pointer follows the table in the binary. Linux -O2: the fruit stall. Other builds
  (-O0, Windows): something invisible, so it "only happened at -O2" and was bursty (needs the rounding case).
- UBSan builds put a bad pointer there: display list at 0x0000ffff -> crash in emu64.

Fix (working tree, user commits): `#ifdef TARGET_PC` clamp of the index to 3 in `aWeatherRain_draw`. Only weather
effect that indexes a table by its timer (checked snow, sakura, leaf, fine). Logged in [`../../port_bugs.md`](../../../docs/port_bugs.md)
(upstream port bug).

## How it was found (in order)
1. **Tools.** Added `valgrind:i386 libubsan1:i386` to `ignore/claude/scripts/linroot_setup.sh` and ran it (valgrind 3.19).
2. **Build without touching the user's tree.** Inside the Linux rootfs, copied the source to `/src` (tar of the
   repo minus `ignore/`, `build/`, `.git`), applied the user's always-rain title demo commit `7b0ad8ce`
   (`patches/*_m_titledemo.c.patch`; no `patch` tool in the rootfs, applied from the host with python), and built
   with `BUILD_DIR=/out/b ./build_linux.sh` (`CB_ROOT=ignore/linroot CB_OUT=~/ac_build_linux_vg`).
   - `-g` via `CFLAGS` did nothing: `pc/cmake/Toolchain-linux32.cmake` sets `CMAKE_C_FLAGS=-m32`. Added `-g` to
     `add_compile_options` in the copy instead (`patches/valgrind_build_CMakeLists.txt.patch`); binary 78 MB.
3. **Run setup.** Game copy `ignore/linroot/game` (bin + `rom/` + `fonts/` copied from `build/windows32/bin`,
   `ap_config.ini` = `offline=offline_example.json`, `settings.ini` with `borderless_acres = 1` like when the user
   saw it). Own `Xvfb :97`, `SDL_VIDEO_X11_FORCE_EGL=1`. The title screen is the demo behind the logo: no input.
4. **Valgrind memcheck, run 1** (`logs/valgrind_run1_with_new_intercepts.log`): `Invalid free()` reports from
   JKRAram* were valgrind's own `operator new/delete` replacing the game's JKRHeap ones (artifact), plus Mesa/LLVM
   noise and one `JUTVideo::JUTVideo` uninit read (boot).
5. **Valgrind run 2** with `--soname-synonyms=somalloc=nouserintercepts --track-origins=yes` (game keeps its own
   allocator; its 24 MB arena is one malloc, still "undefined until written"). `LP_NUM_THREADS=0`. About 0.8 fps
   under valgrind; ~20 min of title demo: **no uninit read in game code** (only SDL's X11 padding in
   `SDL_EGL_MakeCurrent`). ``tools/flyby/vg_summary.py`` groups a memcheck log by game frame (keeps an
   error only when its top frame or its origin is game code: Mesa's LLVM JIT errors have game code far down the
   stack). Logs: `logs/valgrind_run2_*`. Stopped once UBSan found it.
6. **UBSan build.** Second copy `/src_ub` with `-fsanitize=undefined` (`patches/ubsan_build_CMakeLists.txt.patch`):
   - link failed: undefined typeinfo for `JUTGamePadRecordBase` (vptr check needs RTTI) -> `-fno-sanitize=vptr`;
   - then crashed at startup in libz3 static init when Mesa dlopens swrast (libubsan.so pulled in the shared
     libstdc++ next to the exe's static one) -> `-static-libubsan`;
   - run on `Xvfb :98` from `ignore/linroot/game_ub`, `UBSAN_OPTIONS=print_stacktrace=1:log_path=...`.
   First 3-minute run: `ac_weather_rain.c:196` index 4 of `Gfx *[4]`, then a crash with a display list at
   0x0000ffff (`emu64.c:3466`). Logs: `logs/before_fix_from_transcript.txt`.
7. **The user captured it in the real build at the same time** (the gif): splashes drawn as fruit stalls.
8. **Why index 4:** a print at that line in the UBSan copy (`patches/ubsan_build_ac_weather_rain.c.patch`):
   `disp=4 timer=0.000000 work0=1 use=1 dt=1.000111` for six splashes in one frame: alive with a timer that prints
   as 0 -> the float rounding above.
9. **Fix + check.** Clamp in the real tree (Windows build warning-free); same clamp in the UBSan copy, 3 minutes:
   2 clamps logged, no rain report, no crash (`logs/ubsan_after_fix*.log`). Before: report + crash every run.

## Other UBSan reports (look into later; maybe the indoor leaf)
Seen in the same title-demo runs, all still there after the fix (`logs/ubsan_after_fix.log`):
- `src/game/m_player.c:531-532`: index 2 and 3 of an `int [2]`.
- `src/game/m_event.c:2143` and `:2241`: index 255 of `mEv_event_today_c [16]`.
- `src/game/m_actor.c:130` and `:142`: index -1 of `Object_Bank_c [70]`.
- `pc/src/pc_aram.c:59`: null pointer as memcpy source (size probably 0).
- `pc/src/pc_m_card.c:110-121`: `mCD_keep_*` structs at addresses not 32-aligned (their declared alignment).
- `emu64.c` 3970-3971, 5349-5350: misaligned `u64` loads/stores (fine on x86).
Out-of-bounds reads like these read whatever is next in memory, like the rain one; any of them could cause
another "only in some builds" glitch. Not looked into yet (user, 2026-10-17: later).

### Root causes (code reading, 2026-10-24; none explains a GC/PC difference or the indoor leaf)
1. `m_player.c:531-532` (Player_actor_ct): `item_shape_type[2]`/`[3]` are really `item_animation_idx[0..1]` (next
   field, `m_player.h:2117`, ints only, same layout on PC). Its only init; read at `m_player_common.c_inc:2432/2436`.
   Original code, same on GC/PC. Fix: write `item_animation_idx[0/1]` (same stores; decomp edit). Cosmetic UB.
2. `m_event.c:2143/2241`: `&event_today[index]` formed before the `index == 0xFF` check; nothing read through it.
   Same pattern at 644, 671, 1994, 2008, 2166, 2185, 2199, 2216, 2225, 2291. Cosmetic UB (GCC could in theory drop
   the check; guess: it doesn't).
3. `m_actor.c:130/142` (Actor_ct): player spawns with `data_bank_idx = -1` (`m_actor.c:386`), NPC with an
   unregistered texture bank gets -1 (`mSc_bank_regist_check`). `banks[-1].num_exist++` (sizeof Object_Bank_c 0x5C,
   num_exist +0x58) lands on `play->current_scene_data` (`m_play.h:85`): GC +0x10000 per hit, PC +1 byte. Only read
   by `Scene_ct` before actors exist, rewritten next scene (`m_play.c:1025`). Original bug, harmless. Fix: `>= 0`
   guards under `BUGFIXES`. (PC layout = GC assumed, no static assert.)
4. `pc_aram.c:59`: `Na_InitAudio(.., nullptr, 0, ..)` (`boot.c:325`) -> `DVDT_DRAMtoARAM(0, NULL, .., 0)`
   (`dummyrom.c:30`) -> `memcpy(dst, NULL, 0)`. Cosmetic UB. Fix: `if (length == 0) return;` in `ARStartDMA`.
5. `pc_m_card.c:133`: `mCD_keep_*` are `ATTRIBUTE_ALIGN(32)` (`m_card.h:152/165/175`) but come from plain `malloc`
   (16 on glibc i686, probably 8 on 32-bit msvcrt, unchecked). Port bug. Only memset/memcpy today; with `-msse2`
   GCC may emit aligned SSE moves for these types (disassembly not checked). Worth fixing, low priority:
   over-allocate + round up, or `_aligned_malloc`/`posix_memalign`.
6. `emu64.c:3970/5349`: `*(u64*)` compares/copies of `Gfx`/`Gtexture_internal` members (`emu64.hpp:742/757/805`),
   4-aligned on i386. Fine on x86, `-fno-strict-aliasing`. Cosmetic UB. Fix: memcmp/memcpy or `PC_ALIGN8`.
Fixed 2026-10-24 (user OK): 1, 3, 4, 5, 6 (6 via memcmp/memcpy); 2 left as is. UBSan rerun: only 2's reports remain
(`logs/ubsan_after_ub_fixes_2026-10-24.log`; copy built from `ignore/linroot/src_ub2`, patches applied by hand).

## Reproduce
- `ignore/claude/scripts/linroot_setup.sh` (installs valgrind + libubsan1 too).
- Sources `ignore/linroot/src` (valgrind, -g) and `ignore/linroot/src_ub` (UBSan): gone after a rootfs
  re-export; rebuild them from the patches here. Outputs `~/ac_build_linux_vg/b` and `/ub`.
- Run commands: [`../../tooling.md`](../../private/tooling.md) "Native Linux build" + the env above.

---
_Migrated from the legacy notes repository (`research/flyby_rain/index.md`; first committed 2026-10-17). Original content preserved; links and paths adapted to this records layout._
