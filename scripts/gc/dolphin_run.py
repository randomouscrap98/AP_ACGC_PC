# Claude-sandbox Dolphin + dolphin_memory_engine runner (GameCube probe; research/gamecube_port.md "Probe log").
# Launches headless dolphin-emu (sandbox package; Arch: Qt binary with -b under xvfb-run, not the flatpak) on an ISO/CISO and hooks DME from this process.
# Sandbox quirks handled here:
# - /dev/shm is 62.5 MB, Dolphin's arena 64.25 MB -> SIGBUS. shm_shim.so (LD_PRELOAD) moves it to /tmp/shm_shim.
# - DME only accepts /dev/shm mappings: needs the patched DME from dme_shm_shim.patch (setup: dolphin_setup.sh).
# - DME looks for comm "dolphin-emu" (Arch's Qt binary; the old apk nogui's comm was cut to dolphin-emu-nog).
# - yama ptrace_scope 1: only an ancestor may read Dolphin's memory, so Dolphin must be our child.
# Run with ignore/out/gc_venv/bin/python. As a module: with dolphin(iso) as d: d.read_bytes(...)
import contextlib
import os
import subprocess
import sys
import time

REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../.."))
IGN = REPO + "/ignore"
OUT = IGN + "/out/gc"
ROM = REPO + "/build/windows32/bin/rom/Animal Crossing (USA, Canada).ciso"

os.environ["DME_DOLPHIN_PROCESS_NAME"] = "dolphin-emu"  # Arch dolphin-emu (Qt, -b): comm "dolphin-emu"
os.environ["LD_PRELOAD"] = OUT + "/shm_shim.so"  # DME's shm_open must see the same dir
import dolphin_memory_engine as dme  # noqa: E402


@contextlib.contextmanager
def dolphin(iso=ROM, timeout=30, extra=()):
    user = OUT + "/dolphin_user"
    os.makedirs(user, exist_ok=True)
    log = open(OUT + "/dolphin.log", "w")
    cmd = ["dolphin-emu", "-u", user, "-b", "-v", "Null",  # Arch has no nogui build: run under xvfb-run
           "-C", "Dolphin.DSP.Backend=No Audio Output", *extra, "-e", iso]
    p = subprocess.Popen(cmd, stdout=log, stderr=subprocess.STDOUT)
    try:
        end = time.time() + timeout
        while time.time() < end:
            if p.poll() is not None:
                raise RuntimeError("dolphin exited %d, see %s/dolphin.log" % (p.returncode, OUT))
            dme.hook()
            if dme.is_hooked():
                break
            time.sleep(0.5)
        else:
            raise RuntimeError("DME never hooked")
        yield dme
    finally:
        dme.un_hook()
        p.terminate()
        try:
            p.wait(5)
        except subprocess.TimeoutExpired:
            p.kill()


if __name__ == "__main__":
    iso = sys.argv[1] if len(sys.argv) > 1 else ROM
    with dolphin(iso) as d:
        print("game id", d.read_bytes(0x80000000, 6))
        time.sleep(3)
        mem1 = d.read_bytes(0x80000000, 0x1800000)
        print("MEM1 read ok, %d bytes, arena lo/hi words at 0x80000030: %s" % (len(mem1), mem1[0x30:0x38].hex()))
