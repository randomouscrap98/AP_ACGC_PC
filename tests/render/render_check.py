#!/usr/bin/env python3
# Render checks with the game's automated runs (pc_automated.c: clock and audio on frames, offline, no input).
# Each run: fresh game copy (ROM + fonts from build/windows32/bin, read only; the build on top), Wine on one of
# the Xvfb displays, `--render-test <scene>`, wait for it to quit, keep render_test/<scene>.png. Scene names come
# from the build (`--render-list`), so the list lives only in pc_automated.c. Town scenes load fixture_save/.
# Run with Pillow:  uv run -q --with pillow python tests/render/render_check.py [-j N] <command>
#   -j N                        N runs at once, each on its own Xvfb and Wine prefix (default 2; -j 1 for clean
#                               ms/frame). Wine can't share a prefix (one wineserver) across X displays, so workers
#                               after the first use copies in out/wine/<n> (425 MB each, made once)
#   scenes                      the build's scene list
#   repeat <scene|all> [frame]  each scene twice on the build, expect identical pixels
#   set-ref                     copy the build (ignore/out/ac_build32/bin) to the reference (ignore/out/ac_render_ref)
#   compare [scene...]          every scene (or these) on the reference and the build: identical / close (passes:
#                               every channel within CLOSE_MAX, at most CLOSE_SHARE of the pixels; driver float
#                               rounding, e.g. uniform blocks vs loose uniforms) / how different;
#                               out/compare/<scene>_{ref,new,diff}.png + sheet.png (ref | new | diff, a row each)
#   vulkan [scene...]           like compare, but the build against itself: OpenGL (ref) vs --renderer vulkan
#                               (new; Wine's Vulkan = Mesa lavapipe here)
#   stats [scene...]            one run each: the shot frame's counts (draws, fans, lines, points, EFB copies), the
#                               same summed over the whole run, and ms/frame (coarse: wall time under Wine +
#                               llvmpipe, boot and loading included, other runs competing with -j > 1)
#   generate DIR                new town saved into DIR (--generate-save), e.g. a new fixture_save
# Output in ignore/out/tests/render/out/.
import concurrent.futures
import os
IGN_OUT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../ignore/out"))  # build caches live in ignore/out
import queue
import shutil
import subprocess
import sys
import time

from PIL import Image, ImageChops

HERE = os.path.dirname(os.path.abspath(__file__))
IGN = os.path.join(os.path.dirname(os.path.dirname(HERE)), "ignore")  # local scratch
REPO = os.path.dirname(IGN)
OUT = os.path.join(IGN, "out/tests/render/out")
FIXTURE = os.path.join(HERE, "fixture_save")
BUILD = os.path.expanduser(IGN_OUT + "/ac_build32/bin")
REF = os.path.expanduser(IGN_OUT + "/ac_render_ref")
FIRST_DISPLAY = 96
# Window size; RC_WINDOW=WxH for one-off checks (e.g. 1100x800: town_integer gets bars). Scenes compare at this size
W, H = (int(v) for v in os.environ.get("RC_WINDOW", "1280x960").split("x"))
TIMEOUT = 300
SLOWER = 1.5  # compare warns when the build's ms/frame is this much over the reference's (reliable at -j 1 only)
PREFIX = os.path.join(IGN, "out/tests/.wine")
ENV = dict(os.environ, WINEPREFIX=PREFIX, WINEDEBUG="-all", WINEDLLOVERRIDES="mscoree,mshtml=d")


class Displays:
    # One Xvfb + Wine prefix per worker for the whole command; a run borrows a free pair (DISPLAY, WINEPREFIX)
    def __init__(self, count):
        self.free = queue.Queue()
        self.servers = []
        self.prefixes = []
        for i in range(count):
            n = FIRST_DISPLAY + i
            prefix = PREFIX if i == 0 else os.path.join(OUT, "wine", str(i))
            if not os.path.isdir(prefix):
                shutil.copytree(PREFIX, prefix, symlinks=True)
            self.prefixes.append(prefix)
            self.servers.append(subprocess.Popen(["Xvfb", f":{n}", "-screen", "0", f"{W}x{H}x24"],
                                                 stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL))
            self.free.put((f":{n}", prefix))
        for i in range(count):
            sock = f"/tmp/.X11-unix/X{FIRST_DISPLAY + i}"
            for _ in range(100):
                if os.path.exists(sock):
                    break
                time.sleep(0.05)

    def close(self):
        for prefix in self.prefixes:
            subprocess.run(["wineserver", "-k"], env=dict(ENV, WINEPREFIX=prefix))
        for x in self.servers:
            x.kill()
            x.wait()


DISPLAYS = None


def scenes(build):
    out = subprocess.run(["wine", "AnimalCrossing.exe", "--render-list"], cwd=build, env=ENV, capture_output=True,
                         text=True).stdout
    return [line.strip() for line in out.splitlines() if line.strip()]


