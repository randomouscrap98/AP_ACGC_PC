# v3: Catalogsanity, Shellsanity, Nook store and availability

_Report date: 2026-10-09 through 2026-10-14. Covers the work log for this release line._

## Summary

0.3 expanded the randomizer with Catalogsanity, Shellsanity, Nook Store Upgrades, fish and bug availability passes, dynamic critter odds, crash reports, improved museum/timesanity behaviour and a much broader test suite. 0.3.1 followed with generation fixes and item-link stability.

## Design and implementation notes

_Migrated from the legacy `archive/v3_plan.md` and kept as the detailed decision record for this release; links and paths were adapted. The original file is also preserved in the private migration backup._

ARCHIVED 2026-10-16: still-open items moved to [`plan.md`](../todo.md) "Open from 0.3". Not edited after moving.

State at the 0.3.0 release (2026-10-14), with its open items (TODOs, known limitations, in-game test pass).
Work after 0.3.0 (branch b0.3.1, now 0.4.0): [`v4_plan.md`](20261015_v4-catalogsanity-shellsanity-availability.md). Parked ideas: [`plan.md`](../todo.md).

Leftovers from v2 ([`archive/v2_plan.md`](20261008_v2-museumsanity-timesanity-tools.md): timesanity, museumsanity, tools, spawns, weather, QoL; design and
hook detail live there). v1 is [`archive/v1_plan.md`](20261002_v1-house-loans-favors.md). Research: `research/` (game facts by topic).
Record decisions here as they're made.

## Features (not started)
- **Bug / Fish pause pages** (designed 2026-10-13, BUILT 2026-10-13 as shaped below, not run in game). Research: [`research/museum.md`](../research/20261008_museum.md) "Bug/fish pause pages" and
  "Is there an in-game bug/fish journal" (journal = inventory card, icons only, no info).
  Spec (all decided by the user 2026-10-13):
  - Two pause entries "Bugs" and "Fish", always present (offline too), greyed + toast without a save
    (`pc_ap_accepting`), like Catalog. Each: left/right = month (wraps; opens on the current month), ONE column,
    up/down scrolls one line (not smooth). Header = month name; status line = "Locked" for a month not owned under
    Timesanity (no list then), else e.g. "7 / 23 caught"-style count (wording free); gap before the list.
  - Rows: species available that month (any slot, either half), museum/journal index order.
    Line: [star] name, then Mn / Dy / Ev / Ni each in a fixed column (blank where absent; NO owned/unowned
    colouring of slots), then the day range, then a weather symbol. No labels.
  - Colour per line only: gray, no star = has none; white + star = has one; whole line gold = has both.
    "Has", per category's museumsanity mode (never use received items / AP museum state here):
    find+donate: find check sent / donate check sent, gold = both; find-only or donate-only: that check sent = white,
    gold impossible; category without museumsanity (and offline): journal bit / museum display bit, gold = both.
  - Day range (fish only; bugs have no halves): fish tables split days 1-15 / 16-end (`ac_set_ovl_gyoei.c:1822`).
    Show "1-15" or "16-<days in month>" when the species is in only one half, or when the halves have different
    slots. Halves identical -> no range. Halves differ -> show ONE half only (its slots + range, never merged):
    the half the player can reach now (owned month + owned slots under Timesanity); both or neither -> 1-15.
  - Weather: droplet = rain only (snail RAINING_ON_FLOWER, coelacanth); sun = not in rain (ON_FLOWER and
    FLYING_NEAR_FLOWERS_OR_AROUND bugs, ant ON_CANDY/ON_TRASH, firefly deletes itself in rain); else nothing.
    Grasshopper/dragonfly rain checks look like landing checks only (not traced fully).
  Shapes (go 2026-10-13, built as written; status line reads "N / M caught"):
  - Generated `pc/src/pc_ap_critter_data.c` + `pc/include/pc_ap_critter_data.h` by `ignore/tools/museum_dump/
    dump_museum.py` (which today merges fish halves; add a per-half pass + spawn areas for weather), `--check` run
    from check_apworld_sync: `{ u8 slots[12][2]; u8 weather; }` per bug/fish (museum index), slot bits per
    month+half (bugs: same both halves), weather ANY / RAIN_ONLY / NO_RAIN; same >= 2 hours rule and SPECIAL cases
    (bee, ant, coelacanth) as museum_data.py, so it matches the logic. Add both to PC_SOURCES.
  - `pc/src/pc_menu_list.c/.h`: shared paged list (header + status line, rows x columns, scroll clamp, "..."
    markers; built without a callback: the page loops pc_menu_list_first..end). Move `pc_ap_catalog_menu` onto it (2 columns there).
  - `pc/src/pc_ap_critter_menu.c/.h`: one module, enter(bugs|fish); pure helper for the half pick (unit tested).
  - Module `pc_ap_museumsanity_critter_status(m, cat, idx, journal, displayed)` -> 0 none / 1 has one / 2 gold
    (checks via ap_locations_checked); facade `pc_ap_critter_status(cat, idx)` reads journal
    (`mSM_COLLECT_INSECT/FISH_GET`) + museum display bits.
  - Names: `mIN_copy_name_str` (bugs ITM_INSECT_START + idx, fish `mNT_FishIdx2FishItemNo`), trim padding.
  - Tests: status per mode, half pick, month paging + locked months, data --check. Then changelog, reference.md
    module map, in-game test list.
- **Progressive Nook Store** (built 2026-10-12, not run in game; module `pc_ap_store`). Decisions 2026-10-12. Research: [`research/items_and_shop.md`](../research/20261008_items-and-shop.md)
  "Nook store upgrades", stock per level in [`research/catalog.md`](../research/20261012_catalog.md). Gate: `mSP_GetRealShopLevel` (existing TARGET_PC block).
  - One option, one mode: (a) Progressive Nook Store x3 in the pool (default; useful, not progression),
    (b) total spent (cumulative `sales_sum`, like vanilla), settable like loan amounts, default 15k/40k/75k,
    (c) catalog count (all registered items, independent of catalogsanity). Modes don't stack.
  - Sales mode needs the `mSP_PlusSales` clamp (`m_shop.c:1283`, vanilla constants) to follow our thresholds.
  - Online: no visitor requirement ever. Keep vanilla 2-day renovation. No upgrade checks for now.
  - Offline: fully vanilla.
  - Catalog-count defaults: 30/70/120.
  - Built as: target level capped at current + 1 (one renovation at a time), never below current; catalog = current
    player's collected bits minus the bug/fish journal bits; sales mode keeps a clamp (at our thresholds).
  - Opening leaflet (`m_shop.c:1240`) uses `mSP_GetShopLevel()` on PC: with 2+ levels owed the real level is already
    one higher there (vanilla assumes real == current).
