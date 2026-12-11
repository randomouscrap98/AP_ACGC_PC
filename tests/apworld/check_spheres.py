#!/usr/bin/env python3
# Generates SEEDS seeds per yaml in yamls/ (in memory, AP's own fill) and checks the spheres
# against rules written here a second time from the game data (on purpose: a slip in the apworld
# shows up as a mismatch). Prints a summary per yaml to eyeball.
# Run with run.sh (Archipelago venv, cwd = ignore/Archipelago).
import glob
import os
import random
import sys
from collections import Counter

import yaml

sys.path.insert(0, os.getcwd())  # Archipelago clone
import ModuleUpdate  # noqa: F401,E402  (AP's import order: settings before worlds)
from BaseClasses import ItemClassification  # noqa: E402
from Fill import distribute_items_restrictive  # noqa: E402
from Options import OptionError  # noqa: E402
from test.general import setup_multiworld  # noqa: E402
from worlds.AutoWorld import call_all  # noqa: E402
from worlds.animal_crossing.world import AnimalCrossingWorld  # noqa: E402
from worlds.animal_crossing import (bell_credits, bug_availability, catalogsanity, extra_bells,  # noqa: E402
                                    favor_pools, fish_availability, fossil_availability, fruit_filler,
                                    furniture_sets, loansanity, museumsanity, nook_store_upgrades, shellsanity, timesanity, tools_in_pool,
                                    treesanity, radiosanity)
from worlds.animal_crossing.catalog_data import CATALOG_ITEMS  # noqa: E402
from worlds.animal_crossing.game_items import ITEM_NAME_TO_ID as GAME_ITEMS  # noqa: E402
from worlds.animal_crossing.museum_data import BUGS, FISH, FOSSILS  # noqa: E402

SEEDS = int(os.environ.get("SEEDS", 12))
SPHERE1_WARN = 5  # fewer checks than this open at the start = warning
HERE = os.path.dirname(os.path.abspath(__file__))
# The player docs' example yamls (docs/example_yamls) run with the test yamls, so they stay valid
EXAMPLE_YAMLS = sorted(glob.glob(os.path.join(HERE, "../../docs/example_yamls/*.yaml")))
HOUSE = loansanity.PROGRESSIVE_HOUSE
CATALOG_POOL = catalogsanity.PROGRESSIVE_CATALOG_POOL
FAVOR_POOL = favor_pools.PROGRESSIVE_FAVOR_POOL
FROGGY_CHAIR = 0x10a4
MONTHS, SLOTS = timesanity.MONTHS, timesanity.TIME_SLOTS
CATEGORY_TOOL = {museumsanity.MUSEUM_BUG: tools_in_pool.NET, museumsanity.MUSEUM_FISH: tools_in_pool.FISHING_ROD,
                 museumsanity.MUSEUM_FOSSIL: tools_in_pool.SHOVEL}


def generate(options: dict, seed: int):
    random.seed(seed)  # "random" option values
    mw = setup_multiworld(AnimalCrossingWorld, seed=seed, options=options)
    distribute_items_restrictive(mw)
    call_all(mw, "post_fill")
    return mw


def museum_things():
    # (category, thing name, spawn {month: slots} or None)
    for name, when in BUGS:
        yield museumsanity.MUSEUM_BUG, name, when
    for name, when in FISH:
        yield museumsanity.MUSEUM_FISH, name, when
    for name in FOSSILS:
        yield museumsanity.MUSEUM_FOSSIL, name, None


