#!/usr/bin/env python3
# Texture pack test (pc_texture_pack.c) on both renderers, with a generated pack (texpack_gen.py, names.txt): every
# DDS flavour the loader takes, on textures of the scene. Runs (render_check.py's run(), fixture save):
#   gl_none          OpenGL, no pack (the pack must change the image)
#   gl / vk          OpenGL / Vulkan with the pack, loaded on demand: each must log every file as loaded, and
#                    look the same (identical or close, like render_check vulkan)
#   vk_pre1          Vulkan, preload_textures = 1: same image as vk
#   vk_pre2a / b     Vulkan, preload_textures = 2 twice (a writes texture_pack/texture_cache.bin, b loads it): same
#                    image as vk, b says it loaded from the cache
# Run with Pillow:  uv run -q --with pillow python tests/texpack/texpack_check.py [check]
# Output in ignore/out/tests/texpack/out/: the pack, logs, PNGs, sheet.png (gl_none | gl | vk).
#   discover [scene]  one OpenGL run with a dummy pack, prints the textures the scene asked for (largest first)
#                     as names.txt candidates. Needs the "[TexturePack] MISS" log line in pc_texture_pack.c's
#                     lookup (a temporary patch: see research/texture_pack_test.md)
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "render"))
import render_check as rc  # noqa: E402

from PIL import Image  # noqa: E402

SCENE = "town"
OUT = os.path.join(HERE, "../../ignore/out/tests/texpack/out")  # ignore/out/tests/texpack/out
PACK = os.path.join(OUT, "texture_pack")
NAMES = os.path.join(HERE, "names.txt")
CLOSE_SHARE = 0.01


def setup(pack, settings=""):
    def f(game):
        if pack:
            shutil.copytree(pack, os.path.join(game, "texture_pack"))
        if settings:
            with open(os.path.join(game, "settings.ini"), "a") as s:
                s.write(settings)
    return f


def log(name):
    return open(os.path.join(rc.OUT, name + ".log"), errors="replace").read()


def discover(scene):
    dummy = os.path.join(OUT, "dummy_pack")
    shutil.rmtree(dummy, ignore_errors=True)
    os.makedirs(dummy)
    # Parses as a pack entry (so lookups run) but matches nothing
    open(os.path.join(dummy, "tex1_8x8_0000000000000000_14.dds"), "wb").close()
    rc.run_all([("tp_discover", rc.BUILD, rc.scene_args(scene), scene, setup(dummy))])
    names = sorted(set(re.findall(r"\[TexturePack\] MISS (\S+)", log("tp_discover"))),
                   key=lambda n: -int(n.split("_")[1].split("x")[0]) * int(n.split("_")[1].split("x")[1]))
    if not names:
        print("no MISS lines: is the temporary log line in pc_texture_pack.c built in?")
        return 1
    print(f"{len(names)} textures asked for in {scene}, largest first:")
    print("\n".join(names[:40]))
    return 0


