# Read-only latency probe of the Wii's kernel server (nintendont/kernel/ap_server.c): times header reads of the
# game's mailbox sequentially (tight and spaced like gc_client's 1 s sync pause) and pipelined (k requests sent
# before reading the replies; the kernel answers in order). Kicks the PC client off (one client at a time); writes
# nothing. Usage: python3 scripts/wii/wii_latency.py [IP]
import socket, statistics, struct, sys, time

IP = sys.argv[1] if len(sys.argv) > 1 else "192.168.3.185"
PORT, HEADER = 38291, 172

s = socket.create_connection((IP, PORT), timeout=30)
s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)


def recv(n):
    data = b""
    while len(data) < n:
        chunk = s.recv(n - len(data))
        if not chunk:
            raise OSError("closed")
        data += chunk
    return data


def req(cmd, a, b):
    return cmd + b"\0\0\0" + struct.pack(">II", a, b)


s.sendall(req(b"P", 0, 0))
print("hello", recv(8).hex())
s.sendall(req(b"F", 0x80000000, 0))
addr, = struct.unpack(">I", recv(4))
print(f"mailbox at {addr:08X}")
if not addr:
    sys.exit("no mailbox (is the AP game running?)")


def read_k(k):
    # k header reads in one send, then the k replies; seconds for all
    t = time.monotonic()
    s.sendall(req(b"R", addr, HEADER) * k)
    for _ in range(k):
        n, = struct.unpack(">I", recv(4))
        recv(n)
    return time.monotonic() - t


def report(name, ts):
    ms = sorted(t * 1000 for t in ts)
    print(f"{name:28s} n={len(ms):3d} median {statistics.median(ms):6.0f} ms  p90 {ms[int(len(ms) * 0.9)]:6.0f}  "
          f"worst {ms[-1]:6.0f}  best {ms[0]:5.0f}")


s.settimeout(10)
for gap in (0.0, 0.3, 1.0):
    report(f"1 read, {gap} s apart", [read_k(1) for _ in range(30) if time.sleep(gap) is None])
for k in (2, 4, 8):
    report(f"{k} pipelined, 1 s apart", [read_k(k) for _ in range(20) if time.sleep(1.0) is None])
