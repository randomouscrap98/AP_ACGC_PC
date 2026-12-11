#!/usr/bin/env python3
"""Decode a crash_*.txt report from the PC port (pc/src/pc_crash.c).

Turns every 'AnimalCrossing.exe+0x...' / 'ap_client.dll+0x...' into 'function+0x...' using
the COFF symbol table of the matching build (MinGW keeps it unless stripped; no -g needed).

Usage:
  crash_decode.py crash_XXXX.txt              # downloads the release named in the report
  crash_decode.py crash_XXXX.txt --bin DIR    # use a local build's exe/dll instead

Releases are cached in ignore/out/tools/crash_decode/cache/<version>/. Pure Python, no mingw tools needed.
"""
import argparse
import bisect
import io
import os
import re
import struct
import sys
import urllib.request
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
RELEASE_URL = "https://github.com/randomouscrap98/AP_ACGC_PC/releases/download/v{v}/AnimalCrossingAP-{v}.zip"
MODULES = ("AnimalCrossing.exe", "ap_client.dll")


def load_symbols(path):
    """Sorted [(rva, name)] of the code symbols in a PE's COFF symbol table."""
    d = open(path, "rb").read()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    nsec, = struct.unpack_from("<H", d, pe + 6)
    symptr, nsym = struct.unpack_from("<II", d, pe + 12)
    optsize, = struct.unpack_from("<H", d, pe + 20)
    if symptr == 0:
        sys.exit(f"{path}: no symbol table (stripped?)")
    sec_at = pe + 24 + optsize
    sections = []  # (virtual address, executable)
    for i in range(nsec):
        va, = struct.unpack_from("<I", d, sec_at + i * 40 + 12)
        flags, = struct.unpack_from("<I", d, sec_at + i * 40 + 36)
        sections.append((va, bool(flags & 0x20000000)))
    strtab = symptr + nsym * 18
    syms = []
    i = 0
    while i < nsym:
        at = symptr + i * 18
        raw = d[at:at + 8]
        value, secnum, typ, cls, naux = struct.unpack_from("<IhHBB", d, at + 8)
        i += 1 + naux
        if secnum <= 0 or cls not in (2, 3) or not sections[secnum - 1][1]:
            continue
        if raw[:4] == b"\0\0\0\0":
            off, = struct.unpack_from("<I", raw, 4)
            end = d.index(b"\0", strtab + off)
            name = d[strtab + off:end].decode("latin-1")
        else:
            name = raw.rstrip(b"\0").decode("latin-1")
        if name.startswith("."):
            continue  # section symbols
        syms.append((sections[secnum - 1][0] + value, name))
    syms.sort()
    return syms


def lookup(syms, rvas, rva):
    i = bisect.bisect_right(rvas, rva) - 1
    if i < 0:
        return None
    rva0, name = syms[i]
    return f"{name}+0x{rva - rva0:x}"


def fetch_release(version):
    out = os.path.normpath(os.path.join(HERE, "../../../ignore/out/tools/crash_decode/cache", version))
    if all(os.path.exists(os.path.join(out, m)) for m in MODULES):
        return out
    url = RELEASE_URL.format(v=version)
    print(f"downloading {url}", file=sys.stderr)
    data = urllib.request.urlopen(url).read()
    os.makedirs(out, exist_ok=True)
    with zipfile.ZipFile(io.BytesIO(data)) as z:
        for info in z.infolist():
            base = os.path.basename(info.filename)
            if base in MODULES:
                with open(os.path.join(out, base), "wb") as f:
                    f.write(z.read(info))
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("report")
    ap.add_argument("--bin", help="folder with the matching AnimalCrossing.exe and ap_client.dll")
    args = ap.parse_args()

    text = open(args.report, encoding="latin-1").read()
    m = re.search(r"^version (\S+)", text, re.M)
    bindir = args.bin or fetch_release(m.group(1) if m else sys.exit("no version line; use --bin"))

    tables = {}
    for mod in MODULES:
        path = os.path.join(bindir, mod)
        if os.path.exists(path):
            syms = load_symbols(path)
            tables[mod.lower()] = (syms, [s[0] for s in syms])

    def repl(mt):
        mod, off = mt.group(1), int(mt.group(2), 16)
        table = tables.get(mod.lower())
        name = lookup(*table, off) if table else None
        return f"{mt.group(0)}  {name}" if name else mt.group(0)

    # Offsets in the report are RVAs (address - load base), same as the symbol table's
    for line in text.splitlines():
        print(re.sub(r"([\w.-]+\.(?:exe|dll))\+0x([0-9a-fA-F]+)", repl, line))


if __name__ == "__main__":
    main()