def location_rules(world) -> dict:
    # location name -> predicate(Counter of owned item names)
    o = world.options
    rules = {}
    # Selling for bells needs an open shop, and no shop is surely open in Morning
    shops_gated = o.timesanity and not o.shops_always_open
    # Fossil Loans, loans after the first: fossils to sell, so the shovel (when an item) and any dinosaur series
    # item (when they exist; not Single Fossils)
    dino_items = [f for f in world.fossil_series_items if f != "Single Fossils"]

    # A tool: the item with Tools in Pool, else the starting tool or bought in an open shop
    def has_tool(have, tool):
        if o.tools_in_pool:
            return have[tool] > 0
        return tool == world.starting_tool or not shops_gated or any(have[s] for s in SLOTS[1:])

    def fossil_money(have):
        if not o.fossil_loans:
            return True
        if o.tools_in_pool and not have[tools_in_pool.SHOVEL]:
            return False
        return not dino_items or any(have[f] for f in dino_items)
    for k in range(len(loansanity.LOANS)):
        for j in range(1, world.loan_checks[k] + 1):
            rules[loansanity.loan_location_name(k, j)] = lambda have, k=k: (
                have[HOUSE] >= k and (not shops_gated or any(have[s] for s in SLOTS[1:]))
                and (k == 0 or fossil_money(have)))
    # Favor pools: favor n (1-based) is in pool (n - 1) // per, pool k needs k Progressive Favor Pool
    per = o.favors_per_pool.value
    for n in range(1, world.favor_pools * per + 1):
        rules[favor_pools.favor_location_name(n)] = lambda have, k=(n - 1) // per: have[FAVOR_POOL] >= k
    # Shellsanity: a month's items only wash up in that month
    for m in range(len(MONTHS)):
        for k in range(1, shellsanity.per_month(world) + 1):
            rules[shellsanity.beach_location_name(m, k)] = lambda have, m=m: not o.timesanity or have[MONTHS[m]]
    # Treesanity: a non-town fruit's trees need the fruit and planting it the shovel (when an item); the town's trees
    # are there from the start
    for f, fruit in enumerate(fruit_filler.FRUITS):
        for k in range(1, treesanity.per_fruit(world) + 1):
            rules[treesanity.tree_location_name(f, k)] = lambda have, f=f, fruit=fruit: (
                f == o.town_fruit.value
                or (have[fruit] > 0 and has_tool(have, tools_in_pool.SHOVEL)))
    # Radiosanity: a song needs its item and an open shop (a trashed stereo is re-ordered from the catalog)
    for song in radiosanity.songs(world):
        rules[radiosanity.radio_location_name(song)] = lambda have, n=radiosanity.radio_item_name(song): (
            have[n] > 0 and (not shops_gated or any(have[s] for s in SLOTS[1:])))
    season_locked = o.fossil_availability.current_key == "season_locked"
    fish_index = {name: i for i, (name, _) in enumerate(FISH)}
    bug_index = {name: i for i, (name, _) in enumerate(BUGS)}
    for c, name, when in museum_things():
        def rule(have, c=c, name=name, when=when):
            if c in CATEGORY_TOOL and not has_tool(have, CATEGORY_TOOL[c]):
                return False
            # Dug up (mole cricket) / under a rock (pill bug): the shovel too
            if name in ("mole cricket", "pill bug") and not has_tool(have, tools_in_pool.SHOVEL):
                return False
            # Fish passes: a fish needs any of its items
            if (c == museumsanity.MUSEUM_FISH and world.fish_pass_items
                    and not any(have[fish_availability.FISH_PASS_ITEMS[p]] for p in world.fish_passes[fish_index[name]])):
                return False
            # Bug passes: a bug needs its item
            if (c == museumsanity.MUSEUM_BUG and world.bug_pass_items
                    and not have[bug_availability.BUG_PASS_ITEMS[world.bug_passes[bug_index[name]]]]):
                return False
            # Progressive fossils: a series fossil needs its series item
            if c == museumsanity.MUSEUM_FOSSIL and world.fossil_series_items:
                series = fossil_availability.FOSSIL_SERIES_ITEMS[world.fossil_series[FOSSILS.index(name)]]
                if not have[series]:
                    return False
            # Turnips never spoil: the ant only comes from October candy, bought in an open shop
            if o.timesanity and o.turnips_never_spoil and name == "ant":
                if not have["October"] or (shops_gated and not any(have[s] for s in SLOTS[1:])):
                    return False
            # Snail: flowers come from Nook's seeds, bought in an open shop
            if o.timesanity and name == "snail" and shops_gated and not any(have[s] for s in SLOTS[1:]):
                return False
            if o.timesanity and when is not None:
                return any(have[MONTHS[m]] and any(have[SLOTS[s]] for s in slots) for m, slots in when.items())
            if o.timesanity and c == museumsanity.MUSEUM_FOSSIL and season_locked:
                season = world.fossil_seasons[FOSSILS.index(name)]
                return any(have[MONTHS[m]] for m in fossil_availability.SEASON_MONTHS[season])
            return True
        rules[museumsanity.museum_find_name(c, name)] = rule
        rules[museumsanity.museum_donate_name(name)] = rule
    # Catalog pool k (0-based) needs k + 1 pool items (none open at start); Nook's shop needs an open slot
    for k, pool in enumerate(world.catalog_pools):
        for item_id in pool:
            rules[catalogsanity.catalog_location_name(item_id)] = lambda have, k=k: (
                have[CATALOG_POOL] >= k + 1 and (not shops_gated or any(have[s] for s in SLOTS[1:])))
    return rules


