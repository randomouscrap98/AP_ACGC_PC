#!/usr/bin/env python3
# Data the client copies from the apworld must match it. Run by run.sh, in the Archipelago venv with
# cwd = ignore/Archipelago (the apworld's feature modules import Archipelago).
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))  # repo root
sys.path.insert(0, os.getcwd())  # Archipelago clone
import ModuleUpdate  # noqa: F401,E402  (AP's import order: settings before worlds)
import dataclasses  # noqa: E402
from Options import Choice, Range  # noqa: E402
from worlds.animal_crossing import (bell_credits, bug_availability, catalogsanity, favor_pools, fish_availability,  # noqa: E402
                                    fossil_availability, furniture_sets, loansanity, museumsanity, nook_store_upgrades,
                                    options, shellsanity, timesanity, treesanity)
from worlds.animal_crossing.game_items import ITEM_NAME_TO_ID as GAME_ITEMS  # noqa: E402
from worlds.animal_crossing.museum_data import BUGS, FISH, FOSSILS  # noqa: E402
from worlds.animal_crossing.world import SLOT_DATA_VERSION, UT_NOT_OPTIONS  # noqa: E402

fails = 0


def c_int_array(path, name):
    text = open(os.path.join(ROOT, path)).read()
    m = re.search(name + r"\[[^\]]*\]\s*=\s*\{(.*?)\};", text, re.S)
    body = re.sub(r"//[^\n]*", "", m.group(1))
    return [int(v) for v in body.replace("\n", " ").split(",") if v.strip()]


def c_define(path, name):
    # Simple numeric #define (hex, decimal, shifts), trailing comment ignored
    text = open(os.path.join(ROOT, path)).read()
    m = re.search(r"#define\s+" + name + r"\s+([^/\n]+)", text)
    return eval(m.group(1).strip(), {})


def check(what, c, py):
    global fails
    ok = c == py
    print(f"  {'ok  ' if ok else 'FAIL'} {what}")
    if not ok:
        print(f"    C:  {c}\n    py: {py}")
        fails += 1


check("fossil seasons (pc_ap_slotdata_parse.c default_fossil_seasons vs fossil_availability.FOSSIL_SEASONS)",
      c_int_array("pc/src/pc_ap_slotdata_parse.c", "default_fossil_seasons"), fossil_availability.FOSSIL_SEASONS)
MUSEUM_H = "pc/include/pc_ap_museumsanity.h"
SLOTDATA_H = "apclient/include/ap_slotdata.h"
check("museum item id base", c_define(MUSEUM_H, "PC_AP_ITEM_MUSEUM_BASE"), museumsanity.MUSEUM_ITEM_BASE_ID)
check("museum donate location base", c_define(MUSEUM_H, "PC_AP_LOC_DONATE_BASE"), museumsanity.MUSEUM_DONATE_BASE_ID)
check("museum find location base", c_define(MUSEUM_H, "PC_AP_LOC_FIND_BASE"), museumsanity.MUSEUM_FIND_BASE_ID)
# PC_AP_MUSEUM_SLOT(cat, idx) is a macro: compare its stride with museum_slot's
stride = re.search(r"#define PC_AP_MUSEUM_SLOT\(cat, idx\)\s+\(\(cat\) \* (0x[0-9a-fA-F]+) \+ \(idx\)\)",
                   open(os.path.join(ROOT, MUSEUM_H)).read())