def run(name, build, game_args, scene=None, setup=None, keep=None):
    # One game run; returns the PNG (copied to out/<name>.png) or None; True without a scene (generate).
    # name is unique per run: the game copy, log and PNG are named after it. setup(game dir): called before the
    # launch (extra files, settings.ini lines); keep(game dir): called before the game copy is deleted
    game = os.path.join(OUT, name + "_game")
    shutil.rmtree(game, ignore_errors=True)
    for d in ("rom", "fonts"):
        shutil.copytree(os.path.join(REPO, "build/windows32/bin", d), os.path.join(game, d))
    shutil.copytree(build, game, dirs_exist_ok=True)
    open(os.path.join(game, "settings.ini"), "w").write(
        f"[Graphics]\nwindow_width = {W}\nwindow_height = {H}\nvsync = 0\n")
    if setup:
        setup(game)
    disp, prefix = DISPLAYS.free.get()
    start = time.time()
    try:
        subprocess.run(["wine", "AnimalCrossing.exe", "--verbose"] + game_args, cwd=game,
                       env=dict(ENV, DISPLAY=disp, WINEPREFIX=prefix), timeout=TIMEOUT,
                       stdout=open(os.path.join(OUT, name + ".log"), "w"), stderr=subprocess.STDOUT)
    except subprocess.TimeoutExpired:
        print(f"  {name}: timed out after {TIMEOUT} s")
    finally:
        DISPLAYS.free.put((disp, prefix))
    if scene is None:
        print(f"  {name}: done in {time.time() - start:.0f} s (log: out/{name}.log)")
        return True
    png = os.path.join(game, "render_test", scene + ".png")
    if not os.path.exists(png):
        print(f"  {name}: no {scene}.png (log: out/{name}.log)")
        return None
    dst = os.path.join(OUT, name + ".png")
    shutil.copy(png, dst)
    if keep:
        keep(game)
    shutil.rmtree(game, ignore_errors=True)
    return dst


def run_all(jobs):
    # jobs: (name, build, args, scene) tuples, run on the displays; results in the same order
    with concurrent.futures.ThreadPoolExecutor(max_workers=DISPLAYS.free.qsize()) as pool:
        return list(pool.map(lambda j: run(*j), jobs))


def scene_args(scene, frame=None):
    return ["--render-test", scene] + ([str(frame)] if frame else []) + ["--render-save", FIXTURE]


def log_stats(name):
    # The shot frame's counts, the run's, and ms/frame from out/<name>.log ({} if missing)
    stats = {}
    for line in open(os.path.join(OUT, name + ".log"), errors="replace"):
        if line.startswith("[render-test] counts "):
            stats.update((k, int(v)) for k, v in (kv.split("=") for kv in line.split()[2:]))
        elif line.startswith("[render-test] run "):
            stats.update(("run_" + k, int(v)) for k, v in (kv.split("=") for kv in line.split()[2:]))
        elif line.startswith("[render-test] time "):
            stats["ms"] = float(line.split()[2])
    return stats


def difference(a, b):
    # (differing pixels, total, max channel difference, diff image) or None if the sizes differ
    ia, ib = Image.open(a).convert("RGB"), Image.open(b).convert("RGB")
    if ia.size != ib.size:
        return None
    d = ImageChops.difference(ia, ib)
    per_pixel = d.convert("L").point(lambda v: 255 if v else 0)
    diff = per_pixel.histogram()[255]
    peak = max(hi for lo, hi in d.getextrema())
    # Visible: any difference bright red over a dimmed copy of the new frame
    shown = Image.blend(ib, Image.new("RGB", ib.size), 0.7)
    shown.paste((255, 0, 0), mask=per_pixel)
    return diff, ia.size[0] * ia.size[1], peak, shown


# compare only (repeat stays exact): off by at most 1 in a channel, in at most 0.1% of the pixels
CLOSE_MAX = 1
CLOSE_SHARE = 0.001


def is_close(r):
    diff, total, peak, _ = r
    return peak <= CLOSE_MAX and diff <= total * CLOSE_SHARE


def describe(r, allow_close=False):
    if r is None:
        return "FAIL sizes differ"
    diff, total, peak, _ = r
    if diff == 0:
        return "ok   identical"
    label = "ok   close" if allow_close and is_close(r) else "DIFF"
    return f"{label} {diff}/{total} pixels ({100 * diff / total:.2f}%), max {peak}"


def cmd_repeat(args):
    names = scenes(BUILD) if args[0] == "all" else [args[0]]
    frame = int(args[1]) if len(args) > 1 else None
    jobs = [(f"run{k}_{s}", BUILD, scene_args(s, frame), s) for s in names for k in (1, 2)]
    pngs = run_all(jobs)
    bad = 0
    for i, s in enumerate(names):
        a, b = pngs[2 * i], pngs[2 * i + 1]
        r = difference(a, b) if a and b else None
        print(f"{describe(r) if a and b else 'FAIL no image'}  {s}")
        bad += not (r and r[0] == 0)
    return 1 if bad else 0


