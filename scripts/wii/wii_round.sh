#!/bin/sh
# One unattended Wii round (research/nintendont_fork.md "Remote control"): the Wii must be on the Homebrew Channel
# menu. Sends the loader build (ignore/out/ac_nin_out, scripts/nin_build.sh), boots the chosen game with test card
# ap_test_0_1, runs scripts/wii/wii_ap_client.py (local AP server + GC client vs the Wii, 90 s), prints the kernel
# log, quits the game remotely and waits for the HBC. Usage: scripts/wii/wii_round.sh [WII_IP] (default below)
HERE="$(cd "$(dirname "$0")" && pwd)"
cd "$HERE/../.."
WII="${1:-192.168.3.185}"
timeout 60 python3 tools/ap/wiiload.py "$WII" || exit 1
timeout 90 python3 - <<P
import socket, time
for i in range(40):
    s=socket.socket(socket.AF_INET, socket.SOCK_DGRAM); s.settimeout(2)
    s.sendto(b"ACAP?\n", ("$WII", 38290))
    try: print("start screen:", s.recvfrom(256)[0]); break
    except Exception: time.sleep(1)
P
timeout 20 python3 tools/ap/wii_card.py "$WII" ap_test_0_1 2>&1 | tail -1
sleep 30
timeout 200 bash -c "source scripts/ap_env.sh && python $HERE/wii_ap_client.py $WII" 2>&1 | grep -E '^t=|INFO:Client:(Connected to the game|Lost)|ERROR:Client' | head -24
echo "--- server log ---"
timeout 30 python3 tools/ap/wii_ram.py "$WII" log 2>&1 | grep -v -E 'connected$' | tail -15
timeout 30 python3 tools/ap/wii_ram.py "$WII" quit
timeout 60 python3 - <<P
import socket, time
t0=time.time()
while time.time()-t0<50:
    try: socket.create_connection(("$WII",4299),timeout=2).close(); print(f"back on HBC after {time.time()-t0:.0f} s"); break
    except Exception: time.sleep(2)
else: print("HBC not back")
P
