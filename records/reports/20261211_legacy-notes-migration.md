# Legacy notes migration

_Report date: 2026-12-11._

## Summary

The old notes repository at `ignore/claude` was migrated into the records layout without deleting or modifying the source. The work was split by purpose instead of copied as an archive: facts became research, completed work became release and feature reports, deferred/rejected ideas became discussions, open work became `todo.md`, and local/secret material went to `private/`.

The source repository remains intact at commit `6e52f0a` with a clean working tree. A full git bundle and the original long-form history/plans are preserved under the gitignored `records/private/migration/` directory.

## What moved

### Research

- 103 legacy `research/*.md` documents became dated records research files.
- 9 archived design/finding documents were moved into research where they are still factual reference (AP framework/design, client reference, house loans, save-system notes, intro skip, etc.).
- Mixed documents were left as research and their open/deferred parts are called out from `discussions/README.md` and `todo.md`.
- Evidence images, logs, patches and the flyby-rain capture set were copied next to the research layout; about 7 MB of assets in total.

### Reports

- 7 release-line reports: v1, v2/0.2.x, v3/0.3.x, v4/0.4.x, v5/0.5.x, v6/0.6.0 and the 0.7.0 GameCube/Wii work through rc4.
- 15 feature reports for the larger standalone deliverables: Universal Tracker, text client, render scale, Vulkan, SDL3, GameCube/Dolphin, Nintendont/Wii, beach hints, the shared slot_data parser, Radiosanity, traps/DeathLink, Go mode, unread-mail deletion, River Bridge and Arachnophobia.
- 3 standalone reports: early save-loaded removal, the 0.2.0 player-notes draft, and the 2026-11-20 plan snapshot.
- The old release plans were rewritten into the release reports; the original plan files are kept only in the private migration backup.

### Discussions and open work

- Dropped trials, early overlay alternatives, the manual-randomizer idea, next-steps notes and the open 2026-10-15 code review are under `discussions/`.
- Parked idea research is linked from the discussions README with its status, rather than presented as accepted work.
- Current open work, unseen in-game checks, open decisions and the 1.0 compatibility list are in `todo.md`.

### Living documents

- `docs/CHANGELOG.md`: player-facing changelog.
- `docs/reference.md`: current architecture, protocol, IDs, build/test/release reference.
- `docs/port_bugs.md`: upstream-port bugs and fixes for future PRs.

### History

`history.md` has 268 chronological work-log entries plus report, research and discussion links. The detailed session text is preserved inside the release/feature reports it points to; the raw historical file is in the private migration backup.

### Private

- `private/tooling.md`, `private/worklink.md`, `private/winvm/` (including the VM key), `private/pi-ledger.md`.
- `private/migration/`: 9.7 MB git bundle, original `claude_historical.md`, original release plans, research manifest, and source checksums.

`private/` is ignored by `records/.gitignore` and is not committed.

## Verification

- Source `ignore/claude` was only read; `git status` was clean before and after.
- Every legacy research and archive document has a destination; the research manifest has no missing entries.
- Every dated history section is assigned to a release report and appears in `history.md`; the work log has 268 entries.
- The records link check reports no broken relative links after this report was added.
- The bundle was created with `git bundle create --all` and is 9.7 MB; the legacy repository has 1,314 commits.
- No application code, tests, build files or generated game data were changed by this migration.

## Still to migrate: code

`ignore/claude` still owns the runnable code around the notes:

- `scripts/`: AP environment/generation/server scripts, chroot/build wrappers, GameCube and Wii harnesses.
- `tools/`: ROM/disc readers, probes, generators and research helpers.
- `tests/`: the C unit tests, apworld checks, apclient rig, compatibility fixtures, render/UI/Wii harnesses.
- `trials/`: dropped experiment patches (the notes are now in `discussions/`; the patches were copied there too).

These were deliberately not copied into `records/`, because records is for notes and evidence, and because moving 1,273 test/fixture files is a code change that needs its own build/test pass. The next step is to move generic code to the outer repo (`scripts/`, `tools/`, `tests/`), keep sandbox-only recipes in `private/`, and update the now-living `docs/reference.md` paths. This is also tracked in `todo.md` under "Legacy code migration pending".