def cmd_compare(args, ref=REF, new_args=()):
    if not os.path.isdir(ref):
        print(f"no reference: run set-ref first ({ref})")
        return 1
    new_names, ref_names = scenes(BUILD), scenes(ref)
    names = []
    for s in args or new_names:
        if s in ref_names:
            names.append(s)
        else:
            print(f"new  (no reference)  {s}")
    dst = os.path.join(OUT, "compare")
    shutil.rmtree(dst, ignore_errors=True)
    os.makedirs(dst)
    # Each scene's ref and new runs next to each other, so they compete with similar loads
    jobs = [job for s in names
            for job in ((f"ref_{s}", ref, scene_args(s), s), (f"new_{s}", BUILD, scene_args(s) + list(new_args), s))]
    pngs = run_all(jobs)
    rows, bad = [], 0
    for i, s in enumerate(names):
        a, b = pngs[2 * i], pngs[2 * i + 1]
        if not a or not b:
            print(f"FAIL no image  {s}")
            bad += 1
            continue
        r = difference(a, b)
        ms_ref, ms_new = log_stats(f"ref_{s}").get("ms", 0), log_stats(f"new_{s}").get("ms", 0)
        slow = "  SLOWER" if ms_ref and ms_new > ms_ref * SLOWER else ""
        print(f"{describe(r, allow_close=True)}  {s}  ({ms_ref:.2f} -> {ms_new:.2f} ms/frame{slow})")
        if r is None:
            bad += 1
            continue
        shutil.copy(a, os.path.join(dst, s + "_ref.png"))
        shutil.copy(b, os.path.join(dst, s + "_new.png"))
        r[3].save(os.path.join(dst, s + "_diff.png"))
        rows.append([Image.open(a).convert("RGB"), Image.open(b).convert("RGB"), r[3]])
        bad += r[0] != 0 and not is_close(r)
    if rows:
        tw, th = W // 3, H // 3
        sheet = Image.new("RGB", (tw * 3, th * len(rows)))
        for y, row in enumerate(rows):
            for x, im in enumerate(row):
                sheet.paste(im.resize((tw, th)), (x * tw, y * th))
        sheet.save(os.path.join(dst, "sheet.png"))
        print("sheet: out/compare/sheet.png")
    return 1 if bad else 0


def cmd_vulkan(args):
    # compare with the build itself as the reference: OpenGL (ref) vs --renderer vulkan (new)
    return cmd_compare(args, ref=BUILD, new_args=("--renderer", "vulkan"))


def cmd_stats(args):
    names = args or scenes(BUILD)
    run_all([(f"stats_{s}", BUILD, scene_args(s), s) for s in names])
    keys = ["draws", "fans", "lines", "wide_lines", "points", "big_points", "efb_copies", "ms"]
    print(f"{'scene':14}" + "".join(f"{k:>11}" for k in keys))
    for s in names:
        st = log_stats(f"stats_{s}")
        print(f"{s:14}" + "".join(f"{st.get(k, '-'):>11}" for k in keys))
    print("whole run (boot, loading, transitions):")
    run_keys = ["pipelines", "fans", "lines", "wide_lines", "points", "big_points", "efb_copies"]
    print(f"{'scene':14}" + "".join(f"{k:>11}" for k in run_keys))
    for s in names:
        st = log_stats(f"stats_{s}")
        print(f"{s:14}" + "".join(f"{st.get('run_' + k, '-'):>11}" for k in run_keys))
    return 0


def cmd_generate(args):
    # Wine maps the absolute Linux path (Z: drive)
    dst = os.path.abspath(args[0])
    run("generate", BUILD, ["--generate-save", dst])
    ok = os.path.isdir(os.path.join(dst, "card_a"))
    print(("ok   save in " if ok else "FAIL no save in ") + dst)
    return 0 if ok else 1


def main():
    global DISPLAYS
    os.makedirs(OUT, exist_ok=True)
    argv = sys.argv[1:]
    jobs = 2  # -j 4 only ~20 s faster on compare (research/render_backend.md)
    if argv[:1] == ["-j"]:
        jobs = int(argv[1])
        argv = argv[2:]
    cmd, args = (argv[0], argv[1:]) if argv else ("", [])
    if cmd == "scenes":
        print("\n".join(scenes(BUILD)))
        return 0
    if cmd == "set-ref":
        shutil.rmtree(REF, ignore_errors=True)
        shutil.copytree(BUILD, REF)
        print(f"reference: {REF}")
        return 0
    commands = {"repeat": cmd_repeat, "compare": cmd_compare, "vulkan": cmd_vulkan, "stats": cmd_stats,
                "generate": cmd_generate}
    if cmd not in commands or (cmd == "repeat" and not args) or (cmd == "generate" and len(args) != 1):
        print("usage: render_check.py [-j N] scenes | repeat <scene|all> [frame] | set-ref | compare [scene...]"
              " | stats [scene...] | generate DIR")
        return 2
    DISPLAYS = Displays(1 if cmd == "generate" else jobs)
    try:
        return commands[cmd](args)
    finally:
        DISPLAYS.close()


if __name__ == "__main__":
    sys.exit(main())
