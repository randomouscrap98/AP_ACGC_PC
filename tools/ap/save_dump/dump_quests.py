# Dumps villager contest quests (and flower counts around their homes) from a PC-port GCI save.
# Offsets from the struct annotations in include/m_common_data.h, m_npc.h, m_quest.h (GC layout, big endian).
# usage: python3 dump_quests.py <DobutsunomoriP_MURA.gci>
import os, struct, sys
VILLAGERS = {}
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "apworld", "animal_crossing",
                       "villager_data.py")).read())

SAVE = 0x40 + 0x26000            # GCI header + main Save_t offset
FG, ANIMALS = 0x137A8, 0x17438   # Save_t.fg[6][5] (0x200 each), Save_t.animals[15] (0x988 each)
PRIV0_ID = 0x20                  # Save_t.private_data[0].player_ID
CONTEST = 0x8A8
KINDS = ["fruit", "soccer", "snowman", "flower", "fish", "insect", "letter"]
TYPES = ["delivery", "errand", "contest", "none"]
ENV = 0x800
LEAVES0, FLOWER0, TULIP2 = ENV + 60, ENV + 69, ENV + 77
NAMES = {idx: name for name, (idx, _) in VILLAGERS.items()}

d = open(sys.argv[1], "rb").read()
u8 = lambda o: d[SAVE + o]
u16 = lambda o: struct.unpack_from(">H", d, SAVE + o)[0]
pid = lambda o: "%s/%s id=%04x" % (d[SAVE + o:SAVE + o + 8].rstrip(b"\0 "), d[SAVE + o + 8:SAVE + o + 16].rstrip(b"\0 "), u16(o + 0x10))
tm = lambda o: "%04d-%02d-%02d %02d:%02d" % (u16(o + 6), u8(o + 5), u8(o + 3), u8(o + 2), u8(o + 1))

def acre_counts(bx, bz):
    # mFI_GetItemNumOnBlockInField(bx, bz, ...): fg has no border acres -> fg[bz-1][bx-1]
    base = FG + ((bz - 1) * 5 + (bx - 1)) * 0x200
    items = [u16(base + i * 2) for i in range(256)]
    return sum(LEAVES0 <= it <= TULIP2 for it in items), sum(FLOWER0 <= it <= TULIP2 for it in items)

print("player 0:", pid(PRIV0_ID))
for i in range(15):
    a = ANIMALS + i * 0x988
    npc = u16(a)
    if npc == 0 or npc == 0xFFFF:
        continue
    name = NAMES.get(npc - 0xE000, hex(npc))
    bx, bz = u8(a + 0x899), u8(a + 0x89A)
    c = a + CONTEST
    b0, b1 = u8(c), u8(c + 1)
    qtype, kind = b0 >> 6, b0 & 0x3F
    line = "%2d %-9s home acre (%d,%d)" % (i, name, bx, bz)
    if TYPES[qtype] == "contest":
        line += " | contest %s progress=%d limit_on=%d give_reward=%d limit=%s player=[%s] type=%d info=%s" % (
            KINDS[kind] if kind < len(KINDS) else kind, (b1 >> 3) & 0xF, b1 >> 7, (b1 >> 2) & 1, tm(c + 2),
            pid(c + 0x0E), struct.unpack_from(">b", d, SAVE + c + 0x22)[0], d[SAVE + c + 0x24:SAVE + c + 0x28].hex())
        if kind == 3:
            seed, grown = acre_counts(bx, bz)
            line += " | acre flowers incl. leaves=%d (grown %d), requested=%d" % (seed, grown, u8(c + 0x24))
    print(line)
