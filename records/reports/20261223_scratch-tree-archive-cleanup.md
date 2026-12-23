# Scratch tree archive cleanup (2026-12-23)

Audit of the gitignored scratch area (scratch outputs under `out/` plus the two chroot rootfs
dirs), followed by a one-off archive+delete of old runs. No tracked file changed; no commit.

## Audit: what is steady state vs. old runs

Measured on 2026-12-23 before cleanup (scratch `out/` = 13G, 228,816 files):

**Recreated by normal builds/tests (~2.1G; ~2.7G with Nintendont):**

| Item | Size | Written by |
|---|---|---|
| `tests/out` | 29M | `tests/run.sh` (wiped per run) |
| `tests/.wine` | 396M | Wine prefix (one-time; `tests/run.sh`, ui_shot) |
| `ac_build32` | 158M | `scripts/chroot_build.sh` / `build_mingw.sh` |
| `ac_gc_build` | ~0.93G fresh (176M source copy + 755M build) | `scripts/gc/gc_build.sh` |
| `claude_venv` | 293M | `scripts/ap_env.sh` (uv + pip, network) |
| `gc_venv2` | 202M | Dolphin Python env; **no setup script targets it** (`dolphin_setup.sh` still makes the dead musl `gc_venv`) |
| `tests/ap*`, `tests/nes`, `tests/shaders`, `tests/texpack` | ~48M | respective harnesses |
| `gc/disc_vanilla` + `gc/disc_build` | 34M | `gc_disc_build.sh` (vanilla extracted once from user CISO) |
| `devkitpro` | 591M | only `scripts/nin_build.sh` (re-downloads pinned pkgs) |

Notes:
- `tests/render/render_check.py` with parallel workers leaves one ~400M Wine prefix copy per
  worker under `render/out/wine/` (currently 3 = 1.3G); serial runs use `tests/.wine` directly.
- `out/tools/*` are tool caches/dumps (re-dumpable); `tests/apworld/.venv-musl*` and the musl
  `gc_venv` are dead since the Arch container move.

**Old one-off runs / superseded trees (~10G, not recreated by normal runs):**

| Item | Size | Notes |
|---|---|---|
| `tests/ui_shot` | 2.6G | 25 `game_out*` dirs from Oct/Nov; each harness recreates only its own ~90M dir |
| `tests/render/out` | 1.7G | 1.3G stale parallel wine prefixes + 187M leftover game dirs (normally rmtree'd); real png/log ~200M |
| `pi_*`, `lr_shot`, `traps` | ~2.5G | old agent/probe scratch |
| `gc_build`, `gc_base`, stale `ac_gc_build/out` | 1.44G | superseded build trees (Nov 19), unreferenced |
| `gc/*` old outputs | ~0.6G | `shots` 262M, `dolphin_user` 236M (incl. 240M `.avi`), `user_iso`, `patch`, e2e logs |
| dead venvs (`gc_python`, `tests/**/.venv-musl*`, `gc_venv`, `tabs_venv`) | ~0.48G | regenerable, no default dependency |
| `ac-decomp`, `aplite_src`, `sjis`, `tools` | ~0.36G | re-clonable / duplicated (`sjis` copies in `build/tools`) |

## Rootfs check after the Arch container move

- `debroot` (1.1G): **required.** Default `CB_ROOT` of `scripts/chroot_build.sh` (all PC builds
  and `tests/run.sh`) and used by `scripts/nin_build.sh`. Not archived.
- `linroot` (3.6G): **rootfs required** for `--linux` builds/runs (`scripts/index.md`,
  `tests/ui_shot/*_run.py`, `CLAUDE.local.md`, restored by `records/private/tooling/restore.sh`).
  Its `game/` subdir (2.6G, 2.5G of it an old `texture_pack` cache) is rmtree'd and recopied at
  the start of every `--linux` run (`tests/ui_shot/game_run.py:58-69`), so only that was archived.
  Rootfs left in place (1.1G).

## Cleanup performed

One-off script `ignore/archive_oneoffs.sh` (local, not committed) builds a compressed tar of the
old items relative to the scratch dir, verifies it (`zstd -t`/`gzip -t` and sorted `tar -tf` list
equality with the on-disk `find` list), and only then `rm -rf`s; aborts without deleting on any
mismatch. It refuses an existing archive or an archive path inside a target and supports
`--dry-run`. Restore: `tar -xf ARCHIVE -C <scratch dir>`.

Result: archive of ~12G created and verified by the user; scratch `out/` now 2.7G; linroot 1.1G.

## Verification

- `tests/run.sh`: Python/AP portion ran 206 tests OK; 57 C test exes failed with exit 127
  because this agent container has no `wine` on the host (`/usr/bin/wine*` absent). Environment
  limitation, unrelated to the cleanup (no source changed; kept files untouched).
- Other suites (`ap_config.sh`, `ap_rig.sh`, `apworld/run_ut_real.sh`) not run here: they also
  need host Wine / live server. Nothing in the cleanup touches tracked code or test inputs; all
  kept items (`ac_build32`, `ac_gc_build`, `tests/.wine`, venvs, `debroot`, `linroot` rootfs)
  remain present.

## Open

- `gc_venv2` has no replacement setup script (dolphin_setup.sh targets the dead musl venv);
  worth fixing if the GC harness is rebuilt from scratch.
- Parallel `render_check.py` wine-prefix copies grow under `render/out/wine/` (disposable;
  remove or clean in the script).
