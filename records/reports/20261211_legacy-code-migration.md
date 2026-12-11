# Legacy code migration

_Report date: 2026-12-11._

## Summary

The runnable code left in `ignore/claude` after the notes migration now lives in the outer repo. The source folder
was copied, never modified or deleted; the user will delete it. Nothing in the tracked repository, build scripts,
tests or agent instructions needs `ignore/claude` any more.

Layout:

- `tests/` — the whole test tree, including `compat/`, `render/fixture_save/`, `ui_shot/`, `apworld/`, `gc/`,
  `nes/`, `shaders/` and `texpack/`.
- `scripts/` — generic build/test/AP-loop helpers, GC and Wii harnesses.
- `tools/ap/` — ROM/data tools and research helpers.
- `records/private/tooling/` — host/machine-specific provisioning (`restore.sh`, `export_rootfs.sh`,
  `linroot_setup.sh`); not committed.
- `ignore/probes/` — obsolete one-off probes, wiki config and the old GC configure helper; gitignored local scratch.

## What moved

### Tests

- All `test_*.c` / `test_*.cpp`, their `.flags`, `test.h`, `slot_data_upgrade_cases.json`,
  `tables_0_5_0.h`, the `ap/`, `apworld/`, `compat/`, `gc/`, `nes/`, `render/`, `shaders/`, `texpack/` and
  `ui_shot/` trees, including fixtures.
- `tests/compat/` keeps the 0.5.0–0.6.0 frozen fixtures (6.5 MB); `tests/render/fixture_save/` keeps the town
  fixture (480 KB).

### Scripts

- Kept in `scripts/`: `ap_env.sh`, `ap_generate.sh`, `ap_server.sh`, `ap_options.sh`, `chroot_build.sh`,
  `nin_build.sh`, `nin_zip_shim`, `procs.sh`, `gc/*`, `wii/*`.
- Host provisioning moved to `records/private/tooling/`: `restore.sh`, `export_rootfs.sh`, `linroot_setup.sh`.
- Retired to `ignore/probes/scripts/`: `mkdocs.yml`, `mkdocs_hooks.py`, `gc/gc_configure.py`,
  `gc/fallback_units.txt` (superseded by `configure.py --non-matching`).

### Tools

- Kept in `tools/ap/`: `crash_decode/`, `event_schedule/`, `gc_disc.py`, `gc/*`, `ground_map/`, `item_gen/`,
  `msg_dump/`, `nes_dump/`, `paper_dump/`, `save_dump/`, `start_ref/`, `wii_card.py`, `wii_iso.py`, `wii_ram.py`,
  `wiiload.py`, `ap_peek/`.
- Retired to `ignore/probes/tools/`: `pal_probe/`, `flyby/`, `ap_logo/`, `gpu_probe/`, `item_tex/`,
  `catalog/not_for_sale.py`, `title_text.py`, `png_shrink.py`, `wiki_links.py`.

### Trials

`trials/` was already copied to `records/discussions/` in the notes migration. It was not copied again.

## Path changes

- Test sources use repo-root-relative includes: `../../../pc/src/...` became `../../pc/src/...`; the nested
  `tests/nes/nes_harness.c` uses `../../pc/...`.
- Runners compute the repo root from their new location and keep local scratch under `ignore/out/...`
  (`IGN="$REPO/ignore"`).
- Runtime fixture paths that are relative to the test working directory (`ignore/out/tests/out`) were adjusted to
  `../../../../tests/...`.
- 27 source files contained machine-specific `/home/...` paths. Every file kept in the repo now derives the repo
  from its script location; no host path or username is committed. The copies left in `ignore/probes/` keep their
  original local paths because they are scratch references.
- `ap_env.sh` still clones/links Archipelago under `ignore/Archipelago`, and `chroot_build.sh` still uses
  `ignore/debroot`; those are local scratch, not `ignore/claude`.

## Docs and agent instructions

- `docs/reference.md`, `docs/CHANGELOG.md` and `docs/port_bugs.md` now use the new paths.
- Source comments in `pc/include/pc_ap_hint.h`, `pc/include/pc_ap_beach_hint.h`,
  `gc/include/gc_ap_mailbox.h` and `nintendont/kernel/ap_server.c` point at `records/research/` or the new tools.
- `CLAUDE.local.md`, `.claude/skills/wrapup/SKILL.md` and `.claude/settings.local.json` now describe the
  `tests/`/`scripts/`/`tools/ap/`/`records/` layout and no longer commit `ignore/claude`.
- `records/todo.md` no longer has a "Legacy code migration pending" section; the remaining action is the user
  deleting the old folder.
- Historical reports/research keep their old paths as written; this report is the mapping. The migration report's
  now-stale "Still to migrate: code" section is removed by its patch.

## Verification

Measured in the sandbox on 2026-12-11:

- `tests/run.sh` full run: all 55 test executables compile (`build_failed` empty); the C unit tests cannot run in
  this harness because `wine` is not installed (all report exit 127). The apworld part of the same run passed:
  sphere checks for every yaml (12 seeds each, 0 failures), Universal Tracker regeneration (0 failures), compat
  fixtures 0.5.0–0.6.0, and `check_apworld_sync`.
- `tests/shaders/check.sh`: all GLSL 3.30 / Vulkan SPIR-V compile and validation checks pass.
- `scripts/chroot_build.sh`: enters the exported rootfs with the new root calculation.
- `scripts/ap_env.sh`: sources the venv, enters `ignore/Archipelago`, and finds the apworld link.
- Every copied Python file byte-compiles; every copied shell script passes `sh -n`.
- `ignore/claude` was not modified. Its git tree was clean at `6e52f0a` before and after.

Runtime suites that still need the user's sandbox (wine/Xvfb/Dolphin): C unit tests, `ap_config.sh`,
`ap_rig.sh`, the UI/render/texpack/NES harnesses and the GC/Wii harnesses.

## Provenance

The source tree was copied, then paths were rewritten. `records/private/migration/code-manifest.tsv` lists every
source file under `ignore/claude/{tests,scripts,tools,trials}` with its destination and source SHA-256, so the
original content can be checked against the git bundle after the folder is deleted.
