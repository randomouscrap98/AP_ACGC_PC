# Texture pack test

Reproducible check of the Dolphin-style texture pack loader (`pc/src/pc_texture_pack.c`) on both renderers, with a
generated pack: no real pack needed. Built 2026-11-14 (user asked for a reproducible test).

## Running it
    uv run -q --with pillow python ignore/claude/tests/texpack/texpack_check.py

About 6 runs of the `town` render-test scene (fixture save), two at a time, ~5 min. Output in
`ignore/out/tests/texpack/out/` (pack, `sheet.png` = no pack | OpenGL | Vulkan); logs in `ignore/out/tests/render/out/tp_*.log`.

- `gl_none` vs `gl`: the pack changes the image (1138753 of 1228800 pixels at 1280x960).
- `gl`, `vk`: every pack file logged as loaded on demand.
- `gl` vs `vk`: off by at most 1 in at most 1% of the pixels (0.18% seen: the checkerboards put a filtered edge
  every 8 texels; render_check's 0.1% is tuned for normal scenes).
- `vk_pre1` (preload 1), `vk_pre2a` (preload 2, writes `texture_pack/texture_cache.bin`), `vk_pre2b` (preload 2
  from that cache): all files preloaded / cached, images identical to `vk`.

## Pieces
- `names.txt`: "flavour file-name" lines. Ten textures that each change the town shot on their own (pixel counts in
  the file), covering every DDS layout `load_dds_file` takes (legacy 32-bit RGBA, legacy DXT1 / DXT5, DX10 BC1 /
  BC3 / BC7 / R8G8B8A8 / B8G8R8A8), a non-palette texture (I4) and a palette wildcard name (`_$_`). Names are XXH64
  hashes of ROM texture data, so they don't change.
- `texpack_gen.py`: writes each file at 2x the game texture (the HD path) as a two-colour checkerboard of 8x8 cells;
  solid 4x4 blocks, so the BC encoders are a few lines; colours exact in every format (BC7: odd channel values so the
  shared endpoint bit is 1). Checked against Pillow's DDS decoder (all but DX10 BGRA, which Pillow lacks).
- `render_check.run` got `setup` / `keep` hooks (copy files into the game copy, keep files before it is deleted).

## Finding visible textures (only if names.txt needs redoing)
Lookups happen once per decoded texture (the game's texture cache), not per frame, so a log can't tell which
textures are in the shot. What worked:
1. Temporary patch in `pc_texture_pack_lookup`, after `cache_key` is computed (never commit it):
   `printf("[TexturePack] MISS tex1_%dx%d_%016llx[_%016llx]_%u.dds\n", ...)` with data hash, TLUT hash (if any),
   fmt. `texpack_check.py discover [scene]` runs a scene with a dummy pack (lookups only run with a pack loaded)
   and lists the names (153 for town).
2. Pack of all of them changes almost the whole image; then groups of 16, then single textures in the groups that
   changed the image (ad-hoc runs with `setup`), keep the ones with big pixel counts. 48 single runs ~ 30 min at -j 2
   (-j 4 failed: windows not created under Wine).

## Findings
- On-demand loading worked on Vulkan before this test (first runs). Preload (`preload_textures` 1 / 2) was never
  called on Vulkan: the Vulkan branch of window setup in `pc_main.c` returned before it. Fixed 2026-11-14 (user kept it) by calling `pc_texture_pack_preload_all` there too; the test's preload checks fail
  without it.

## Real pack, preload on Vulkan (2026-11-22)
User report (0.7.0-rc2, Linux, Vulkan, `preload_textures` on): segfault in a shared library (null + 0x30) ~9 s
after start, inside `pc_platform_init` (crash report had no os/gpu/modules: `pc_crash_init_info` runs after it).
Preload off = fine. Pack: "ACHD V25.zip" (`ignore/`), 19078 DDS, 1.2 GB unpacked, unzipped into `linroot/game/texture_pack`.

Native Linux build (HEAD), title render-test:
- RADV GFX1100 (dGPU) and GFX1036 (iGPU), Mesa 22.3.6: preload 1 and 2 (cache write 1.25 GB, then cache read) all
  fine, ~0.8 s, 18563/19074 loaded (rest = duplicate keys). VmSize 490 MB without preload, 547 MB with.
- lavapipe (i686): 16042 loaded, 2593 failed, then ROM loading fails ("No ROM data found") = 32-bit address space
  exhausted (lavapipe keeps textures in process memory). No segfault, error box instead.
- So: a driver that keeps texture memory in the process runs out of the 4 GB with this pack; the user's driver
  probably does that and crashes instead of failing. Not confirmed (user's GPU/driver unknown).

---
_Migrated from the legacy notes repository (research/texture_pack_test.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
