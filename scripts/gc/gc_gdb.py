# Minimal client for Dolphin's GDB stub (the sandbox gdb has no PowerPC): stop the CPU, read registers / memory,
# print a symbolized backtrace, continue. Start Dolphin with GDB_EXTRA in dolphin(extra=...); Dolphin waits at boot
# until a client connects, so connect + cont() right after launching.
#   g = Gdb(); g.cont()            # boot on
#   ...; g.stop(); print(g.backtrace(d)); g.cont()
import socket
import subprocess

from gc_boot_check import GC_TREE, NM, REPO, module_sections, nearest

PORT = 55020
GDB_EXTRA = ("-C", "Dolphin.General.GDBPort=%d" % PORT, "-C", "Dolphin.General.EnableDebugging=True")  # debugging: JIT honours breakpoints
STATIC_ELF = GC_TREE + "/build/GAFE01_00/static.elf"


class Gdb:
    def __init__(self, port=PORT, timeout=30):
        import time
        end = time.time() + timeout
        while True:
            try:
                self.s = socket.create_connection(("127.0.0.1", port), timeout=10)
                break
            except OSError:
                if time.time() > end:
                    raise
                time.sleep(0.3)
        self.buf = b""
        self.cmd("?")  # stop reason; the CPU is halted at connect

    def _read_packet(self):
        while True:
            i = self.buf.find(b"$")
            j = self.buf.find(b"#", i + 1) if i >= 0 else -1
            if i >= 0 and j >= 0 and len(self.buf) >= j + 3:
                data = self.buf[i + 1:j]
                self.buf = self.buf[j + 3:]
                self.s.sendall(b"+")
                return data.decode()
            chunk = self.s.recv(65536)
            if not chunk:
                raise EOFError("gdb stub closed")
            self.buf += chunk

    def _send(self, data):
        cs = sum(data.encode()) & 0xFF
        self.s.sendall(b"$%s#%02x" % (data.encode(), cs))

    def cmd(self, data):
        self._send(data)
        return self._read_packet()

    def cont(self):
        self._send("c")  # no reply until the next stop

    def stop(self):
        # Dolphin 2603a answers the interrupt with a stop reply, then an empty packet and a second stop reply:
        # drain them all, or every later reply is off by two
        self.s.sendall(b"\x03")
        first = self._read_packet()
        self.s.settimeout(0.5)
        try:
            while True:
                self._read_packet()
        except (socket.timeout, TimeoutError):
            pass
        self.s.settimeout(10)
        return first

    def reg(self, n):
        # "p": 0-31 GPR, 0x40 PC, 0x41 MSR, 0x42 CR, 0x43 LR, 0x44 CTR ("g" only sends the GPRs)
        return int(self.cmd("p%x" % n), 16)

    def set_break(self, addr):
        # software breakpoint (CPU must be stopped); a hit arrives as a stop reply after cont()
        return self.cmd("Z0,%x,4" % addr)

    def wait_stop(self, timeout):
        # -> the stop reply, or None if the CPU didn't stop in time (it keeps running)
        self.s.settimeout(timeout)
        try:
            first = self._read_packet()
        except (socket.timeout, TimeoutError):
            self.s.settimeout(10)
            return None
        self.s.settimeout(0.5)
        try:
            while True:
                self._read_packet()
        except (socket.timeout, TimeoutError):
            pass
        self.s.settimeout(10)
        return first

    def mem32(self, addr):
        return int(self.cmd("m%x,4" % addr), 16)

    def backtrace(self, d, depth=16):
        pc, lr, sp = self.reg(0x40), self.reg(0x43), self.reg(1)
        out = [pc, lr]
        for _ in range(depth):
            if not 0x80000000 <= sp < 0x81800000:
                break
            sp = self.mem32(sp)
            if not 0x80000000 <= sp < 0x81800000:
                break
            out.append(self.mem32(sp + 4))
        return [(a, symbolize(d, a)) for a in out]


_static = None


def symbolize(d, addr):
    global _static
    sects = module_sections(d)
    if sects and sects[1] <= addr < sects[1] + 0x400000:
        from gc_boot_check import load_syms
        global _rel
        try:
            _rel
        except NameError:
            _rel = load_syms(GC_TREE + "/build/GAFE01_00/foresta/foresta.plf")
        return "rel " + nearest(_rel, 1, addr - sects[1])
    if _static is None:
        txt = subprocess.run([NM, "-n", STATIC_ELF], capture_output=True, text=True).stdout
        _static = {1: sorted((int(p[0], 16), p[2]) for p in (l.split() for l in txt.splitlines())
                             if len(p) == 3 and p[1] in "Tt")}
    return "dol " + nearest(_static, 1, addr)


def threads(d, depth=16):
    # Every OS thread from __OSActiveThreadQueue (0x800000DC) with its saved context (dolphin/os/OSThread.h:
    # context gpr[1] at 0x4, lr 0x84, srr0 0x198; state u16 at 0x2C8; linkActive.next at 0x2FC); the running one's
    # saved context is stale. -> [(thread, state, [(addr, symbol)])]
    def r32(a):
        return int.from_bytes(d.read_bytes(a, 4), "big")
    out, t, n = [], r32(0x800000DC), 0
    while 0x80000000 <= t < 0x81800000 and n < 32:
        state = int.from_bytes(d.read_bytes(t + 0x2C8, 2), "big")
        sp = r32(t + 0x4)
        bt = [r32(t + 0x198), r32(t + 0x84)]
        for _ in range(depth):
            if not 0x80000000 <= sp < 0x81800000:
                break
            sp = r32(sp)
            if not 0x80000000 <= sp < 0x81800000:
                break
            bt.append(r32(sp + 4))
        out.append((t, state, [(a, symbolize(d, a)) for a in bt]))
        t = r32(t + 0x2FC)
        n += 1
    return out
