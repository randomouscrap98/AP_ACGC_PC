# Plays the AP client's side of the Animal Crossing AP loader's disc image upload (nintendont/loader/source/ap_wait.c):
# connects to the Wii's start screen, sends "ISO <size>" and the file, prints the progress and the answer (or the ERR
# reason). The Wii writes it to /games/ACAP_UPLOAD/game.iso on its boot device and boots it for this boot only; its
# /acap_cfg.bin keeps the image that was saved before it. Same as /wii_iso in gc_client.py, for a bare Python.
# Usage: python3 tools/ap/wii_iso.py WII_IP PATH
import os
import socket
import sys
import time

CHUNK = 1 << 20  # bytes per send (gc_wii.ISO_CHUNK)


def read_line(s):
    data = b""
    while len(data) < 256:
        c = s.recv(1)
        if not c or c == b"\n":
            break
        data += c
    return data.decode("ascii", "replace").strip()


if len(sys.argv) != 3:
    print("usage: wii_iso.py WII_IP PATH")
    sys.exit(2)
host, path = sys.argv[1], sys.argv[2]
size = os.path.getsize(path)
print(f"{path}: {size / (1 << 20):.1f} MB to {host}")
start = time.monotonic()
with socket.create_connection((host, 38290), timeout=10) as s:
    print("wii:", read_line(s))
    s.sendall(b"ISO %d\n" % size)
    sent, step = 0, -1
    with open(path, "rb") as f:
        while True:
            chunk = f.read(CHUNK)
            if not chunk:
                break
            s.settimeout(60)  # per chunk: a stalled Wii, not a slow one
            s.sendall(chunk)
            sent += len(chunk)
            if sent * 100 // size // 10 != step:
                step = sent * 100 // size // 10
                print(f"  {step * 10}% ({sent / (1 << 20):.1f} MB)")
    s.settimeout(120)  # the Wii writes the last chunk to its card, then answers
    answer = read_line(s)
seconds = time.monotonic() - start
print("wii:", answer)
print(f"{size / (1 << 20):.1f} MB in {seconds:.1f} s ({size / (1 << 20) / max(seconds, 0.001):.1f} MB/s)")
sys.exit(0 if answer.split(" ")[0] == "OK" else 1)
