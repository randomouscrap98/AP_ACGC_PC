#!/usr/bin/env python3
# `#ifdef TARGET_PC` blocks in src/ that call pc_ap_*: "pure" (only pc_ap_* / AP_* port symbols inside, can become
# AP_HOOKS as is) or "mixed" (other pc_* / g_pc_* / SDL symbols: needs a look). --convert rewrites the pure ones'
# `#ifdef TARGET_PC` to `#ifdef AP_HOOKS` (GC phase 3, stage 4). Run from the outer repo.
import os
import re
import sys

PORT_SYM = re.compile(r"\b(g_pc_\w+|pc_\w+|SDL_\w+|PC_\w+)")
AP_OK = re.compile(r"^(pc_ap_\w+|PC_AP_\w+)$")


def blocks(lines):
    # (start, else_line or None, end) of each top-level-or-nested `#ifdef TARGET_PC`
    out, stack = [], []
    for i, line in enumerate(lines):
        s = line.strip()
        if s.startswith("#if"):
            stack.append([i, s, None])
        elif s.startswith("#else") and stack:
            stack[-1][2] = i
        elif s.startswith("#endif") and stack:
            start, cond, els = stack.pop()
            if cond == "#ifdef TARGET_PC":
                out.append((start, els, i))
    return out


def main():
    convert = "--convert" in sys.argv
    files = 0
    for root, _, names in os.walk("src"):
        for f in sorted(names):
            if not f.endswith((".c", ".c_inc", ".cpp", ".h")):
                continue
            path = os.path.join(root, f)
            lines = open(path, encoding="utf-8", errors="replace").read().split("\n")
            changed = False
            for start, els, end in blocks(lines):
                body = lines[start + 1:(els if els is not None else end)]
                text = "\n".join(re.sub(r"//.*|/\*.*?\*/", "", l) for l in body)
                if "pc_ap_" not in text:
                    continue
                syms = set(PORT_SYM.findall(text))
                incl = set(re.findall(r'#include\s+"([^"]+)"', text))
                bad = sorted(s for s in syms if not AP_OK.match(s)) + \
                    sorted(h for h in incl if not h.startswith("pc_ap_") and not h.startswith("ap_"))
                tag = "pure " if not bad else "mixed"
                print("%s %s:%d-%d %s" % (tag, path, start + 1, end + 1, " ".join(bad)))
                if convert and not bad:
                    lines[start] = lines[start].replace("#ifdef TARGET_PC", "#ifdef AP_HOOKS")
                    changed = True
            if changed:
                open(path, "w", encoding="utf-8", errors="replace").write("\n".join(lines))
                files += 1
    if convert:
        print("converted blocks in %d files" % files)


main()