- **Catalogsanity (progressive item pools)** (steps 1-5 built 2026-10-12, not run in game; decisions 2026-10-12). Research: [`research/catalog.md`](../research/20261012_catalog.md).
  - N pools x M items (validate N*M <= eligible), eligible = A/B/C minus fixed/starting hand-outs (652 of 687),
    balanced per category where possible. Pool 1 is open at start (not settable); N can be set to 1 (no pool items);
    other pools are progression AP items. Defaults: 10 x 10 (decided 2026-10-12; 100 checks; default yaml today = 130).
    Froggy chair (FTR_ARI_ISU01 0x10A4, ftr list B) is never in a pool (user 2026-10-12: a later froggy chair goal
    comes from outside the pools), so eligible = 651. Registering a pool item in the catalog = check (`mPr_SetItemCollectBit`).
  - Step 1 (apworld) decisions 2026-10-12: options `catalogsanity` (on), `catalog_pools` N 1-100 (10), `catalog_pool_size`
    M 1-100 (10), `new_item_chance` 0-100 (75); error if N*M > 651. Unlocks: (N-1)x "Progressive Catalog Pool"
    (progression, id 0x10005); pool k needs k-1. Locations "Catalog: <name>", id 0x40000 + game item id (all 651
    registered). All 16 starting shirts excluded. Timesanity (Shops Always Open off): catalog checks need a slot
    with the store open (Day/Evening/Night, same as loans). Pools balanced per category by largest remainder.
    Eligible data generated into the apworld by a script in `ignore/tools/catalog/`, sync-tested.
    slot_data: `catalogsanity`, `catalog_pools` (N lists of game item ids), `new_item_chance`.
    BUILT 2026-10-12 (`catalog.py`, `catalog_data.py` from `tools/catalog/gen_catalog_data.py`). Default seed: 230 locations.
  - Step 2 (client sends checks) decisions 2026-10-12: module `pc_ap_catalogsanity`; no decomp hook: every tick
    (`pc_ap_tick`, gated by `pc_ap_accepting`) send "Catalog: X" for each open-pool item with its catalog bit set
    (`mSP_CollectCheck`), so a pool unlock sends already-registered items at once (user OK'd). Nothing persisted.
    Repeat `ap_send_location` = ~10 ns, no network (benchmarked). No toast/overlay yet. Offline: forced off.
    BUILT 2026-10-12 (U): DLL parses `catalogsanity`, `catalog_pools` (flattened items + pool index, max
    AP_CATALOG_MAX 651), `new_item_chance`; offline forces it off. Tests: facade tick in test_pc_ap_logic, id sync
    in check_apworld_sync. ap_rig checks slot_data parsing (3 x 4 pools, real seed). Not run in game.
  - Step 3 (picker) decisions 2026-10-12: hooks (all #ifdef TARGET_PC) = picker `if` at the top of
    `mSP_SelectRandomItem_New` after `goods_seg_p` (common/uncommon/rare/ABC requests only), source begin/end
    around `mSP_MakeRandomGoodsList` (Nook); un-static `mSP_get_cloth_season`. Non-source requests use the
    "everything else" picker from step 3 on (0% new, vanilla tier odds gone). Diaries EXCLUDED from pools
    (eligible 651 -> 636; diaries stay vanilla). Nothing left to pick = empty slot (shop skips EMPTY_NO,
    `ac_shop_design.c:173`; not checked in game). December tree/New Year swap stays. "Uncollected only" requests
    from non-sources (sale-day spotlight `ac_event_manager.c:425`) = a non-pool item you don't own. Wisp doesn't
    use the selector: own hook in step 4/5 (until then he can leak pool items).
    BUILT 2026-10-12 (U): picker `pc_ap_catalogsanity_pick` (request struct, buckets new / everything else,
    fallbacks: other bucket (sources only) -> repeats (not for "not in catalog") -> EMPTY_NO), facade
    `pc_ap_catalog_source` / `pc_ap_catalog_pick`, hooks in m_shop.c. Diaries removed in gen_catalog_data.py
    (636). Tests: test_catalog_pick (facade, fake lists; negative-checked), sphere yaml catalog_max 53 x 12, ap_rig.
    Not run in game.
    New Item Chance minimum raised to 5 (user 2026-10-12): at 0 non-furniture pool checks were unreachable (only
    Nook's rare slot is "always new", the else bucket is never empty) while logic counted them.
  - Step 4 (sources) decisions 2026-10-12: option set `catalog_sources` "Catalog Sources" (Favors, Trades, Lost and
    Found, Dump, Letters, Trees, Presents, Grab Bags, Wisp; all on), sent like `goal` (sorted names -> bits). No
    logic effect (Nook covers everything). One New Item Chance for all. RARE requests from sources always new
    (presents, grab bags, letter-quality top ranks). Letters = villager reply presents (`m_npc.c:1532`) AND
    letter-quality rewards (`mQst_GetPresent` `m_quest.c:589`). Presents = tree + balloon (indistinguishable at the
    roll, `m_private.c:603`). Wisp as source: always a new open-pool item (any category) while one is left; not a
    source / none left: port copy of his scan that skips unregistered pool items. Lost & found: only the daily item
    (`m_all_grow_ovl.c:3173`), not the 3 placed at town creation. Other givers stay non-sources.
    BUILT 2026-10-12 (U): option `CatalogSources` (options.CATALOG_SOURCES), DLL `catalog_sources` bits
    (`read_catalog_sources`), module `is_source` + `wisp_pick`, facade `pc_ap_wisp_item`; source markers in
    ac_quest_talk_init.c (favors), ac_quest_talk_normal_init.c (trades loop), m_all_grow_ovl.c (lost and found,
    dump), m_npc.c (reply present), m_quest.c (letter quality), bg_item_common.c_inc (trees), m_private.c
    (presents), m_tag_ovl.c (grab bags); Wisp `if` in aEGH_not_collect_get (EMPTY_NO -> peach). Tests:
    test_catalog_sources (negative-checked), sync of source names/bits, ap_rig (Lost and Found + Wisp). Not run in game.
  - Step 5 (leaks) 2026-10-12, BUILT (U): `pc_ap_catalog_item_allowed` (pool item not in the catalog = not allowed;
    furniture any facing, stationery any stack) makes such passwords invalid (`mMpswd_check_present`, every
    redeem path). `pc_ap_catalog_safe_item(item, source)` at the end of `aQMgr_actor_set_reward` (favors: worn
    shirt, house furniture, other player's shirt) and per trade offer: a disallowed item becomes a roll of its
    shop category (`mSP_ItemNo2GoodsListCategory`, un-static) as that source; empty roll (only stationery can run
    out) = CLOTH001. A swapped worn shirt switches the reward talk to plain cloth (as the game does for another
    player's shirt). Tests: test_catalog_allowed (negative-checked). Not run in game.
  - Leak sweep (2026-10-13, [`research/catalog.md`](../research/20261012_catalog.md) "leak sweep"), DONE: 1-2 (letter paper, Nook job PAPER55): all
    stationery out of the pools; 3: CLOTH226 (inventory background) excluded. Eligible 636 -> 575
    (gen_catalog_data.py, AP_CATALOG_MAX, sphere yaml catalog_max 23 x 25). 4 (Card B town visiting) out of scope:
    cheating is the player's call. The port's stationery handling (`_entry` stack size) stays, harmless.
    Catalogsanity goal: built 2026-10-13 (below).
    TODO (user may ask): generate a seed where a category's "everything else" bucket is empty, to check the
    empty shop slot in game.
    Later steps: 3 picker, wired to Nook first (Nook is always a source, never an option), 4 the other sources + RARE always new, 5 leaks.
  - Pool items are exclusive: only enabled sources produce them, via our picker. Port: one hook at the top of
    `mSP_SelectRandomItem_New` (`m_shop.c:513`) for ABC/COMMON/UNCOMMON/RARE: enabled source context -> pool
    picker; otherwise our non-pool picker (A/B/C minus pool items, vanilla tier odds, season tags).
  - Sources: Nook always; options (all on by default): favors, villager trades/sales, lost & found, dump, villager
    letter replies (only; not mom/Valentine's/birthday), tree shakes, balloon presents, grab bags, Wisp.
    Each needs a one-line context hook before its call.
  - Pool picker, one option "new item chance" 0-100 (default 75): per roll, with that chance pick an unregistered
    item of the requested category from unlocked pools, if any. Otherwise (bad roll or none left) pick uniformly
    from everything else: non-pool A/B/C + already-registered pool items (no difference between the two). Locked
    pools never roll. Rarity/tier ignored, except: RARE requests from enabled sources (Nook's rare slot `m_shop.c:852`,
    grab bags `m_tag_ovl.c:5153`, tree/balloon presents `m_private.c:603`) are always new when possible (100%).
    Disabled sources use the same "everything else" bucket (0% new); vanilla luck/feng shui odds are dropped. Seasons dropped for pool clothes, kept for non-pool clothes.
  - Leaks: passwords block pool items (`mMpswd_check_present` `m_mail_password_check.c:1168`); Wisp filtered when
    not a source; villager house furniture / worn clothes: see open item. e-Reader unreachable on PC.
  - Offline: forced off (fully vanilla).
  - Shop star marker for unregistered items: later (research in items_and_shop.md).
  - Villager items (favor reward from house, worn clothes, islander room furniture): a hand-over of a pool item
    not from our picker is replaced by a picker roll (same category/source, same new-item chance).
- **Froggy chair goal** BUILT 2026-10-13 (U): Goal value "Froggy Chair" (AP_GOAL_FROGGY). Done when the froggy
  chair (FTR_ARI_ISU01, never in a catalog pool) is in the current player's catalog (`pc_ap_goals_done`), any
  way it got there; no logic (always true, user). Sent with K.K. like the others. Tests: test_goal_froggy,
  sphere yaml goal_froggy. No overlay line.
- **Catalog goal** BUILT 2026-10-13 (U): Goal value "Catalog" (AP_GOAL_CATALOG) + Catalog Goal Percent (85,
  1-100). Needs Catalogsanity (OptionError). slot_data `catalog_goal_count` = ceil(pool total x %). Done when that
  many open-pool items are in the current player's catalog (`pc_ap_catalogsanity_registered`, = checks sent);
  locked-pool entries don't count. Logic: pools needed to hold the count (each Progressive Catalog Pool), plus a
  shop slot with Timesanity (and shops not always open). Tracker line "Catalog: x / goal" under Catalog Pools.
  Not in the default goal set (user). Tests: test_goal_catalog, sphere yamls goal_catalog / goal_catalog_time
  (check_spheres: slot_data count, one pool short can't beat it; negative-checked).
- **Island design** (OPEN; research [`research/island.md`](../research/20261015_island.md) 2026-10-15; island is closed in AP until then, `pc_ap_island_closed`, Kapp'n line 0x3074).
  Ideas: pre-appraised fossils (GBA placeholder 0xFEA6, `m_shop.c:2325`), island fish/bugs, island villager
  (islander name -> id table; rolled in mISL_init + finaliser). Island weather is still random.
- **Painting checks**: `painting_checks` has only "disabled". Plan: 15 art items + "Buy X" find checks (ids
  reserved: item `0x10100 + 0x40 + idx`, find `0x30140 + idx`), not counted in the museum goal until enabled.
- **Glowsanity**: in v2 scope, never started. Research: [`research/museum.md`](../research/20261008_museum.md) "Option B'" (glowing spots, "Glow k").
- **QoL "shop never sells out"** (user, 2026-10-07): bought items stay in stock. Research [`research/shop_never_sells_out.md`](../research/20261015_shop-never-sells-out.md) (2026-10-15).
- **Ideas only**: favorsanity tool batches, passwords, holiday checks ([`research/holidays.md`](../research/20260930_holidays.md)),
  catalog unlock, Ring Link ([`research/ap_framework.md`](../research/20261008_ap-framework.md)). Golden Net/Rod trophies may change with catch checks.
- **External ideas** (2026-09-30, not needed now): `archive/ideas/` (ideas PDF, FridayFables Manual apworld).
- **From the original wishlist** (2026-09-28, `archive/randomizer_plan.txt`; code leads in
  [`archive/archipelago_randomizer_notes.md`](../research/20261001_archipelago-randomizer-notes.md) §3, unverified):
  - Goals: N villager portraits (no portraits in GC: [`research/friendship.md`](../research/20261015_friendship.md)), catalog % (done as the Catalog goal, pool items only).
  - Locations: villager friendship levels ([`research/friendship.md`](../research/20261015_friendship.md)), catalog registrations.
  - Items: weather, holidays, Nook store upgrades (gate `shop_level` increments instead of `sales_sum`).
  - QoL: friendship multiplier, cost multiplier, higher chance of new items from villagers (gift logic around
    `m_npc.c` `mNpc_SetPresentCloth` / `mNpc_GetRemailPresent`).

- **Defaults tuned from sphere analysis** (2026-10-13, user; [`research/spheres_defaults.md`](../research/20261015_spheres-defaults.md)): Catalog Pools 5 x 15
  (was 10 x 10: thin sphere 1, long 10-location tail), Shops Always Open on (Morning starts had no shop: sphere 1 of
  10), Museum Goal Percent 70 (was 85), and only museum_goal_count donation items are progression (rest useful):
  progression 63% -> 48%. Season-locked fossils checked: little sphere effect, left as an option. Starting tool
  random was measured (sphere 1 ~46) but not adopted. More gates: [`plan.md`](../todo.md).

## Known limitations (left as is unless they bite)
- Favors with igloo / joint-event villagers use their own talk (no handover); workaround = change the date.
- Weather forecast on the Date & Time page doesn't know event days or Nook's job overrides.
- Normalized fish spawns are only roughly equal (wrong-area rows aren't zeroed, vanilla redraws).
- Blathers says "it'll be on display" for a donation whose item isn't received yet.
- Year is always free in the Date & Time menu; revisit if holiday checks need predictable weekdays/Feb 29.
- Offline on a timesanity save: clock jumps from the frozen date to the real date (normalized if on). Read in
  code, not tested.

## In-game test pass (built + unit tested, NOT run in game)
- Museumsanity: display sync, Blathers accept/refuse per mode, plaques, mail donations, T-rex completion line.
- Catch checks (incl. island/tourney), instant fossils beyond the basic case, vanilla fossil mode.
- Critter + fossil spawns (normalized/dynamic/season_locked; critter dynamic = normalized x4 since 2026-10-12),
  goal on K.K. song. Loan options as NamedRange on the web page / Options Creator.
- Tools in pool: shop filter, lost & found sapling, contest block, tool letters (shovel mail verified).
- Weather: fixed per date, rain on the 13th, forecast symbols (181 may not be the lightning glyph).
- QoL: villagers never sleep / don't leave, turnips never spoil, no falling stalks, no weeds, shops always open.
- Villager blacklist + starting pool, town day, starting shirt.
- Date & Time reload details: season, shop stock, mail, no Resetti, mailbox kept, right player.
- 0.2.1/0.2.2 leftovers: tracker months/hours/tools lines, morning-loan logic rule, run-from-exe-folder
  (`pc_chdir_to_exe`), message patch warnings, force_remove_date countdown fix, borderless-acres net creep /
  dash-turn, quest expiry fix under frozen clock, letter options, loansanity off, offline "who are you?",
  Set clock same-day earlier hour, Date & Time page without timesanity, mini tracker hidden in submenus.
- Crash report (`pc/src/pc_crash.c`): per-frame sections (scene/date/weather/player, scene ring + heap) and the
  error box over fullscreen. Only `--crash-test` at boot was run (Xvfb never reaches play scenes).
- Vanilla OOB fixes under BUGFIXES (sound slots, insect list Jul->Aug, fish water check): build-verified only.

- Nook Store Upgrades (all three modes, leaflet text, one level per renovation).
- Goal letter (2026-10-14): sent once when all goals are done, retry on full mailbox, survives save/reload.
- Catalogsanity: check on pool unlock (registering a Nook purchase sends its check: user 2026-10-14); Nook's stock (new items, rare slot, December swap,
  empty slot); each Catalog Source on/off; Wisp; invalid pool passwords; swapped favor reward (worn shirt talk) and
  trade offers. Froggy Chair goal (catalog bit, sent at K.K.). Catalog goal (open-pool count, sent at K.K.;
  tracker "Catalog: x / goal" line).
- Catalog / Bugs / Fish pause pages: user checked in game 2026-10-13, look good.
- Native Linux build (2026-10-14; sandbox: EGL + llvmpipe only, title/intro/town/AP connect/--crash-test). User ran
  it in game (60 fps). Not checked: GLX on a real GPU, Wayland + `install-desktop-entry.sh` picking up the icon,
  audio (pulse/alsa), saving/loading (a copied Windows save loads, user 2026-10-14), receiving AP items, setup_en.md package names for Arch/Fedora/Ubuntu 24.04 (t64).
- 2026-10-13 session, user confirmed in game: pause main page centered, status/seed/version hidden in submenus,
  black boot + Nintendo logo/voice. Not run by the user: Fossil Dynamic equal odds, no-audio-device fallback (Wine only).

## Smaller TODOs / open user decisions
- Villager Blacklist / Starting Villagers yaml keys (research [`research/villager_yaml_keys.md`](../research/20261015_villager-yaml-keys.md): option 2 works via an alias subclass) need the personality ("Punchy (Lazy)", `villager_key` in
  options.py), hard to write by hand (user, 2026-10-13). Options: (1) bare names as keys (Claude's pick; Options
  Creator loses the personality), (2) accept both forms via a key-normalizing override (depends on OptionSet
  internals, unchecked). Maybe `valid_keys_casefold = True` too (unverified in the vendored AP). Not decided.
- Location names with an id suffix (duplicate item names in items.py): "Catalog: school desk (0x3208)", "Catalog:
  bus stop (0x3270)" (2026-10-13; was "organizer (0x2b02)", a diary, gone with diaries). Asked 2026-10-12 whether to
  rename; no answer yet.
- Player crash report (2026-10-12): crashes ON crossing an acre border, light rain, umbrella open, borderless
  acres OFF (vanilla acre scroll), hunting a snail. No cause found (two subagent sweeps; see history log). Needs a
  crash_*.txt from a build with pc_crash.c. Open question for the player: was borderless turned off in-game
  (`apply_borderless_acres_setting` only refreshes actors when turning it ON) or before starting?
  Weak lead: `aTUMB_actor_draw` derefs `parent` without a NULL check.
- Linux "flying actors" (user, 2026-10-14): actors (gyroid, signs, villagers) briefly fly across the screen, random,
  then stopped; not reproduced. osGetTime overflow fixed but probe runs didn't link it. Next step if it returns:
  note uptime + scene, probe build (render-side too). [`ignore/docs/research/linux_flying_actors.md`](../research/20261014_linux-flying-actors.md).
- pc/lib vendored deps (glad, fixNES, fontstash, stb_truetype) don't copy their licences to bin/licenses
  (only stb's LICENSE does since the Linux icon). Noticed 2026-10-14, not fixed.
- Example YAMLs in `docs/game_info_en.md` never generated; maybe copy into `apworld/animal_crossing/docs/`.
- Stale player docs (sweep 2026-10-08; `game_info_en.md` rewritten 2026-10-14): [`archipelago.md`](../research/20261001_archipelago-development-notes.md) lists done
  features as "Pending" (user may drop the file); `setup_en.md` vs `offline_example.json` file name;
  DLL fallbacks `no_cockroaches`/`more_favors`/`critter_spawns` and example `critter_spawns` differ from the apworld.
- Overlay direction undecided (depends on what it should do beyond status/toasts): options in
  [`research/overlay_options.md`](../research/20261008_overlay-options.md). Also: always-on vs title/pause option; toasts capped by count not height, no line gap.
- Prefill train name editors from slot_data; island villager option; real wss server test; in-game log viewer.

## Open review findings (re-checked 2026-10-08; ask before changing)
- Status handlers: socket_error and disconnect log at error level on every retry (spam), `ap_archipelago.cpp:314/321`.
- `ApLogEntry` stores no level and `ap_log_get` has no min-level filter, so a log viewer can't filter (`ap_log.h:27-43`).
- `format(printf, ...)` may want `gnu_printf` on mingw; harmless until a log call uses `%zu`/`%lld` (`ap_log.h:34`).
- IDs/defaults duplicated C vs apworld. `check_apworld_sync.py` covers museum ids + fossil seasons only; not checked:
  Progressive House, loan base + `k*0x1000` stride, favor base, Bell Credit ids, month/slot bases, and the other
  `ap_slotdata.cpp` defaults (`default_loans`, `default_loan_checks`, every `.value(key, default)`).
- Server release on goal marks every Favor n checked; `pc_ap_favorsanity_done()` takes the max with
  `ap_highest_checked`, so the saved count jumps to favorsanity. Harmless unless favors mean more than checks.
- Overlay: status line has no clipping for long host/reason; SLOTREFUSED needs a restart (no retry);
  `pc_ap_overlay_toggle()` never called.
- Museum nits: apworld sends constant `fossil_seasons` (two sync paths with the C copy); `SEASONS` in museum.py
  unused; `pc_ap_museumsanity_slot_of` comment sits after the range checks, insect `<` vs fish `<=`.
- Public header: `AP_MAXSTRING`/`ap_config`/`ap_getconfig` exposed (overlay reads host/slotname, so needs a getter
  first); `ap_log.h` comment typos (:41-42 stray period, :20-23 `define` without `#`).
- Offline: a bad offline json shows the generic "invalid AP config" box (`pc_main.c:425-431`); gender, face, house,
  town_fruit, grass_shape have no "random" offline (missing key = 0; only starting_shirt defaults to random).

## Detailed work log

This is the migrated chronological work log for the period. It preserves the original session entries; facts that became standalone research are listed in `../history.md`.


### 2026-10-12: Crash report handler + rain/acre crash hunt

- Report: crashes on acre-border crossing in light rain, umbrella open, borderless acres off. Not reproduced;
  sandbox Xvfb runs never reach a play scene (5 min).
- New `pc/src/pc_crash.c` (+ `pc/include/pc_crash.h`, PC_SOURCES): SetUnhandledExceptionFilter (top of main, again
  after GL init) writes `crash_<date>_<time>.txt` (exception + module+offset, registers, 16 KB stack scan for
  call-preceded return addresses, gamePT doing_point via ReadProcessMemory, per-frame snapshot from `pc_ap_tick`,
  ring of 16 scene changes with zelda arena free/max/alloc, Toolhelp module list (startup + crash time), last 40
  AP log lines), then MessageBoxA. Static buffers, wvsprintfA/WriteFile, re-entry guard. `--crash-test` flag kept.
- DLL: `ap_log_try_get` (try_lock, ~50 ms) so the handler can't deadlock on the log mutex.
- `ignore/tools/crash_decode/crash_decode.py`: pure-Python COFF symbol lookup; downloads the GitHub release named
  in the report (cache gitignored), `--bin` for local builds. Release exes keep the symbol table (v0.2.2: 115k).
- Decisions: no `-g` (function names enough); error box yes; context beyond scene/date/weather OK.
- Verified: `--crash-test` report + decode (`_pc_crash_test` <- `_main`), release download. NOT verified: play-
  frame sections (temp crash at play frame 600 never fired under Xvfb).
- Crash hunt (subagents, then checked by hand): no confirmed cause. Ruled out: our weather hooks, rain particles,
  umbrella drip effects, snail/insect code, player wade timer, AP spawn hooks, player umbrella lifetime.
  Correction: villager-umbrella NULL-parent draw lead is weak (Actor_delete clears dw_proc of the deleted one).
- Vanilla bugs fixed under `#ifndef BUGFIXES` (user approved): `Na_SysLevStart` i->j; insect spawn array 43->45
  (Jul->Aug 8AM-4PM merges 21+21+3, counted from l_insect_month; next max 41); fish water check 40x40 -> 16x16
  (changes vanilla behaviour for dry acres). Build warning-free; not run.
- Mistake: the two earlier ignore/ commits this session (809769f, 5c5a3ab) used the default git identity, not
  Claude's. Left as is (no history rewrite).


### 2026-10-12: Dynamic spawns math + loan NamedRange

- Monte Carlo on the real spawn tables (scratchpad `spawn_sim.py`, not kept): mean spawns to collect a whole list.
  Fossils vanilla 144 / dynamic 55 / equal 96 / equal x4 43. River fish ~215 / ~65 / ~55 / ~27. Old critter dynamic
  (vanilla base x4) was no better than Normalized (the default); normalized x4 ~2x faster than either.
- `pc_ap_spawn_factors` (`pc_ap_museumsanity.c`): dynamic = normalized shares, wanted x PC_AP_SPAWN_BOOST, total kept.
  Header comment, options.py CritterSpawns doc, tests (`test_fish_spawns`/`test_insect_spawns`), CHANGELOG. Fossils
  unchanged (still vanilla base x4). Verified: museumsanity tests 447/447, build warning-free. NOT run in game.
- Loan options: `LoanAmount` Range -> NamedRange, max 9,999,999 -> 999,999, `special_range_names` default/vanilla per
  loan. Reason: AP shows Range only as a slider (WebHost + OptionsCreator, no text box; TextChoice would need our own
  int parsing). Verified: from_any vanilla/default/limits, apworld sphere checks all yamls + a vanilla/custom yaml.
  Web page itself not viewed; dropdown labels show "Vanilla (17400)" per the WebHost template.
- Full `ignore/tests/run.sh` failed linking test_pc_ap_logic (`pc_crash_note_frame` unstubbed since the crash handler
  work). Added the stub; that unmasked `test_critter_spawns` expecting old dynamic (nothing wanted = vanilla), now
  expects normalized. Full suite: all test files pass, apworld sphere checks 13 yamls x 12 seeds, 0 errors.


### 2026-10-12: Catalogsanity + Progressive Nook Store research and design (no code)

- Research (code only, nothing in game), all in [`docs/research/catalog.md`](../research/20261012_catalog.md) unless noted:
  - Registration: `mPr_SetItemCollectBit` (`m_private.c:559`) via pockets (NORMAL cond), opened presents, hand cursor,
    wearing, reading letters. Diaries, balloons, fans, pinwheels, tools register as furniture (`m_room_type.c:1915`).
  - Every item source (subagent sweep, then spot-checked), shop list sizes, which list each source uses; nearly all
    random items go through `mSP_SelectRandomItem_New` (`m_shop.c:513`, 45 call sites). Tier odds, clothes seasons.
  - Nook stock per store level; upgrade flow (`ac_shop_level.c`, `mSP_GetRealShopLevel`) in [`research/items_and_shop.md`](../research/20261008_items-and-shop.md).
  - Eligible pool set: A/B/C 687, minus 35 fixed/starting hand-outs = 652. Able Sisters hand out nothing.
  - Corrections: passwords are NOT blocked in the port (only planned); e-Reader unreachable (GBA stubs).
  - Shop "unregistered" star marker: feasible as an overlay (projection + CHAR_SYMBOL_STAR); [U] whether shop
    furniture is in the shop FG layer.
- Measured: default yaml = 130 locations (80 catch, 25 dig, 15 loans, 10 favors), seed in `~/ap_output`.
- Decisions recorded in [`docs/v3_plan.md`](20261014_v3-museumsanity-expansion.md) (Progressive Nook Store; Catalogsanity pools). Open: N/M defaults
  (leaning 10x10), nothing else blocking.
- Mistake: every ignore/ commit this session used the default (user) git identity instead of Claude's. Left as is.


### 2026-10-12: Nook Store Upgrades built (not run in game)

- Option `nook_store_upgrades` (items 1 default / sales 2 / catalog 3) + 3 sales and 3 catalog threshold options, in
  the main options area. Items: 3x Progressive Nook Store (0x10004, useful). slot_data `nook_store_upgrades`,
  `nook_store_thresholds` ([] with items). DLL `store_upgrades`/`store_thresholds`, offline forced AP_STORE_VANILLA.
- Module `pc_ap_store` (config only, no sidecar): level capped at current + 1 and never below current; sales clamp;
  catalog count = current player's collected bits minus the bug/fish journal (also in the furniture bits).
  Facade hooks `pc_ap_shop_real_level`, `pc_ap_shop_sales_cap`; decomp: `m_shop.c` `mSP_GetRealShopLevel`
  (existing TARGET_PC block) and `mSP_PlusSales` (new block).
- Tests: `test_pc_ap_store` (35), logic test includes the module, sync checks (id, levels, mode values), apworld yamls
  `store_sales`, `store_catalog` + pool/slot_data checks in check_spheres. All pass; build warning-free.
- [U] multi-level jump leaflet text (`m_shop.c:1240`), noted in v3_plan.
- Follow-up: world_version 0.3.0; CHANGELOG split (0.2.2 = master release; 0.3.0 = crash reports, Dynamic oomph,
  loan dropdown, memory-bug fixes, Nook Store). Leaflet fixed: `m_shop.c` uses `mSP_GetShopLevel()` under TARGET_PC.


### 2026-10-12: Catalogsanity step 1 (apworld) built

- `ignore/tools/catalog/gen_catalog_data.py` -> `apworld/.../catalog_data.py`: 651 eligible ids (A/B/C 687 minus 35
  fixed hand-outs minus froggy chair); asserts counts; `--check` run by check_apworld_sync.
- `catalog.py`: location "Catalog: <name>" (stationery drops " x4"), id 0x40000 + game id; `make_pools` (category
  share by largest remainder over all picks, spread evenly over pools). Options group Catalogsanity (catalogsanity,
  catalog_pools, catalog_pool_size, new_item_chance). (N-1) Progressive Catalog Pool 0x10005 progression; rules
  pool k needs k, + store-open slot under timesanity. slot_data catalogsanity/catalog_pools/new_item_chance.
- check_spheres: catalog rules, pool shape/eligibility/category share/pool items/slot_data; yamls catalog_off,
  catalog_one_pool, catalog_max (93x7). All pass; low_favors sphere-1 WARN is pre-existing.
- Option dataclass reordered earlier this session; order check in check_spheres.


#### Wrap-up (2026-10-12)

- NOT run in game: Nook Store Upgrades (all modes, leaflet fix, renovation per level), Options Creator order.
- Open: catalogsanity default is on but the client can't send catalog checks yet (seeds unbeatable if progression
  lands there) -> asked user whether to default it off until step 2; location name "Catalog: organizer (0x2b02)"
  (duplicate name suffix from items.py) -> asked whether to rename. Next: step 2 (DLL slot_data + check hook in
  `mPr_SetItemCollectBit`, stationery/clothes id normalization).


### 2026-10-12/13: Catalogsanity client (steps 2-5), Froggy Chair goal

- Options: Nook store options in group "Nook's Cranny" (after Museumsanity); slider text "Sales/Catalog Upgrades
  only:"; new Catalogsanity option texts; New Item Chance min 5 (0 left non-furniture checks unreachable).
- Step 2: DLL parses catalogsanity/catalog_pools (flattened items + pool idx, AP_CATALOG_MAX)/new_item_chance;
  module `pc_ap_catalogsanity` (open pools = 1 + received, next_check via mSP_CollectCheck); facade tick sends
  open-pool items in the catalog every tick (no hook). Benchmarked repeat ap_send_location ~10 ns (memory).
- Step 3: picker hook at top of mSP_SelectRandomItem_New (ABC/COMMON/UNCOMMON/RARE), Nook source markers in
  mSP_MakeRandomGoodsList; buckets new / everything else; RARE from a source always new; empty -> EMPTY_NO.
  Diaries removed from pools (only Nookway+ sells them): 651 -> 636; sphere yaml catalog_max 53x12.
- Step 4: option set Catalog Sources (9, all on, no logic), DLL bits AP_CATALOG_SOURCE_* (used directly, aliases
  removed at user request), 9 marker pairs in decomp, Wisp `if` in aEGH_not_collect_get (port pick, no copy).
- Step 5: pc_ap_catalog_item_allowed (passwords invalid in mMpswd_check_present), pc_ap_catalog_safe_item (end of
  favor reward choice + each trade offer; same shop category roll via un-static mSP_ItemNo2GoodsListCategory,
  CLOTH001 if empty; swapped worn shirt -> plain cloth reward talk).
- Froggy Chair goal (AP_GOAL_FROGGY, catalog bit, no logic, off by default).
- Tests: test_pc_ap_logic catalog/picker/sources/allowed/froggy (negative-checked each), sync checks (ids, max,
  source names/bits), ap_rig (3x4 pools, sources), sphere yamls. Build warning-free. NOTHING run in game.
- Sphere-test ImportErrors (AP Fill circular import) are pre-existing (same with HEAD apworld).
- Leak sweep (subagent, leaks 1-3 re-checked): letter paper registration, Nook job PAPER55, CLOTH226 background,
  Card B visiting. Recommendations in v3_plan, not decided.


### 2026-10-13: Review fixes, leak sweep decisions, tracker + Catalog pause page, bug/fish page design

- Review of catalogsanity + store (findings 1-8 in chat). Fixed: (1) one pool lookup by catalog entry
  (`pc_ap_catalogsanity_index` normalizes facing/stack; `_allowed` = index < 0 || CollectCheck); (2) random picks
  collect into a buffer (`_draw`, `_wisp_collect`; wisp_count/nth gone; Wisp lists ~1000 items measured, buffer
  2048); (4) catalog entry count moved to `pc_ap_catalogsanity_entry_count` (popcount all arrays minus journal bits),
  store module is value -> level only; (6) `source` out of the module: now `g_ap.catalog_source` (facade field).
  Not done: (3) decomp including pc_ap_catalogsanity.h for constants, (5) all_grow back-to-back ifdefs,
  (7) zero thresholds cap sales at 0, (8) Wisp peach fallback at hook site.
- Leak sweep decided: no stationery in pools at all + CLOTH226 excluded (636 -> 575; gen_catalog_data.py,
  AP_CATALOG_MAX, sphere yaml catalog_max 23x25, option texts); Card B visiting out of scope (cheating is fine).
- Mini tracker "Catalog Pools: open / total" (open capped at total). Facade pools_open/total, module pool_count.
- Catalog pause page `pc_ap_catalog_menu.c/.h`: main menu refactored to an entry list (`main_update`,
  pc_pause_menu.c); 2 columns row-major, scale 0.9, 11 rows, star + white for registered, gray otherwise, "Locked"
  for locked pools (facade returns no items for them), opens on first unfinished pool. test_pc_ap_catalog_menu.
  NOT run in game: layout values are guesses; user may switch to column-major after seeing it.
- Offline "Nook sells only a shovel": vanilla (Nook's Cranny tools gated by sales_sum 3k/8k/12k, 2 tool slots ->
  blank). Selling to Nook adds half the price to sales_sum.
- Correction: first said GC AC has no bug/fish journal; it does (inventory collection card, icons only). Still no
  month/time info anywhere in game (all messages dumped).
- Bug/fish pause pages: researched (fish halves, weather), all decisions + shapes in v3_plan, waiting for go.
- All tests pass (full run incl. apworld spheres), build warning-free.


### 2026-10-13: Bug/Fish pause pages built; pause pages as instances

- Built the Bug/Fish pages as shaped (v3_plan): dump_museum.py writes pc_ap_critter_data.c/.h (slots per month +
  half, weather from spawn areas; --check in check_apworld_sync; museum_data.py unchanged), pc_menu_list,
  pc_ap_critter_menu, pc_ap_museumsanity_critter_status + facade pc_ap_critter_status, pause entries Bugs/Fish.
  Only 7 fish differ per half. Tests: test_pc_ap_critter_menu, critter status (negative-checked). Not run in game.
- User wants consistent design: Date & Time, Catalog, Critter pages are now instance structs (pc_ap_*_menu* m),
  owned by pc_pause_menu.c; still read the facade (UI layer, no new facade). pc_menu_list lost its draw
  callback (pc_menu_list_first/end/y loop instead). Page table de-dup discussed and rejected (~12 lines saved,
  needs void* + optional entries).
- Pages now take input as one call: `pc_menu_action` enum + PC_MENU_STAY/BACK/RESUME in pc_menu_util.h;
  `pc_ap_{time,catalog,critter}_menu_input(m, act)`; pause menu's SDL translators return pc_menu_action and one
  block dispatches the three pages (Settings unchanged, own nav API).
- Data-flow sweep of pc_ap code (user: maintainability = clear ownership, no foreign mutation). Done: Date & Time
  reload state (step/date/player) moved out of pc_ap_timesanity into facade `g_ap.reload` (pc_ap_reload struct,
  pc_ap_logic.c) + `g_ap.time_change_allowed`; pc_ap_init clears them as before. Villager starter pick scratch
  state (statics) -> local `pc_ap_villagers_pick` passed to helpers. Left alone on purpose: overlay toast queue,
  g_ap.catalog_source (decomp marker scope), the modules. Rule agreed: module when logic decides by itself;
  plain facade struct when the state is a sequence of game side effects.
- `ignore/tools/gen_all.sh [--check]` runs all three generators (museum, catalog, villagers; villagers got
  `--check`); check_apworld_sync calls it once. reference.md: new "Generated code" and "Tests" sections (suites,
  per-file list, how to write a test, rig) for the user; memory `unit-tests` points there.
- Slip: ran `git checkout` on apworld/animal_crossing/villagers.py in the outer repo to undo a negative-test edit
  (file matched HEAD otherwise; told the user).
- run.sh on the user's host: NOT verified (needs debroot, unprivileged userns, host wine, uv); user may change later.


### 2026-10-13: Catalog goal

- Goal "Catalog" (AP_GOAL_CATALOG) + Catalog Goal Percent (85); slot_data catalog_goal_count; counts open-pool
  items in the catalog (pc_ap_catalogsanity_registered); logic = pools needed + Timesanity shop slot; tracker line.
- Tests: test_goal_catalog; sphere yamls goal_catalog(_time) with a one-pool-short negative check. Built clean.


#### 2026-10-13: sphere analysis + default tuning

- Tools: tests/apworld/sphere_report.py (AC detail) and sphere_compare.py (any world, defaults). FRLG 1.1.5
  apworld downloaded to the clone's custom_worlds/; setuptools<81 installed in .venv-musl for its pkg_resources.
- Findings in research/spheres_defaults.md: old defaults sphere 1 10-22 (Morning start = 10), 63% progression,
  catalog tail; vs OoT (39% prog, depth ~24) and FRLG (23%, sphere 1 of 4).
- Defaults changed (options.py): CatalogPools 5 / CatalogPoolSize 15, ShopsAlwaysOpen DefaultOnToggle
  (+ offline_example.json), MuseumGoalPercent 70. world.py: museum_progression = random museum_goal_count
  donation items progression, rest useful (Museum goal).
- check_spheres: museum progression count + one-short negative check; both goal negative checks now use exact
  counts + has_beaten_game (get_all_state double-counts placed items after fill; can_beat_game sweeps them back).
  Negative-checked against the old classification. All yamls pass; nothing run in game.
- Correction: suggested an Able Sisters gate, but they hand out no items (research/catalog.md). Gate ideas
  parked in new docs/v4_plan.md.


#### 2026-10-13: build_podman.sh host networking

- Added `--network=host` to `podman build` and `podman run` in build_podman.sh (+ comment): another builder's rootless
  podman failed in pasta ("Failed to mount empty tmpfs for pivot_root(): Permission denied") at the apt step.
- NOT verified: no podman in sandbox; fix not yet confirmed on their machine. Root cause on their host unknown.


### 2026-10-13: Fossil Dynamic equal base, Nook-shop AP items dropped

- Fossil Spawns Dynamic: base weight 1 for all 25 (was vanilla 1 part : 4 single), wanted x PC_AP_SPAWN_BOOST
  (`pc_ap_museumsanity_pick_fossil`). Vanilla 1:4 test dropped (vanilla never reaches that function). options.py doc,
  CHANGELOG. Verified: test_pc_ap_museumsanity 455/455, build warning-free. Not run in game.
- "AP items in Nook's shop" dropped (user): v4_plan.md "Dropped ideas", Q13 heading marked.


#### 2026-10-13: polish + boot fixes (pause menu, overlay, audio, black boot, Nintendo logo)

- Pause main page vertically centered (`draw_main_page`, block height from entry count). User confirmed.
- Overlay: status, seed and version hidden in any submenu/settings like the tracker (`pc_ap_overlay.c`). User confirmed.
- Xvfb "renders black" root cause: Wine hides `SDL_AUDIODRIVER` (use `WINESDL_AUDIODRIVER`); WASAPI fails with no
  sound card, the ring never drains, producer never runs, boot stalls (60 fps, 0 draws). GL was llvmpipe all along.
  Fix: `AIInit` falls back to `SDL_AudioInit("dummy")`. Verified in Wine only.
- Boot garbage on user's GPU: boot swaps from VIWaitForRetrace before any `pc_gx_begin_frame` showed uncleared
  buffers. `g_pc_gx_frame_begun` + `pc_gx_clear_black` before swaps until the first frame, plus clear+swap x2 after
  `pc_gx_init`. User: boot black.
- No boot logo/voice: vanilla (checked vs ACreTeam/ac-decomp) draws it from the initial_menu thread (never run:
  single-threaded `osStartThread`) and queues the voice via `DVDT_CheckPass(__OK)` (jaudio DVD queue only drained
  once before BootSound; gdb: `__OK` never hit). Fix (decomp, TARGET_PC, approved): `mTR_first_flag` FALSE, no
  `msleep(2500)` in `sound_initial`. User confirmed logo + voice. Boot timeline recipe in tooling.md.
- haloocritter.yaml (ignore/Archipelago, gitignored) set to all defaults except intro/identity options.
- Logged in port_bugs.md (3 entries) + CHANGELOG. Software renderer question: answered (Mesa llvmpipe = no code).
- Mistake: all ignore/ commits this session used the user's identity (plain git commit), not Claude's. Left as is.


### 2026-10-14: native Linux build

- Question round first: Vulkan/RT (not worth it), perf (already lean; vsync off by default was the hitch), GL
  version floor (3.0/3.1 easy, 2.1 days), 32-bit lib split (impossible in one process). Then: native Linux, go.
- `Dockerfile.linux` (debian:12 for glibc 2.36; static SDL2 2.30.10 + OpenSSL 3.5.8, i386 zlib), `build_linux.sh`,
  `build_podman.sh --linux`. CMake: SDL2::SDL2-static branch, no libGL link (glad via SDL), static libgcc/libstdc++,
  rpath `$ORIGIN`; `libap_client.so` gets `--exclude-libs,ALL -Bsymbolic` so its operator new isn't the game's JKRHeap.
- glibc vs decomp header clashes (bcmp/bcopy const, fsqrt C23, errno via osContPad.h hack, MSL ctype `_CTYPE_H`
  guard, `_mem.h` noexcept, FLT_MAX via SDL float.h) all solved by the force-included `pc/include/pc_linux_compat.h`;
  no decomp edits.
- `pc_crash.c` split into shared report code + Windows (SEH) / Linux (sigaction + sigaltstack, process_vm_readv,
  dl_iterate_phdr) parts. Windows report checked unchanged in Wine.
- Boot crash = arena 16-aligned under glibc (port_bugs.md). Fixed by 32-aligning.
- Tested natively (chroot + Xvfb EGL + llvmpipe): title at 60 fps, K.K. intro, town walking, --crash-test report +
  box, AP server (port 38282, own seed): slot connect + AP intro skip into town. Not tested: real GPU/GLX,
  Wayland, audio, saving, receiving items, the podman image itself (steps replayed via linroot_setup.sh).
- 5 `-Wformat-truncation` warnings only on Linux (gcc 12 + glibc): user chose `-Wno-format-truncation` for the Linux target.


#### 2026-10-14: osGetTime overflow + Linux window icon

- `osGetTime` u64 overflow (455 s on Linux): fixed; probe runs didn't link it to the flying actors
  (research/linux_flying_actors.md, still open).
- Window icon: vendored stb_image v2.30 (pinned SHA, `pc/lib/stb/README.md`, licence to bin/licenses),
  `pc_window_icon.c` (Linux only) loads `icon.png` (`pc/res/icon_128.png`, made with `ignore/tools/png_shrink.py`).
  `SDL_VIDEO_X11_WMCLASS=AnimalCrossingAP` (SDL2 uses it as Wayland app_id too). `install-desktop-entry.sh`
  (user-local, Wayland only, `--remove`). Verified: xprop WM_CLASS + 128x128 _NET_WM_ICON; script with spaces.
  Not verified: a real Wayland compositor picking up the entry.

- Setup docs (`docs/setup_en.md` "Linux version"): 32-bit libs per distro (GL, X11+Xext, pulse/alsa = what SDL dlopens);
  Debian names checked in the Debian 12 chroot, Arch/Fedora/Ubuntu-t64 names not verified.


#### 2026-10-14: wrapup

- v3_plan: Linux runtime checks added to the in-game test pass; flying actors + missing pc/lib licence copies in TODOs.
- Correction: earlier I suggested the osGetTime overflow as the likely flying-actor cause; probe runs (3 wraps) said no.
- User committed all outer-repo work (80b81e6..5390da7).


#### 2026-10-14: build dir layout + Linux save layout

- Build dirs: `pc/build32` -> `pc/build/windows32` (build_mingw.sh default + .clangd), Linux stays `pc/build/linux32`;
  releases build in `pc/release/{windows32,linux32}` (full cmake trees), zip/tarball/apworld in `pc/release/`.
  Updated .gitignore/.dockerignore (`pc/release/`), gen_runtime_assets.py, docs, ignore/ scripts + ROM-reading tools.
  User moved the dir; old CMakeCache had to be deleted by hand (`--clean` runs configure first). Release generator: user OK.
- Correction: I first said `.gitignore` already covered `pc/release` (misread `ls` output); it didn't, added.
- Linux: Windows saves crashed on load. Cause: i386 SysV aligns 64-bit struct members to 4 (Anmmem_c 0x134 vs 0x138,
  Save_t 0x24100 vs 0x242a0). Fix: `PC_ALIGN8` on s64/u64/f64 in `include/dolphin/types.h` + `include/types.h`
  (TARGET_PC && __linux__ only; not -malign-double, which changes glibc/SDL structs). Verified: probe with real
  i686-linux-gnu-gcc gives Windows sizes, Linux build warning-free, user loaded a Windows save. port_bugs.md entry.
- Correction: I said I couldn't build Linux; `~/linroot` had just been wiped by a reset. Recreated with
  linroot_setup.sh; CLAUDE.local.md sandbox section now says so.
- User test: registering a Nook purchase sent its catalog check. Rest of catalogsanity still untested.


#### 2026-10-14: linroot on the host + Linux build research

- [`research/linux_build.md`](../research/20261014_linux-build.md): all 16 Linux-port problems explained; header clashes, `.so` operator new binding re-proven
  by removing each fix. New: compat `<string.h>` line currently redundant (C++ `<math.h>` pulls it in); zlib TEXTREL
  avoided by `--exclude-libs`; format-truncation warnings now 2 (pc_dirs.c).
- `ignore/linroot` now host-exported like debroot (`export_rootfs.sh --linux`); `linroot_setup.sh` only adds test
  packages; `dockerfile_to_sh.py` removed. User exported the real image; clean Linux build in it: 0 warnings
  (so the Dockerfile.linux podman image itself is now verified).
- Wrapup: memory build paths `pc/build32` -> `pc/build/{windows32,linux32}`; Linux game test copy moved to
  `ignore/linroot/game` (the exported image owns `/run`). No player-facing changes this session.


#### 2026-10-14: options review, build dirs at root, goal letter, game_info, Universal Tracker

- options.py (user reformat): parses + generates; new defaults (loans 10k/30k/20k/40k/50k, filler 80, new item 50,
  museum goal 65) logged in CHANGELOG + CLAUDE.local.md. User's multi-line CATALOG_SOURCES broke
  check_apworld_sync.py's regex: made it re.S.
- Build/release dirs moved to repo root (`build/{windows32,linux32}`, `release/`): scripts, docs, tools, memory.
  Moved only `bin/` + release archives (CMake caches hold absolute paths); old pc/build, pc/release left for the user.
- README build section: one set of steps + Windows/Linux table.
- Goal letter: `pc_ap_goal_letter` in pc_ap_tick, `g_ap.goal_letter_sent` in the sidecar's GLOBAL section
  (pc_ap_ini_get/set_int: NULL section = global; user rule: sections only for modules). Tests in test_pc_ap_logic.
  Not run in game.
- docs/game_info_en.md rewritten (catalogsanity, store, goals, letter, saves/island/pause pages, offline checks).
  Checked: checks made while disconnected queue in apclientpp until reconnect, lost on quit (loans/favors/catalog resent).
- Universal Tracker: no hooks before. Added ut_can_gen_without_yaml, static interpret_slot_data, ut_restore_options
  (every option with a same-named slot_data key) + stored rolls; slot_data += starting_tool, museum_progression (ids).
  Tolerant of missing keys forever (user). check_ut.py + check_ut_real.py (real UT v0.3.5): all 21 yamls pass, both
  fail with the passthrough off. Correction: I first said starting month/tool were wrong in UT; UT drops
  precollected items and uses server items, so they weren't.
- slot_data size measured: 1,716 -> 2,205 B; table of 9 games in research/universal_tracker.md.


#### 2026-10-14: 0.3.1 start, item links fix, depth research, NES (v4) research + tooling

- 0.3.0 released (user); world_version 0.3.1, CHANGELOG 0.3.1 section. 0.3.1 = bugfixes/small updates only.
- Item links crashed generation (group worlds skip generate_early; create_item read museum_progression etc.):
  class defaults museum_progression/museum_modes + CATEGORY_TOOLS constant. check_ap_general.py runs AP's own
  test/general against our world (206 tests OK, our world generated 24x).
- Depth: fish passes simulated (sim_fish_passes.py): +0.1..+1.0 spheres. Why: 69 of 94 progression items gate
  nothing (museum goal items), months are OR-redundant, gates are parallel not chained. All 76 installed games
  compared (sphere_compare_all.sh): AC 7.2 spheres, 48th, median 9.4. User: not overcomplicating for now.
- NES checks (v4 only): research/nes_checks.md + v4_plan entry; slice SMB, Zelda, DK, Balloon Fight (user).
  nes_dump.py: all 18 ROMs match No-Intro; SMB + Balloon Fight stock, DK + Zelda AC builds. Correction: I first
  said SMB didn't match (compared with the with-header CRC).
- Headless harness tests/nes/ (port's pc_nes_fixnes.c + fixNES, fm2 input). SMB TAS 1715M plays to the ending
  (after allowing L+R in a harness-only input.c copy; fixNES blocks it). DK and Zelda TAS desync (AC builds or
  fixNES timing, undecided); Balloon Fight has only 2-player movies (fixNES has no P2). Correction: I claimed
  fixNES movie playback could be used; fm2play is a stub in the port (harness parses fm2 itself).


#### 2026-10-14: other ROMs / PAL languages research (v4)

- User request (Spanish ROM). Inspected ignore/AnimalCrossingMaybePal.iso = GAFP01: 5 embedded TGC full games
  (Eng/Frn/Gmn/Itl/Spn). Text in forest_msg.arc + forest_1st_script.arc as BMG; counts match US message/mail/etc.
  1:1 by index; control codes differ (0x80 scheme, ~65 kinds, gender/article group 0x13). Item names in forestd.rel,
  layout differs from US (no Bells, reordered lists).
- PAL English has 99.2% of pc_assets bytes (14470/14495); missing = localized textures. PAL lacks 5 NES games;
  audiorom differs (untested). US events all translated in PAL text; Spanish has 262 blank entries where US has text.
- Decided (user): v4, support either disc alone (US or PAL), all 5 languages, as many PAL textures as doable;
  PAL drops the 5 NES games from the pool, events stay US. Written to v4_plan.md + research/other_roms.md.
- Probe scripts saved to tools/pal_probe/. Nothing built or run in game.


#### 2026-10-14: licences, offline fallbacks, Coconuts Wash Up, Shellsanity

- Setup guide (docs/setup_en.md): Text Client section. Correction: I first said "most" direct-connect games send
  players to the Text Client; most have in-game chat and list it as optional (Meritous/Heretic are the close cases).
- Licences: pc/lib/glad/LICENSE written (Khronos + Apache-2.0), glad + fixNES copied by pc/CMakeLists.txt; unused
  fontstash, pc/lib/fonts, stb_truetype.h deleted; Dockerfile keeps SDL2 LICENSE.txt, build_mingw.sh copies it
  (warns until the image is rebuilt). docs/archipelago.md moved to ignore/docs/archive/.
- DLL fallbacks (ap_slotdata.cpp) = apworld defaults for offline-relevant keys only (skip_intro 2, cockroaches,
  shops open, more favors, critter spawns 1, loans); AP-only keys stay off (older seed missing a key = safe).
- Catalogsanity: foreign fruit and the raffle (LOTTERY list) untouched by the picker (code read).
- Coconuts Wash Up (QoL, on): research/coconuts.md (palms grow only on the town's bottom acre row; beach max 20,
  refill on load + 1/10 min; shells persist forever; Timesanity: minute stays 0 so no trickle, refill on load only).
  3% of town shells (user picked 3, measured ~20 shells per walk; rate not measured in game).
- Shellsanity: research/shellsanity.md (subagent + spot checks). Built: apworld Shellsanity Range 0-20 (0 off,
  under Favorsanity; user changed from toggle + count) + Beach Item Chance 8; "Beach: <Month> k" = 0x50000 +
  m*0x100 + k, Timesanity rule = month. Module pc_ap_shellsanity, facade pc_ap_shell_item/pc_ap_beach_pickup
  (pc_ap_shells now only the coconut pick). Ids 0x2531+month; hooks: mNT_get_itemTableNo, mFI_GetShell + shell
  count, bIT_IS_SHELL macro (5 offset checks; non-PC expansion identical, MWCC NOT built), new draw type in 4
  bg_item variants via pc/include/pc_ap_beach_draw.c_inc (static assert), pickup (m_player_main_pickup), lost and
  found x2. Logo: tools/ap_logo/gen_ap_logo.py -> pc/src/pc_ap_beach_logo.c (box filter, sat 1.4, alpha cut 100,
  CI4 + RGB5A3 palette; format verified by decoding the real shell from foresta.rel), in gen_all.sh --check.
- Verified: Windows + Linux builds warning-free, all unit tests (new test_pc_ap_shellsanity, facade test, both
  negative-checked), sync checks, shellsanity.yaml spheres (12 seeds), UT regen, AP general tests.
  NOT verified: anything in game (logo look in 4 variants + hand, pickup, toast, caps), name bubble ("unknown"),
  town ranking / Wisp with beach items.


#### Shellsanity item names, town ranking + Wisp

- Name was "unknown": ids 0x2531+ are past ETC_NUM (49), so mNT_check_unknown hit; mIN_get_item_article also read
  itemArt_Etc out of bounds. Fix: TARGET_PC early returns in both (m_item_name.c) -> facade pc_ap_beach_item_name
  (pc_menu_fixtext) -> module pc_ap_shellsanity_name ("AP Shell Jan".."Dec", space-padded), article AN (user).
  Extending the tables instead rejected: itemName_etc is filled from ROM at a fixed size, check_unknown's limit
  is ETC_NUM, and other ETC-indexed tables would then accept the ids.
- Town ranking + Wisp checked (code only): both ignore beach items (research/shellsanity.md).
- Verified: build warning-free, test_pc_ap_shellsanity (new test_name). NOT verified in game.


#### 2026-10-14: Shells page, logo shading, Save, Catalogsanity 0 start pools

- Pause page "Shells" (Shellsanity only): pc_ap_shell_menu.c/.h, facade pc_ap_shells_per_month/left; 12 months,
  found / per_month, white + star when complete. pc_menu_list layout moved up 8 px (header 14, status 30, Y0 58),
  affects Bugs/Fish/Catalog too. Main pause menu: line_h 18 -> 17, shifted up 10 (overlapped the AP status lines).
- Beach logo: gen_ap_logo.py alpha cut 128 (strays gone), orbs classified by hue, flat colour + 0.68 shadow on
  lower-right edges + one shared highlight pixel; 13 colours.
- Save: first built as a live mode-1 save (mCD_SaveHome_bg(1), no reload) from a subagent's research saying it
  was safe. WRONG: in game it wiped 12 structures + the player house from the save (fg tiles are dummy/RSV
  markers while the scene runs; restore_fgdata_all alone doesn't undo them). User's linux32 save restored from
  .bak2 (broken copy kept as *.broken). Now: pause "Save" = the Date & Time reload with keep_date (no set_date,
  no normalize), mode 0 quit save, "Game saved"/"Save failed" toast when the screen uncovers.
  Then merged the two pause requests into g_ap.request {pending, save_only, date} + pc_ap_request_tick
  (timesanity request functions + their test removed). test_save_reload added; pc_menu_fixtext stub added
  (test_pc_ap_logic didn't link since 9010ae4).
- Catalogsanity: no pool open at start (user): open = count (pc_ap_catalogsanity.c), world.py N items, pool k
  needs k+1, goal rule catalog_goal_pools, new OptionError when catalog checks are the only checks
  (check_spheres check_catalog_only). Decisions in v3_plan; research catalog_zero_start.md + catalog_pool1_start.md
  (I first misread "start with 0" as "no option"; December Cranny furniture finding kept).
- Bell credit sizes for HalooCritter.yaml: measured from 3 generated seeds (Small 300-400, Modest 1000-1200,
  Large 3400-4100).
- v4_plan: DeathLink idea (stung sends, receive = Resetti next load), Progressive Favorsanity.
- Verified: builds warning-free, all unit tests, all sphere yamls (sphere 1 = 12 everywhere now), UT regen, AP
  general tests. NOT verified in game: Shells page, new layouts, logo look, Save reload + toast, 0-pool start.


#### 2026-10-14: tracker museum checks, 3 QoL options, beach chance 15%

- Tracker: Fossils/Bugs/Fish lines now count sent find+donate checks / category checks
  (pc_ap_museumsanity_checked, facade pc_ap_museum_checked, apo_append_museum); "Museum: x / goal" stays received
  items (what the goal counts). test_checked added.
- QoL No Fishing Trash (DefaultOn): one condition on the 1-in-20 trash swap in aGTT (ac_gyo_test.c) + aGKK
  (ac_gyo_kaseki.c, sea fish); random roll still runs (RNG unchanged).
- QoL Easier Critter Catch (off, user: flat +60 frames, not a multiplier; one option for both): work0 += 60 after
  aGTT/aGKK_bite_init (window 20-90 -> 80-150 frames); aINS_calc_patience stress *0.5 (ac_insect_move.c_inc,
  include in ac_insect.c). Constants in pc_ap_qol.c. Research: research/easier_critters.md (2 subagents, hook
  lines re-checked).
- QoL Skip HRA Talk (DefaultOn): mEv_RenewalDataEveryDay clears HRAWAIT without setting HRATALK (m_event.c).
  Speech choice stores nothing; membership = hra_member via first mMkRm_MarkRoom. Research appended to research/hra.md.
- Beach Item Chance default 8 -> 15 (options.py, ap_slotdata.cpp default + out-of-range fallback).
- All new options: apworld options/world (QoL group, slot_data), ap_slotdata.h/.cpp, pc_ap_qol, offline_example.json,
  CHANGELOG, CLAUDE.local.md.
- Verified: builds warning-free, all unit tests, seed generation (no_fishing_trash seen in slot_data). NOT run in game.


#### 2026-10-14 (late): coconut/critter defaults, progressive fossils, favor pools, renovation fix

- Coconut chance 3 -> 2% (`PC_AP_SHELLS_COCONUT_PERCENT`); Critter Spawns default Normalized -> Dynamic (apworld,
  ap_slotdata.cpp fallback, offline_example.json).
- Fossil Spawns split (user) into Fossil Availability (all / season_locked / progressive, default progressive) x
  Fossil Odds (vanilla / normalized / dynamic). Progressive: 7 "<Series> Fossils" items (0x10030+, museum.py
  FOSSIL_SERIES), only with fossil checks; client `pc_ap_museumsanity_fossil_open` + one weighted pick for all
  modes; vanilla odds = weights 4 (singles) / 1 (parts), verified from m_shop.c:2005 + birth types (5/20). Game-pick
  shortcut removed (pc_ap_pick_fossil always picks). Tracker Fossils "sent / open / total". Missing slot_data key
  = All (0.3 seeds keep dinosaurs).
- Shellsanity default 0 -> 3 (catalog_off.yaml failed: 7 series items vs 1 spare check; found only by the full run).
- Favor Pools (replaced Favorsanity): pools x per (default 5 x 3), Progressive Favor Pool 0x10006, banked favors
  sent by the existing per-tick Favor 1..done resend capped at the open pools (`pc_ap_favorsanity_open`).
- Normalized time travel shifts `Save.shop.renewal_time` while mEv_SAVED_RENEWSHOP is on (days left - 1 from the
  new date, `pc_ap_timesanity_shift_renewal`). User's save: renovation Dec 9 pending, jumped Dec 8 -> Nov 8; the
  game cancels + reschedules 2 days out (ac_shop_level.c:339).
- Research only: palm saplings (sand = KILL_PLANT removes them, checkerboard neighbour rule, bottom row only;
  research/coconuts.md), tourney villager facing = fixed def_angle table (vanilla data), raffle = last day of
  month, 5 tickets of the current month.
- Verified: unit tests, sphere yamls, UT regen + real UT, AP general suite, builds. NOT run in game.


## Sources

- `docs/CHANGELOG.md` for the player-facing release notes.

- `records/research/` for the detailed game/AP research behind these changes.


---
_Compiled from the legacy notes repository during the 2026-12-11 migration. Session text preserved; links adapted._