check("museum slot stride", stride and int(stride.group(1), 16), museumsanity.museum_slot(1, 0))
check("slot_data version (AP_SLOTDATA_VERSION)", c_define(SLOTDATA_H, "AP_SLOTDATA_VERSION"), SLOT_DATA_VERSION)
check("check bit find (AP_MUSEUM_FIND)", c_define(SLOTDATA_H, "AP_MUSEUM_FIND"), options.CHECK_FIND)
check("check bit donate (AP_MUSEUM_DONATE)", c_define(SLOTDATA_H, "AP_MUSEUM_DONATE"), options.CHECK_DONATE)
check("fossil count (AP_FOSSIL_NUM)", c_define(SLOTDATA_H, "AP_FOSSIL_NUM"), len(FOSSILS))
check("fossil series item base", c_define(MUSEUM_H, "PC_AP_ITEM_FOSSIL_SERIES_BASE"), fossil_availability.FOSSIL_SERIES_ID_BASE)
check("fish pass item base", c_define(MUSEUM_H, "PC_AP_ITEM_FISH_PASS_BASE"), fish_availability.FISH_PASS_ID_BASE)
check("fish pass count", c_define(MUSEUM_H, "PC_AP_FISH_PASS_NUM"), len(fish_availability.FISH_PASS_ITEMS))
check("fish pass order (PC_AP_FISH_PASS_* vs fish_availability.FISH_PASS_ITEMS)",
      [c_define(MUSEUM_H, "PC_AP_FISH_PASS_" + n) for n in ("SMALL_RIVER", "MEDIUM_RIVER", "LARGE_RIVER", "POND", "SEA")],
      [fish_availability.FISH_PASS_ITEMS.index(n) for n in ("Small River Fish", "Medium River Fish", "Large River Fish",
                                                  "Pond Fish", "Sea Fish")])
check("bug pass item base", c_define(MUSEUM_H, "PC_AP_ITEM_BUG_PASS_BASE"), bug_availability.BUG_PASS_ID_BASE)
check("bug pass count", c_define(MUSEUM_H, "PC_AP_BUG_PASS_NUM"), len(bug_availability.BUG_PASS_ITEMS))
check("bug pass order (PC_AP_BUG_PASS_* vs bug_availability.BUG_PASS_ITEMS)",
      [c_define(MUSEUM_H, "PC_AP_BUG_PASS_" + n) for n in ("TREE", "BEETLE", "FLOWER", "GROUND", "FLYING")],
      [bug_availability.BUG_PASS_ITEMS.index(n) for n in ("Tree Bugs", "Beetles", "Flower Bugs", "Ground Bugs", "Flying Bugs")])
check("fossil series count", c_define(MUSEUM_H, "PC_AP_FOSSIL_SERIES_NUM"), len(fossil_availability.FOSSIL_SERIES))
# Frozen calendar choices both sides use (0.5.0 seeds' logic depends on them, the client acts on them)
_slot_hours = eval(re.search(r"^SLOT_HOURS = (.*)$", open(os.path.join(ROOT, "pc/tools/ap/dump_museum.py")).read(),
                             re.M).group(1), {"range": range})
_first = c_int_array("pc/src/pc_ap_timesanity.c", "l_slot_first_hour")
check("timesanity slot hours (pc_ap_timesanity.c l_slot_first_hour vs dump_museum.py SLOT_HOURS)",
      [sorted(h) for h in _slot_hours],
      [sorted(h % 24 for h in range(_first[s], _first[s + 1] if s < 3 else _first[0] + 24)) for s in range(4)])
check("fossil season months (pc_ap_museumsanity.c l_season_of_month vs fossil_availability.SEASON_MONTHS)",
      c_int_array("pc/src/pc_ap_museumsanity.c", "l_season_of_month"),
      [next(s for s, months in enumerate(fossil_availability.SEASON_MONTHS) if m in months) for m in range(12)])
# The DLL's own copies of the counts it range-checks the slot_data tables with (bug_passes, fish_passes, ...)
check("critters (AP_CRITTER_NUM vs PC_AP_CRITTER_NUM, BUGS, FISH)", [c_define(SLOTDATA_H, "AP_CRITTER_NUM")] * 3,
      [c_define(MUSEUM_H, "PC_AP_CRITTER_NUM"), len(BUGS), len(FISH)])
