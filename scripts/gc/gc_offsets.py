# Struct offsets / sizes as the GC build sees them: compiles `u32 v[] = { <exprs> };` with MWCC 3.0a5 and the
# AP unit flags (configure.py), then reads the numbers back from the object's .data. Harnesses use it to read game
# state by symbol + offset without hardcoding layouts (dt work grew some structs vs the decomp comments).
#   from gc_offsets import gc_values
#   loan_off, = gc_values(["offsetof(Private_c, inventory.loan)"], ["m_private.h"])
import os
import subprocess
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(HERE + "/../..")
GC_TREE = os.environ.get("GC_TREE", REPO + "/ignore/out/ac_gc_build")  # Claude's GC build (scripts/gc/gc_build.sh)
OBJCOPY = GC_TREE + "/build/binutils/powerpc-eabi-objcopy"
NM = GC_TREE + "/build/binutils/powerpc-eabi-nm"
FLAGS = ("-nodefaults -proc gekko -align powerpc -enum int -char unsigned -fp hardware -Cpp_exceptions off "
         "-nosyspath -i include -i include/dolphin -i include/libc -i src/static/dolphin -i build/GAFE01_00/include "
         "-DVERSION=0 -DDEBUG=0 -DNDEBUG -d _LANGUAGE_C -d F3DEX_GBI_2 -d MUST_MATCH -sdata 0 -sdata2 0 -d IS_REL -O0 -d AP_HOOKS -d GAME_ENHANCEMENTS -d BUGFIXES -d AP_GC_UNIT -d AP_BEACH_HINT -i pc/include "
         "-i apclient/include -i gc/include -i apclient/lib/ini -lang=c99").split()


def gc_values(exprs, headers, compiler="GC/3.0a5"):
    # compiler "GC/1.3.2": the game's own (C89: no -lang=c99, no AP_GC_UNIT); layouts must agree with 3.0a5's
    flags = FLAGS
    if compiler != "GC/3.0a5":
        flags = " ".join(FLAGS).replace(" -d AP_GC_UNIT", "").replace(" -lang=c99", "").split()
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "v.c")
        obj = os.path.join(tmp, "v.o")
        raw = os.path.join(tmp, "v.bin")
        with open(src, "w") as f:
            f.write('#include "types.h"\n#include <stddef.h>\n')
            for h in headers:
                f.write('#include "%s"\n' % h)
            f.write("u32 gc_values[] = {\n%s\n};\n" % ",\n".join("  (u32)(%s)" % e for e in exprs))
        cmd = [GC_TREE + "/build/tools/wibo", GC_TREE + "/build/compilers/%s/mwcceppc.exe" % compiler, *flags, "-c", src,
               "-o", obj]
        r = subprocess.run(cmd, cwd=GC_TREE, capture_output=True, text=True)
        if r.returncode != 0:
            raise RuntimeError("MWCC failed:\n" + r.stdout + r.stderr)
        subprocess.run([OBJCOPY, "-O", "binary", "-j", ".data", obj, raw], check=True)
        data = open(raw, "rb").read()
        # The array's own offset: a header's static data (e.g. month names) can come first in .data
        syms = subprocess.run([NM, obj], capture_output=True, text=True, check=True).stdout.split()
        base = int(syms[syms.index("gc_values") - 2], 16)
    return [int.from_bytes(data[base + i * 4:base + i * 4 + 4], "big") for i in range(len(exprs))]


if __name__ == "__main__":
    print(gc_values(["offsetof(common_data_t, now_private)", "offsetof(Private_c, inventory.loan)",
                     "sizeof(ap_slotdata)"], ["m_common_data.h", "m_private.h", "ap_slotdata.h"]))
