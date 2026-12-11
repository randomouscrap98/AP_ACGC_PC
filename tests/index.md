# tests

Test suites. Output, the wine prefix and venvs go to `ignore/out/tests/` (same layout as here, e.g.
`ignore/out/tests/out` for [run.sh](run.sh)). Sandbox recipes: `records/private/tooling.md`.

- [run.sh](run.sh): unit tests: every `test_*.c` / `test_*.cpp` (includes the real source file, mingw in the chroot,
  headless wine), then [check_apworld_sync.py](check_apworld_sync.py) (apworld vs C tables, generated files) and, on a
  full run, the apworld suite. Shared: [test.h](test.h); per-test extra flags in `test_*.flags`.
- [ap_rig.sh](ap_rig.sh) + `ap/`: the real `ap_client.dll` against a live local server (port 38283; slow).
- [ap_config.sh](ap_config.sh): `ap_config.ini` handling of the real DLL, no server.
- [ap_hint_rig/run.sh](ap_hint_rig/run.sh): `ap_hint_location` against a live local server (port 38285): the hint lands in `ap_hint_get` (beach hints).
- `apworld/`: [run.sh](apworld/run.sh): sphere checks, Universal Tracker regen, compat fixtures, Archipelago's
  test/general; [run_ut_real.sh](apworld/run_ut_real.sh): the real UT; sphere report / compare tools.
- [compat/](compat/index.md): frozen backwards-compat fixtures per release (0.5.0 on).
- [render/](render/index.md): `--render-test` scenes ([how they work, adding one](render/scenes.md)), reference compare,
  one-off shot script.
- `texpack/`: [texpack_check.py](texpack/texpack_check.py): texture pack load/preload/cache on GL and Vulkan.
- `shaders/`: [check.sh](shaders/check.sh): GLSL 3.30 + Vulkan SPIR-V compile and validate.
- `ui_shot/`: [run.sh](ui_shot/run.sh): AP text client screenshots; `*_run.py`: drive the real game under
  Xvfb + wine (keys, mouse, screens) for features (tracker, outdoor furniture, map, storage, fossils, planting, window size).
- `gc/players/`: AP slot of the GC end-to-end test ([scripts/gc/gc_ap_e2e.py](../scripts/gc/gc_ap_e2e.py)).
- `gc/`: [client_tabs_check.py](gc/client_tabs_check.py): GC client Items / Checks tabs (lists + aplite panes, headless Textual; venv setup in its header).
- `gc/`: [wii_check.py](gc/wii_check.py): GC client Wii side (gc_wii.py discovery + card handshake, `/wii`) vs a fake Wii loader on 127.0.0.1 (AP venv, see header).
- [test_pc_ap_slotdata_parse.cpp](test_pc_ap_slotdata_parse.cpp): shared C slot_data parser through both client paths
  (Python `gc_client` upgrade + dumps vs `ap_slotdata_upgrade` + dump): same json and same bytes over every fixture;
  hand-written trap cases. Its Python half is `gc/slot_data_py.py` (run.sh runs it first).
- `gc/`: [check_slotdata.py](gc/check_slotdata.py) + `slotdata_cases/`: second half of test_gc_mailbox
  (mailbox header offsets = gc_client.py constants).
- `nes/`: [run.sh](nes/run.sh): NES emulator harness (fixNES glue) with movie playback.
