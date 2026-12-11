# Render-test scenes

How to see a change in the real game without driving it by hand: `--render-test <scene>` runs the PC build on its
own (clock on frames, offline built-in slot_data, Start Game and the new-town talk by themselves), does one action,
saves the render target as `render_test/<scene>.png` at a frame and quits. Everything lives in
`pc/src/pc_automated.c`. Use it for anything that draws (menus, actors, items, palettes) where a harness walk is
fragile: a pi report that says "couldn't reach it in the harness" is the case this exists for.

## Running one
- One shot with the fixture town (copied fresh each run), PNG under `ignore/out/tests/render/out/`:
  the pattern is [stereo_shot.py](stereo_shot.py) (`render_check.run(name, BUILD, args, scene=...)` with one
  `Displays(1)`); copy it for a new scene. Build first (`./scripts/chroot_build.sh`, output
  `ignore/out/ac_build32/bin`).
- All scenes against a reference build: [render_check.py](render_check.py) `compare` (see its header; `--render-list`
  prints the scenes). A new scene has no reference image until the reference is rebuilt (`set-ref`).
- By hand: `AnimalCrossing.exe --render-test <scene> [frame] [--render-save <save dir>]`; a big frame (999999)
  keeps the window open. Without `--render-save` it builds a new town first (slower).

## The scene table
`s_scenes[]` is the only list. Fields: `name`, `town` (1 = go to town; `frame` then counts from arriving), `act`
(what to do `RT_ACT_FRAME` = 30 frames after arriving), `frame` (shot frame), `hour`, `month/day/year`, `rain/snow`,
`msaa`, `scale`, `uber`. 0 = default (noon 2026-06-15, the day's weather, settings.ini).

Existing scenes (2026-11-27): `title`, `town` (+ `_evening`, `_night`, `_rain`, `_snow`, `_msaa4`, `_scale1`,
`_integer`), `house`, `nook`, `museum` (door scene changes), `pause` (PC pause menu), `map`, `inventory`
(+ `_msaa4`), `letter`, `letter_hint` (a built letter opened like "Read"), `flower_bugs` (FG flowers + insects placed
in front of the player), `ground_items` (FG items placed), `nes` (NES emulator), `stereo` (house stereo song grid in
the field, `--radio-owned` / `--radio-ap`), and `*_uber` variants.

## Adding a scene
1. Add an `RT_*` value to the enum and a row to `s_scenes[]` (one comment line saying what the shot shows).
2. Add a `case` to the `switch` in `pc_automated_play` (runs once, in town, at arrival + 30 frames). Patterns there:
   - scene change like a door: `go_inside(play, SCENE_..., x, z)`;
   - a submenu straight from the field: `mSM_open_submenu(&play->submenu, mSM_OVL_..., ...)` then
     `player_menu_opened(play)` (map, inventory, stereo);
   - put things in the world in front of the player: `mFI_SetFG_common(item, pos, TRUE)` on unit centres
     (`mFI_Wpos2UtCenterWpos`), insects via `insect_clip->make_insect_proc` (flower_bugs, ground_items);
   - call the feature's own entry point, the way the game or AP tick would (e.g. a trap's apply function).
3. AP-only state: the run is offline (built-in slot_data forces AP features off), so fake what the scene needs
   through a small facade setter meant for test runs (example: `pc_ap_radio_test` in `pc_ap_logic.c`, fed by the
   `--radio-*` flags parsed in `pc_main.c` -> `pc_automated_set_radio`). Keep it unreachable outside
   `g_pc_automated`.
4. Settings the run forces: `pc_automated_settings_loaded` (e.g. `disable_resetti = 1`; a scene that needs Resetti
   must undo that for itself).
5. Test it: the one-shot script, look at the PNG. If the scene takes options, add them to `pc_main.c --help` and
   `records/private/tooling.md`.

## Limits
- PC only (GC: the Dolphin harnesses in `scripts/gc/`, frame dumps per `records/private/tooling.md`).
- Input during a render test is not driven; it shows one state. Several states = several scenes or a frame argument.
- Time runs on frames, so animations land on the same frame every run (comparisons are stable).