def check():
    shutil.rmtree(PACK, ignore_errors=True)
    subprocess.run([sys.executable, os.path.join(HERE, "texpack_gen.py"), NAMES, PACK], check=True)
    files = sorted(os.listdir(PACK))
    cache_dir = os.path.join(OUT, "cache_pack")

    def keep_cache(game):
        shutil.rmtree(cache_dir, ignore_errors=True)
        shutil.copytree(os.path.join(game, "texture_pack"), cache_dir)

    args = rc.scene_args(SCENE)
    vk = args + ["--renderer", "vulkan"]
    pre1 = "preload_textures = 1\n"
    pre2 = "preload_textures = 2\n"
    first = rc.run_all([
        ("tp_gl_none", rc.BUILD, args, SCENE, None),
        ("tp_gl", rc.BUILD, args, SCENE, setup(PACK)),
        ("tp_vk", rc.BUILD, vk, SCENE, setup(PACK)),
        ("tp_vk_pre1", rc.BUILD, vk, SCENE, setup(PACK, pre1)),
        ("tp_vk_pre2a", rc.BUILD, vk, SCENE, setup(PACK, pre2), keep_cache),
    ])
    pngs = dict(zip(["gl_none", "gl", "vk", "vk_pre1", "vk_pre2a"], first))
    if os.path.isdir(cache_dir):
        pngs["vk_pre2b"] = rc.run_all([("tp_vk_pre2b", rc.BUILD, vk, SCENE, setup(cache_dir, pre2))])[0]
    bad = 0

    def fail(msg):
        nonlocal bad
        bad += 1
        print("FAIL " + msg)

    for k in ("gl_none", "gl", "vk", "vk_pre1", "vk_pre2a", "vk_pre2b"):
        if not pngs.get(k):
            fail(f"no image: {k} (log: ignore/out/tests/render/out/tp_{k}.log)")
    if bad:
        return 1
    # Every file loaded on demand, on both renderers
    for k in ("gl", "vk"):
        # Paths as the game prints them (texture_pack\name on Windows)
        loaded = set(re.split(r"[\\/]", p)[-1]
                     for p in re.findall(r"\[TexturePack\] Loaded HD \S+ \(was \S+\): (\S+)", log("tp_" + k)))
        missing = [f for f in files if f not in loaded]
        if missing:
            fail(f"{k}: not loaded: {' '.join(missing)}")
        else:
            print(f"ok   {k}: all {len(files)} files loaded")
    # Preload: every file at startup (1: one by one, 2a: and writes the cache, 2b: from the cache)
    for k, pattern in (("vk_pre1", r"\[TexturePack\] Preloaded (\d+)/"), ("vk_pre2a", r"\[TexturePack\] Wrote cache: (\d+)"),
                       ("vk_pre2b", r"\[TexturePack\] Loaded (\d+) textures from cache")):
        m = re.search(pattern, log("tp_" + k))
        if not m or int(m.group(1)) != len(files):
            fail(f"{k}: expected {len(files)} textures from /{pattern}/, got {m.group(0) if m else 'no line'}")
        else:
            print(f"ok   {k}: {m.group(0)}")
    # Images
    r = rc.difference(pngs["gl_none"], pngs["gl"])
    if r is None or r[0] == 0:
        fail("gl: the pack didn't change the image")
    else:
        print(f"ok   gl: the pack changed {r[0]} pixels")
    # OpenGL vs Vulkan: off by 1 (driver rounding) like render_check's "close", but up to CLOSE_SHARE of the pixels:
    # the checkerboards put a filtered colour edge every 8 texels (0.18% seen, llvmpipe vs lavapipe). Preload runs:
    # identical to on-demand loading
    for a, b, close in (("gl", "vk", True), ("vk", "vk_pre1", False), ("vk", "vk_pre2a", False),
                        ("vk", "vk_pre2b", False)):
        r = rc.difference(pngs[a], pngs[b])
        ok = r is not None and (r[0] == 0 or (close and r[2] <= rc.CLOSE_MAX and r[0] <= r[1] * CLOSE_SHARE))
        if r is None:
            print(f"FAIL sizes differ  {a} vs {b}")
        elif r[0] == 0:
            print(f"ok   identical  {a} vs {b}")
        else:
            print(f"{'ok   close' if ok else 'DIFF'} {r[0]}/{r[1]} pixels ({100 * r[0] / r[1]:.2f}%), max {r[2]}  {a} vs {b}")
        bad += not ok
    tw, th = rc.W // 2, rc.H // 2
    sheet = Image.new("RGB", (tw * 3, th))
    for x, k in enumerate(("gl_none", "gl", "vk")):
        sheet.paste(Image.open(pngs[k]).convert("RGB").resize((tw, th)), (x * tw, 0))
    sheet.save(os.path.join(OUT, "sheet.png"))
    print("sheet: ignore/out/tests/texpack/out/sheet.png (no pack | OpenGL | Vulkan)")
    print("PASS" if not bad else f"{bad} failed")
    return 1 if bad else 0


def main():
    argv = sys.argv[1:]
    os.makedirs(OUT, exist_ok=True)
    os.makedirs(rc.OUT, exist_ok=True)
    rc.DISPLAYS = rc.Displays(2)
    try:
        if argv[:1] == ["discover"]:
            return discover(argv[1] if len(argv) > 1 else SCENE)
        if argv in ([], ["check"]):
            return check()
        print("usage: texpack_check.py [check] | discover [scene]")
        return 2
    finally:
        rc.DISPLAYS.close()


if __name__ == "__main__":
    sys.exit(main())
