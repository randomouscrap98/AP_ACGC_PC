# Plays the AP client's side of the Animal Crossing AP loader handshake (nintendont/loader/source/ap_wait.c), for
# testing before gc_client.py does it: connects to the Wii, names the memory card, prints the replies.
# Usage: python3 tools/ap/wii_card.py WII_IP [CARD_NAME]   (default card name: ap_test_0_1)
#        python3 tools/ap/wii_card.py WII_IP --log   (the last game session's kernel log; boots nothing)
#        python3 tools/ap/wii_card.py WII_IP --exit  (back to the Homebrew Channel)
import socket
import sys

host = sys.argv[1]
name = sys.argv[2] if len(sys.argv) > 2 else "ap_test_0_1"
if name == "--exit":
    with socket.create_connection((host, 38290), timeout=10) as s:
        f = s.makefile("rwb")
        print("wii:", f.readline().decode().strip())
        f.write(b"EXIT\n")
        f.flush()
        print("wii:", f.readline().decode().strip())
    sys.exit()
if name == "--log":
    with socket.create_connection((host, 38290), timeout=10) as s:
        f = s.makefile("rwb")
        print("wii:", f.readline().decode().strip())
        f.write(b"LOG\n")
        f.flush()
        n = int(f.readline().decode().split()[1])
        print(f.read(n).decode("ascii", "replace"))
    sys.exit()
with socket.create_connection((host, 38290), timeout=10) as s:
    f = s.makefile("rwb")
    print("wii:", f.readline().decode().strip())
    f.write(f"CARD {name}\n".encode())
    f.flush()
    print("wii:", f.readline().decode().strip())
