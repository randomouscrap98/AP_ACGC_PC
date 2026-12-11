# Linux: actors flying across the screen (2026-10-14, open)

## SOLVED for the rain title demo (2026-10-17): rain splash index one past its table
Full write-up, every step, the user's capture (gif), logs and the sandbox build patches: ``flyby_rain/index.md``.
User captured 3 frames: rain splashes drawn as Nook's fruit stalls for a frame (not actors flying). UBSan sandbox
build (`-fsanitize=undefined -fno-sanitize=vptr`, `-static-libubsan`; `ignore/linroot/src_ub`, game in
`linroot/game_ub`, display :98) found `ac_weather_rain.c` index 4 of `Gfx*[4]` + a crash at 0x0000ffff; a print
showed timer ~1e-7 (float, dt 1.000111) -> 8.0f - timer == 8.0f -> index 4. Fix + detail: [`port_bugs.md`](../../docs/port_bugs.md) "Rain
splashes drawn as other models". -O2 vs -O0 only changes what follows the table in memory.
Indoor leaf: NOT explained by this (no rain indoors); still open. Other UBSan reads seen in the same runs (vanilla
code, worth a look for the leaf): `m_player.c:531-532` index 2/3 of `int[2]`, `m_event.c:2143/2241` index 255 of
`mEv_event_today_c[16]`, `m_actor.c:130/142` index -1 of `Object_Bank_c[70]`, `pc_aram.c:59` null memcpy src,
`pc_m_card.c:110-121` misaligned keep structs, emu64 misaligned u64 (x86: harmless).
Valgrind memcheck (somalloc=nouserintercepts, ~0.8 fps under valgrind) saw no game-code uninit reads in ~20
min of title demo. Tools: `tools/flyby/vg_summary.py`; `linroot_setup.sh` now installs valgrind + libubsan1.

## RESUME HERE (state 2026-10-17 before the fix; the dated sections below are the history)
**Bug.** Native Linux build only (i686 gcc 12, `-O2`): things are drawn somewhere wrong for 1-2 frames.
- Title demo: villagers / umbrella / other objects fly across the screen; with the rain demo forced it happens in
  most runs within ~1 s of the title. Never seen in the Windows build (also not under Wine on the same machine,
  same host GL driver).
- Indoors: dropping a furniture leaf very often makes the leaf fly to the top left of the screen out of sight, then
  the furniture appears in the right spot. Linux only. Fast, frequent repro: use it as the main test.
- `-O0` Linux build: 0 in 13 runs. `-O2`: was "most runs", but a later 13-run -O2 baseline showed it ONCE. Bursty:
  once it happens it repeats for a while, then quiet for a long time. So the bisect's 13-run verdicts are NOT
  statistically meaningful; the rate swings too much.
