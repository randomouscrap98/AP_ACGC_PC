# scripts

Build, test and AP-loop helpers. Paths are found from the script's own location: the repo root is `..` from
this directory, and local scratch (Archipelago clone, rootfs exports, venvs, test output) lives in `ignore/`.

- [chroot_build.sh](chroot_build.sh): build in the exported image (`ignore/debroot`) via a user namespace + chroot,
  output in `ignore/out/ac_build32` (`/out`). `CB_ROOT=ignore/linroot` for the native Linux image.
- [nin_build.sh](nin_build.sh): Nintendont fork build (`build_nintendont.sh` in debroot, pinned devkitPro packages
  in `ignore/out/devkitpro`, output `ignore/out/ac_nin_out`).
- [nin_zip_shim](nin_zip_shim): stand-in `zip` for nin_build.sh (debroot has none).
- [procs.sh](procs.sh): list processes matching a pattern without matching itself (use instead of `pgrep -f`;
  exit 1 = none, for wait loops).
- [ap_env.sh](ap_env.sh): sourced: enters `ignore/Archipelago` with its venv (`ignore/out/claude_venv/sandbox`,
  `~/ap_output`, port 38282 in the sandbox).
- [ap_generate.sh](ap_generate.sh) / [ap_server.sh](ap_server.sh) / [ap_options.sh](ap_options.sh): generate a seed,
  host it, or open the Options Creator.
- [gc/](gc/index.md): GameCube / Dolphin harnesses (build, disc, Dolphin + DME runner, pad input, feature checks).
- [wii/](wii/index.md): Wii hardware rounds (`wii_round.sh`, `wii_ap_client.py`).

Host provisioning (`restore.sh`, `export_rootfs.sh`, `linroot_setup.sh`) lives in
[`records/private/tooling/`](../records/private/tooling/) because it is specific to the user's machine.
