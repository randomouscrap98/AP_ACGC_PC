# Minimal unifdef for TARGET_PC: prints a C file as the GC build sees it (TARGET_PC undefined). Handles
# #ifdef/#ifndef TARGET_PC, #if [!]defined(TARGET_PC) (alone), #elif/#else/#endif nesting; other #if lines kept.
# Usage: strip_pc.py FILE   (or import strip(text))
import re
import sys

PC_IF = re.compile(r"\s*#\s*(ifdef\s+TARGET_PC|ifndef\s+TARGET_PC|if\s+(!?)\s*defined\s*\(?\s*TARGET_PC\s*\)?)\s*(//.*|/\*.*)?$")


def strip(text):
    out = []
    stack = []  # entries: None = foreign #if (kept), or [keep_now, ever_kept] for a TARGET_PC #if
    for line in text.split("\n"):
        live = all(e is None or e[0] for e in stack)
        m = PC_IF.match(line)
        d = re.match(r"\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b", line)
        if m:
            keep = m.group(1).startswith("ifndef") or (m.group(2) == "!")
            stack.append([keep, keep])
            continue
        if d and d.group(1) in ("if", "ifdef", "ifndef"):
            stack.append(None)
        elif d and stack and stack[-1] is not None and d.group(1) in ("else", "elif", "endif"):
            e = stack[-1]
            if d.group(1) == "endif":
                stack.pop()
            elif d.group(1) == "else":
                e[0] = not e[1]
            else:  # #elif after a TARGET_PC #if: only handle when the PC branch was the dead one
                e[0] = False if e[1] else True
                e[1] = e[1] or e[0]
                if e[0]:
                    line = re.sub(r"#\s*elif", "#if", line)
                    stack[-1] = None  # treat the rest as a foreign #if (rare)
                    if live:
                        out.append(line)
            continue
        elif d and d.group(1) == "endif" and stack:
            stack.pop()
        if live:
            out.append(line)
    return "\n".join(out)


if __name__ == "__main__":
    sys.stdout.write(strip(open(sys.argv[1], encoding="utf-8", errors="surrogateescape").read()))
