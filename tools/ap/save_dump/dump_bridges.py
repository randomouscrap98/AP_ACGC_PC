# Lists RSV_BRIDGE0/1 spots and built BRIDGE_A FG items per acre in PC-port GCI saves (offsets as dump_quests.py).
# usage: python3 dump_bridges.py <DobutsunomoriP_MURA.gci>...
import struct, sys, glob
SAVE = 0x40 + 0x26000; FG = 0x137A8
for path in sys.argv[1:]:
    d = open(path, "rb").read()
    if len(d) < SAVE + FG + 30*0x200: continue
    out = []
    for bz in range(1, 7):
        for bx in range(1, 6):
            base = SAVE + FG + ((bz-1)*5 + (bx-1))*0x200
            items = struct.unpack_from(">256H", d, base)
            for i, it in enumerate(items):
                if it in (0xFE1D, 0xFE1E): out.append("acre(%d,%d) ut(%d,%d) %s" % (bx, bz, i % 16, i // 16, "RSV0" if it == 0xFE1D else "RSV1"))
                if it in (0x5800+75, 0x5800+76): out.append("acre(%d,%d) BRIDGE_A" % (bx, bz))
    print(path, len(out)); [print("  ", o) for o in out]
