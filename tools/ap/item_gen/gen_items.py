import collections, json
rel = open("foresta.rel","rb").read()
# (label, rel offset, size, base item number, stride)
item1 = ["paper","money","tool","fish","cloth","etc","carpet","wall","fruit","plant","minidisk","dummy (diaries)","ticket","insect","hukubukuro (grab bags)","kabu (turnips)"]
offs = [(0x54F4A0,0x1000),(0x5504A0,0x40),(0x5504E0,0x5C0),(0x550AA0,0x280),(0x550D20,0xFF0),(0x551D10,0x310),(0x552020,0x430),(0x552450,0x430),(0x552880,0x80),(0x552900,0xB0),(0x5529B0,0x370),(0x552D20,0x100),(0x552E20,0x600),(0x553420,0x2D0),(0x5536F0,0x20),(0x553710,0x40)]
tabs = [(item1[c], o, s, 0x2000 | c << 8, 1) for c,(o,s) in enumerate(offs)]
tabs += [("furniture (FTR0)", 0x553750, 0x4000, 0x1000, 4), ("furniture (FTR1)", 0x557750, 0xF20, 0x3000, 4)]
SPECIAL = {124: "é", 135: "ñ"}  # game charset: acute e, tilde n
def decode(b):
    out = ""
    for c in b.rstrip(b" "):
        if c in SPECIAL: out += SPECIAL[c]
        elif 32 <= c <= 126 and c not in (43,47,59,91,92,93,94,96,123,124,125,126): out += chr(c)
        else: return None  # leftover/garbage entry
    return out or None
entries = []  # (label, id, name)
for label, off, size, base, stride in tabs:
    for i in range(size // 16):
        name = decode(rel[off+i*16:off+i*16+16])
        if name is None: continue
        if label == "paper" and i >= 64: name += f" x{i // 64 + 1}"
        if label == "ticket" and i & 7: name += f" x{(i & 7) + 1}"
        entries.append((label, base + i*stride, name))
item_names = {n for l,_,n in entries if not l.startswith("furniture")}
entries = [(l,i,n + " (furniture)" if l.startswith("furniture") and n in item_names else n) for l,i,n in entries]
# Unobtainable copies (mRmTp_birth_type UNOBTAINABLE) that would take the plain name from the real item
RENAMES = {0x1200: "school desk (unused)", 0x10a0: "bus stop (unused)", 0x3058: "spring medal (unused)",
           0x305c: "fall medal (unused)", 0x31d8: "scary painting (unused)"}
# Other same-name variants (decomp names in m_name_table.h / m_ftr_def.h; research records/research/id_audit.md)
RENAMES.update({0x1484: "bass (instrument)", 0x1c80: "bass (furniture)", 0x1fbc: "Legend of Zelda (Disk System)",
                0x2b02: "organizer (diary)", 0x2e01: "NES grab bag"})
RENAMES.update({0x2224 + k: f"design umbrella {k + 1}" for k in range(8)})  # ITM_MY_ORG_UMBRELLA0-7
RENAMES.update({0x223d + k: f"worn axe {k + 1}" for k in range(7)})  # ITM_AXE_USE_1-7
RENAMES.update({0x251f + k: f"golden {t} present" for k, t in enumerate(["net", "axe", "shovel", "rod"])})
RENAMES.update({0x2524 + k: f"exercise card ({k + 1} stamp{'s' if k else ''})" for k in range(12)})
RENAMES.update({0x2d29 + k: f"spirit x{k + 2}" for k in range(4)})  # ITM_SPIRIT1-4: stacks of 2-5
entries = [(l,i,RENAMES.get(i,n)) for l,i,n in entries]
seen = set(); final = []
for l,i,n in sorted(entries, key=lambda e: e[1]):
    if n in seen: n = f"{n} ({i:#06x})"
    assert n not in seen; seen.add(n); final.append((l,i,n))
maxid = max(i for _,i,_ in final)
out = ['# Generated from the US ROM\'s item name tables (foresta.rel: itemName_*, ftrName_table, ftrName2_table).',
       '# AP item id == the game\'s item number (mActor_name_t), so the client can use ids directly.',
       '# Garbage/empty entries are skipped. Duplicate names get " xN" (paper/ticket stack size),',
       '# " (furniture)" (furniture that shares an item\'s name), or a hand-picked name (RENAMES in gen_items.py).',
       '', 'ITEM_NAME_TO_ID = {']
cur = None
for l,i,n in final:
    if l != cur: out.append(f"    # {l}"); cur = l
    out.append(f"    {json.dumps(n, ensure_ascii=False)}: {i:#06x},")
out += ['}', '']
open("game_items.py","w").write("\n".join(out))
print(len(final), hex(maxid))