- Game logic is fine: the actor probe (`--debug` (was `--actor-probe`)) saw no position, draw-matrix, joint-matrix, fixed-point,
  emu64-matrix or camera jumps at the fly-bys. The probe can't see: actors whose matrix count changes per frame
  (joint check skipped; e.g. the room actor's leaf), drawers' non-first objects, anything after emu64 (pc_gx, GL).
- No in-game hitch (`--profile`: peak frame <= 16.8 ms); a ~4 s stutter in the user's recording is the recorder.
- Not reproducible in the sandbox (llvmpipe): -O0 and -O2 render bit-identical frames with fixed/jittered clocks
  at 640x480 and 1280x800.

**Hypotheses (older, see history below).** Audio race (unlikely now), uninitialized/UB read in a not-yet-covered
file (actor code by the bisect, but see the statistics caveat), player item / room leaf position path.

**Bisect mechanism.** Branch `bugfix/o2-flyby` (pushed) = `b0.4.1` + `7b0ad8ce temporary always rain scene` +
`93862df4 really trying to fix this bug`. `pc/o0_files.txt`: regex lines (`#` = comment, `.` = everything);
matching exe sources build at `-O0` via a TEMP block in `pc/CMakeLists.txt` before `add_executable` (configure
time, prints `O0: <file>`; applies to Windows builds too while the file exists). User edits it,
`./build_podman.sh --linux`, tests leaf drops + rain demo.

**Bisect so far (2026-10-17; user runs; "flies" = seen at least once).** Flies with -O0 on: audio
(`jaudio_NES/`, `pc_audio`); audio + render path (emu64.c, pc_gx, pc_mtx, sys_matrix, c_keyframe); `src/game/`;
"B" (`src/static/`, top-level `src/*.c`, `src/system/`, `pc/src/`). Clean: full -O0 (13 runs), "A" (`src/actor/`,
`src/effect/`, `src/bg_item/`, 13 runs), `src/actor/` (prelim). Round 7 in progress when paused: top-level
`src/actor/[^/]*\.c$`. Given the -O2 baseline of 1/13, treat "clean" results as weak; "flies" results are solid
(those sets really don't fix it).
- Ruled out: vsync on/off (no effect), timing/dt (`--profile`: -O0 adds ~1 ms work, ~14 ms idle either way, every
  frame 16.67 ms; a flying and a clean -O2 run look identical), glibc version (same for -O0 and -O2).
- Static scan of `src/actor/` (`tools/flyby/warn_scan.sh`): no warning on a path either symptom uses.

**Paused 2026-10-17; user wants a new strategy: capture it programmatically instead of eyeballing runs.** Ideas:
1. **valgrind memcheck** on the -O2 Linux build (in linroot or on the user's machine): flags uninitialized reads
   whether or not they become visible, so the sandbox doesn't need to reproduce the glitch. Check valgrind exists
   in the image (add to Dockerfile.linux / linroot_setup.sh if not); slow (~20-50x), so run the rain title demo +
   a room with `--fixed-clock`. Also UBSan (`-fsanitize=undefined`, gcc 12 supports it) build.
2. **GL-side jump probe** in pc_gx draw submit: per draw, project the first vertex with the current
   modelview*projection to screen; key by vertex/DL pointer; log screen jumps > N px between consecutive frames
   for the same key. Sees what the actor probe can't (after emu64). Log lines carry the frame number.
3. **"I saw it" hotkey**: writes frame number + time to the probe log (or dumps a ring buffer of the last ~2 s of
   frames, see "Next options" below), so logs can be lined up with what the user saw.

**Temporary things to remove when done** (all on `bugfix/o2-flyby`, not on b0.4.1):
- `src/game/m_titledemo.c` `mTD_demono_get`: `#ifdef TARGET_PC` always `mEv_TITLEDEMO_START2` (rain demo).
- `pc/CMakeLists.txt` O0 hook block + `pc/o0_files.txt`.
- Debug flags (maybe keep; user's call): `--dump-frames N` (pc_render_target.c `dump_frame`), `--fixed-clock` /
  `--jitter-clock` (pc_os.c `g_pc_fixed_clock`, `pc_os_fixed_clock_frame` called from pc_vi.c
  `VIWaitForRetrace` before the swap), parsed in pc_main.c.
- Kept on b0.4.1 already: `--debug` (was `--actor-probe`) with the joint check + reset fix (`pc/src/pc_actor_probe.c`).

**Sandbox tools:** `ignore/claude/tools/flyby/` (README: run.sh / cmp.py / off.py / pair.py, game dirs, build dirs).

## Report (user, native Linux build only, 60 fps)
Near houses, actors (gyroid, signs, villagers) sometimes fly across the screen in ~2 frames, any direction,
every few seconds at times, then it stopped; user can't reproduce it now. Never seen on Windows.

## Ruled out / tested
- Gyroid animation: not it (static actors like signs fly too).
- emu64 matrix caching: none; `dl_G_MTX` reads the game's matrix at draw time.
- High (>2 GB) pointers through emu64 `seg2k0`: only 0x03000000-0x0FFFFFFF outside the exe image is treated as
  segmented; Linux heap/arena addresses are 0x5.../0xc.../0xf..., so no.
- `osGetTime` u64 overflow every 455 s on Linux (real bug, fixed in `pc_os.c`, port_bugs.md). Probe builds
  (clock started 320 s in, so the wrap lands in town) with a per-actor probe in `Actor_draw` (log any drawn actor whose
  `world.position` moves > 40 units between consecutive frames):
  - old formula, 290 s walking: clock went back once at ~135 s; 0 actor jumps; frame scan around the wrap: nothing.
  - old formula, 650 s by the house (gyroid, mailbox, notice board in view): 2 wraps; 0 actor jumps.
  - fixed formula, 290 s: no wrap; 0 actor jumps.
  Effects of the wrap: in-game clock back ~7.6 min, one frame of dt clamped to 4. Game users of the clock:
  `lb_rtc.c` (calendar), `graph.c` (dt), `irqmgr` (retrace time once), `majin4`, `jsyswrap` pad throttle (handles
  backward time), JSystem reset timers.
- Sandbox never showed the glitch at all (llvmpipe, Xvfb, dt exactly 1.000).

## Compiler / float (2026-10-15, subagent, verified in build files)
- Both builds: `-O2 -fno-strict-aliasing -fwrapv -msse2 -mfpmath=sse` (`pc/CMakeLists.txt:55-61`); Linux adds `-m32`
  and `-include pc_linux_compat.h`. No fast-math/float-store. So the old x87 issue (commit f78f2e0, upside-down
  player / camera flips under the Linux-hosted mingw, [`archive/SESSION_NOTES_container_and_flips.md`](../private/20260924_container-and-flips-session.md)) can't recur.
- Toolchains: Windows mingw gcc 14 (Debian 13), `-mstackrealign` on by default; Linux i686 gcc 12.2, glibc 2.36,
  no stackrealign. Float->int (`cvttss2si`), char signedness, long double: same on both.
- Real differences left: stack alignment (misalignment would more likely crash than misplace) and libm
  (glibc vs msvcrt sinf/cosf/atan2f, ulp-level; only matters at thresholds). Neither fits a smooth fly-by well.

## Probe module (2026-10-15, kept in tree, built on both, not run yet)
`--debug` (was `--actor-probe`) -> `actor_probe.txt` (`pc/src/pc_actor_probe.c`). Hooks: `Actor_draw` begin/end (m_actor.c),
`_MtxF_to_Mtx` (sys_matrix.c), `guMtxF2L` (pc_mtx.c), emu64 `dl_G_MTX` modelview. Line kinds: `pos`, `draw` (first
draw matrix of the actor moved > 40), `fix` (fixed-point copy doesn't decode to the float), `gpu` (Mtx changed
between build and emu64 use), `camera`. Caps: 20 lines per actor, 5000 total.

## Not checked yet
- Render-side only glitches (position fine, drawn wrong): the probe only watches `world.position`.
- Skeleton/skin matrices (`cKF_Si3_draw_R_SV`), billboards, shadows.
- Real GPU driver / GLX path (sandbox is EGL + llvmpipe).

## Probe (temporary, reverted)
In `Actor_draw` after `Matrix_scale`: table keyed by `(actor >> 4) & 255`, compare `world.position` to the previous
frame's (`play->game_frame`), `fprintf(stderr, ...)` (stdout is lost when the game is killed). In `osGetTime`: log
when elapsed goes down (also fires once before `OSInit` and on harmless thread races of the probe's `last`).

## Title screen probe run (2026-10-17, user, native Linux)
User sat on the title screen ~100 s; something (probably a villager) flew across at the end. `actor_probe.txt`: only
false positives from actors that draw many objects: FIELD_DRAW 0x04 (640-unit acre steps), BGITEM 0x01 /
BGCHERRYITEM 0x4f (first item drawn changes), EFFECT_CONTROL 0x21, WEATHER 0x37 (petals), TRAIN0 0x48 /
ANIMAL_LOGO 0xab at f=2 (setup); one real `pos` jump, T_UMBRELLA 0x2f, 48 units at 96 s. No NPC lines, zero
`fix` / `gpu` / `camera` lines.
- Blind spots: drawer actors only check their first object; NPC bodies are skeleton joint matrices
  (`cKF_Si3_draw_R_SV`), not checked. A villager whose root stays put while joints jump wouldn't show.

## Next options (not started; user to pick)
1. External replay buffer, no code: `gpu-screen-recorder -w focused -f 60 -r 10 -o ~/replays`, save the last
   10 s with `killall -SIGUSR1 gpu-screen-recorder` (bind to a hotkey). OBS replay buffer works the same.
2. Built-in flight recorder (`--frame-recorder`): keep the last ~2 s of frames, downscaled (blit from the render
   target + async PBO readback, ~100 MB RAM); hotkey dumps numbered images next to the exe with the frame
   number, to line up with `actor_probe.txt`. ~150 lines.
3. Probe: also check skeleton joint matrices (`cKF_Si3_draw_R_SV`) per actor. Pairs with 1 or 2.

## Second run (2026-10-17, by the ocean) + probe changes
Again only drawer-actor lines; nothing after ~110 s although the user kept playing and saw several fly-bys, one
an umbrella (drawn at the holder's hand joint -> points at joint matrices). Probe changes (built, not run):
- Bug fixed: after the play's frame counter restarts (f=4291 -> 81 in the log) old entries looked alive for
  ~4300 frames (`pos_frame + 60 >= s_frame`), inherited line caps and blocked slots. Table + matrix cache now
  cleared when the play changes or the frame goes backwards.
- New `joint` lines: every matrix packed during an actor's draw (skeleton joints come through `_Matrix_to_Mtx` ->
  `_MtxF_to_Mtx`, hooked) is remembered by draw order (max 64); when the count matches last frame and the first
  matrix didn't jump, the largest jump > 40 is logged with its index. Drawer actors (BGITEM etc.) will still
  produce noise.

## Third run (2026-10-17, probe with joint check + --profile 60)
User saw a probable fly-by in the last ~5 s (log ends t=77.4 s). Both plays are the title demo (ANIMAL_LOGO 0xab
letters fly in at f=105-124 each time: real animation; second play starts t~68 s after a ~2 s black load).
- Last 5 s: only BGITEM 0x01 (first item alternating ground/tree height), FIELD_DRAW, EFFECT_CONTROL 0x21. No NPC,
  no umbrella, no `pos`, `fix`, `gpu` or `camera` lines. WEATHER 0x37 joints jump ~200 units in x (petals wrapping).
- Profile: peak frame <= 16.78 ms in every 60-frame window: no in-game hitch. The ~4 s hitch is the recorder.
- So the game side (positions, every matrix an actor builds, matrices as emu64 reads them) shows nothing; left:
  emu64 -> pc_gx -> GL (vertex conversion, batching, modelview uniform dirty tracking), or actors whose matrix
  count changes between frames (joint check skipped).
- Suggested next: same machine, Windows build under Wine. Happens there too -> machine/driver/GL side; not -> the
  native Linux build.
- Windows build: user watched the ocean title demo for a long time, nothing. Treating it as native-Linux-only.
- TEMP patch in the tree (revert by hand): `src/game/m_titledemo.c` `mTD_demono_get` always returns
  `mEv_TITLEDEMO_START2` (the rain demo, `mEnv_NowWeather`) under `#ifdef TARGET_PC`.

## Fourth run (2026-10-17, rain demo forced, native Linux)
Very consistent on native Linux, never seen in the Windows build under Wine on the same machine (same host GL
driver). Two fly-bys, one in the last ~2 s (log ends t=14.3 s): that window has only EFFECT_CONTROL 0x21 `draw`
lines (first effect changes). Probe again blind -> the jump is after the game's matrices (emu64 / pc_gx / GL) or
in something the probe doesn't key on. Rendering is single-threaded (only the audio producer is a real thread).
Proposed bisect: SDL_VIDEODRIVER=x11 (windowing path), a -O0 Linux build (compiler/UB), then a GL-side probe in
pc_gx (per vertex array pointer: first vertex through the current position matrix, jump between frames).

## -O0 vs -O2 (2026-10-17)
User: -O2 Linux build shows it in most runs within ~1 s of the (rain) title demo; -O0 never.
Sandbox automation (Linux build in linroot, Xvfb + llvmpipe):
- New debug flags: `--dump-frames N` (frames/NNNNN.ppm, half size, pc_render_target.c), `--fixed-clock`
  (osGetTime advances exactly 1/60 s per VIWaitForRetrace), `--jitter-clock` (0.8-1.2x per frame, fixed seed).
  With `--time 12:00:00 --date 4/10/2026` runs are frame-for-frame repeatable (the qrand seed is osGetCount; the
  start time must be fixed to the second). Scripts: scratchpad run.sh / cmp.py (not kept).
- TEMP hook in pc/CMakeLists.txt: regex lines in pc/o0_files.txt (main repo, so it travels with a branch) build matching sources at -O0.
- Result: -O0 vs -O2 bit-identical for 600 frames: fixed clock 640x480, jitter 640x480, jitter 1280x800
  (render 1536x960). Not reproducible in the sandbox.
- Left: real GPU/driver, real timing, or a race with the audio producer thread (only other thread; runs the
  jaudio engine, Jac_UpdateDAC, concurrently with the game). Next: user-side bisect with pc/o0_files.txt on a bugfix branch; round 1
  candidates audio (jaudio_NES, pc_audio) vs render path (emu64.c, pc_gx*, pc_mtx, sys_matrix, c_keyframe).

## Related? Dropped furniture leaf flies off (2026-10-17, user)
In the house, dropping a furniture leaf very often makes the leaf fly to the top left of the screen, out of
sight, and the furniture then appears where it should (instead of the leaf dropping onto that spot). Seen on the
-O2 build before the o0 bisect started. Native Linux only (never on Windows). A much
more repeatable test case than the title demo.
- Code notes (not traced to the end): indoors the player's held/moving item is drawn via
  `shop_goods_clip->single_draw_proc(game, item, item_pos_p, ...)` from `m_player_draw.c_inc:348-370`, with
  item_pos_p = pickup / pickup_jump item_pos, scoop_pos or left_hand_pos (`Matrix_Position_VecX(1100, ...)` in a
  skeleton draw callback, m_player_draw.c_inc:95). The room actor draws a separate leaf (`aMR_DrawLeaf`, set by
  pickup / pickup_jump via set_leaf_proc) only on frames it exists -> matrix count changes, so the probe's joint
  check skips it. In a room, world (0,0,0) is the top-left corner: "flies to the top left" fits a zeroed / unset
  item position. Which player action the inventory "drop" uses indoors: not checked yet.

---
_Migrated from the legacy notes repository (research/linux_flying_actors.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._

_Code, test and tool paths mentioned above still live in the legacy notes repository; see the migration report for the pending code move._
