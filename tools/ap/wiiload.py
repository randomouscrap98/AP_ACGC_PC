#!/usr/bin/env python3
# Sends a .dol to the Homebrew Channel over the network ("wiiload", TCP 4299) and the HBC runs it: a new loader build
# without copying it to the SD card. The HBC must be on its main menu with the network up.
# Protocol (HBC 1.0.5+, version 0.5): "HAXX", u8 0, u8 5, u16 args length, u32 zlib length, u32 raw length, the zlib
# data, then the args (zero-separated; the first is argv[0]).
# Usage: python3 tools/ap/wiiload.py WII_IP [file.dol]   (default: Claude's loader build, ignore/out/ac_nin_out)
# argv[0] is "boot.dol" (no folder): the Animal Crossing AP loader then uses /apps/AnimalCrossingAP/ for its files.
import os
IGN_OUT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../ignore/out"))  # build caches live in ignore/out
import socket
import struct
import sys
import zlib

host = sys.argv[1]
path = sys.argv[2] if len(sys.argv) > 2 else os.path.expanduser(IGN_OUT + "/ac_nin_out/apps/AnimalCrossingAP/boot.dol")
raw = open(path, "rb").read()
packed = zlib.compress(raw, 6)
args = b"boot.dol\0"
with socket.create_connection((host, 4299), timeout=60) as s:
    s.sendall(b"HAXX" + bytes([0, 5]) + struct.pack(">HII", len(args), len(packed), len(raw)))
    s.sendall(packed)
    s.sendall(args)
print(f"sent {path} ({len(raw)} bytes, {len(packed)} packed) to {host}")
