# Classify the GC build's non-matching units (0.7.0 phase 1 step 4). Reads build/GAFE01_00/report.json + build.ninja
# (object -> source), compares each non-matching unit's source as MWCC sees it (strip_pc) against ac-decomp at
# the PC port's base commit. "same-src" units differ only through headers / flags: those are the suspicious ones.
# Usage: python3 unit_diff.py [--base 7030f2ee] [--out FILE]   (run after ninja in the outer repo)
import argparse
import json
import os
IGN_OUT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../../ignore/out"))  # build caches live in ignore/out
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from strip_pc import strip  # noqa: E402

REPO = os.path.abspath(HERE + "/../../..")
GC_TREE = os.environ.get("GC_TREE", os.path.expanduser(IGN_OUT + "/ac_gc_build"))  # Claude's GC build (scripts/gc/gc_build.sh)
ACD = REPO + "/ignore/out/ac-decomp"


def sources():
    out = {}
    lines = open(GC_TREE + "/build.ninja").read().split("\n")
    for i, l in enumerate(lines):
        m = re.match(r"build (build/GAFE01_00/\S+\.o): mwcc\S*(.*)", l)
        if m:
            toks = [t for t in (m.group(2) + " " + lines[i + 1]).split() if t.startswith("src/")]
            if toks:
                out[m.group(1)] = toks[0]
    return out


def inline(path, read):
    # source text with local .c / .c_inc includes pasted in (what the unit really compiles)
    out = []
    for line in strip(read(path)).split("\n"):
        m = re.match(r'\s*#\s*include\s+"([^"]+\.c(?:_inc|pp)?)"', line)
        if m:
            inc = os.path.normpath(os.path.join(os.path.dirname(path), m.group(1)))
            if not os.path.exists(REPO + "/" + inc):
                inc = os.path.normpath(m.group(1).replace("../", ""))
            try:
                out.append(inline(inc, read))
                continue
            except (OSError, KeyError):
                pass
        out.append(line)
    return "\n".join(out)


def norm(t):
    # ignore whitespace-only differences
    return [x.strip() for x in t.split("\n") if x.strip()]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--base", default="7030f2ee")
    ap.add_argument("--out")
    a = ap.parse_args()
    rep = json.load(open(GC_TREE + "/build/GAFE01_00/report.json"))
    objd = {u["name"]: u for u in json.load(open(GC_TREE + "/objdiff.json"))["units"]}
    srcs = sources()
    rows = []
    for u in rep["units"]:
        p = u["measures"].get("fuzzy_match_percent", 0)
        if p >= 100:
            continue
        name = u["name"]
        base = objd.get(name, {}).get("base_path")
        src = srcs.get(base)
        kind = "no-src"
        if src:
            def read_ours(p):
                return open(REPO + "/" + p, encoding="utf-8", errors="replace").read()

            def read_base(p):
                r = subprocess.run(["git", "-C", ACD, "show", "%s:%s" % (a.base, p)], capture_output=True)
                if r.returncode:
                    raise KeyError(p)
                return r.stdout.decode("utf-8", "replace")

            try:
                theirs = inline(src, read_base)
                kind = "same-src" if norm(inline(src, read_ours)) == norm(theirs) else "src-diff"
            except KeyError:
                kind = "new-file"
        rows.append((kind, p, name, src or ""))
    rows.sort()
    lines = ["%-8s %7.2f %s %s" % r for r in rows]
    counts = {}
    for r in rows:
        counts[r[0]] = counts.get(r[0], 0) + 1
    lines.append("# %d non-matching units: %s" % (len(rows), counts))
    text = "\n".join(lines) + "\n"
    if a.out:
        open(a.out, "w").write(text)
    print(text if not a.out else lines[-1])


if __name__ == "__main__":
    main()
