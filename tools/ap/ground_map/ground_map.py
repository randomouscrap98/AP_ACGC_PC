#!/usr/bin/env python3
# Ground (collision attribute) maps of the town acres, from src/data/field/bg/acre/bg_data.c.
# Each square's attribute decides what a planted sapling does (l_attribute_action_info, m_collision_bg_info.c_inc):
#   .  GRASS0/SOIL0: grows fully        1  GRASS1/SOIL1: stops as a small tree (never bears)
#   2  GRASS2/SOIL2/cliff + river edges: dies on the next growth pass
#   x  removed (sand, water, stone, bush, bridges, ...)
# Usage: ground_map.py [BG_TYPE substring ...]   (no args: summary of every acre type)
#        ground_map.py --save <DobutsunomoriP_MURA.gci>   (that town's 5x6 acres, 2 chars per square: ground +
#        F fruit tree, s fruit sapling, T other tree; the game's runtime "poor" squares applied, see mFM_PoorTree)
import os
import re
import struct
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
SRC = os.path.join(REPO, "src/data/field/bg/acre/bg_data.c")
ATTR_H = os.path.join(REPO, "include/m_collision_bg.h")
INFO_C = os.path.join(REPO, "src/game/m_collision_bg_info.c_inc")


def attr_values():
    # enum order in m_collision_bg.h -> value
    text = open(ATTR_H).read()
    body = text[text.index("mCoBG_ATTRIBUTE_GRASS0"):]
    names = re.findall(r"(mCoBG_ATTRIBUTE_\w+)\s*(?:=\s*(\d+))?,", body)
    out, v = {}, 0
    for name, val in names:
        if val:
            v = int(val)
        out[name] = v
        v += 1
        if name == "mCoBG_ATTRIBUTE_NONE":
            break
    return out


def plant_levels():
    text = open(INFO_C).read()
    table = text[text.index("l_attribute_action_info[64]"):]
    table = table[table.index("{") + 1:table.index("};")]
    return [re.search(r"mCoBG_(PLANT\d|KILL_PLANT)", row).group(1) for row in table.split(",\n") if "mCoBG" in row]


def symbol(level):
    return {"PLANT4": ".", "PLANT3": "3", "PLANT2": "1", "PLANT1": "1", "PLANT0": "2"}.get(level, "x")


def acres():
    text = open(SRC).read()
    for m in re.finditer(r"\{\s*\n\s*(BG_TYPE_\w+),.*?// collision data\s*\{(.*?)\n\s*\},\s*\n\s*// sound", text, re.S):
        rows = re.findall(r"\{ (\{.*?\}, )\},", m.group(2))
        grid = [re.findall(r"(mCoBG_ATTRIBUTE_\w+)\}", r) for r in rows]
        yield m.group(1), grid


def combi_bg_names():
    text = open(os.path.join(REPO, "src/data/combi/data_combi.c")).read()
    return re.findall(r"\{ (BG_TYPE_\w+), FG_TYPE_\w+, \w+ \}", text)


def item_char(it):
    if 0x805 <= it <= 0x82C:  # apple .. cherry trees
        return "s" if (it - 0x805) % 8 == 0 else "F"
    if 0x800 <= it <= 0x83B or 0x854 <= it <= 0x85B or 0x85D <= it <= 0x861:
        return "T"
    return " "


def town(path, grids, sym_of):
    d = open(path, "rb").read()
    save = 0x40 + 0x26000  # GCI header + Save_t (big endian)
    u16 = lambda o: struct.unpack_from(">H", d, save + o)[0]
    names = combi_bg_names()
    poor = {"GRASS0": "GRASS2", "GRASS1": "GRASS2", "SOIL0": "SOIL2", "SOIL1": "SOIL2"}
    for bz in range(1, 7):
        acre_rows = []
        for bx in range(1, 6):
            combi = u16(0x173A8 + (bz * 7 + bx) * 2) >> 2  # combination_type:14 (high bits)
            grid = [row[:] for row in grids[names[combi]]]
            # mFM_PoorTree: the town's west/east edge columns; mFM_PoorTreeUnderPlayerBlock: acre (3,3) 2x2
            cols = ([0] if bx == 1 else []) + ([15] if bx == 5 else [])
            cells = [(z, c) for z in range(16) for c in cols]
            if (bx, bz) == (3, 3):
                cells += [(0, 7), (0, 8), (1, 7), (1, 8)]
            for z, x in cells:
                a = grid[z][x].replace("mCoBG_ATTRIBUTE_", "")
                if a in poor:
                    grid[z][x] = "mCoBG_ATTRIBUTE_" + poor[a]
            fg = 0x137A8 + ((bz - 1) * 5 + (bx - 1)) * 0x200
            acre_rows.append([[sym_of(grid[z][x]) + item_char(u16(fg + (z * 16 + x) * 2)) for x in range(16)]
                              for z in range(16)])
        for z in range(16):
            print("|".join("".join(acre[z]) for acre in acre_rows))
        print("+".join(["-" * 32] * 5))


def main():
    vals = attr_values()
    levels = plant_levels()
    want = sys.argv[1:]
    if want[:1] == ["--save"]:
        grids = {name: grid for name, grid in acres() if len(grid) == 16}
        town(want[1], grids, lambda a: symbol(levels[vals[a]]))
        return
    for name, grid in acres():
        if len(grid) != 16:
            continue
        sym = [[symbol(levels[vals[a]]) for a in row] for row in grid]
        if want:
            if not any(w in name for w in want):
                continue
            print(name)
            for row in sym:
                print("  " + " ".join(row))
            print()
        else:
            flat = "".join("".join(r) for r in sym)
            print(f"{name:40s} grows {flat.count('.'):3d}  stunted {flat.count('1'):3d}  dies {flat.count('2'):3d}")


main()
