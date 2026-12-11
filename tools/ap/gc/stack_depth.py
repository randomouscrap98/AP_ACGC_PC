#!/usr/bin/env python3
# Worst-case stack depth per function from GC objects (MWCC): frame = stwu r1,-N(r1), calls = bl targets
# (relocation or local symbol). Function pointers / recursion are not followed (recursion: cut, marked "*").
# usage: stack_depth.py <objdump> <build/GAFE01_00/src> [func ...]   (no funcs: top 40 pc_* roots)
import os, re, subprocess, sys
from functools import lru_cache

objdump, root = sys.argv[1], sys.argv[2]
want = sys.argv[3:]
frame, calls, defined = {}, {}, {}  # key "obj::name"

fn_re = re.compile(r'^[0-9a-f]+ <(.+)>:$')
stwu_re = re.compile(r'stwu\s+r1,-(\d+)\(r1\)')
bl_re = re.compile(r'\sbl\s+[0-9a-f]+ <([^>+]+)')
rel_re = re.compile(r'R_PPC_REL24\s+(\S+)')

for dp, _, fs in os.walk(root):
    for f in fs:
        if not f.endswith('.o'):
            continue
        o = os.path.join(dp, f)
        out = subprocess.run([objdump, '-dr', o], capture_output=True, text=True).stdout
        cur = None
        pending_bl = None
        for line in out.splitlines():
            m = fn_re.match(line)
            if m:
                cur = o + '::' + m.group(1)
                defined.setdefault(m.group(1), []).append(cur)
                frame[cur] = 0
                calls[cur] = []
                continue
            if cur is None:
                continue
            m = stwu_re.search(line)
            if m:
                frame[cur] = max(frame[cur], int(m.group(1)))
            m = rel_re.search(line)
            if m and pending_bl is not None:
                calls[cur][-1] = ('name', m.group(1))
                pending_bl = None
                continue
            m = bl_re.search(line)
            if m:
                calls[cur].append(('local', o + '::' + m.group(1), m.group(1)))
                pending_bl = True
            else:
                pending_bl = None

def resolve(caller, c):
    obj = caller.split('::')[0]
    if c[0] == 'local':
        if c[1] in frame:
            return c[1]
        name = c[2]
    else:
        name = c[1]
    if obj + '::' + name in frame:
        return obj + '::' + name
    d = defined.get(name)
    return d[0] if d else None

sys.setrecursionlimit(100000)
best = {}
def depth(k, stack):
    if k in best:
        return best[k]
    if k in stack:
        return (0, ['*recursion ' + k.split('::')[1]])
    stack.add(k)
    worst = (0, [])
    for c in calls.get(k, []):
        t = resolve(k, c)
        if t is None:
            continue
        d = depth(t, stack)
        if d[0] > worst[0]:
            worst = d
    stack.discard(k)
    r = (frame.get(k, 0) + worst[0], [k.split('::')[1] + '(' + str(frame.get(k, 0)) + ')'] + worst[1])
    best[k] = r
    return r

if want:
    keys = [k for w in want for k in defined.get(w, [])[:1]]
else:
    keys = [ks[0] for n, ks in defined.items() if n.startswith('pc_')]
res = sorted(((depth(k, set()), k) for k in keys), key=lambda x: -x[0][0])
for (d, chain), k in res[:40 if not want else None]:
    print(d, k.split('::')[1], ' <- ' + os.path.relpath(k.split('::')[0], root))
    print('    ' + ' > '.join(chain[:14]))