def check_seed(mw, errors: list, stats: dict):
    world = mw.worlds[1]
    o = world.options
    me = 1

    def err(msg):
        errors.append(f"seed {mw.seed}: {msg}")

    # Starting items: month + slot (timesanity), starting tool
    start = Counter(i.name for i in mw.precollected_items[me])
    want = Counter()
    if o.timesanity:
        want[MONTHS[o.starting_month.value]] += 1
        want[SLOTS[o.starting_time.value]] += 1
    if o.starting_tool.value:
        want[world.starting_tool] += 1
        if o.starting_tool.value != 4 and world.starting_tool != tools_in_pool.TOOLS[o.starting_tool.value - 1]:
            err(f"starting tool {world.starting_tool} for option {o.starting_tool.current_key}")
    if start != want:
        err(f"start inventory {dict(start)}, want {dict(want)}")

    # Item pool: counts and classification
    placed = [loc.item for loc in mw.get_filled_locations(me)]
    names = Counter(i.name for i in placed)
    # Bell credits: none worth 0, and only the tiers create_items kept (low filler Bells drop the big ones)
    amounts = bell_credits.amounts(world)
    if min(amounts.values()) <= 0:
        err(f"bell credit worth nothing: {amounts}")
    dropped = [n for n in bell_credits.BELL_CREDITS if n not in world.filler_tiers and names[n]]
    if dropped:
        err(f"dropped bell credit tiers placed: {dropped} (kept {world.filler_tiers})")
    # Extra Bells: exactly the option while any Bell Credit is left, else every filler a bag, as close as fits
    target = o.extra_bells.value
    bags = names[extra_bells.TEN_K] + 3 * names[extra_bells.THIRTY_K]
    credits = sum(names[n] for n in bell_credits.BELL_CREDITS)
    if credits and bags != target:
        err(f"extra bells x10k {bags}, want {target}")
    if not credits and not (bags == target or (bags < target and (bags == target - 1 or not names[extra_bells.TEN_K]))):
        err(f"extra bells x10k {bags} best fit for {target} ({dict(names)})")
    if target:
        stats["extra_bells"].append(f"{bags}/{target}+{credits}c")
    # Fruit Filler: one useful of each non-town fruit, in the filler slots the bags can never need (one per 10k).
    # Treesanity: each non-town fruit once, progression, whatever Fruit Filler says
    non_town = [f for v, f in enumerate(fruit_filler.FRUITS) if v != o.town_fruit.value]
    if o.treesanity:
        wanted = non_town
    else:
        slots = (sum(names[n] for n in fruit_filler.FRUITS) + names[extra_bells.TEN_K] + names[extra_bells.THIRTY_K]
                 + credits)
        wanted = non_town[:max(0, slots - target)] if o.fruit_filler else []
    for fruit in fruit_filler.FRUITS:
        n = 1 if fruit in wanted else 0
        if names[fruit] != n:
            err(f"{fruit} x{names[fruit]} in the pool, want {n}")
        if o.treesanity and any(not i.advancement for i in placed if i.name == fruit):
            err(f"{fruit} not progression with Treesanity")
        if not o.treesanity and any(i.advancement or not i.useful for i in placed if i.name == fruit):
            err(f"{fruit} not useful-only")
    if len(placed) != len(mw.get_locations(me)):
        err(f"{len(mw.get_locations(me))} locations, {len(placed)} filled")
    for tool in tools_in_pool.TOOLS:
        n = 1 if o.tools_in_pool and tool != world.starting_tool else 0
        if names[tool] != n:
            err(f"{tool} x{names[tool]} in the pool, want {n}")
    tool_cats = {t: [c for c, ct in CATEGORY_TOOL.items() if ct == t] for t in tools_in_pool.TOOLS}
    tool_cats[tools_in_pool.SHOVEL].append(museumsanity.MUSEUM_BUG)  # mole cricket, pill bug
    for item in placed + list(mw.precollected_items[me]):
        if item.name in tools_in_pool.TOOLS:
            needed = any(world.museum_modes[c] for c in tool_cats[item.name])
            needed = needed or (item.name == tools_in_pool.SHOVEL
                                and bool((o.loansanity and o.fossil_loans) or o.treesanity))
            prog = bool(o.tools_in_pool) and needed
            if item.advancement != prog:
                err(f"{item.name} progression={item.advancement}, want {prog}")
    # Nook store: 3 useful Progressive Nook Store with items mode, else thresholds in slot_data
    store = nook_store_upgrades.PROGRESSIVE_NOOK_STORE
    items_mode = o.nook_store_upgrades.current_key == "progressive"
    if names[store] != (nook_store_upgrades.NOOK_STORE_UPGRADES if items_mode else 0):
        err(f"{store} x{names[store]}")
    if any(i.advancement or not i.useful for i in placed if i.name == store):
        err(f"{store} not useful-only")
    sd = world.fill_slot_data()
    if sd["nook_store_upgrades"] != o.nook_store_upgrades.value:
        err(f"slot_data nook_store_upgrades {sd['nook_store_upgrades']}")
    want_t = {"progressive": [],
              "sales": [o.nook_n_go_sales.value, o.nookway_sales.value, o.nookingtons_sales.value],
              "catalog": [o.nook_n_go_catalog.value, o.nookway_catalog.value, o.nookingtons_catalog.value]}
    if sd["nook_store_thresholds"] != want_t[o.nook_store_upgrades.current_key]:
        err(f"slot_data nook_store_thresholds {sd['nook_store_thresholds']}")
    # Favor pools: pools - 1 progression Progressive Favor Pool, favor_pools x per favor checks
    want_pools = max(world.favor_pools - 1, 0)
    if names[FAVOR_POOL] != want_pools or any(not i.advancement for i in placed if i.name == FAVOR_POOL):
        err(f"{FAVOR_POOL} x{names[FAVOR_POOL]}, want {want_pools} progression")
    favor_locs = [loc for loc in mw.get_locations(me) if loc.name.startswith("Favor ")]
    # Favorsanity off: 0 pools
    if world.favor_pools != (o.favor_pools.value if o.favorsanity else 0):
        err(f"favor_pools {world.favor_pools}")
    if len(favor_locs) != world.favor_pools * o.favors_per_pool.value:
        err(f"{len(favor_locs)} favor locations, want {world.favor_pools} x {o.favors_per_pool.value}")
    # slot_data = the options; the client computes the favor checks from them
    if (sd["favorsanity"], sd["favor_pools"], sd["favors_per_pool"]) != (
            o.favorsanity.value, o.favor_pools.value, o.favors_per_pool.value):
        err(f"slot_data favorsanity {sd['favorsanity']} / favor_pools {sd['favor_pools']} / "
            f"favors_per_pool {sd['favors_per_pool']}")
    if (sd["favor_pools"] * sd["favors_per_pool"] if sd["favorsanity"] else 0) != len(favor_locs):
        err("client's favor check count (favor_pools x favors_per_pool) != favor locations")
    # Shellsanity: slot_data = the options; the client computes the beach checks per month from them
    beach_locs = [loc for loc in mw.get_locations(me) if loc.name.startswith("Beach: ")]
    if (sd["shellsanity"], sd["beach_checks_per_month"]) != (o.shellsanity.value, o.beach_checks_per_month.value):
        err(f"slot_data shellsanity {sd['shellsanity']} / beach_checks_per_month {sd['beach_checks_per_month']}")
    if 12 * (sd["beach_checks_per_month"] if sd["shellsanity"] else 0) != len(beach_locs):
        err(f"{len(beach_locs)} beach locations, want 12 x the client's checks per month")
    # Treesanity: slot_data = the options; the client computes the tree checks per fruit from them
    tree_locs = [loc for loc in mw.get_locations(me) if loc.name.startswith("Tree: ")]
    if (sd["treesanity"], sd["tree_checks_per_fruit"]) != (o.treesanity.value, o.tree_checks_per_fruit.value):
        err(f"slot_data treesanity {sd['treesanity']} / tree_checks_per_fruit {sd['tree_checks_per_fruit']}")
    if len(fruit_filler.FRUITS) * (sd["tree_checks_per_fruit"] if sd["treesanity"] else 0) != len(tree_locs):
        err(f"{len(tree_locs)} tree locations, want 5 x the client's checks per fruit")
    # Shuffle Hourly Music: [] when off, else every hour theme (1-24) once
    want_songs = list(range(1, 25)) if o.shuffle_hourly_music else []
    if sorted(sd["hourly_music"]) != want_songs:
        err(f"slot_data hourly_music {sd['hourly_music']}")
    if names[HOUSE] != (len(loansanity.LOANS) - 1 if o.loansanity else 0):
        err(f"{HOUSE} x{names[HOUSE]}")
    for name in MONTHS + SLOTS:
        n = (0 if start[name] else 1) if o.timesanity else 0
        if names[name] != n:
            err(f"{name} x{names[name]}, want {n}")
    # Catalogsanity: N pools of M distinct eligible items (never the froggy chair), categories by size,
    # N - 1 progression pool items, slot_data = the pools
    pools = world.catalog_pools
    n, m = (o.catalog_pools.value, o.catalog_pool_size.value) if o.catalogsanity else (0, 0)
    flat = [i for pool in pools for i in pool]
    eligible = {i for ids in CATALOG_ITEMS.values() for i in ids}
    if len(pools) != n or any(len(pool) != m for pool in pools) or len(set(flat)) != len(flat):
        err(f"catalog pools {[len(p) for p in pools]}, want {n} x {m}, distinct")
    if FROGGY_CHAIR in eligible or not set(flat) <= eligible:
        err("catalog pools: froggy chair eligible or item outside the eligible set")
    # Shares over what's left once the set goals' pieces are out
    left = catalogsanity.eligible(furniture_sets.catalog_excluded(world))
    left_count = sum(len(ids) for ids in left.values())
    for cat, ids in left.items():
        got = len(set(flat) & set(ids))
        share = n * m * len(ids) / left_count
        if abs(got - share) >= 1:
            err(f"catalog {cat}: {got} picked, share {share:.2f}")
    if names[CATALOG_POOL] != n:
        err(f"{CATALOG_POOL} x{names[CATALOG_POOL]}, want {n}")
    if any(not i.advancement for i in placed if i.name == CATALOG_POOL):
        err(f"{CATALOG_POOL} not progression")
    if sd["catalog_pools"] != pools or sd["new_item_chance"] != o.new_item_chance.value:
        err("slot_data catalog_pools / new_item_chance")
    # Fish passes: one progression item per pass, only with fish checks
    passes_on = o.fish_availability.current_key == "progressive" and bool(world.museum_modes[museumsanity.MUSEUM_FISH])
    for name in fish_availability.FISH_PASS_ITEMS:
        if names[name] != (1 if passes_on else 0):
            err(f"{name} x{names[name]}, want {1 if passes_on else 0}")
    if any(not i.advancement for i in placed if i.name in fish_availability.FISH_PASS_ITEMS):
        err("fish pass item not progression")
    if sd["fish_availability"] != o.fish_availability.value or sd["critter_odds"] != o.critter_odds.value:
        err("slot_data fish_availability / critter_odds")
    # Bug passes: one progression item per pass, only with bug checks
    bug_passes_on = o.bug_availability.current_key == "progressive" and bool(world.museum_modes[museumsanity.MUSEUM_BUG])
    for name in bug_availability.BUG_PASS_ITEMS:
        if names[name] != (1 if bug_passes_on else 0):
            err(f"{name} x{names[name]}, want {1 if bug_passes_on else 0}")
    if any(not i.advancement for i in placed if i.name in bug_availability.BUG_PASS_ITEMS):
        err("bug pass item not progression")
    if sd["bug_availability"] != o.bug_availability.value:
        err("slot_data bug_availability")
    # Progressive fossils: one progression item per series, only with fossil checks
    series_on = o.fossil_availability.current_key == "progressive" and bool(world.museum_modes[museumsanity.MUSEUM_FOSSIL])
    for name in fossil_availability.FOSSIL_SERIES_ITEMS:
        if names[name] != (1 if series_on else 0):
            err(f"{name} x{names[name]}, want {1 if series_on else 0}")
    if any(not i.advancement for i in placed if i.name in fossil_availability.FOSSIL_SERIES_ITEMS):
        err("fossil series item not progression")
    museum_items = sum(n for name, n in names.items() if name.startswith("Museum: "))
    # Donation items: only with the Museum goal, one per thing in each category with checks
    want_museum = sum(len(museumsanity.MUSEUM_NAMES[c]) for c, m in world.museum_modes.items() if m)
    # Arachnophobia: no spider item or locations
    spider_on = bool(world.museum_modes[museumsanity.MUSEUM_BUG]) and not o.arachnophobia
    if bool(world.museum_modes[museumsanity.MUSEUM_BUG]) and o.arachnophobia:
        want_museum -= 1
    spider_locations = {museumsanity.museum_find_name(museumsanity.MUSEUM_BUG, "spider"),
                        museumsanity.museum_donate_name("spider")}
    if not spider_on and spider_locations & set(world.museum_locations):
        err("spider locations with Arachnophobia / without bug checks")
    if "Museum" not in o.goal.value:
        want_museum = 0
    if museum_items != want_museum:
        err(f"{museum_items} museum items, want {want_museum}")
    # Museum goal: exactly museum_goal_count donation items are progression, the rest useful
    if "Museum" in o.goal.value:
        museum_placed = [i for i in placed if i.name.startswith("Museum: ")]
        prog = sum(i.advancement for i in museum_placed)
        if prog != world.museum_goal_count or sd["museum_goal_count"] != world.museum_goal_count:
            err(f"{prog} museum items progression, want museum_goal_count {world.museum_goal_count}")
        if any(not i.advancement and not i.useful for i in museum_placed):
            err("museum items neither progression nor useful with the Museum goal")

    # Spheres (1 = open at the start): every location lands in the first sphere where our rule holds
    rules = location_rules(world)
    have = Counter(start)
    spheres = list(mw.get_spheres())
    for i, sphere in enumerate(spheres):
        if not sphere:
            rest = spheres[i + 1] if i + 1 < len(spheres) else set()
            err(f"{len(rest)} unreachable locations, e.g. {sorted(loc.name for loc in rest)[:3]}")
            break
        for loc in sphere:
            rule = rules.get(loc.name)
            if rule is None:
                err(f"no test rule for {loc.name}")
            elif not rule(have):
                err(f"{loc.name} in sphere {i + 1}, but its rule fails with the items before it")
        # Anything still out whose rule already holds should have been in this sphere
        new = Counter(loc.item.name for loc in sphere if loc.item.player == me)
        if i == 0:
            stats["sphere1"].append(len(sphere))
        for loc in sphere:
            if loc.item.name in tools_in_pool.TOOLS:
                stats["tool_sphere"][loc.item.name].append(i + 1)
        have += new
        later = set().union(*spheres[i + 1:]) if i + 1 < len(spheres) else set()
        for loc in later:
            if loc.name in rules and rules[loc.name](have - new) and loc not in sphere:
                err(f"{loc.name} is later than sphere {i + 1}, but its rule already holds there")
                break
    stats["spheres"].append(len([s for s in spheres if s]))

    # Goal
    state = mw.get_all_state()
    if not mw.can_beat_game(state):
        err("goal not reachable with everything")
    # Museum goal: one progression donation item short must not beat it (useful ones don't count in logic)
    if "Museum" in o.goal.value and world.museum_progression:
        # Exact counts: after fill get_all_state has every placed item twice (item pool + locations)
        short = mw.get_all_state()
        for i, name in enumerate(sorted(world.museum_progression)):
            short.prog_items[me][name] = 1 if i > 0 else 0
        if mw.has_beaten_game(short):
            err("Museum goal beaten one progression donation item short")
    # Catalog goal: ceil(N x M x percent) items, so one pool short of holding them must not beat it
    if "Catalog" in o.goal.value:
        want = -(-n * m * o.catalog_goal_percent.value // 100)
        if sd["catalog_goal_count"] != want:
            err(f"slot_data catalog_goal_count {sd['catalog_goal_count']}, want {want}")
        need = -(-want // m)  # Progressive Catalog Pool, one per pool
        state.prog_items[me][CATALOG_POOL] = need - 1
        if mw.has_beaten_game(state):
            err(f"Catalog goal beaten with {need - 1} {CATALOG_POOL}, needs {need}")
    # Set goals: each piece once, progression, never a Catalogsanity check; one piece or the basement short fails
    pieces = []
    if "Furniture Set" in o.goal.value:
        set_name = list(furniture_sets.FURNITURE_SETS)[o.furniture_set.value]
        pieces += furniture_sets.FURNITURE_SETS[set_name]
        if sd["furniture_set_items"] != [GAME_ITEMS[p] for p in furniture_sets.FURNITURE_SETS[set_name]]:
            err(f"slot_data furniture_set_items {sd['furniture_set_items']}")
    elif sd["furniture_set_items"]:
        err("furniture_set_items without the Furniture Set goal")
    if "Chess Set" in o.goal.value:
        pieces += list(furniture_sets.CHESS_PIECES)
    for name in pieces:
        got = [i for i in placed if i.name == name]
        if len(got) != 1 or not got[0].advancement:
            err(f"set piece {name}: {len(got)} placed, progression {[i.advancement for i in got]}")
    pooled = {i for pool in world.catalog_pools for i in pool}
    if pooled & {GAME_ITEMS[p] for p in pieces}:
        err("set piece in a Catalogsanity pool")
    for name in pieces[:1] + pieces[-1:]:
        short = mw.get_all_state()
        short.prog_items[me][name] = 0
        if mw.has_beaten_game(short):
            err(f"set goal beaten without {name}")
    # Statue goal with Fossil Loans: the last loan's rule too (no shovel / no dinosaur item, Single Fossils kept, fails)
    if "Statue" in o.goal.value and o.fossil_loans:
        shorts = []
        if o.tools_in_pool:
            shorts.append(("the shovel", [tools_in_pool.SHOVEL]))
        if world.fossil_series_items:
            shorts.append(("a dinosaur fossil item", [f for f in world.fossil_series_items if f != "Single Fossils"]))
        for what, names_out in shorts:
            short = mw.get_all_state()
            for name in names_out:
                short.prog_items[me][name] = 0
            if mw.has_beaten_game(short):
                err(f"Statue goal beaten without {what}")
    if pieces and o.loansanity:
        short = mw.get_all_state()
        short.prog_items[me][loansanity.PROGRESSIVE_HOUSE] = 1
        if mw.has_beaten_game(short):
            err("set goal beaten without the basement")


def run_yaml(path: str) -> int:
    with open(path) as f:
        data = yaml.safe_load(f)
    options = data.get("Animal Crossing") or {}
    label = os.path.basename(path)[:-5]
    errors = []
    stats = {"sphere1": [], "spheres": [], "tool_sphere": {t: [] for t in tools_in_pool.TOOLS}, "extra_bells": []}
    for seed in range(1, SEEDS + 1):
        try:
            mw = generate(options, seed)
        except Exception as e:  # OptionError, FillError: report and go on
            errors.append(f"seed {seed}: generation failed: {type(e).__name__}: {e}")
            continue
        check_seed(mw, errors, stats)

    print(f"== {label}: {SEEDS} seeds, {len(errors)} errors")
    if stats["sphere1"]:
        s1 = stats["sphere1"]
        print(f"  sphere 1 checks: min {min(s1)}, avg {sum(s1) / len(s1):.0f}, max {max(s1)}; "
              f"spheres: {min(stats['spheres'])}-{max(stats['spheres'])}")
        tools = ", ".join(f"{t} {sorted(v)}" for t, v in stats["tool_sphere"].items() if v)
        if tools:
            print(f"  tool spheres found in: {tools}")
        if stats["extra_bells"]:
            print(f"  extra bells x10k got/option+credits: {', '.join(stats['extra_bells'])}")
        if min(s1) < SPHERE1_WARN:
            print(f"  WARN sphere 1 has only {min(s1)} checks in some seed")
    for e in errors[:10]:
        print(f"  FAIL {e}")
    if len(errors) > 10:
        print(f"  ... {len(errors) - 10} more")
    return len(errors)


def check_option_order() -> int:
    # The Options Creator lists a group's options in dataclass order, the WebHost in group-list order: keep them equal
    fields = list(AnimalCrossingWorld.options_dataclass.type_hints.values())
    fails = 0
    for group in AnimalCrossingWorld.web.option_groups:
        if not all(o.__module__.endswith("animal_crossing.options") for o in group.options):
            continue  # AP's own groups (Item & Location Options)
        in_dataclass = [o for o in fields if o in group.options]
        if in_dataclass != list(group.options):
            print(f"  FAIL option group {group.name}: dataclass order {[o.__name__ for o in in_dataclass]}")
            fails += 1
    print(f"== option order: {fails} group(s) out of order")
    return fails


# Option sets with no check doable at the start: must stop with the apworld's OptionError, not a FillError
NO_START_CHECKS = {
    # Catalog checks all need a Progressive Catalog Pool
    "catalog only": {"loansanity": False, "favorsanity": False, "museumsanity": False, "shellsanity": False,
                     "timesanity": False, "tools_in_pool": False, "catalogsanity": True, "goal": ["Froggy Chair"]},
    # Museum checks all need a tool, catalog checks a pool
    "museum needs tools": {"loansanity": False, "favorsanity": False, "shellsanity": False, "catalogsanity": True,
                           "museumsanity": True, "tools_in_pool": True, "starting_tool": "none",
                           "goal": ["Museum"]},
    # Loan and catalog checks all need shop hours, Morning has none
    "morning, shops closed": {"favorsanity": False, "shellsanity": False, "catalogsanity": True, "museumsanity": False,
                              "timesanity": True, "starting_time": "morning", "shops_always_open": False,
                              "goal": ["Statue"]},
    # Without Tools in Pool the tools are bought from Nook: museum checks need shop hours too (catalog checks a pool)
    "morning, shops closed, nook's tools": {"loansanity": False, "favorsanity": False, "shellsanity": False,
                                            "catalogsanity": True, "museumsanity": True, "tools_in_pool": False,
                                            "starting_tool": "none", "timesanity": True, "starting_time": "morning",
                                            "shops_always_open": False, "bug_availability": "all",
                                            "fish_availability": "all", "fossil_availability": "all",
                                            "goal": ["Museum"]},
}


def check_no_start_checks() -> int:
    fails = 0
    for label, options in NO_START_CHECKS.items():
        try:
            generate(options, 1)
            msg = "generated"
        except OptionError as e:
            msg = "" if "at the start" in str(e) else f"other OptionError: {e}"
        except Exception as e:
            msg = f"{type(e).__name__}: {e}"
        print(f"== no start checks ({label}): " + ("OptionError" if not msg else "FAIL " + msg))
        fails += 1 if msg else 0
    return fails


def check_extra_bells_fit() -> int:
    # extra_bells.filler_items over option x free slots (stub world): exact when it fits (10k three times as likely),
    # else every slot a bag, as close as fits without going over
    class Stub:
        pass
    fails = 0
    tens = thirties = 0
    for target in range(0, 101):
        for free in (0, 1, 5, 20, 34, 40, 60, 200):
            w = Stub()
            w.random = random.Random(target * 1000 + free)
            w.options = Stub()
            w.options.extra_bells = Stub()
            w.options.extra_bells.value = target
            names = extra_bells.filler_items(w, free)
            n10, n30 = names.count(extra_bells.TEN_K), names.count(extra_bells.THIRTY_K)
            got = n10 + 3 * n30
            if len(names) < free and got != target:
                ok = False
            elif len(names) > free or got > target:
                ok = False
            elif got < target:
                ok = len(names) == free and (got == target - 1 or n10 == 0)
            else:
                ok = True
            if free == 200:
                tens, thirties = tens + n10, thirties + n30
            if not ok:
                fails += 1
                print(f"   FAIL extra bells {target} in {free} slots: {n10} x 10k, {n30} x 30k")
    print(f"== extra bells fit: {fails} fail(s); 10k:30k with room {tens}:{thirties}")
    return fails


def check_catalog_max_with_sets() -> int:
    # The set goals' pieces leave the eligible list: over the reduced count, the pool size is lowered to fit (same
    # pool count)
    options = {"goal": ["Furniture Set", "Chess Set", "Catalog"], "catalogsanity": True, "catalog_pools": 3,
               "catalog_pool_size": 89, "furniture_set": "classic"}
    try:
        sizes = [len(p) for p in generate(options, 1).worlds[1].catalog_pools]  # 267 fits in 575 - 7 - 2 = 566
        msg = "" if sizes == [89] * 3 else f"3 x 89 gave {sizes}"
        options["catalog_pools"], options["catalog_pool_size"] = 6, 95  # 570 > 566: 6 x 94
        sizes = [len(p) for p in generate(options, 1).worlds[1].catalog_pools]
        msg = msg or ("" if sizes == [94] * 6 else f"6 x 95 gave {sizes}")
    except Exception as e:
        msg = f"{type(e).__name__}: {e}"
    print("== catalog max with set goals: " + ("lowered" if not msg else "FAIL " + msg))
    return 1 if msg else 0


def main():
    order_fails = (check_option_order() + check_no_start_checks() + check_extra_bells_fit()
                   + check_catalog_max_with_sets())
    yamls = sys.argv[1:] or sorted(os.path.join(HERE, "yamls", f) for f in os.listdir(os.path.join(HERE, "yamls"))) + EXAMPLE_YAMLS
    failed = sum(1 for y in yamls if run_yaml(y))
    print(f"== {failed} yaml(s) failed")
    sys.exit(1 if failed or order_fails else 0)


if __name__ == "__main__":
    main()