check("bug pass count (AP_BUG_PASS_NUM)", c_define(SLOTDATA_H, "AP_BUG_PASS_NUM"), len(bug_availability.BUG_PASS_ITEMS))
check("fish pass count (AP_FISH_PASS_NUM)", c_define(SLOTDATA_H, "AP_FISH_PASS_NUM"), len(fish_availability.FISH_PASS_ITEMS))
check("fossil series count (AP_FOSSIL_SERIES_NUM)", c_define(SLOTDATA_H, "AP_FOSSIL_SERIES_NUM"),
      len(fossil_availability.FOSSIL_SERIES))
# pc_ap_museumsanity_fossil_series (the game's groups, vanilla odds) hard-codes the museum order: 3 per series,
# Mammoth 2, then the singles
check("fossil series order (fossil_availability.FOSSIL_SERIES_OF)", fossil_availability.FOSSIL_SERIES_OF,
      [fossil_availability.FOSSIL_SERIES_ITEMS[i // 3] for i in range(18)] + [fossil_availability.FOSSIL_SERIES_ITEMS[6]] * 2
      + [fossil_availability.FOSSIL_SERIES_ITEMS[c_define(MUSEUM_H, "PC_AP_FOSSIL_SERIES_SINGLE")]] * 5)
check("Bell Credit ids (PC_AP_ITEM_BELL_CREDIT + tier)", [c_define("pc/include/pc_ap_credit.h", "PC_AP_ITEM_BELL_CREDIT") + t for t in range(3)],
      [bell_credits.ITEMS[n] for n in (bell_credits.SMALL_BELL_CREDIT, bell_credits.MODEST_BELL_CREDIT, bell_credits.LARGE_BELL_CREDIT)])
check("Progressive Nook Store id", c_define("pc/include/pc_ap_store.h", "PC_AP_ITEM_PROGRESSIVE_NOOK_STORE"),
      nook_store_upgrades.ITEMS[nook_store_upgrades.PROGRESSIVE_NOOK_STORE])
check("store upgrades (AP_STORE_LEVELS)", c_define(SLOTDATA_H, "AP_STORE_LEVELS"), nook_store_upgrades.NOOK_STORE_UPGRADES)
CATALOG_H = "pc/include/pc_ap_catalogsanity.h"
check("Progressive Catalog Pool id", c_define(CATALOG_H, "PC_AP_ITEM_PROGRESSIVE_CATALOG_POOL"),
      catalogsanity.ITEMS[catalogsanity.PROGRESSIVE_CATALOG_POOL])
check("Progressive Favor Pool id", c_define("pc/include/pc_ap_favorsanity.h", "PC_AP_ITEM_PROGRESSIVE_FAVOR_POOL"),
      favor_pools.ITEMS[favor_pools.PROGRESSIVE_FAVOR_POOL])
check("favor location base", c_define("pc/include/pc_ap_favorsanity.h", "PC_AP_LOC_FAVOR_BASE"), favor_pools.FAVOR_BASE_ID)
check("favors max", c_define("pc/include/pc_ap_favorsanity.h", "PC_AP_FAVORS_MAX"), favor_pools.FAVORS_MAX)
check("catalog location base", c_define(CATALOG_H, "PC_AP_LOC_CATALOG_BASE"), catalogsanity.CATALOG_LOCATION_BASE_ID)
check("catalog items (AP_CATALOG_MAX)", c_define(SLOTDATA_H, "AP_CATALOG_MAX"), catalogsanity.CATALOG_ELIGIBLE)

SHELLSANITY_H = "pc/include/pc_ap_shellsanity.h"
check("beach location base", c_define(SHELLSANITY_H, "PC_AP_LOC_BEACH_BASE"), shellsanity.BEACH_BASE_ID)
check("beach checks per month max (AP_BEACH_PER_MONTH_MAX)", c_define(SLOTDATA_H, "AP_BEACH_PER_MONTH_MAX"),
      shellsanity.BEACH_PER_MONTH_MAX)
check("beach location stride", shellsanity.LOCATIONS["Beach: February 1"] - shellsanity.BEACH_BASE_ID, 0x101)
TREESANITY_H = "pc/include/pc_ap_treesanity.h"
check("tree location base", c_define(TREESANITY_H, "PC_AP_LOC_TREE_BASE"), treesanity.TREE_BASE_ID)
check("tree checks per fruit max (AP_TREE_PER_FRUIT_MAX)", c_define(SLOTDATA_H, "AP_TREE_PER_FRUIT_MAX"),
      treesanity.TREE_PER_FRUIT_MAX)
check("tree location stride (cherry = fruit 1)", treesanity.LOCATIONS["Tree: Cherry 1"] - treesanity.TREE_BASE_ID, 0x101)
check("fruit count (PC_AP_FRUITS)", c_define(TREESANITY_H, "PC_AP_FRUITS"), len(treesanity.FRUITS))
# Catalog Sources: the DLL's name list (bit order) must be the apworld's CATALOG_SOURCES
py_sources = re.search(r"CATALOG_SOURCES = \[(.*?)\]", open(os.path.join(ROOT, "apworld/animal_crossing/options.py")).read(), re.S)
c_sources = re.search(r"static const char ?\* ?names\[\] = \{(.*?)\};",
                      open(os.path.join(ROOT, "pc/src/pc_ap_slotdata_parse.c")).read(), re.S)
check("catalog sources (pc_ap_slotdata_parse.c names vs options.CATALOG_SOURCES)",
      re.findall(r'"([^"]+)"', c_sources.group(1)), re.findall(r'"([^"]+)"', py_sources.group(1)))
bits = [c_define(SLOTDATA_H, "AP_CATALOG_SOURCE_" + n.upper().replace(" AND ", "_").replace(" ", "_"))
        for n in re.findall(r'"([^"]+)"', py_sources.group(1))]
check("catalog source bits (AP_CATALOG_SOURCE_*, in order)", bits, [1 << i for i in range(len(bits))])
# Furniture sets: each FURNITURE_SETS entry is exactly that base series in the game's HRA table (mMkRm_ftr_info,
# one entry per furniture index; id = 0x1000 + idx * 4, from 0x400 on 0x3000 + ...)
mark_room = open(os.path.join(ROOT, "src/game/m_mark_room_ovl.c")).read()
ftr_info = mark_room[mark_room.index("mMkRm_ftr_info[FTR_NUM] = {"):]
series_of = re.findall(r"\{\s*mMkRm_SERIES_(\w+),", ftr_info[:ftr_info.index("};")])
game_series = {}
for idx, series in enumerate(series_of):
    game_series.setdefault(series, set()).add(0x1000 + idx * 4 if idx < 0x400 else 0x3000 + (idx - 0x400) * 4)
for name, pieces in furniture_sets.FURNITURE_SETS.items():
    if name != "Instruments":  # not an HRA series
        check(f"furniture set {name} (m_mark_room_ovl.c)", game_series[name.upper()], {GAME_ITEMS[p] for p in pieces})
# Every goal piece is orderable once in the catalog (the goal's rule assumes it): in a priced shop list (ftr_list.c,
# FTR_START(<enum>) = 0x1000 + enum index * 4; enum order from m_ftr_def.h)
ftr_def = open(os.path.join(ROOT, "include/m_ftr_def.h")).read()
ftr_def = ftr_def[ftr_def.index("enum ftr_name {"):]
ftr_enum = re.findall(r"^\s*(FTR_\w+),", ftr_def[:ftr_def.index("};")], re.M)
ftr_lists = dict(re.findall(r"mActor_name_t (ftr_list\w+)\[\] = \{(.*?)\};",
                            open(os.path.join(ROOT, "src/data/item/ftr_list.c")).read(), re.S))
priced = set()
for list_name in ("ftr_listA", "ftr_listB", "ftr_listC", "ftr_listEvent", "ftr_listLottery"):
    for enum in re.findall(r"FTR_START\((\w+)\)", ftr_lists[list_name]):
        idx = ftr_enum.index(enum)
        priced.add(0x1000 + idx * 4 if idx < 0x400 else 0x3000 + (idx - 0x400) * 4)
for name, pieces in furniture_sets.FURNITURE_SETS.items():
    check(f"furniture set {name} orderable (ftr_list.c A/B/C/Event/Lottery)",
          [p for p in pieces if GAME_ITEMS[p] not in priced], [])
check("chess pieces (m_mark_room_ovl.c CHESS)", game_series["CHESS"],
      {GAME_ITEMS[p] for p in furniture_sets.CHESS_PIECES})
check("furniture set size (AP_FURNITURE_SET_MAX)", c_define(SLOTDATA_H, "AP_FURNITURE_SET_MAX"),
      max(len(p) for p in furniture_sets.FURNITURE_SETS.values()))
# pc_ap_chess_pieces / pc_ap_chess_needed: same order as CHESS_PIECES (FTR_NOG_<KIND><W|B>)
furniture_c = open(os.path.join(ROOT, "pc/src/pc_ap_furniture.c")).read()
c_pieces = re.findall(r"FTR_START\(FTR_NOG_(\w+?)([WB])\)", furniture_c)
check("chess pieces (pc_ap_chess_pieces vs CHESS_PIECES)", [f"{'white' if c == 'W' else 'black'} {k.lower()}"
                                                          for k, c in c_pieces], list(furniture_sets.CHESS_PIECES))
check("chess counts (pc_ap_chess_needed vs CHESS_PIECES)", c_int_array("pc/src/pc_ap_furniture.c", "pc_ap_chess_needed"),
      list(furniture_sets.CHESS_PIECES.values()))
# options.py needs Archipelago: read the choice values from its source
opts = open(os.path.join(ROOT, "apworld/animal_crossing/options.py")).read()
for mode in ("progressive", "sales", "catalog"):
    py = re.search(r"class NookStoreUpgrades.*?option_" + mode + r" = (\d+)", opts, re.S)
    check(f"store mode {mode}", c_define(SLOTDATA_H, "AP_STORE_" + mode.upper()), py and int(py.group(1)))
LOAN_H = "pc/include/pc_ap_loansanity.h"
TIME_H = "pc/include/pc_ap_timesanity.h"
check("Progressive House id", c_define(LOAN_H, "PC_AP_ITEM_PROGRESSIVE_HOUSE"),
      loansanity.ITEMS[loansanity.PROGRESSIVE_HOUSE])
check("loan location base", c_define(LOAN_H, "PC_AP_LOC_LOAN_BASE"), loansanity.LOAN_BASE_ID)
loan_stride = re.search(r"PC_AP_LOC_LOAN_BASE \+ k \* (0x[0-9a-fA-F]+) \+ n \+ 1",
                        open(os.path.join(ROOT, "pc/src/pc_ap_loansanity.c")).read())
check("loan location stride (pc_ap_loansanity.c)", loan_stride and int(loan_stride.group(1), 16),
      loansanity.LOCATIONS[loansanity.loan_location_name(1, 1)] - loansanity.LOCATIONS[loansanity.loan_location_name(0, 1)])
check("loan count (AP_LOAN_NUM)", c_define(SLOTDATA_H, "AP_LOAN_NUM"), len(loansanity.LOANS))
check("month item base", c_define(TIME_H, "PC_AP_ITEM_MONTH_BASE"), timesanity.MONTH_ID_BASE)
check("time slot item base", c_define(TIME_H, "PC_AP_ITEM_SLOT_BASE"), timesanity.TIME_SLOT_ID_BASE)
check("year range (pc_ap_slotdata_parse.c start_year)", re.search(r'"start_year", (\d+), (\d+), (\d+)\)',
      open(os.path.join(ROOT, "pc/src/pc_ap_slotdata_parse.c")).read()).group(2, 3),
      (str(timesanity.MIN_YEAR), str(timesanity.MAX_YEAR)))
for name, py in (("BUG_AVAIL", options.BugAvailability), ("FISH_AVAIL", options.FishAvailability),
                 ("FOSSIL_AVAIL", options.FossilAvailability), ("CRITTER_ODDS", options.CritterOdds),
                 ("FOSSIL_ODDS", options.FossilOdds)):
    check(f"choice values AP_{name}_*", {n: c_define(SLOTDATA_H, f"AP_{name}_{n.upper()}") for n in py.options},
          dict(py.options))
# Missing-key defaults and accepted ranges of pc_ap_slotdata_parse.c's sd_int / sd_bool vs the option of that name
# (slot_data sends the option value): every value the apworld can send must be in range, and a missing key acts
# like the apworld default unless listed here (AP-only features default to off, older seeds' keys to old behaviour)
DEFAULT_DIFFS = {
    "favorsanity": "AP-only: off", "favor_pools": "0 = no favor checks", "favors_per_pool": "0 = no favor checks",
    "museumsanity": "AP-only: off", "bug_checks": "AP-only: off", "fish_checks": "AP-only: off",
    "fossil_checks": "AP-only: off", "new_item_chance": "AP-only (Catalogsanity)",
    "beach_checks_per_month": "0 = no beach checks", "tree_checks_per_fruit": "0 = no tree checks",
    "bug_availability": "older seeds: all", "fish_availability": "older seeds: all",
    "fossil_availability": "0.3 seeds: all", "nook_store_upgrades": "offline / older seeds: vanilla",
    "global_storage": "older seeds / offline: off",
    "river_bridge": "new option, default on: older seeds / offline = vanilla Tortimer",
}
# Mismatches nobody has decided on yet: printed, not failed
OPEN_DIFFS = {}
cpp = re.sub(r"//[^\n]*", "", open(os.path.join(ROOT, "pc/src/pc_ap_slotdata_parse.c")).read())
fields = {f.name: f.type for f in dataclasses.fields(options.AnimalCrossingOptions)}
for kind, key, args in re.findall(r'sd_(int|bool)\(&d, "(\w+)", ([^;]*?)\)(?:\s*[;:?])', cpp):
    args = [a.strip() for a in args.split(",")]
    # args may be AP_* names or expressions of them (AP_MUSEUM_FIND | AP_MUSEUM_DONATE)
    c_val = [eval(re.sub(r"AP_\w+", lambda m: str(c_define(SLOTDATA_H, m.group(0))), a), {"INT_MAX": 2**31 - 1})
             for a in args]
    default, lo, hi = c_val if kind == "int" else (c_val[0], 0, 1)
    opt = fields.get(key)
    if opt is None or key in UT_NOT_OPTIONS:
        continue
    if issubclass(opt, Range):
        py_lo, py_hi = opt.range_start, opt.range_end
    elif issubclass(opt, Choice):
        py_lo, py_hi = min(opt.options.values()), max(opt.options.values())
    else:  # Toggle
        py_lo, py_hi = 0, 1
    check(f"slot_data {key} range (C {lo}..{hi} covers apworld {py_lo}..{py_hi})", lo <= py_lo and py_hi <= hi, True)
    if opt.default == "random" or key in DEFAULT_DIFFS:
        continue
    if key in OPEN_DIFFS and default != opt.default:
        print(f"  open {key} default: C {default}, apworld {opt.default} ({OPEN_DIFFS[key]})")
        continue
    check(f"slot_data {key} missing-key default", default, opt.default)
check("default loans (pc_ap_slotdata_parse.c default_loans vs the loan options)",
      c_int_array("pc/src/pc_ap_slotdata_parse.c", "default_loans"),
      [fields[f"{n.lower()}_loan"].default for n in loansanity.LOANS])
# Generated files must match what their generators make (pc/tools/ap/gen_all.sh)
import subprocess  # noqa: E402
gen = subprocess.run(["sh", os.path.join(ROOT, "pc/tools/ap/gen_all.sh"), "--check"], capture_output=True, text=True)
print(gen.stdout.rstrip())
if gen.returncode != 0:
    print(gen.stderr.rstrip())
    fails += 1
sys.exit(1 if fails else 0)
