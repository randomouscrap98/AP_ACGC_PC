#!/usr/bin/env python3
# AP hook sites in src/: every pc_ap_* call with the #if conditions around it, and whether that block is still
# TARGET_PC only (GC phase 3, stage 4: move them to AP_HOOKS module by module).
# Usage: hook_sites.py [--pc-only] [name-substring...]   (run from the outer repo)
import os
import re
import sys

pc_only = "--pc-only" in sys.argv
filters = [a for a in sys.argv[1:] if not a.startswith("--")]
rows = []
for root, _, files in os.walk("src"):
    for f in files:
        if not f.endswith((".c", ".c_inc", ".cpp", ".h")):
            continue
        path = os.path.join(root, f)
        stack = []
        for n, line in enumerate(open(path, encoding="utf-8", errors="replace"), 1):
            s = line.strip()
            if s.startswith("#if"):
                stack.append(s)
            elif s.startswith("#else") and stack:
                stack[-1] = "!(" + stack[-1] + ")"
            elif s.startswith("#elif") and stack:
                stack[-1] = s
            elif s.startswith("#endif") and stack:
                stack.pop()
            elif not s.startswith("#"):
                for m in re.finditer(r"\b(pc_ap_\w+)\s*\(", line):
                    conds = " && ".join(stack)
                    ap = any("AP_HOOKS" in c for c in stack)
                    rows.append((m.group(1), path, n, conds, ap))
for fn, path, n, conds, ap in sorted(rows):
    if pc_only and ap:
        continue
    if filters and not any(x in fn or x in path for x in filters):
        continue
    print("%-40s %s:%d  [%s]%s" % (fn, path, n, conds, "" if ap else "  <- PC only"))
