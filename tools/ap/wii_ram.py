#!/usr/bin/env python3
# Talks to the Animal Crossing AP loader's kernel server on a Wii (nintendont/kernel/ap_server.c, TCP 38291) once
# the game has booted: ping, find the game's mailbox and print its game tick twice (it must count up), the log.
# Usage: python3 tools/ap/wii_ram.py WII_IP [log|quit]   (quit: the game exits to the loader / HBC)
# Uses apworld/animal_crossing/gc_wii.py (NintendontRAM) directly, no Archipelago needed.
import importlib.util
import os
import struct
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location("gc_wii", os.path.join(HERE, "../../apworld/animal_crossing/gc_wii.py"))
gc_wii = importlib.util.module_from_spec(spec)
spec.loader.exec_module(gc_wii)

ram = gc_wii.NintendontRAM(sys.argv[1])
if not ram.hook():
    sys.exit(f"no kernel server at {sys.argv[1]}:{gc_wii.KERNEL_PORT}")
print("connected, server v%d" % gc_wii.KERNEL_VERSION)
if sys.argv[2:] == ["quit"]:
    ram.quit()
    sys.exit("quit sent")
if sys.argv[2:] == ["log"]:
    print(ram.log())
    sys.exit()
t0 = time.time()
addr = ram.find_magic(0x80000000)
print(f"first ACAPMBOX at {addr:08X} ({time.time() - t0:.2f} s)")
if addr:
    GAME_TICK = 26  # gc_client.H_GAME_TICK
    for _ in range(2):
        t0 = time.time()
        tick, = struct.unpack(">I", ram.read(addr + GAME_TICK * 4, 4))
        print(f"game_tick {tick} (read took {(time.time() - t0) * 1000:.1f} ms)")
        time.sleep(1)
print("--- log ---")
print(ram.log())
