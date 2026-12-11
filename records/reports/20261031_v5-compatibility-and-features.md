# v5 (0.5.x): compatibility policy, goals and the text client

_Report date: 2026-10-17 through 2026-10-31. Covers the work log for this release line._

## Summary

0.5.0 became the last breaking version and established the slot_data/save compatibility policy. It added Furniture Set and Chess Set goals, Favor Pools, Extra Bells, Fossil Loans, Shop Never Sells Out, the render-scale work and a large batch of fixes; 0.5.1-0.5.5 added the ImGui text client, Treesanity, Settings work, Global Storage and release-compatibility tooling.

## Design and implementation notes

_Migrated from the legacy `archive/v5_plan.md` and kept as the detailed decision record for this release; links and paths were adapted. The original file is also preserved in the private migration backup._

ARCHIVED 2026-10-18 at the 0.5.0 release: still-open items (TODOs, open decisions, not-yet-seen in-game tests) stay in
[`plan.md`](../todo.md) ("Open from 0.5" and the sections they belong to). Not edited after moving.

Work after the 0.4.0 release (branch b0.4.1; the unreleased 0.4.1 became 0.5.0 on 2026-10-17, the last breaking
version). Player-facing summary: `../CHANGELOG.md` 0.5.0 / `../CHANGELOG_0.5.0.md`.

Also built 2026-10-18 (not in the sections below): Dynamic boost 4 -> 6; lake-only / waterfall-only fish get 3/4 of
their acre's spawns under Normalized/Dynamic (`pc_ap_museumsanity_fish_habitat`); bug lists under 50 (of 100) raised
to 50 under Normalized/Dynamic (`PC_AP_BUG_MIN_TOTAL`). Item renames done for the freeze ("Location names with an id
suffix" from 0.3: school desk / bus stop / spring medal plain, copies "(unused)").

## Render target / render scale (BUILT 2026-10-17, U; detail [`research/render_target.md`](../research/20261017_render-target.md))
Built: offscreen buffer at N x 480 lines (Settings > Video > Render scale: Auto = round up, max 6x; 1x-6x; Window),
linear blit to the window; MSAA in the buffer (live, default off); GXCopyTex = GPU blit (no glReadPixels / CPU
flip); Resolution row removed (fullscreen = desktop mode, borderless = desktop, windowed size remembered from
resizing, default 640x480). User feedback, filtering off: Auto at 1080p (2.25x) looks soft, a 1-texel rim reads as
dashes; exact 2x (1280x960) is clean; the title logo and 3D stay uneven at any scale (the game scales/rotates
them; only texture filtering helps).
Open decisions:
1. Add "Integer" render scale (largest whole multiple that fits, shown 1:1 centred with black bars; ~15 lines)?
   Suggested, not decided.
2. Default stays Auto, or Window (old look) for filtering-off players? Undecided.
3. Keep the debug flags `--dump-frames`, `--fixed-clock`, `--jitter-clock` (on the bugfix branch) after the bug?
Unseen in game: menu-background capture now RGB8 (alpha 1), live MSAA / scale switching, display mode switching,
NES viewport, window size remembering.

## Backwards compatibility from 0.5.0 (user, 2026-10-16/17; BUILT 2026-10-17, rules in [`reference.md`](../../docs/reference.md) "Versions")
Policy (user): **0.5.0 is the last breaking version.** Old seeds keep working on newer clients; old yamls on newer
apworlds where possible; saves keep loading. 0.4.0 and older are not covered. Newer data on an older client is
refused cleanly (not supported).

Prep done 2026-10-17 (before the freeze; [`research/id_audit.md`](../research/20261017_id-audit.md)): museum names in game spelling, the hex-suffixed
item names named (`RENAMES` in `gen_items.py`), unobtainable copies "(unused)". Ids were already fine.

Design (agreed):
- **Upgrade on load, one direction.** Old data is translated up to the current format once, where it's read; game
  code only ever sees the current structs. Version numbers appear in exactly two places: the slot_data upgrade
  function (DLL) and the sidecar loader. A grep for them must never hit feature code.
- **Behaviour changes = named per-feature modes**, not version checks: e.g. `fossil_dig_mode` CLASSIC/NEW in the
  config, the feature branches on it; old seeds get the old mode (usually just as the missing-key default).
- **New keys need no compat code:** missing key = default = old behaviour ("off" = vanilla = what the old client did).
  Upgrade steps only exist for versions with a removal or a meaning change, so a seed 10 versions old runs 0-2 steps.
- **Version numbers** (three, each its own job): `world_version` = release; `slot_data_version` (int, 0.5.0 = 1);
  sidecar `version=` (int, 0.5.0 = 1). Bump slot_data_version on any change the client reads (new key, new item/
  location ids, removed/renamed key, meaning/units/format change): an old client then refuses a new seed instead of
  silently playing it without the feature. Bump the sidecar version on any change to its keys (an old client would
  otherwise drop unknown keys on save). No bump for apworld-only changes (logic, defaults, descriptions, yaml aliases)
  or client-only fixes. No per-seed "minimum client" number (decided: one counter, players update).
- **Seed newer than client:** block "Start Game", message on the overlay. **Sidecar newer than client:** refuse to load.
- **Ids/names:** ids append-only, never reused. Names: keep; a rename gets an item/location group named after the old
  name (works for local/non-local items, start hints, exclude/priority locations; not start_inventory).
- **yaml:** keys never removed; a renamed option keeps its old key as a hidden option mapped onto the new one.
- **Universal Tracker:** regenerates with the current apworld, so a meaning change the apworld's logic depends on
  would need the same old-seed mapping in Python. Not built until a change needs it (avoid a second upgrade copy).

Fixtures (per release, never regenerated; `ignore/tests/compat/<release>/`):
- `slot_data/*.json` (a few seeds), `expected/*.txt` (`key=value` of the parsed struct **as of that release**),
  `yamls/`, `ap_state.ini` + `ap_settings.ini`, `ids.json` (item + location name -> id).
- One script `freeze_compat.sh <release>` writes a folder at release time.
- One test loops over every release folder: blob -> upgrade -> parser -> compare only the fields that release's
  expected file lists (new fields ignored, so no churn); sidecars load; yamls generate; every id/name still there.
- A failing old folder = a bug, or a deliberate change confirmed by editing that one expected file.
- Keep it dumb (plain text, one dump function, no framework); if it gets annoying to maintain, that's the warning sign.

Built 2026-10-17 (all below; unit + apworld suites pass, negative checks fail as they should). **At the 0.5.0
release: `ignore/tests/compat/freeze.sh 0.5.0 --force`** (frozen now from the branch; re-freeze once, then never).
Not run in game: the refusal box / overlay message. Bump reminders (2026-10-17): compat tests fail "bump it" on new ids / slot_data
keys / sidecar keys while the version equals the newest frozen release's (top-level slot_data keys only).
0.5.0 work:
1. DLL: `AP_SLOTDATA_VERSION 1`, read `slot_data_version` (missing = 1), empty upgrade function, newer = start blocked
   + overlay message.
2. Sidecars: write `version=1`, read (missing = 1), empty upgrade step, newer = refuse to load.
3. apworld: `SLOT_DATA_VERSION = 1` in slot_data.
4. `freeze_compat.sh` + the fixture test; freeze `0.5.0` at release.
5. [`reference.md`](../../docs/reference.md): the version rules (short).

## Furniture Set / Chess Set goals: BUILT 2026-10-16 (U)
Research [`research/furniture_set_goal.md`](../research/20261016_furniture-set-goal.md). Decided (user): 11 shop base series + Chess (no seasonal sets, maybe
later); separate goals, both off by default, Furniture Set option in Goals (random); chess = one item per kind, rest
ordered; basement + open-shop slot for both; Catalogsanity max reduced; blocked pickers fall back to non-set items.
Decomp touches (TARGET_PC): m_shop.c vanilla list count (`pc_ap_ftr_count_select`), both unowned-picker loops.
Check in game: chess pieces orderable once registered (code says yes; players said no), letters + presents, goal
letter after placing a set, Redd / raffle / Wisp never offering a blocked piece.
Tracker pages (2026-10-17, U): pause > AP > Furniture Set / Chess Set (`pc_ap_ftr_menu.c`); check in game: live
counts while inside the house (code: room grids point into the save house), done/basement status (layout seen, ok).

## Bell bags: BUILT 2026-10-16 as Extra Bells (U)
Decided: extra on top of the credits, not counted inside. Option Extra Bells (x10k, 0-100, default 0, Matters of
Money; apworld only, no slot_data: the client mails any received 10k/30k bag). `extra_bells.py`: random bags 30k at
1/4 while >= 30k left, then 10k, exact; takes filler slots before Bell Credits; too few slots = every slot a bag,
best fit (can leave no credits). Filler Bells Percent renamed Loan Credit Percent. Client `pc_ap_money.c`: mailed
count in received order, "<player>\nsent you some Bells!", mailed after the other letters. Bags stay filler.
Open: runtime check (letter + bag opens in game). Later: sender name in other letters too (user, 2026-10-16).
Letter wording (open, user 2026-10-16): Bells/furniture say "<player>\nsent you some X!", tools still "X sent your\n<tool>!".
User tried "<player>\nfound your\n<tool>!" for tools, then stashed it once it differed from the Bells verb; decide one
pattern for all letters (incl. sender names in the other letters).

## Per-feature apworld (built 2026-10-16 while the user was away; decisions to review)
Asked for: the apworld split per feature so one feature can be read in one file, no framework. Done: one file per
feature, named after its option; `world.py` (305 lines, was 683) only calls them per generation step. The function contract is in
`world.py`'s header comment; layout is in [`reference.md`](../../docs/reference.md) "Apworld". Verified: `tests/apworld/snapshot.py` (new: placements,
classifications, spheres, slot_data, and reachability under 24 random item subsets per seed), 31 yamls x 4 seeds, came out
**identical** before/after (0 of 124 files differ). Full `tests/apworld/run.sh` (spheres, UT regen, AP general suite),
`check_apworld_sync.py` and a real `Generate.py` run all pass. pyflakes clean. Not tested: item links, plando, the built
`.apworld` zip (relative imports only, so it should be fine).

Decisions I made instead of asking (numbered for going through):
1. **File names / grouping.** Files: `goal`, `intro`, `town_generation`, `loansanity`, `bell_credits`, `timesanity`,
   `favor_pools`, `shellsanity`, `museumsanity`, `fossil_availability`, `fish_availability`, `bug_availability`,
   `tools_in_pool`, `catalogsanity`, `nook_store_upgrades`, `quality_of_life`. Intro / Town Generation follow the
   option groups. Bell Credits got its own file: it's the filler, even though Filler Bells Percent sits in the
   Loansanity group.
2. **Where the in-between options went.** Critter Odds and Fossil Odds -> `quality_of_life` (their option group; no
   logic). New Item Chance -> `catalogsanity`, Shellsanity Item Chance -> `shellsanity` (QoL group, but they
   only mean something to that feature). Shops Always Open / Turnips Never Spoil -> `quality_of_life` slot_data,
   read by logic where needed.
3. **Rule helpers live in `timesanity.py`**, not a `common.py`: `shop_open_rule`, `month_rule`, `kk_rule`,
   `spawn_rule`. Each returns None when not gated (callers skip the rule). The shop-hours tuple now exists once.
4. **Who owns a rule.** A feature owns rules on its own locations (museumsanity: spawn times, Ant, Snail; fossil
   season lock is in `fossil_availability` since it's that option's value). Gating features add their gate to the
   locations they gate: the 3 availability features and `tools_in_pool` add to museum locations through
   `museumsanity.add_museum_rule`.
5. **Goals:** each goal's rule is in its feature (`loansanity.statue_goal`, `museumsanity.museum_goal`,
   `catalogsanity.catalog_goal`, Froggy Chair in `goal.py`); `goal.py` checks the goal options ("Statue needs
   Loansanity", ...) and adds the K.K. slot rule.
6. **`create_item` loops over `ITEM_FEATURES`** (each `classify(world, name)` returns a class or None). This is the
   one place with a module list instead of explicit calls (an if-chain over 10 features read worse).
7. **`add_rule` only, no `set_rule`**: rule order no longer matters (same results: AP's add_rule on an empty rule
   just sets it).
8. **setup order kept from the old code so seeds stay identical** (random calls: starting tool, museum goal pick,
   town day, catalog pools). The only real dependency is museumsanity before the availability features. Can be
   reordered freely later (changes which seed number gives which result; harmless before stable).
9. **`items.py` split**: the generated table is `game_items.py`. The AP items' names and ids moved into their features.
   All ~2,300 game items are still AP items (review C8 not done). `ignore/item_gen/gen_items.py` now writes
   `game_items.py` (fixed 2026-10-16: output identical to the committed file).
10. **`villagers.py` -> `villager_data.py`**, so every generated file is `*_data.py` / `game_items.py`. Generators,
    `dump_quests.py` and docs updated.
11. **`CHECK_FIND` / `CHECK_DONATE` moved to `options.py`** (they are the option values; avoids an import cycle
    options <-> museumsanity).
12. **Removed dead code** (review C9): `AP_ITEM_NAME_TO_ID`, `SEASONS`, the hand-made `ITEM_ID_TO_NAME` (uses AP's
    `World.item_id_to_name`). Fixed comment "series s (0-6)" (it's 0-7).
13. **`options.py` untouched** (one file: AP wants the dataclass in one place; mostly doc text).
14. **Universal Tracker overrides** are now in each feature's `setup` (via `world.ut`), not gathered (review C9 asked
    to gather them; per feature seemed to fit the goal better).
15. **Decisions stay on the world** (`world.loan_checks`, `world.museum_modes`, ...) with the same names as before, so
    the tests barely changed. Feature files say "Reads: world.x (from feature y)" at the top.
16. **Asserts at import**: an item or location name defined by two features fails loudly instead of keeping one id.
17. **`check_apworld_sync.py` now runs in the Archipelago venv** (feature modules import Archipelago). Changed in
    `tests/run.sh`; a standalone run is `(source ignore/ap_env.sh && python ../tests/check_apworld_sync.py)`.
18. **Outside the apworld**: comment-only path updates in the C headers' "keep in sync with apworld X.py" WARNs
    (`pc/include/pc_ap_*.h`, `apclient/src/ap_slotdata.cpp`). `ignore/tests/apworld/check_spheres.py` imports updated.
    Installed `pyflakes` into the sandbox's `.venv-musl`.
19. Left as is: the web option groups stay in `world.py` (one list, it decides the Options Creator layout).
    `slot_data` key order changed (merged per feature); JSON consumers don't care.

## Bell bags as items (user, 2026-10-15)
- A few actual bell bags (10,000 and 30,000) in place of some filler, classified useful instead of filler. Only a
  few, so they don't spam the mailbox. Researched: [`research/bell_bags.md`](../research/20261016_bell-bags.md) (no new ids; mail like tools with a
  per-denomination count). BUILT 2026-10-16 as Extra Bells (see top).

## Nook "waiting on a permit" line: BUILT 2026-10-16 (U)
- Approach A of [`research/nook_permit_line.md`](../research/20261016_nook-permit-line.md): 4241 swapped in `pc_ap_msg_patch` when `pc_ap_house_permit_pending()`;
  draft text, no stage word, sale greeting wins, no arrival toast, Pelly unchanged. Check in game: fits the window,
  name code renders.

## Chess goal (user, 2026-10-16)
- New goal "Chess": a chess board set up in the player's house, in any orientation (board rotated 0/90/180/270).
- Items exist (`game_items.py`): white/black rook, queen, bishop, king, knight, pawn (0x1e8c-0x1eb8, one item per
  kind, so a board needs several of each); also "chessboard rug" (0x2635) and "chess table" (0x3250).
- Open (unresearched): which room sizes fit 8x8 with pieces (guess: only the largest rooms); whether the rug is
  required; whether a piece's facing matters; how to read furniture placement from the house layout; where the
  pieces come from in logic (catalog pools / Nook / Redd) and if they need their own items or gates.

## slot_data upgrade steps: BUILT 2026-10-19 (0.5.1)
Built differently from the design below in one point (user): ONE shared json, `apworld/animal_crossing/
slot_data_upgrades.json`, read by Python (`pkgutil`) and embedded into the DLL (`apclient/embed_upgrades.cmake`),
instead of a C mirror table + sync check. All four ops built even though only `added` is used; `remapped` pairs
are `[[old, new], ...]` in both. First steps (v2): `fruit_filler: 0`, `extra_bells: 6` (0.5.0 seeds didn't send
Extra Bells; 6 was its 0.5.0 default; user picked pinning it over leaving it). New guard: check_compat fails when a
key sent today is missing from every upgraded frozen blob. Current rules: [`reference.md`](../../docs/reference.md) "Versions".

Original design entry (2026-10-18):
- **slot_data upgrade steps** (design agreed with the user 2026-10-18; build it with the FIRST change after 0.5.0
  that needs a step, not before: nothing in 0.5.0 has to exist for it, 0.5.0 seeds/sidecars already carry version 1).
  Rules it extends: [`reference.md`](../../docs/reference.md) "Versions"; 0.5.0 compat history: `archive/v5_plan.md` "Backwards compatibility".
  - **Problem.** A newer apworld/client reads an older seed's slot_data. Today: the client's parser defaults
    (`read_int(slot_data, key, def, ...)` in `apclient/src/ap_slotdata.cpp` `ap_slotdata_fill`) are chosen to mean
    the old behaviour, key by key; `ap_slotdata_upgrade` (same file) is an empty hook. The apworld side is WRONG for
    UT: `world.py` `interpret_slot_data` returns slot_data as is and `ut_restore_options` leaves a key the seed
    lacks at TODAY's option default, so a new default-on option changes Universal Tracker's logic for old seeds.
  - **Design.** One upgrade step per slot_data_version, run oldest first (v1 -> v2 -> ...) on the raw json, the same
    in both languages; after it, code only ever sees the current format. Each step = data ops, then an optional
    code step. Data ops (one entry per version):
    `added {key: value meaning the old behaviour}` (set when the key is missing), `renamed {old: new}`,
    `removed [key]`, `remapped {key: {old value: new value}}`. Code steps only for what data can't say: meaning or
    format changes and splits/merges (percent -> count, list -> per-area entries, one int -> toggle + count).
  - **Where.** Python is the source: new `apworld/animal_crossing/slot_data_upgrade.py` with `UPGRADES = {2: {...}}`
    and `upgrade(slot_data) -> dict`; `interpret_slot_data` calls it (UT then restores options from upgraded data).
    C: a hand-written table in `ap_slotdata.cpp` next to `ap_slotdata_upgrade` (key + json literal parsed with
    nlohmann, e.g. `{ 2, "ant_needs_candy", "0" }`), plus the code steps; a `check_apworld_sync.py` check that the
    C table equals `UPGRADES` (repo pattern: hand-written mirrors + sync checks, no generator).
  - **Test (the safety net).** `test_compat_slotdata.cpp` gets a `COMPAT_UPGRADED=<dir>` mode writing the upgraded
    json of every frozen blob (`ignore/tests/compat/<release>/slot_data/*.json`); `check_compat.py` runs the Python
    `upgrade` on the same blobs and requires identical json (run it after the C test in `tests/run.sh`). The frozen
    `expected/*.txt` keep checking what each release's client parsed. Plus a unit test per step (old blob in,
    expected json out) on each side.
  - **Worked example.** 0.6 adds logic-only option "Ant Needs Candy" (default on), sent as `ant_needs_candy` for UT:
    bump `SLOT_DATA_VERSION` / `AP_SLOTDATA_VERSION` to 2 (once per release), `UPGRADES = {2: {"added":
    {"ant_needs_candy": 0}}}`, same row in C. A 0.5.0 seed then tracks with the rule off; a 0.6 seed sends its value.
  - **Checklist for the first one:** write `slot_data_upgrade.py` + call it in `interpret_slot_data`; C table +
    loop in `ap_slotdata_upgrade`; sync check; `COMPAT_UPGRADED` dump + Python comparison; unit tests; update
    [`reference.md`](../../docs/reference.md) "Versions" ("Upgrade on load" bullet) and this entry -> archive when done.
  - After this, the parser's inline defaults are only guards against bad input. Offline json without a version = v1,
    so a key missing from it gets the old value (the example json lists every key, fine).
  - Sidecars: same idea in `pc_ap_state_upgrade` (`pc/src/pc_ap_state.c`) if a sidecar key ever changes (data ops
    only, client only; `PC_AP_STATE_VERSION`).

# 0.5.2 (released 2026-10-21 at 72b56c95)

ARCHIVED 2026-10-21 at the 0.5.2 release; still-open items stay in [`plan.md`](../todo.md) ("Open from 0.5").
Player-facing summary: `../CHANGELOG.md` 0.5.2.

## AP fruit trees / Treesanity (user idea 2026-10-20; research [`research/fruit_trees.md`](../research/20261020_fruit-trees.md))
BUILT 2026-10-20 (U; unit/apworld/compat tests only): apworld `treesanity.py` (slot_data_version 3), client
`pc_ap_treesanity` + facade + decomp hooks (bg_item drop/draw-table/overlay, ground-item hooks, m_shop sapling slots,
mFI_GetOtherFruit, mom's December apple, gift passwords, Wisp's peach), Trees page, tracker line. Not seen in game:
the mixed tree look (AP logo + the fruit's ground model at the drop spots: size / angle unchecked), the shake
animation of an AP tree (may briefly show vanilla fruit), the drop landing, Nook's shelf with a fruit in a sapling
slot, the other trees switching back to fruit once an AP drop lands. Not gated: Card B town visits.
User-tested 2026-10-20: tree look, drops, pickup, check names OK. Fixed: a fruit in a sapling slot showed "sold out"
(`ac_shop_design.c` had no shelf spot for fruit; now the sapling spot, sale = plant branch). (U)
DECIDED (user 2026-10-20):
1. Own "Treesanity" option group: toggle (default off) + Tree Checks per Fruit (like Beach Checks per Month,
   default 3). No coconuts / palms.
2. Stateless: a bearing tree of fruit X shows + drops AP items while X has unsent checks (minus AP items already
   on the ground); otherwise its real fruit. Town fruit's own trees count from day one.
3. Treesanity forces the 4 non-town fruit into the pool as progression, once (with Fruit Filler on too).
4. Nook, each restock (not raffle days / Halloween; cedar slot untouched; vanilla prices): if any available fruit
   (received or town) has unsent tree checks, the first plain sapling slot is one of them (random), other slots
   stay saplings; else each plain sapling slot is 33% a random fruit with all checks sent. Saplings don't matter to
   players (user), so no rule protects them. Shop Never Sells Out: buy as many as wanted.
   Treesanity off too (user 2026-10-20): every owned fruit counts as done, so 33% per plain slot sells one
   (Fruit Filler fruit, the town's). Client only, no slot_data.
5. With Treesanity on (only then), other fruit sources are gated (`mFI_GetOtherFruit` etc., [`research/fruit_sources.md`](../research/20261020_fruit-sources.md)).
6. Pause page "Trees" (found / total per fruit) + tracker line.
7. Defaults (user OK'd by not objecting): locations "Tree: <Fruit> k"; non-town fruit checks need the fruit item, no
   time rule; gated sources give a received fruit (town fruit if none); a lost drop stays unsent until the next
   bearing; received fruit mailed as now regardless of Fruit Filler.
Earlier notes:
- Fruit trees of type X bear AP items (Shellsanity's AP logo) instead of fruit while X has unsent tree checks
  (3 per fruit, 15 total); shaking drops `min(3, unsent)` AP items, real fruit for the rest; pickup sends the next
  unsent check. No new save state: derive from the server like Shellsanity's beach cap. Lost drops (`fruit_set` fades
  out when no free unit, `bg_item_common.c_inc:959-1006`) just stay unsent until the tree regrows. Any tree of the
  type, not "the first" (that would need tracking). Hook: `drop_fruit` (`bg_item_common.c_inc:1026`).
- Visual (hardest part): fruit is baked into the tree model (`obj_s_tree5_apple_appleT_gfx_model`,
  `bg_item_data.c_inc:270`); draw the no-fruit model + 3 AP logos at `pos_part` (`bg_item_common.c_inc:854`). Four
  bg_item variants (normal/cherry/winter/xmas). Precedent: hive drawn in bee trees (hidden bug hints).
- Logic: non-native fruit needs its item (progression in such seeds; same ids, only classification changes), planting
  + growth days. Re-buying fruit becomes needed (sold/eaten/sapling died): rotate received fruit into an existing
  Nook sapling/flower slot (`mSP_SelectPlant`, `m_shop.c:1024`; Cranny has 1 sapling + 2 flower slots), no bigger
  store needed. Earlier alternative (pause-page re-mail once/day) if trees aren't done.
- Other fruit sources (presents, trades, letters, mom, passwords, town visits; most via `mFI_GetOtherFruit`, one
  possible hook): [`research/fruit_sources.md`](../research/20261020_fruit-sources.md).
- Compat: nothing in 0.5.1 blocks it (client mails any received fruit regardless of Fruit Filler; new option + ids
  append-only; slot_data_version bump).

## Planting ground marks / Plant vision (user, 2026-10-20; user-tested Windows + Linux 2026-10-21: works, looks right)
- Settings > Gameplay "Plant vision" (`planting_marks`, default off): empty squares within 2 of the player get a
  55% red X (dies: ground level 0 or the neighbour rule) / 55% yellow ! (level 1-3), pale red 255,118,118 / gold 185,148,50 (same luminance ~148), outline = half-intensity same colour, 200 ms fades. `pc_planting.c`
  (rule + fade + draw loops), bg_item draw types `bIT_DRAW_TYPE_PC_PLANT_DIES/_STUNTED` (4 variants,
  `pc_planting_draw.c_inc`), hook in `bg_item_common_classifyitemDataTable` (empty units) + forced rebuild on a setting
  change. Textures: `tools/ap_logo/gen_plant_marks.py` -> `pc/src/pc_planting_marks.c`. Research
  [`research/sapling_death.md`](../research/20261020_sapling-death.md). Harness: `tests/ui_shot/plant_run.py` (offline town, walks, game_out_plant/).
- Follow-up ideas (marks on planted saplings, days until fruit, acre tree count, saplings never die, house
  plots): [`research/sapling_death.md`](../research/20261020_sapling-death.md) "Follow-up ideas".

## Instant text (user, 2026-10-20; built, works in game per user)
- Settings > Gameplay "Instant text" (`instant_text`, default off): A or B in `mMsg_Check_CancelOrder` uses the vanilla
  cancel path in every message. No other speed setting (user's choice). Research: [`research/text_speed.md`](../research/20261020_text-speed.md).
  User 2026-10-21: one press doesn't run into the next prompt (only continuous mashing does). Done.
- Normalized Time Travel growth fix: user-tested 2026-10-21 (a few jumps), fixed.

# 0.5.3 (released 2026-10-22 at 1e448901)
ARCHIVED 2026-10-22 at the 0.5.3 release; still-open items stay in [`plan.md`](../todo.md) ("Open from 0.5").
Player-facing summary: `../CHANGELOG.md` 0.5.3. Compat fixtures frozen at the release commit; all suites passed there.

## Instruments furniture set goal (BUILT 2026-10-22, b0.5.3; research: [`research/instruments_set.md`](../research/20261022_instruments-set.md))
- A Furniture Set goal option for instruments (not an HRA series). 16 instrument items in `game_items.py`:
  folk / country / rock guitar, ivory / ebony piano, Jingle piano, violin, bass (instrument), cello, harp,
  vibraphone, biwa lute, taiko / conga / timpano / djimbe drum. Jingle piano is Christmas-list only and
  not orderable: leave it out (15). Not counted: metronome, brown/green/red drum (oil drums), stereos, gyroids.
- Built: `FurnitureSet.option_instruments = 11` (in random), 15 pieces, `SLOT_DATA_VERSION` 4,
  `AP_FURNITURE_SET_MAX` 15; sync check: every set piece in a priced shop list. Catalogsanity over the eligible
  count now lowers the pool size (was an OptionError; random rolling Instruments broke the frozen
  `goal_sets_catalog_max.yaml`). Not run in game.

## Fishing bite sound (BUILT 2026-10-22, b0.5.3; research: [`research/fishing_bite_sound.md`](../research/20261021_fishing-bite-sound.md))
- Play a sound when the bobber goes under (the bite), so it's noticeable without watching the bobber.
  Vanilla has none (splash + rumble only). Built: Settings > Gameplay > Bite sound (`bite_sound`, default off),
  positional at the bobber: bite `NA_SE_TUMBLE_WAVE` in `aUKI_set_proc_bite`, each nibble `NA_SE_11A` (touched_flag
  in `aUKI_set_spd_relations_in_water`). User heard the bite sound (then 0x227); new sounds not heard yet.

## Mayflash adapter not working (player report, 2026-10-22; BUILT 2026-10-22, b0.5.3; [`research/mayflash_adapter.md`](../research/20261022_mayflash-adapter.md))
- Windows 11, PC mode, SDL sees it, no input in game. Likely: `pc_pad.c` opened only the first game controller and PC
  mode exposes 4 (one per port, empty ones too). Built: all controllers open (up to 8, hotplug each frame), buttons
  ORed, each axis/trigger from the one pushed furthest, rumble to all, `[PAD] opened/closed` under --verbose.
  Not run with a real controller; needs the player to confirm.

# 0.5.5 (released 2026-10-31 at 280729f8; moved from plan.md 2026-11-14)

## 0.5.5 (branch b0.5.5; world_version 0.5.5, no slot_data / sidecar bump)
- DONE: logic fix, tools from Nook: without Tools in Pool, museum find/donate + Treesanity planting need a shop slot
  (`tools_in_pool.tool_rule`), Starting Tool exempt. Apworld suite incl. new no-start case: pass.
- BUILT (U): Map divination (Settings > Gameplay, default on; [`research/map_divination.md`](../research/20261031_map-divination.md)). User-tested 2026-10-31:
  real walkers in the right acre, home smile. Not seen: bubble with 3+ walkers, map opened indoors (snapshot
  positions), setting toggle. 2026-10-31: cloud came loose from
  the tail when stretched (user screenshot): FIXED (U in game; harness all acres x 0/1/3 walkers), caps keep their size.
  2026-10-31 (user: gyroids missing): Dig Spots = units with the deposit bit + an item (was ITM_FOSSIL anywhere, also
  unburied ones); no hole check (collision not loaded indoors). User-tested 2026-10-31: counts match the cracks on
  many acres; bubble look OK.
- BUILT (U): Window size (Settings > Video, `pc_window_size.c` + test): list below the Display row, sizes over the
  desktop's usable area minus window borders skipped, unlisted (hand-resized) size shown as is (no "Custom": too wide
  for the value column), grayed + no left/right unless pending Display = Windowed; Apply = un-maximize, resize,
  centre, save. Wine harness (scratch, title Settings): 1000x700 -> 1024x768 resized + saved, grayed in Fullscreen.
  User-tested 2026-10-31 ("seems to work"). Not seen: maximized window, small desktop, Wayland, multi-monitor.
- OPEN (asked 2026-10-31, no answer yet): without Tools in Pool, logic = "Nook open" for net / rod / shovel, but
  vanilla Nook's Cranny stocks the net only after 3,000 Bells of sales and the rod after 8,000 (`mSP_SelectTool`,
  m_shop.c:953; 2 random tool slots per day; Sales store mode caps the Cranny's sales at the Nook 'n' Go threshold,
  min 1,000, so rod / net wait for the upgrade). Never impossible, just grind. Option: skip the lockout when Tools
  in Pool is off (one TARGET_PC line). Reviewed OK 2026-10-31: tool_rule, shovel bugs need both (mole cricket dug
  out then netted, ac_ins_kera.c), Fossil Loans / Statue imply an open shop already.
- Release: DONE 2026-10-31 on outer 280729f8: `freeze.sh 0.5.5` (ids / options / sidecars identical to 0.5.4, +1 yaml
  tools_off_morning) + full tests all pass (39 unit files, AP general 206 OK, all yamls x 12 seeds, compat 0.5.0-0.5.5,
  ap_config, ap_rig, real UT). Map divination indoors + toggle: user "seems to work". Next: user tags + release build.

## Window size setting (user, 2026-10-26; BUILT 2026-10-31, see 0.5.5)
- Settings > Video "Window size": sets the window to an exact resolution; grayed out in fullscreen / borderless.
  Today the windowed size is only remembered from resizing (no Resolution setting).
- Candidate list: 640x480, 800x600, 960x720, 1024x768, 1280x720, 1280x960, 1366x768, 1440x1080, 1600x900,
  1920x1080, 2560x1440, 3840x2160 (maybe hide ones bigger than the desktop). Open: also show "Custom" when the
  remembered size from a resize matches none.

## Detailed work log

This is the migrated chronological work log for the period. It preserves the original session entries; facts that became standalone research are listed in `../history.md`.


### 2026-10-17: Pause menu AP page, Furniture/Chess Set tracker pages

- `pc_pause_menu.c`: main = Resume, AP, Date & Time, Save, Settings, Quit; new PAGE_AP list (Catalog, Bugs, Fish,
  Shells, Furniture Set, Chess Set, Back) sharing one `MenuList` struct + input/draw path with main; trackers back to
  AP page; AP greyed + toast before a save; AP page keeps overlay status/tracker (not a "submenu").
- New `pc_ap_ftr_menu.c/.h` (PC_SOURCES): every piece, gray / white + star (received) / gold + key (in house, count
  >= needed); chess "in house / needed"; status line (top, under title) "x / y found" -> "All pieces are in your
  house!" / "All in! Now build the basement". No house glyph in the ROM charset; key chosen by user. Layout: longest
  name + chess counter centered, star/key hangs 12 px left (user confirmed in game; was fixed x=26 first, too sparse).
- Facade getters `pc_ap_ftr_set_count/_set_piece/_chess_on/_received` (pc_ap_logic).
- Verified by code reading: in a player room, fg items_p / fg2_p point into Save homes floors (m_field_make.c:193,846,
  mFI_BkNum2UtFGTop_layer), so the house scan is live. NOT seen in game.
- Verified: test_pc_ap_ftr_menu (37 checks), warning-free build. NOT verified: anything in game.


### 2026-10-17: Backwards compat from 0.4.1 (names cleanup + versioning)

- Policy (user): 0.4.1 is the last breaking version; old seeds/yamls/saves keep working. world_version 0.4.1;
  CHANGELOG 0.4.1 section split out of 0.4.0.
- Id audit ([`research/id_audit.md`](../research/20261017_id-audit.md)): ids fine. Names: museum names now game spelling (dump_museum.py no title
  case; "Dig up"); fossil series lookup made case-insensitive (lowercase would have put every fossil in Single);
  `add_museum_rule` asserts the name. Snapshot (sorted by old names) identical in reach/slot_data/classes.
  `gen_items.py` reproduces game_items.py (old note stale); `RENAMES`: unobtainable copies "(unused)" (birth type
  UNOBTAINABLE), hex-suffixed variants named (worn axe, design umbrella, golden * present, exercise card stamps,
  spirit xN, organizer (diary), NES grab bag, Legend of Zelda (Disk System), bass (instrument) / bass (furniture)).
- Versioning (design in plan.md, rules in reference.md "Versions"): `AP_SLOTDATA_VERSION` / `SLOT_DATA_VERSION` 1
  (sync check), `ap_slotdata_upgrade` (newer seed -> SLOTREFUSED reason; offline too); `ap_slotdata.cpp` includes
  only nlohmann json now. Sidecars: `PC_AP_STATE_VERSION` stamped by `pc_ap_state_write`, `pc_ap_state_upgrade`,
  newer -> `pc_fatal_error` (new, pc_crash.c: box + exit).
- Fixtures `ignore/tests/compat/<release>/` via `freeze.sh` (freeze.py + COMPAT_DUMP mode of the C tests); frozen
  0.4.1 from the branch (re-freeze --force at release). Tests: `test_compat_slotdata.cpp` (run.sh builds test_*.cpp
  with g++ now), `test_compat_sidecars` + `test_sidecar_version` in test_pc_ap_logic, `apworld/check_compat.py`
  (ids + yamls load, unknown keys fail). Negative checks fail as expected. Full suite + build pass, no warnings.


#### 2026-10-17: compat bump reminders, wrap-up

- Decided: bump `slot_data_version` / sidecar version once per release (first format change on the branch), not
  per change. Separate numbers on purpose (seed format vs save format; merged would refuse unchanged saves).
- `check_compat.py` `check_bump` (new ids / top-level slot_data keys vs the newest frozen release with the same
  version) and `t_compat_new_keys` in test_pc_ap_logic (new sidecar keys). Verified with a temporary probe key and
  a removed fixture section (both reverted). Not covered: names inside nested slot_data values.
- Not verified in game: seed-too-new overlay reason, newer-sidecar error box.


### 2026-10-17: Review C1/C3/C8 before the 0.4.1 seed test

- C8 LEAVE (user: keep the full game item list), C1 LEAVE (init copy = valid default, push = explicit override,
  DLL slot_data stays untouched).
- C3 FIXED: `read_int(json, key, def, min, max)` / `read_bool` in `ap_slotdata.cpp` for every int key; out of
  range or wrong type = default + `APLOG_WARN`; json bools = 1/0 (nlohmann `get<int>` throws on a bool, found by
  the test). Bounds from the apworld option ranges / `AP_*` enums; goal counts unbounded above (museum) or
  `AP_CATALOG_MAX`. `pc_ap_newgame.c` sentinel checks (station -1, town day 0/4, shirt 16) kept.
  New `tests/test_ap_slotdata.cpp`; the 37 frozen 0.4.1 blobs parse unchanged; chroot build warning-free.
- C4 FIXED: `pc_m_card.c` `pc_save_write_home()` (card A paths + AP sidecar) and `pc_save_write_card_b()` (scanned
  path + ".tmp", no sidecar); `pc_save_write_gci_to(..., with_ap_state)` replaces the `strcmp` against the card B
  path. All 6 call sites converted, unused forward declaration dropped. Card B buffers stay `PC_PATHSIZE + 256`.
  Build warning-free; no unit test covers pc_m_card (in-game: save, Date & Time reload, train to card B and back).
- C9 quick ones: dead comments removed; `pc_menu_draw_star` (3 menus; test stubs forward to their draw_left stub as
  "*"); `pc_ap_museum_sent` shared by `pc_ap_museumsanity_checked` / `pc_ap_museum_unsent`; merged two adjacent
  `#ifdef TARGET_PC` blocks in `m_all_grow_ovl.c` (TARGET_PC only, no MWCC effect). Full run.sh passes, build clean.
- C9 month names: one header-only `pc_ap_month_names` (pc_ap_timesanity.h; tests needn't link pc_ap_strings.c);
  shellsanity "AP Shell Jan" via `%.3s`. DLL getters `ap_getslotdata/ap_getconfig/ap_getconnectstate` return const;
  the DLL fills slot_data through `ap_slotdata_writable()` (C++-only part of ap_slotdata.h); exe locals, 4 test stubs
  and `pc_ap_newgame_identity` made const. Full run.sh passes, build warning-free.
- C6 postponed: user really wants to return to it (plan.md "Open from 0.4"); re-scoped as medium (~90 calls).
- `ignore/restore.sh` (host, fresh clone): Archipelago at the apworld's minimum_ap_version tag (0.6.7 = current
  clone's commit), UT from FarisTheAncient `Tracker_v0.3.5` sparse checkout (checksums identical to installed copy),
  debroot/linroot via export_rootfs.sh. Include folders come from build_mingw.sh. Pointer in tooling.md. Not run end
  to end (needs podman on the host).
- Memory: `no-upstreaming` (upstream doesn't want our changes; refactor pc/ port files freely).


### 2026-10-17: Render target, Resolution removed, Linux -O2 flying actors hunt

- Render target (`pc/src/pc_render_target.c`, `render_scale` setting, Auto/1x-6x/Window, MSAA live default off,
  GPU EFB copies), user committed as "new render setup". Unit test `tests/test_pc_render_target.c`. Detail:
  [`research/render_target.md`](../research/20261017_render-target.md); open decisions (Integer scale, default) in plan.md. User found Auto soft at 2.25x
  with filtering off; logo/3D unevenness is the game's own scaling.
- Resolution row + keep-resolution prompt removed; fullscreen/borderless use desktop size, windowed size tracked
  on resize and saved at exit (`pc_settings_note_window_size` / `_save_window_size`). User committed.
- Tool letter: "<player>\nsent your <tool>!" (pc_ap_tools.c + test).
- Flying actors (Linux only): probe got a joint check + scene-reset fix; logs from 4 runs show nothing; -O0 never
  flies, -O2 almost always; sandbox can't reproduce (fixed/jittered clock frame compare). Bisect by file on branch
  `bugfix/o2-flyby` via `pc/o0_files.txt`. Everything: [`research/linux_flying_actors.md`](../research/20261014_linux-flying-actors.md) "RESUME HERE";
  tools `tools/flyby/`.


#### 2026-10-17: lessons / corrections

- Wrong first guess (dest alpha for the logo outline) corrected openly; port_bugs render entry got the user's commit.
- Sandbox determinism needs `--fixed-clock` (or `--jitter-clock`) plus `--time HH:MM:SS --date` (qrand is seeded
  from osGetCount; `--time 12` alone leaves minutes/seconds real). Boot timing can still shift a run by one frame.
- Background builds: `pkill -f "Xvfb :97"` matched my own shell; scratch script named copy.py broke `uv run python`.


#### 2026-10-17: flying actors bisect (paused)

- Rounds on `bugfix/o2-flyby` via `pc/o0_files.txt` (user ran them): audio, audio+render path, `src/game/`, "B"
  (static/top-level/system/pc/src) all still fly; full -O0 and "A" (actor/effect/bg_item) clean in 13 runs each,
  `src/actor/` clean (prelim). Then an -O2 baseline of 13 runs flew only once: the bursty rate makes the "clean"
  verdicts weak. Paused; user wants a programmatic capture (ideas in research doc: valgrind memcheck / UBSan, GL-side
  screen-jump probe, "I saw it" hotkey).
- Ruled out by measurement: vsync, timing/dt (`--profile` -O0 vs -O2), glibc version.
- New tool `tools/flyby/warn_scan.sh` (-O2 + -Wmaybe-uninitialized/-Wreturn-type over a dir, in linroot): src/actor
  findings not on either symptom's path.
- Mistake: `pkill -f warn_scan.sh` killed my own shell again (same trap as the Xvfb one), so a sed after it never ran
  and the first scan had `-w` on (0 warnings). Check the script after a kill.


### 2026-10-17 (evening): config, defaults, butterflies, Nook renovation, rain flyby solved

- ap_config.ini: template created when missing; `AP_CSTATE_BADCONFIG` + reason on the overlay ("EDIT ap_config.ini:
  ..."), no error box; key names trimmed (`ap_ini_find`); reasons measured against the version box (font table);
  offline ones "offline: ...". Test `tests/ap_config.sh`.
- Drag hold 15 frames; borderless 5-tile bug/fish filter removed (open in plan); Extra Bells default 6; Fossil Loans
  option (later loans + Statue need shovel + a dinosaur fossil item; UT_ONLY_KEYS in check_compat); Hidden Item
  Hints (money rock + item trees sparkle; 0.4.1 compat fixtures refrozen, no version bump: unreleased);
  borderless off + Resetti disabled by default; "Easier critters" label; tree wiggle 80 frames.
- Purple butterfly: Easier Critter Catch flies it low (no tree column). Butterfly orbit trap (latch never clears when
  the orbit grazes the waypoint): probe (`--debug`, butterfly_probe.txt) captured it; fix sq < 2 clears the latch.
- Nook renovation never scheduled under Timesanity (frozen clock at/before 9:00 cancels it the same frame); date-only
  cancel. Read the user's slot over a Tracker-tag connection (no mutations) to confirm 2 store items received.
- `--debug` replaces `--actor-probe`: both probes + stdout/stderr into debug_log.txt + DEBUG on the overlay.
- Rain flyby SOLVED: valgrind (nothing in game code) then UBSan sandbox build found the rain splash index 4 (float
  timer ~1e-7 -> 8.0f - t == 8.0f); user's capture showed splashes as fruit stalls. Clamp fix, UBSan-verified.
  Everything in `research/flyby_rain/`. Other UBSan reads listed there for later.
- Mistakes: `pkill -f valgrind` killed my own shell (exit 144) again; deleted the before-fix ubsan logs with an rm
  between runs (reconstructed from the transcript); lost a yaml line with a careless `sed '3d'` (rewrote the file).


#### Wrap-up

- Verified: Windows build warning-free after every change; full `tests/run.sh` + apworld sphere/compat checks pass;
  `tests/ap_config.sh` 26/26; rain clamp under UBSan (sandbox). NOT run in game: everything else in plan.md
  "Built 2026-10-17, not seen in game yet". The TEMP butterfly probe is still in `ac_ins_chou.c` (remove after the
  user confirms the orbit fix).


### 2026-10-17: Shop sparkle for Catalogsanity checks (built, not run in game)

- The shop "star" marker was only ever researched (2026-10-12), never built. Replaced by: Hidden Item Hints also
  sparkles (HEM_KIRA, every 60 frames, staggered by unit) over Nook goods on the floor/shelves (shelves only in
  mode 1) that are open-pool, unregistered Catalogsanity items. Hook `aSG_pc_catalog_hints` in
  `Shop_Goods_Actor_move` (`ac_shop_goods.c`); facade `pc_ap_catalog_is_check` -> `pc_ap_catalogsanity_unregistered`.
- All goods incl. furniture sit in the shop block FG (`mSP_SetGoods2ReservedPoint`). Multi-unit furniture: random
  float spot in the box of its units (`mRmTp_GetFurnitureData`, rotation included) plus the 1x1 jitter (user's pick
  over centre / random unit). Test checks added to test_catalog.


### 2026-10-17: Short Shop Talk trims catalog orders (built, not run in game)

- 4262-4269 (catalog intro, offer, unavailable, cancel, confirm, no funds, full, furniture only) cut to one page
  + menu each via pc_msg_cut; 4264 "But... perhaps" -> "Perhaps" (user caught the lowercase). Result text in
  research/nook_shop_talk.md; ROM-byte tests in test_pc_ap_strings.c.


### 2026-10-17: Easier Critter Catch: sea fish face the beach (built, not run in game)

- Vanilla: fish spawn and (ac_gyo_test wait, aGTT_flow_direction) idle facing against the water flow; the sea's flow
  is fixed (0,0,-1) toward the beach (`mCoBG_GetWaterFlow`), so sea fish face out to sea. Kaseki-program fish
  (sea bass, snapper, knifejaw, coelacanth, jellyfish) only use it at spawn and also turn seaward on shallow/sand
  bumps (`aGKK_check_wall`, left vanilla). Hook: aGTT/aGKK_Get_flow_angle_rv return the unreversed flow for
  mCoBG_ATTRIBUTE_SEA (`pc_ap_qol_sea_fish_face_shore`). Offing blocks skip BG checks (attr 0): unchanged there.


### 2026-10-17: 0.4.1 renamed to 0.5.0 (unreleased)

- User: enough features for 0.5.0. world_version 0.5.0; "last breaking version" now 0.5.0 (CLAUDE.local.md,
  reference.md, plan.md, changelog, memory); compat fixtures re-frozen as compat/0.5.0 (identical to 0.4.1 but the
  version string), 0.4.1 removed. Branch still b0.4.1 (user's). Full suite + build pass.


### 2026-10-17: AP settings tab from the title screen, grayed until available (built, not run in game)

- pc_ap_update: right after pc_ap_init (slot connected / offline json), pc_card_dir_set_root_ap + pc_ap_settings_open
  (mCD_LoadLand still does both: a harmless re-read). Settings menu: AP tab always drawn, darker gray (90) and
  skipped by the cursor until pc_ap_settings_available; the AP snapshot is retaken on a tab move if it became
  available while the menu was open. test_init checks the open at connect.
- User confirmed in game (2026-10-17): shop sparkle and Short Shop Talk catalog order trims work.


### 2026-10-18: odds tweaks, slot_data pass tables, compat hardening before 0.5.0

- Fish: Dynamic boost 4 -> 6 (`PC_AP_SPAWN_BOOST`, shared with bugs/fossils). Cause of rare giant catfish measured in
  code: lake (POOL) rows roll against the whole river list (5.3% with all wanted). New `pc_ap_museumsanity_fish_habitat`
  (normalized/dynamic): open lake-only rows in a lake acre / waterfall rows in a waterfall acre get 3/4
  (`PC_AP_FISH_UNIQUE_SHARE`); `pc_ap_fish_spawns` gained `block_type` (hook in ac_set_ovl_gyoei.c, TARGET_PC block).
- Bugs: lists under 100 roll "nothing" for the rest (winter 17/100). Normalized/dynamic now raise bug rows to a total
  of 50 (`PC_AP_BUG_MIN_TOTAL`, user picked 50 over 65). Also applies on the island (offline only; open question).
- Docs: README (settings, cmdline, offline link), game_info (Fossil Loans, AP pause page, Hidden Item Hints, Extra
  Bells 60,000, Updating section). Plan: 0.5 work archived to [`archive/v5_plan.md`](20261031_v5-compatibility-and-features.md); fruit-in-pool idea added.
  `CHANGELOG_0.5.0.md`: split copy (features / bugfixes / tweaks).
- Compat review: tables only the client had (bug/fish passes, fossil series) moved into slot_data: `bug_passes`,
  `fossil_series`, `fish_passes` = per pass `[fish index, area]` (area "" = everywhere; only killifish split; user
  chose uniform pairs so slot_data stays strongly typed: all 78 keys single-typed, checked). C: `fish_area_passes`
  per fish x area, `pc_ap_museumsanity_fish_row_open` (frozen area rules gone); built-in C tables deleted
  (dump_museum.py no longer writes them). apworld reads tables from `world.ut` (also `fossil_seasons`, which UT
  ignored before). `fish_river_passes` existed briefly, dropped (derivable).
- Ids: pass items moved to 64-wide blocks (fossil 0x10200, fish 0x10240, bug 0x10280), Bell Credits 0x10300+tier;
  old ranges never reused (pre-0.5 seeds are read as v1).
- Tests: `compat/0.5.0/tables.json` (C tables captured before deletion) + `test_compat_slotdata` check_tables;
  `tests/tables_0_5_0.h` for C unit tests; `check_ut.py` seed-tables test (negative-checked); parser + module tests;
  sync checks for AP_* counts, slot hours, season months (`l_season_of_month` replaced a formula), Bell Credit ids;
  `option_values.json` + bump reminder for changed values of client-read options (negative-checked). 0.5.0
  refrozen several times (pre-release; `freeze.sh --force` deletes tables.json: restore it). apworld snapshot
  (31+ yamls x 4 seeds) identical to before every step apart from the new keys.
- Plan: slot_data upgrade steps design (data ops + code steps, both languages, cross-check test), build with the
  first change after 0.5.0.
- NOT run in game: everything above (list in plan.md "Open from 0.5").


#### 2026-10-18: full test sweep, wrapup runs all suites

- User asked whether AP's own test/general suite ran on the apworld: it is in `tests/apworld/run.sh` (full runs,
  `check_ap_general.py`), last logged 2026-10-15; not mentioned for the 0.5 compat work. Re-ran: 206 OK.
- New rule: wrapup runs ALL suites (skill step 0 in `.claude/skills/wrapup/SKILL.md`, memory `wrapup-all-tests`).
- Results: `tests/run.sh` 0 failed (incl. apworld spheres, UT regen, compat 0.5.0, AP general 206 OK);
  `ap_config.sh` 0 failed; `run_ut_real.sh` 0 failed; `ap_rig.sh` 1 FAILED: "/send appends one item" (got 0x10300,
  want 0x10001). Stale test constant: `tests/ap/ap_rig.c` `ID_SMALLCREDIT` still the pre-move id, Bell Credits
  moved to 0x10300 (bell_credits.py). Not fixed (awaiting user).
- Fixed after user OK: `ID_SMALLCREDIT` = 0x10300 in `tests/ap/ap_rig.c`; `ap_rig.sh` now 0 failed in all 3 phases.


#### 2026-10-18: 0.5.1 option tweaks (b0.5.1)

- Checked user's option description rewrite since v0.5.0 (PR #1 + 2 commits + working tree): AST minus docstrings
  identical to v0.5.0, only `options.py` changed. Nothing broken.
- `LetterPaper.default = "random"` (was 0, airmail).
- `LetterSender` / `LoanLetterText` default `""`; fallback constants `DEFAULT_LETTER_SENDER` /
  `DEFAULT_LOAN_LETTER_TEXT` in `town_generation.py` (loan fallback used to be `LoanLetterText.default`, so an empty
  default would have sent `""`; client only falls back when the key is missing). slot_data unchanged.
- `Goal` / `CatalogSources` `valid_keys` now lists: WebHost sorts non-Sequence valid_keys alphabetically
  (`WebHostLib/options.py` test "ordered"), so the page order now matches the descriptions. Client keeps its own
  name copies (`ap_slotdata.cpp` read_catalog_sources / read_goal), matched by string, order irrelevant.
- Answered: vanilla shirt = RANDOM(8) from the gender table (`mPr_GetRandomCloth`), face not involved.
- plan.md: remote co-op idea (player suggestion). CHANGELOG 0.5.1 section started.
- Tests: `run.sh` 0 failed (spheres, UT regen, compat 0.5.0, AP general), `ap_config.sh`, `ap_rig.sh`,
  `run_ut_real.sh` all 0 failed. NOT verified: options web page rendering (order), yaml template look.


### 2026-10-19: simpler default seed research (no code changes)

- Player suggested fewer sanities in the default seed. Measured ~15 option variants with `sphere_compare.py`
  (10 seeds each): [`research/simpler_default_seed.md`](../research/20261018_simpler-default-seed.md) + plan.md entry. Key facts: Statue goal doesn't change the fill;
  Timesanity keeps sphere 1 small; with the Museum goal museum checks can't hold the availability/store items, so a
  museum-only seed needs another check source (best: Favorsanity 5x5, depth ~11, 0 filler). Nothing decided.
- No tests run (no code touched).


#### 2026-10-19: Fruit Filler + simpler default candidate (b0.5.1)

- Answered: OptionGroups only affect the web Options Creator + template yaml comments; yaml/seeds/slot_data are flat
  by option name, so regrouping is compat-safe (renaming the option attribute is not).
- Fruit Filler (`FruitFiller`, default on, Game Options): `apworld/.../fruit_filler.py`, one of each non-town fruit
  (no coconut), useful; placed after Extra Bells, before Bell Credits, but only in slots the bags can never need
  (`free - extra_bells`) so UT's regen (different bag roll) gets the same pool. UT-only slot_data keys `extra_bells`,
  `fruit_filler` (check_compat `UT_ONLY_KEYS`). Client `pc_ap_fruit.c/.h` (copy of pc_ap_money, own `[fruit] mailed`
  counter; user asked why a counter: received list is replayed every connect). SLOT_DATA_VERSION /
  AP_SLOTDATA_VERSION 2, PC_AP_STATE_VERSION 2, world_version 0.5.1. User committed it all (080cef01). Default seed measured: 246 items, 86 filler.
- Simpler default candidate: `tests/apworld/yamls/simpler_default.yaml` (Statue, no Time/Catalog/Shellsanity/Tools
  in Pool, favors 3x5, shops not always open): 135 checks, sphere 1 = 7 (Starting Loan 1-2 + favor pool 1, verified),
  depth ~12. User strongly leaning to make it the defaults, current defaults -> "haloopdy's pick" example yaml;
  user to play it first. Tools off: vanilla Cranny tool unlocks by sales (3k net / 8k rod / 12k axe), no tool logic.
  Default-change compat: 5/39 frozen 0.5.0 yamls would fail; user leaning to accept with a changelog note.
- Tests: `run.sh` (C + spheres + UT regen + compat + AP general), `ap_config.sh`, `ap_rig.sh`, `run_ut_real.sh`
  all 0 failed; chroot build warning-free. NOT verified in game: fruit mail, the candidate yaml.


#### 2026-10-19: slot_data upgrade steps (b0.5.1)

- Built the agreed design with one change (user): a single `apworld/animal_crossing/slot_data_upgrades.json`
  shared by `slot_data_upgrade.py` (pkgutil; `interpret_slot_data`) and the DLL (embedded by
  `apclient/embed_upgrades.cmake` as a raw-string header; `run.sh` generates the same header into `tests/out/`).
  All four ops (renamed, remapped, added, removed, in that order). A `code_step` hook was built, then removed
  (user: may never be needed; a new op on both sides instead, when it is).
  v2 steps: `fruit_filler: 0`, `extra_bells: 6` (0.5.0 default; user chose pinning over leaving it).
- Tests: shared `tests/slot_data_upgrade_cases.json` (both languages); `test_compat_slotdata` dumps upgraded frozen
  blobs to `out/upgraded/`, `check_compat.py` compares with Python and fails on a key sent today but missing after
  the upgrade. Both guards checked by breaking them on purpose. Plan entry -> [`archive/v5_plan.md`](20261031_v5-compatibility-and-features.md).
- Tests: `run.sh` all 0 failed, `run_ut_real.sh` 0 failed; chroot build warning-free, json edit regenerates the
  header. NOT run: native Linux build (same CMake), `ap_rig.sh`, a real 0.5.0 seed in UT.


#### 2026-10-19: AP text client (ImGui in the DLL, b0.5.1)

- User asked for an ImGui text client in ap_client.dll usable by any consumer: pause menu only, "AP" box -> window,
  mouse while paused, keys only when typing. Design talk: GL lookup passed in (`ap_ui_init(SDL_GL_GetProcAddress)`
  -> gl3w `imgl3wInit2`), no SDL in the DLL (Linux SDL2 is static), lazy start, Settings > Video toggle, scale -/+ in
  the window + 3000 lines (user), hidden offline, Esc always the menu's. Layer rule bent on purpose (CLAUDE.local.md).
- Built: `apclient/src/ap_messages.cpp` (log + `ap_say`), `ap_ui.cpp`, `ap_imconfig.h`, `embed_font.cmake`, vendored
  ImGui 1.92.9b + Noto Sans subset (licences to bin/licenses); `pc/src/pc_ap_ui.c`; settings `ap_text_client`.
- Found while testing: the render target leaves its FBO bound after present (UI invisible until binding fb 0);
  `io.WantTextInput` lags a frame; CalcTextSize rounding gaps. Details [`research/imgui_text_client.md`](../research/20261019_imgui-text-client.md).
- Tests: `test_ap_messages` (22), `tests/ui_shot/run.sh` harness (0 failed, screenshots looked at), real game via
  `tests/ui_shot/game_run.py` (Wine, native Linux EGL, `--off`): box, expand, chat round trip with a live server,
  close/reopen. `run.sh` all 0 failed, `ap_rig.sh` 0 failed; Windows + Linux builds warning-free (new DLL files
  also checked with -Wall -Wextra). DLL +0.93 MB. NOT run: `run_ut_real.sh` (apworld untouched since its last run).
  NOT verified: real hardware/GPU, HiDPI/fullscreen mouse mapping, Settings row look, clipboard, IME.
- Follow-ups (same day): box + default window moved top left (mini tracker is on the right). Fonts: full Noto Sans +
  Noto Symbols 2 / Symbols / Math subsets merged (sizes measured, [`research/imgui_text_client.md`](../research/20261019_imgui-text-client.md)), merged glyphs
  scaled to Noto Sans' em size with `ExtraSizeScale`; harness screenshot checked. DLL 13.07 MB.
- Version colour (user): match green; other compatible apworld version = white "v0.5.1" + gray " (0.5.0)" (no
  "seed" word, space); before 0.5.0 or no version = red "v0.5.1 (0.4.1)" / "(?)" (`APO_OLDEST_COMPATIBLE` in
  `pc_ap_overlay.c`). test_pc_ap_overlay 49/49, build warning-free. Pre-0.5.0 seeds still load (only marked red).


#### 2026-10-19: text client Part A (log tab)

- Self / Chat / System filters (line kinds from the PrintJSON type), Copy line, sent-line history, `!hint` /
  `!hint_location` completion from this game's data package names. Found: apclientpp's default disk cache means the
  data package is usually only loaded (no callback): a store subclass (`ap_names_store`) takes the names on load and
  save. Dropped the local orange command echo (the server echoes commands as chat).
- Tests: test_ap_messages 29/29; ui_shot harness 0 failed (history, Tab/Down/click completion incl. names with
  spaces, cursor kept at the end after a click, Copy line, Self box, filters from ap_ui.ini); real game (Wine):
  completion with real names (cached and fresh data package), hint sent; run.sh all 0 failed, rig 0 failed; Windows
  + Linux builds warning-free. Driver: "!" typed with Shift. NOT checked: Linux run of Part A, real hardware.


#### 2026-10-19: text client Part B (tabs)

- `apclient/include/ap_info.h` (names, my slot, hints kept current through data storage, hint status changes,
  received item location/flags, missing/checked ids), `apclient/src/ap_ui_tabs.cpp` + `ap_ui_internal.h` (Hints,
  Items, Checks), tab bar in `ap_ui.cpp` (tab remembered), own chat/commands magenta+orange, text-height checkboxes
  and status drop-downs, any text field takes keys.
- Tests: ui_shot harness 0 failed (stub session: hints in every state + status change by mouse, items + search,
  checks groups + open + search, tab from ini and by click); real game (Wine, free hints): own chat colours, live
  hints, starting items, 205 grouped checks; run.sh all 0 failed, rig 0 failed; Windows + Linux builds clean
  (new files also -Wall -Wextra; fixed a %zu). DLL 13.23 MB. NOT checked: native Linux run of the tabs, real hardware,
  hints with entrances from a real ER game, very large multiworlds.
- Follow-ups: Log filter "Self" (hide others) replaced by "Everyone" (show others, default on; `everyone=` in
  ap_ui.ini) so all filters add; window fits inside the game window when that resizes (harness: 1100x560 at 300,200
  in 640x400 -> 0,0 640x400). Code review of the text client requested by the user before 0.5.1 (plan.md + memory).


#### 2026-10-19: wrapup

- Tests: run.sh (full incl. AP general) 0 failed, ap_config.sh 0 failed, ap_rig.sh 0 failed, run_ut_real.sh 0 failed,
  ui_shot harness 0 failed. Memory: design-preferences (additive filters), ui-work-small-steps, text-client-code-review.


#### 2026-10-19: simpler option defaults (user played simple.yaml, approved)

- `options.py`: Goal Statue only; Timesanity, Catalogsanity, Shellsanity, Tools in Pool, Fossil Loans, Shops Always
  Open off; Favor Pools 3 x Favors per Pool 5. All 9 keys are in 0.5.0 slot_data, so old seeds / UT unchanged; no
  slot_data bump. `docs/example_yamls/simple.yaml` -> `expert.yaml` (old defaults); museum_short keeps
  `shellsanity: true`; game_info_en.md + changelog. Test yamls (all but default.yaml) + the 5 failing frozen 0.5.0
  yamls got the old values appended; check_spheres inline sets got `catalogsanity: True`.
- Tests: apworld/run.sh 0 failed (default: sphere 1 = 7, spheres 9-17; expert 8, 12-23). Not run: rig, real UT.
- Added tests/apworld/yamls/new_*.yaml: one option on top of the new defaults each (museum goal, timesanity, tools,
  tools + fossil loans, shellsanity, catalogsanity); all 0 errors, UT regen 0 failed.


### 2026-10-20: wrapup (simpler defaults session)

- Tests: run.sh (full incl. AP general) 0 failed, ap_config.sh 0 failed, ap_rig.sh 0 failed, run_ut_real.sh 0 failed.
- Also this session: plan.md "Help tab in the text client" idea (flower-bug rules found in code as examples); hint
  status column explained (UpdateHint, `ap_hint_set_status`). Main repo changes (options.py, example yamls,
  game_info_en.md) left uncommitted for the user.


### 2026-10-20: AP text client code review + cleanup

- Review (maintainability / module pattern / data flow); user picked items, rest saved in plan.md.
- Split: `ap_ui.cpp` (774 -> ~450: setup, input, ap_ui.ini, box, window; owns one struct per part) +
  `ap_ui_log.{h,cpp}` (`ui_log`: copy, wrap, unread, autoscroll), `ap_ui_cmdline.{h,cpp}` (`ui_cmdline`: input,
  history, completion, focus flags; state via InputText user data), `ap_ui_tabs.*` -> `ap_ui_lists.{h,cpp}`
  (`ui_hints` / `ui_items` / `ui_checks`; user calls them "lists"). Every tab in the same `##tab` child
  (`ui_log_tab`, no special case). `g_ui_typing` now a local; completion cache = input + name count (refreshes when
  names arrive).
- Colours in one place: `ap_msg_item_color` / `ap_msg_hint_color` / `ap_msg_player_color` (ap_messages.cpp), used by
  the PrintJSON parser and the UI; new `ap_slot_is_me` (ap_info.h, `slot_concerns_self`: groups magenta in the UI too).
- Bugs: box unread count only reset on the Log tab and counted filtered lines (now `ui_log.unread`: shown lines while
  closed); "Copy line" by index could copy the next line after the 3000 cap (text taken at right-click). Removed
  `ap_hint_count`, the dead "log cleared" branch; `ap_msg_clear` kept (tests).
- `ap_messages.h` C++ block -> `src/ap_messages_internal.h`; `ap_getitem_location` / `ap_getitem_flags` + AP_ITEM_*
  -> `ap_archipelago.h` (ap_info.h includes it); ap_ui.ini saved when `ui_ini_text()` differs from the last text
  (no field-list `operator!=`), streams both ways; `ui_check_shown`; named hint rank constants.
- Verified: build warning-free; ui_shot harness 0 failed and all 17 screenshots pixel-identical to a pre-refactor
  baseline after each step; ap.ini round trip in the harness. Wrapup: run.sh (full incl. AP general) 0 failed,
  ap_config.sh 0 failed, ap_rig.sh 0 failed, run_ut_real.sh 0 failed. test_ap_messages: colour helper checks.
  NOT verified: real game run (unread count fix not covered by the harness), item-link group colours.
- Main repo changes left uncommitted for the user (renames show as delete + new).


### 2026-10-20: 0.5.1 release check, fruit/Treesanity + out-of-logic research, title "Settings"

- Release check: nothing blocking in plan.md; leftovers listed (TEMP butterfly probe `ac_ins_chou.c:650`, changelog
  "in progress" headers, unseen-in-game items). 0.5.1 locks nothing in for future Treesanity / out-of-logic options
  (fruit = game item ids, classification per seed, client mails any fruit regardless of Fruit Filler).
- Yaml versioning: advised against own versioned defaults; AP's `requires: game: {min,max}` (Generate.py:550) only
  refuses, can't keep old defaults.
- New research: [`research/fruit_sources.md`](../research/20261020_fruit-sources.md) (foreign fruit mostly via `mFI_GetOtherFruit`, BUGFIXES on = 25% each;
  presents, trades, letters, mom, passwords, Card B visits), [`research/out_of_logic.md`](../research/20261020_out-of-logic.md) (21 AP gates classed A/B/C;
  fossil gate trap: all-zero weights fall back to any fossil, museumsanity.c:374). plan.md: "AP fruit trees" and
  "General out of logic option" sections link them.
- Title menu "Options" -> "Settings" (`ac_animal_logo.c:837` + comments, PC_ENHANCEMENTS block); docs/setup_en.md
  line to match; CHANGELOG. Built warning-free; not seen on screen. Correction: I first claimed the title said
  "Settings" (only checked the pause menu); user's screenshots were right.
- Reviewed the user's own doc rewrite (game_info_en/setup_en); notes in plan.md, not applied.
- Tests: run.sh (C + sync + apworld incl. AP general, 206 tests) / ap_config.sh / ap_rig.sh / run_ut_real.sh: all pass.


#### 0.5.1 release notes + compat freeze

- 0.5.1 bugfixes: none in CHANGELOG or `git log v0.5.0..c8bef668` (22 commits); closest is the version colour
  change (a3716483). Reviewed the user's GitHub release notes: Loansanity is still a default check, "Letter Send"
  typo, 0.5.1 seeds need a 0.5.1 client (not mentioned). Release assets checked: apworld `world_version` 0.5.1,
  Windows zip contents, doc links 200; Linux tarball not opened.
- Released v0.5.1 = c8bef668 (GitHub tag API; `gh` not installed, ssh fetch fails in the sandbox).
- 0.5.1 bumped slot_data_version 1->2 and PC_AP_STATE_VERSION 1->2. Froze `tests/compat/0.5.1/` (46 blobs);
  test_compat_slotdata reads 0.5.0 (39) + 0.5.1. Decided: freeze every release (cheap, covers yaml-only
  options), as the last step on the release commit before tagging; reference.md "Versions" release step + memory
  reminder. CHANGELOG 0.5.0 / 0.5.1 headers no longer "in progress".
- Tests: run.sh (C + sync + apworld incl. AP general, 206 tests) / ap_config.sh / ap_rig.sh / run_ut_real.sh: all pass.


### 2026-10-20 (b0.5.2 start)

- New version 0.5.2: `world_version` 0.5.1 -> 0.5.2 in `archipelago.json` (client reads it via CMake). No
  slot_data / sidecar bump (only on the first client-read change, per reference.md "Versions").
- CHANGELOG: "0.5.2 (in progress)" header. plan.md: header says 0.5.1 shipped; dropped the three BUILT rows from the
  research sweep table (shop never sells out, bell bags, Nook permit line; all described in archives). Every other
  0.5.x item in plan.md is still open or unseen in game, so nothing else moved; no archive file for 0.5.1.


### 2026-10-20 (user in-game checks)

- User confirmed in game (Wine + native Linux): title "Settings" label, `--debug` overlay + logs, AP text client
  under Wine (mouse/keyboard, copy/paste, scaled mouse mapping), new-install defaults, ap_config.ini status line,
  butterfly orbit trap (no stuck ones), rain splash on Linux, grayed Settings > AP until connect, Nook permit line,
  Furniture/Chess goals (seed finished: pieces orderable, letters, presents, goal letter), Extra Bells, render
  scale / live MSAA. Dropped or trimmed in plan.md; TEMP butterfly probe removal still open.
- Later the same day: user also confirmed fish/bug/fossil gating (no out-of-logic spawns in a running seed; gating
  code unchanged since v0.5.0 apart from Fruit Filler), fruit letters, Shop Never Sells Out (not grab bags), no
  "long time no see", purple butterfly low, hint visuals (sparkles, wiggle, hives, clods), toasts, Short Shop Talk
  tools, No Fishing Trash, Settings > AP ungraying on connect. Sea fish: often sideways along the shore (noted).
  Butterfly TEMP probe kept on purpose.
- Text client review closed (2026-10-20): flags bool, `ap_ui_state` -> `ui_settings` (`ap_ui_*` = DLL API, `ui_*` =
  internals), clipboard callbacks set once, `ap_game_name` lifetime comment, log + Items tab colours resolved at draw
  (light-theme proof), unread count owned by `ui_log_sync`; harness step `box_unread`. Ownership sweep: only
  `scroll_bottom` requests and the log filters cross parts, both intended. Accidental outer-repo commit 254486a6
  (failed `cd`) undone with `git reset HEAD~1` before push (user OK); CLAUDE.local.md now says `git -C` + author vars.


#### 2026-10-20: Treesanity (design + build)

- Design with the user (decisions in [`plan.md`](../todo.md) "AP fruit trees / Treesanity", research [`research/fruit_trees.md`](../research/20261020_fruit-trees.md)):
  own option group (toggle off, Tree Checks per Fruit 1-20, default 3), no coconuts, stateless (AP items per
  bearing tree = unsent - tree items on the ground, max 3, mixed look), non-town fruit progression once (Fruit Filler
  or not), Nook sapling slot rule (also with Treesanity off and offline: user wants that), foreign fruit sources gated
  only with Treesanity on, Trees page + tracker line.
- apworld: `treesanity.py` (locations 0x60000 + f*0x100 + k), options/world wiring, fruit_filler skips with
  Treesanity, `SLOT_DATA_VERSION` 3 + upgrade step "3" (= `AP_SLOTDATA_VERSION`). Tests: check_spheres rules/pool/
  slot_data, yamls treesanity / treesanity_only.
- Client: `pc_ap_treesanity.c/.h`, `pc_ap_tree_menu.c/.h`, facade (`pc_ap_tree_*`, `pc_ap_ground_*` for beach +
  tree items, `pc_ap_shop_sapling`, `pc_ap_other_fruit` / `pc_ap_gate_fruit` / `pc_ap_fruit_allowed`; ground count
  cached per `pc_ap_update` frame), slot_data `tree_per_fruit`, offline forced off, tracker "Trees" line.
- Decomp hooks (all `#ifdef TARGET_PC`, user OK'd): bg_item_common (drop_fruit/fruit_set AP-first drops, draw table
  bare tree, `bIT_pc_tree_ap_draw` overlay, bIT_IS_SHELL), ground-item hook lines (pickup, name, article, police box,
  draw type), m_shop sapling loop, mFI_GetOtherFruit, mom's December apple, gift passwords, Wisp's peach.
- Cleanup after: DLL `ap_unchecked_count` / `ap_first_unchecked` (range queries) replace the id-array loops in
  shellsanity/treesanity; `pc_ap_beach_pickup` / `pc_ap_beach_item_name` merged into the ground functions.
- Tests (all pass): run.sh full (C tests, sync incl. tree ids, apworld spheres/UT/compat, AP general 206), ap_config.sh,
  ap_rig.sh (new range-query checks), run_ut_real.sh. NOT seen in game: anything Treesanity (look of the mixed tree:
  flat AP quad + ground fruit model at the drop spots, shake animation, landing, Nook shelf, trees switching back).
  Not gated: Card B town visits.


### 2026-10-21: instant text, Treesanity shop/growth fixes, sapling death research, Plant vision (session of 10-20/21)

- Instant text: Settings > Gameplay `instant_text` (default off); `mMsg_Check_CancelOrder` TARGET_PC block: A or B fills
  the page via the vanilla cancel path (only 6 ROM messages had ABLE_CANCEL). Research [`research/text_speed.md`](../research/20261020_text-speed.md).
  User: works.
- Treesanity shop fruit: shelf showed "sold out" then couldn't be talked to. Fixed in `ac_shop_design.c` (three item
  lists lacked fruit: `aSD_ItemName2ReservePointName` -> sapling spot, `aSD_ReportGoodsSales` -> plant branch,
  `aSD_UnitNum2ItemNo`). User bought an apple: 2000 Bells (vanilla foreign-fruit price, kept).
- Normalized Time Travel: `pc_ap_timesanity_normalize` set all_grow_renew_time to midnight the day before -> 2 growth
  stages per jump after 6 AM. Now `pc_ap_timesanity_grow_before` (new time - 1 day - 1 s; same-hour version gave 0
  stages at exactly 6:00). Test `test_normalize_one_growth` (models mAGrw_get_pastDays). Not seen in game.
- Sapling death research ([`research/sapling_death.md`](../research/20261020_sapling-death.md), tool `tools/ground_map/ground_map.py`): ground plant level
  (PLANT0 kills even grown trees; ~44-47% of plantable squares; all house plots are 3x3 killing ground), neighbour
  checkerboard rule, 32-tree acre cap, vanilla bottom-row acre bug (fixed under BUGFIXES, port_bugs.md).
- Plant vision (user's name; code says planting marks): `pc_planting.c/.h`, `pc_planting_draw.c_inc`, draw types
  `bIT_DRAW_TYPE_PC_PLANT_DIES/_STUNTED` in all 4 bg_item variants, hook in `bg_item_common_classifyitemDataTable`
  (empty units) + `pc_planting_tick` forced rebuild. Textures `gen_plant_marks.py` (IA4, fill + half-intensity
  same-colour outline). Final look (user-tuned): pale red 255,118,118 / gold 185,148,50 (same luminance), 55%,
  200 ms fades, 5x5. Bug found by user: our material left geometry mode/prim for the next items (trees unlit/tinted);
  fixed by re-running `texture_z_light_fog_prim_bb_pal_opa` after the marks. Harness `tests/ui_shot/plant_run.py`
  (offline town, mashes through K.K.). Colour preview tool `tools/ap_logo/preview_plant_marks.py`.
- Also: `treesanity_short.yaml` test yaml (ignore/), ideas saved ([`research/sapling_death.md`](../research/20261020_sapling-death.md) follow-ups,
  [`research/goal_ideas.md`](../research/20261020_goal-ideas.md)), Linux build checked clean.
- Tests at wrapup: run.sh (all C + sync + apworld incl. AP general) pass, ap_config pass, ap_rig pass, real UT pass.
- User in-game (2026-10-21): Instant text OK (a single press doesn't run into the next prompt; only continuous mashing
  does), Plant vision tested on Linux too (works, looks right in the environments), time-travel growth fix OK.


### 2026-10-21: 0.5.2 release check + freeze

- Release v0.5.2 checked: tag = master 72b56c95, assets built after it, exe/Linux binary say 0.5.2, apworld = source
  (+ packaging version fields), asset file lists = 0.5.1 + `treesanity.py`.
- All suites pass on 72b56c95 (run.sh, ap_config, ap_rig, real UT). Froze `tests/compat/0.5.2` (expected/ diffs vs
  0.5.1 are only rerolled random values). CHANGELOG 0.5.2 no longer "in progress".
- Docs: finished 0.5.2 sections (Treesanity, Plant vision, Instant text) moved from plan.md to [`archive/v5_plan.md`](20261031_v5-compatibility-and-features.md);
  unseen Treesanity bits + Plant vision ideas kept under "Open from 0.5".


#### 2026-10-21: Treesanity shovel logic (0.5.2 apworld hotfix)

- Gap: non-town fruit tree checks only needed the fruit; with Tools in Pool, planting (digging) needs the shovel.
  `treesanity.rules` now also wants `SHOVEL` when `tools_in_pool`; `tools_in_pool.classify` makes the shovel
  progression with Treesanity. apworld only (no slot_data/client change).
- Mirrored in `tests/apworld/check_spheres.py` (rule + shovel classification); new yaml `yamls/treesanity_tools.yaml`.
  CHANGELOG: folded into the 0.5.2 Treesanity entry.
- User re-uploaded the 0.5.2 apworld as a hotfix; checked: release asset's treesanity.py / tools_in_pool.py = source.
- Tests at wrapup: run.sh (full incl. AP general), ap_config, ap_rig, real UT: all pass.


#### 2026-10-21: Flatpak groundwork (shelved, outer branch `flatpak`)

- Discussed AppImage (no gain: host 32-bit glibc/GL still needed) vs Flatpak (Compat.i386 + GL32 give 32-bit
  runtime) vs x86_64 (decomp assumes 32-bit pointers; expensive). Chose self-distributed Flatpak bundle.
- `--data-dir DIR` in `pc_main.c` (default unchanged); both builds warning-free; linroot run with read-only app
  dir + symlinked data dir OK, bad dir exits 1.
- `flatpak/` manifest/launcher/desktop/metainfo written, not built. Research + test steps: [`research/flatpak.md`](../research/20261021_flatpak.md);
  status in plan.md "Flatpak".


### 2026-10-22: b0.5.3 (bite sound, Instruments set, QoL settings move, apworld world.py stubs)

- apworld `world.py`: shared world attributes declared in the class (grouped per feature); every feature file has
  all hooks (stubs at the end), `FEATURES` + `in_order(...)` per-step orders (legacy orders kept so seeds don't
  change; real constraints named in a comment). `extra_bells`/`fruit_filler` `items(world, free)` renamed
  `filler_items`. Verified: `tests/apworld/snapshot.py` before/after identical (196 files). Step 2 (one order for
  everything) skipped: only saves ~20 lines, changes every seed.
- Instruments Furniture Set (`option_instruments = 11`, 15 pieces, no Jingle piano: Christmas list, not orderable;
  in random). `SLOT_DATA_VERSION` 4, `AP_FURNITURE_SET_MAX` 15. Sync check: every set piece in a priced shop list
  (ftr_list.c A/B/C/Event/Lottery). Random rolling Instruments broke frozen `goal_sets_catalog_max.yaml` (11 shop
  pieces leave the catalog pool): Catalogsanity now lowers the pool size to fit (warning) instead of OptionError
  (user rejected lowering the max to 550: same break, deterministic).
- Bite sound (Settings > Gameplay, off): nibble NA_SE_11A (touched_flag in `aUKI_set_spd_relations_in_water`), bite
  NA_SE_TUMBLE_WAVE (`aUKI_set_proc_bite`), positional at the bobber; decomp hooks under TARGET_PC. User heard 0x227
  first, then picked these; "it sounds good".
- QoL split (user): no cockroaches / no fishing trash / easier critters / hidden bug + item hints / short shop talk
  are global Settings > Gameplay (defaults as old yaml: on, short shop talk off). Removed from Settings > AP,
  ap_settings.ini (`t_compat_changed` in test_pc_ap_logic.c), DLL slot_data fields + parsing and apworld slot_data
  (`REMOVED_FIELDS` in test_compat_slotdata.cpp); yaml options kept in a collapsed "Deprecated" group, default off.
  No sidecar/slot_data bump needed for removals (rule written in reference.md "Versions"). Skip HRA talk stays per seed.
- Settings menu: `Item.help` one-line help for every Gameplay row (AP tab keeps its own); Plant vision shows On/Off;
  Shop upgrade default Singleplayer (new settings files only).
- world_version 0.5.3. Plan: 1.0 may break 0.5.x to drop the deprecated options.
- Corrections: I first said moving the QoL keys out of ap_settings.ini needed to wait (wrong: only a compat-test
  skip list); I said AP skips the vanilla voice option (wrong: only "who are you?" is skipped; Bebebese is in the
  start menu's settings, so no new setting).
- Research saved: [`research/fishing_bite_sound.md`](../research/20261021_fishing-bite-sound.md), [`research/instruments_set.md`](../research/20261022_instruments-set.md).
- Tests at wrapup: run.sh (all C + sync + apworld incl. AP general), ap_config, ap_rig, real UT: all pass.
- NOT seen in game: Instruments goal, catalog clamp, nibble/tumble sounds (bite sound seen with 0x227), moved QoL
  toggles + help lines (no screenshot), shop upgrade default.
- User in-game (2026-10-22): final nibble/bite sounds good; Gameplay help lines show fine.


### 2026-10-22: Mayflash adapter / combined controller input

- Player report: Mayflash GameCube adapter, Windows 11, PC mode, SDL sees it, no input in game.
- Research (code + web, [`research/mayflash_adapter.md`](../research/20261022_mayflash-adapter.md)): `pc_pad.c` opened only the first game controller; PC mode
  exposes 4 controllers (one per port, empty ones too; SDL 2.30.10 HIDAPI GameCube driver for 0079:1843/1846,
  DInput mapping for 0079:1844). Likely the game read an empty port or a virtual pad. Not reproduced.
- Decided (user): combine all controllers rather than a picker or last-pressed switching; stick drift accepted.
- Built `pc/src/pc_pad.c`: `s_pads[8]`, `pads_refresh()` each PADRead (close detached, open new by instance id),
  buttons ORed, each axis/trigger from the one pushed furthest (`axis_max`), rumble to all, `[PAD] opened/closed`
  printf (visible with --verbose). Changelog, plan, port_bugs.md (commit pending), CLAUDE.local.md updated.
- Verified: warning-free build; all suites pass (run.sh, ap_config, ap_rig, run_ut_real). NOT run with any
  controller; player confirmation pending.


### 2026-10-22: 0.5.3 release check + freeze

- User released 0.5.3 before merging to master: tag `v0.5.3` was on old master bb6e98bd. Spot-checked the release
  files (downloaded from GitHub): apworld identical to master 1e448901 (only the build's rewritten
  `archipelago.json` differs), both binaries include the 0.5.3 code, zip file list same as 0.5.2. User force-moved the tag
  to 1e448901 (the release followed the tag, files kept); checked via the GitHub API.
- Froze `tests/compat/0.5.3` at 1e448901 (ignore b7ff0d6). All suites pass at 1e448901: run.sh (incl. AP general,
  compat 0.5.0-0.5.3), ap_config, ap_rig, run_ut_real.
- plan.md: 0.5.3 sections (Instruments, bite sound, Mayflash) moved to [`archive/v5_plan.md`](20261031_v5-compatibility-and-features.md); unseen items stay.


### 2026-10-24: plan ideas, fog probe + logs/, g_pc_debug struct, 0.5.4 small fixes, storage research

- Plan entries added (user ideas, nothing built): Nook sparkle visibility, easier town gen, villagers don't wander far
  QoL (vanilla walkers: wishing well / another villager's acre / random empty acre incl. track + beach rows,
  `m_npc_walk.c`; no port bug found in schedule/walk code), quick Apply, shorter Christmas tree season, bright
  flash on camera moves, pause menu Storage (eventually). Coconut palm growth confirmed by user -> dropped from plan.
- Christmas trees: vanilla `mSP_SetSeasonFTR` replaces the first 2 furniture slots Dec 1-24 (Cranny/Nook 'n' Go: no
  other furniture). Now Dec 18-24 (`#ifdef TARGET_PC`, `src/game/m_shop.c`); New Year items Dec 26-31 untouched.
- Nook sparkle (`aSG_pc_catalog_hints`, `ac_shop_goods.c`): start 55-70 above the good (was 25-40, started inside
  tall items like the stove); wallpaper/carpets keep 25-40 (user likes them; `ITEM_IS_CARPET/WALL`).
- Settings: Back with unapplied changes -> Apply (default) / Discard / Keep editing (`BACK_CHOICE_*`,
  `pc_menu_draw_three_choice` in `pc_menu_util.c`). Seen in the Wine harness via the title's Settings (prompt,
  cycling, Apply writes settings.ini). Harness keys: WASD = menus (short presses), Shift = B (tooling.md).
- Fog flash: projection changes do re-dirty emu64 fog (`emu64.c:4556`; my first "stale fog" guess was wrong). Probe
  `pc_gx_fog_probe` (`pc_gx.c`): REVERSED lines (start >= end / non-finite: shader draws no fog) + scene fog per
  frame when it changes, `logs/fog_probe.txt`. Waiting on a user log. Title screen run: 1 scene line, no REVERSED.
- `--debug` files moved to `logs/` (made at startup); crash reports stay next to the exe. Then all debug state into
  one global `PcDebug g_pc_debug` (`pc/include/pc_debug.h`, `pc/src/pc_debug.c`: `enabled`, `actor_probe`, actor /
  butterfly / fog probe structs, `pc_debug_open`); `g_pc_actor_probe` gone; flag users in m_actor.c, sys_matrix.c,
  emu64.c, ac_ins_chou.c (TARGET_PC only). Wine run: logs/ written by all probes.
- Furniture in wardrobes ([`research/furniture_in_storage.md`](../research/20261024_furniture-in-storage.md)): gate is `mSM_check_item_for_furniture`; storage slot 0
  shares the table-top layer. Correction during the session: option A (slots 2-3) is NOT vanilla-safe either:
  vanilla compacts storage on open/take-out, so furniture reaches slot 0 -> spawned on the wardrobe + stored (dupe)
  and multi-unit RSV_FE1F writes can erase neighbouring table-top / slot-0 items (code reading only). User: saves
  breaking in vanilla/upstream = breaking -> shelved for a sidecar-based pause menu Storage (plan).
- 0.5.4: `world_version` bumped; changelog 0.5.4 section = commits after the v0.5.3 tag (1e448901): cf198d85,
  01fd57ee, 801f10e4 (I had wrongly listed them under 0.5.3).
- Tests at wrapup: run.sh (all C + sync + apworld incl. AP general), ap_config, ap_rig, run_ut_real: all pass.
- NOT seen in game: Christmas tree dates, raised sparkle, Settings prompt from the pause menu, fog probe on a camera
  move (play scenes aren't reached in the sandbox).


### 2026-10-24 (later): sync checker, UBSan fixes, help facts, dusk flash, Global Storage, Integer scale, menu repeat, frozen-clock timer

- `check_apworld_sync.py`: Progressive House, loan base + stride, month/slot bases, AP_LOAN_NUM, year range, choice
  values (bug/fish/fossil availability, critter/fossil odds), and every `read_int`/`read_bool` key in
  `ap_slotdata.cpp`: apworld range inside C's range, missing-key default = option default unless in `DEFAULT_DIFFS`.
  Found `shops_always_open` missing-key default 1 vs apworld 0 (since 0.5.1): user -> client now 0.
- UBSan (research/flyby_rain/index.md "Root causes"): fixed pc_m_card 32-aligned blocks (over-allocate + round),
  ARStartDMA length 0, emu64 u64 punning (TARGET_PC memcmp/memcpy), m_actor banks[-1] (BUGFIXES guards),
  m_player item_animation_idx (TARGET_PC). m_event 0xFF address left (harmless, 12 sites). Rerun from a fresh
  `ignore/linroot/src_ub2` copy: only m_event left. port_bugs.md entry.
- Help tab facts: research/help_tab_facts.md (spawn rules with refs). Found: Timesanity froze the 10-minute shell refill.
- Dusk bright flash: fog probe extended to per-frame lines (projection, fog, draws with/without fog, object depth,
  camera). User log: every 3D draw fog-off during the flash. Cause: upstream PC_ENHANCEMENTS block in `mEnv_SetFog`
  (53b56a43) turned fog off whenever `camera.focus_distance != 620`; now tests the C-stick indices. User-tested: fixed.
- Global Storage (option, default off): apworld `GlobalStorage` (Game Options), slot_data `global_storage`
  (slot_data_version 5 + upgrade step), offline json key; `pc_ap_storage.{h,c}` module (200/player, sidecar
  `[storage] player<N>`, sidecar version 3, PCAP_MAXFILE 16 KB), gate = Date & Time gate minus outdoors
  (`pc_ap_storage_open_allowed`), pause page `pc_ap_storage_menu.{h,c}`. Harness `tests/ui_shot/storage_run.py`
  (offline, two runs): take/scroll/put seen. NOT seen: indoors (harness couldn't walk), save/reload, presents, 2nd player.
- Integer render scale (-2): largest multiple of 480 lines that fits, window wide, presented 1:1 centred on black
  (`pc_render_target.c`); Wine-checked.
- Menu repeat: `pc_menu_repeat.{h,c}` (+test), hidden settings.ini `menu_repeat_delay`/`menu_repeat_rate`
  (400/70); pause menu tracks held directions from events (pc_main now forwards KEYUP/CONTROLLERBUTTONUP while
  paused: without it a held direction got stuck); title menu + Settings use pad 0's state. Harness-checked both.
- Frozen-clock timer: `pc_ap_clock_day_seconds/_day/_minute` (frozen hour + play frames); hooks: shells
  (`mFI_CheckSetShell`), balloons (`m_fuusen.c`, also broken under Timesanity), train (`m_train_control.c`, user
  wanted it as a cosmetic; train_day follows the virtual day). Unit-tested only (offline forces Timesanity off).
- Answered: no slingshot in GC AC; balloons snag on plain / picked fruit trees, shake to get the present.
- Tests at wrapup: run.sh full (C + sync + apworld incl. AP general), ap_config, ap_rig, run_ut_real: all pass.


#### 2026-10-24 (evening): Integer scale 4:3, F12 screenshots

- Integer render scale now keeps the game's 4:3 (user: purists use it): n = min(win_h/480, win_w/640), target
  n*640 x n*480, bars on all sides (`pc_render_target_size`); under 640x480 either way = Auto. Tests updated
  (tall window, narrower than 640); settings.ini comment updated.
- F12 screenshot (`pc_screenshot.c/.h`, PC_SOURCES): request flag, `pc_screenshot_frame` in
  `pc_render_target_present` reads the resolved target (GL_RGB, pack 1; window fb when no target), detached
  SDL thread writes PNG via vendored `stb_image_write.h` v1.16 (same stb commit), SDL atomic state, one at a time;
  main thread toasts "Screenshot saved/failed\n<red relative path>" (`screenshots/shot_<date>_<time>[_N].png`;
  relative path = fixed length, no overflow; span text clips anyway). stb licence copy moved to the all-platform
  block. Port malloc is CRT (thread-safe); only operator new is JKRHeap. Only other exe thread: audio producer.
- Discussed: small plan items (raffle tickets, storage paging, options layout, letter wording, starting critter
  items), none for 0.5.4; goals: Gyroids / K.K. songs look small (catalog bits), Orchard needs a logic decision;
  user thinking about it. Unchecked: whether Catalogsanity's picker blocks gyroids.
- NOT verified: neither feature run in game (build warning-free); glReadPixels cost at 6x not measured.
- Tests at wrapup: run.sh full, ap_config, ap_rig, run_ut_real: all pass.
- User-tested F12 screenshot: works, red path, no hitch (fast PC).


### 2026-10-24/25: outdoor furniture (Place / models / pickup / grab / switch)

- Feature: item-menu "Place" in the own town draws the furniture model instead of a leaf. Module `pc/src/pc_outdoor_ftr.c`
  (+ `.h`, `pc_outdoor_ftr_allow.c`, test `tests/test_pc_outdoor_ftr.c`, 117 checks), sidecar `[outdoor_ftr]
  pieces=ux:uz:rot:item[:sw]` in ap_state.ini (section new on 0.5.4, sidecar version already bumped on the branch).
  Decisions: save FG keeps the plain item (vanilla = leaf); 1x2/2x2 extra units hold ITM_PAPER00 placeholders (fail
  safe in vanilla; RSV_FE1F rejected); rotation in the sidecar, not item low bits (vanilla pocket risk); own town only;
  no setting (Place = opt-in); kill switch define `PC_OUTDOOR_FTR` gates every decomp hook.
- Decomp hooks (TARGET_PC + PC_OUTDOOR_FTR): m_tag_ovl.c (tag types + "Place" proc), bg_item_common.c_inc (no
  leaf/paper under a model, draw, update in common_move, silent landing of a placed leaf), m_collision_bg_column.c_inc
  (column per unit), m_player_common.c_inc (pickup redirect to the anchor on all 3 probes, picked_up hook in
  putin_item, A grab), m_player_main_wait/walk/hold.c_inc (grab; fromHold outdoor judge), ac_my_room.c (aMR_pc_*
  draw / actor runner, un-gated), ac_my_room_move.c_inc (aMR_GetPlayerLookAtUnit, aMR_GetDustAngle not static on PC).
  Port: pc_ap_logic.c load/save + `pc_ap_before_save` (prune) called from pc_m_card.c before the .gci copy.
- Stages, all Wine-harness checked (`tests/ui_shot/ftr_run.py` modes): 1x1 -> 1x2/2x2 with placeholders -> skeleton
  pieces (24-slot FTR_ACTOR pool) -> pop/shrink (aMR_FtrBirth/Bye math, dust, sounds) -> unique-code runner +
  114-piece allow-list (10 grid batches, no crash) -> design cleanup (update hook, explicit prune) -> silent leaf
  landing + NA_SE_CLEAN_UP_FTR -> A switch (sidecar 5th field) -> room-style hold (tap < 14 frames = switch; judge with
  the room's state codes for later push/pull) from standing/walking, nothing in hand.
- Corrections: town rating only counts the 3 trash items (no rating hook needed, earlier claim wrong); the first
  prune ran after the .gci was written (fixed by pc_ap_before_save); grid harness bugs were mine (global frame
  counter), not scene loading.
- NOT verified: any sound; daytime look; cliffs/rivers/acre borders; villagers vs 2x2; vanilla load; villager talk +
  grab at once; yaz_mario_flower / kon_cracker look vs indoors. Open items in plan.md "Outdoor furniture".
- Tests at wrapup: run.sh full, ap_config, ap_rig, run_ut_real: all pass. Both builds warning-free.


### 2026-10-25: totem pole sparkle, catalog collect sync, churning dirt clods

- Shop sparkle hidden by tall furniture: one-off vertex scan of all furniture models (temp patches in ac_my_room.c,
  c_keyframe.c skeleton hook + longjmp, pc_main.c env var; all reverted by hand) flagged ~180 tall models, but the
  user found only the totem poles hide sparkles in game. `pc_ap_qol_sparkle_wide` (FTR_SUM_TOTEMP01-04) ->
  `aSG_pc_catalog_hints` spawns on a ring radius 7.5-18 (tried +-40 too wide, +-11.25 barely, +-15 nearly).
  Research: [`research/shop_sparkle_hidden_ftr.md`](../research/20261025_shop-sparkle-hidden-ftr.md). User-tested with a throwaway hack (random shop slots -> poles,
  in aSD_GetGoodsInfo; removed). My early "B: scale up the sparkle" proposal misread the request (sparkles are
  single particles spawned once a period; the user wanted wider spawn spread).
- Catalogsanity collect sync: other players' collects/releases checked our Catalog locations but catalog bits
  stayed unset. DLL `ap_checked_generation()` (+1 in apclientpp's location-checked handler: connect + RoomUpdate);
  exe `pc_ap_catalogsanity_sync` (from pc_ap_tick) runs when the counter or `now_private` changes, or after
  pc_ap_load (clears synced_player): one `ap_locations_checked` batch, `mPr_SetItemCollectBit` for checked pool
  items missing from the catalog (any pool). Measured: set copy (5000) + 1100 lookups ~0.18 ms under Wine.
  Chosen for this case (user: DLL usage is per case, no general rule): counter triggers, state decides. Verified: unit test
  `test_catalog_sync`, ap_rig checks (counter up on connect, changes on the goal release). NOT seen in game.
- test_pc_ap_qol hadn't built since the totem pole change (missing mRmTp_FtrItemNo2FtrIdx stub): fixed + test.
- Churning dirt clods: `pc_ap_qol_churn_clod` (one half-size DIG_MUD, radius 0-10, random direction, arg1 3-7)
  every PC_AP_QOL_CHURN_PERIOD (20) frames from aIKR_pc_hint / aIDG_pc_hint (pill bug: +z half). DIG_MUD is the
  only clod effect; arg1 0-2 fast spray (~90 units out) and radius 8-20 looked too far, dropped. User-tested.
  Smaller clods idea saved in [`research/hidden_critter_hints.md`](../research/20261015_hidden-critter-hints.md).
- Tests at wrapup: run.sh full (incl. apworld + AP general 206 tests), ap_config, ap_rig, run_ut_real: all pass.
  Windows build warning-free (Linux build not run this session).


#### 2026-10-25 (later): storage order, runtime timer, Less Mail, outdoor furniture moving + sitting, storage modes

- Global Storage: newest first (put inserts at 0, page jumps to the top); tried newest last + jump to bottom, user
  preferred the first. Storage above Save in the pause list. Option is now a Choice off / indoors_only (default) /
  anywhere (0/1/2; missing key = off; no slot_data_version bump, v5 unreleased); gate split into
  `pc_ap_own_town_menu_allowed` (shared with Date & Time). User-tested indoors only.
- Pause "Runtime h:mm:ss" above the version (`pc_ap_session_seconds`, SDL_GetTicks since the first play frame; wall
  clock, not play_frames which depends on the frame rate). Test stubs added (my change had broken two test builds).
- Christmas trees Dec 18-24 only under Timesanity (else vanilla Dec 1-24), `mSP_SetSeasonFTR`.
- Less Mail (Settings > Gameplay, off): Mom without present, HRA hints, Nook rare ad + new-store leaflet, foreign
  villager letter, then event leaflets (sale day + Crazy Redd, at `mPO_delivery_one_address_event_leaflet`). Research
  [`research/less_mail.md`](../research/20261025_less-mail.md). Not seen in game.
- Outdoor furniture: collision from Place on (`pc_outdoor_ftr_blocks`: anchor RSV_NO while landing) + Place skips
  villager units (37); Nook renovation hook (`pc_outdoor_ftr_ground_cleared` in aSL_GroundClean: placeholders no
  longer reach the Lost & Found, no invisible blockers). Moving: grab snap (aMR_SetNicePos), turn (lever around the
  held end, ellipse ease-out), push / pull (furniture_push / _pull keys at the room's speed 0.5; I first used 1.0 from
  the research and it slid twice as fast), pull's piece doesn't block while sliding, walkable unit behind; decomp:
  hold switch 2/3/4/5/9/10, rotate-state exit branch, grab call. Rig re-made inside the move (one-frame flicker fix).
  Sitting (`pc_outdoor_ftr_sit_check`, no decomp change; vanilla sit/stand sounds via the furniture number). Cleanup
  pass. Harness modes ftr_run.py --turn/--push/--pull/--sit. User-tested: turn/push/pull (1x2 + 2x2), sofa, toilet.
- Corrections: I claimed the floor sound was muted outdoors (sou_scene_mode is 1 there, it plays); I claimed a
  renovated-over anchor would be pruned on save (prune skips RSV_NO).
- Unverified: stools, villagers vs 2x2, vanilla load of placed pieces, Less Mail over days, storage full / anywhere /
  off, presents/turnips refused, Timesanity balloons/train, catalog collect sync.
- Tests at wrapup: run.sh (all), ap_config, ap_rig, run_ut_real: all pass.


#### 2026-10-25: 0.5.4 release

- Froze 0.5.4 compat fixtures at outer 163781cf (`tests/compat/freeze.sh 0.5.4`); clean full build warning-free.
- User tagged v0.5.4 on 163781cf (= origin/master); reviewed the GitHub release notes against CHANGELOG + code:
  flagged the Christmas line (only the two trees moved to Dec 18-24), runtime box is pause-only, sparkle is
  higher/wider not larger; Start = cancel path, so the Apply prompt on B/Start is right.
- Tests at freeze and wrapup: run.sh (all), ap_config, ap_rig, run_ut_real: all pass.


### 2026-10-31: 0.5.5 tools logic fix + Map divination

- Logic fix (reported spoiler: Morning-only start, no Shops Always Open, no Tools in Pool, logic expected bug
  catching): `tools_in_pool.tool_rule(world, tool)` = item with Tools in Pool, else none for the Starting Tool, else
  `timesanity.shop_open_rule`. Used for all museum find/donate (+ mole cricket / pill bug shovel) and Treesanity
  planting; Fossil Loans left alone (loans already need the shop). world.py no-start-checks message updated.
  `archipelago.json` world_version 0.5.5 (logic only: no slot_data_version bump). Tests: check_spheres model
  `has_tool`, yaml `tools_off_morning`, NO_START_CHECKS "morning, shops closed, nook's tools" (availability All;
  shown to fail on the old rule via in-process monkeypatch; first version raised the check-count error instead).
- Map divination (Settings > Gameplay `map_divination`, default on): `pc/src/pc_map_divination.c` + 2 hooks in
  `m_map_ovl.c` (bubble segment in `mMP_set_win_dl`, text after `mMP_set_label_dl`). Smile (CHAR_SYMBOL_SMILE) after
  residents at home, "Dig Spots: N" (ITM_FOSSIL in Save fg), "Walking:" wrapped at 0.6 scale, later rows indented
  6 px. Bubble = waku5 sliced at its lobe valleys (texture rows 45/83), middle lobe repeated/stretched, 0 lobes =
  caps joined + stretched. User rejected a flat rounded box (wanted the game's speech bubble), chose marking residents
  over a "Home:" list, named the setting.
- Villager position research (subagent, code-verified): npclist position is the only acre record; live actor for
  spawned villagers; acre from world coords (mFI_Wpos2BlockNum fails indoors); off-screen IN_HOUSE/SLEEP schedule
  counts as home. Details [`research/map_divination.md`](../research/20261031_map-divination.md).
- Mistakes fixed during the session: mFont_GetStringWidth cut=FALSE is fixed-width (needed TRUE); smile used the
  padded name width; three wrong expectations in my first unit test.
- Verified: harness shots (map_run.py, fake + real data; real dig spots + smiles). NOT verified: real walking
  villagers on the map, indoor map.
- Tests at wrapup: run.sh (all), ap_config, ap_rig, run_ut_real: all pass.


#### 2026-10-31: Window size setting, map bubble fixes, 0.5.5 freeze

- Window size (Settings > Video, under Display): `pc/src/pc_window_size.{c,h}` (size list, `pc_window_size_step`
  wraps + skips sizes over the usable desktop minus window borders, `_max`, `_set` = restore + resize + centre),
  menu row in `pc_settings_menu.c` (`s_window_size_touched`: shows the live size until changed; grayed / inert unless
  pending Display = Windowed; applied after `pc_settings_apply`). "Custom 1000x700" ran off the value column in the
  harness -> plain "< 1000x700 >"; `pc_window_size_listed` then removed. Test `test_pc_window_size.c` (SDL stubs,
  SDL_MAIN_HANDLED). Harness `tests/ui_shot/winsize_run.py`. User-tested ("seems to work"). Video tab now scrolls
  (9 rows, 7 shown): user fine with it.
- Storage held repeat was already done (plan note stale); page up/down shelved (GC pads report L/R as trigger axes).
- Map bubble came loose from the tail (user screenshot): the tail is a fixed model (`kan_win_sakiT_model`), so the
  top cap must keep its vanilla size. First fix stretched the bottom cap instead -> its side curves rose into the
  text (old vs new compared by a temp revert). Final: both caps fixed, ceil(lobes) squeezed to fit, min half lobe
  (fewer = side points), never smaller than the caps, vertex y rounded. User's "1 px shift" = vanilla bubbles
  (acres with nothing extra) differ per size; measured with outline masks (`map_sheet.py outline`): all ours identical.
  User: leave vanilla ones.
- Dig Spots (user: gyroids missing): now deposit bit + an item (fossils, gyroids, player-buried), was ITM_FOSSIL
  anywhere incl. unburied. No hole check (collision not loaded indoors). User-tested: counts match cracks on many
  acres; walkers, smile, indoor map, toggle seen OK.
- Tools logic review (user asked): correct; shovel bugs need net AND shovel (mole cricket dug out then netted,
  ac_ins_kera.c). Open: vanilla Cranny tool lockout (net 3k / rod 8k sales) vs "Nook open" logic (plan.md 0.5.5).
- 0.5.5 frozen at outer 280729f8 (ids / options / sidecars identical to 0.5.4, +tools_off_morning yaml). User asked
  if freezing piles up: ~1 MB + ~1 s per release, kept.
- Tests at freeze and again at wrapup (280729f8): run.sh (39 unit files, AP general 206 OK, all yamls, compat 0.5.0-0.5.5), ap_config, ap_rig, run_ut_real: all pass.


## Sources

- `docs/CHANGELOG.md` for the player-facing release notes.

- `records/research/` for the detailed game/AP research behind these changes.


---
_Compiled from the legacy notes repository during the 2026-12-11 migration. Session text preserved; links adapted._

## Historical player-facing notes

_Migrated verbatim from the legacy `CHANGELOG_0.5.0.md`; kept here because it is an alternative, player-ordered view of this release._

# 0.5.0

Compatibility: 0.5.0 is the last breaking version. Yamls, seeds and saves from 0.5.0 on keep working with later
versions. 0.4.0 yamls need the changes marked **Breaking**.

## New features

- New goals Furniture Set and Chess Set (off by default; option Furniture Set in Goals, random by default, picks
  one of 11 ten-piece series: Exotic, Lovely, Classic, Ranch, Cabana, Blue, Modern, Regal, Green, Cabin, Kiddie).
  Furniture Set: every piece of the series somewhere in your house. Chess Set: a full board's pieces (8 pawns,
  2 rooks/knights/bishops, queen, king per colour). Each piece (one per kind for chess) is an item, mailed to you
  ("<player> sent you some furniture!"); before it arrives no shop, Redd, raffle, Wisp, villager, password or prize
  gives it. Their pieces leave the Catalogsanity pool (Catalog Pools x Size max drops to match). Both need the
  basement (2nd Progressive House with Loansanity) and an open-shop slot in logic (to re-order lost pieces).
- New AP pages "Furniture Set" and "Chess Set" (only with their goal): every piece, gray until received, white +
  star once received, gold + key once in your house (live, also while inside). Chess shows "in house / needed" per
  piece. The status line says when every piece is in (and asks for the basement if it's missing).
- **Breaking:** New option Favorsanity (on by default) in a new "Favorsanity" group with Favor Pools and Favors per
  Pool, above Loansanity. Favor Pools now starts at 1: use `favorsanity: false` instead of `favor_pools: 0`.
- New option Extra Bells (Matters of Money, x10,000 Bells, 0-100, default 6): real Bells on top of the Bell
  Credits, as 10,000 and 30,000 Bell bags (10,000 three times as likely), mailed to you with
  "<player> sent you some Bells!". They take filler slots before the Bell Credits; with too few slots you get as
  close as fits and no credits.
- New option Fossil Loans (Loansanity group, on by default): the loans after the first (Medium, Basement, Large,
  Upper) and the Statue goal also expect the shovel (with Tools in Pool) and one dinosaur fossil item (with
  Progressive fossils; Single Fossils doesn't count), so you can dig fossils to sell. Off = as before.
- New QoL option Shop Never Sells Out (off by default, also in Settings > AP as "Never sells out"): things you buy
  in Nook's shop stay on the shelf. Grab bags still sell out. A mannequin you tried clothes on gets its outfit back
  after the buy.
- New Settings > Video > Render scale (Auto by default; 1x-6x; Window): the game draws at a whole multiple of
  480 lines and is scaled down to the window. 2D elements (text boxes, menus) now have even pixel sizes and no
  single-pixel holes, also with texture filtering off; 3D gets supersampled. Window is the old behaviour (drawn
  at the window size).

## Bugfixes

- Fix (Timesanity): Nook's store never renovated (no leaflet, no closing) while the clock was frozen in the Morning
  slot or at 9:00. The renovation is now scheduled whatever the hour.
- Logic fix: with Tools in Pool, the Mole Cricket and Pill Bug also need the shovel (the shovel is progression
  whenever bug checks exist).
- Fix: butterflies (any kind, purple ones on top of their tree) could get stuck circling one spot forever.
- Offline json: a value out of range (or of the wrong type) now falls back to that option's default with a log
  line, instead of wrapping to another value (`house: 5` was the top-right house) or going through unchecked.
  `true` / `false` work for on/off options.
- Fix: in rain, splashes on the ground could be drawn as another model for a frame (Linux: Nook's fruit stands
  flying across the title screen).

## Tweaks

- **Breaking:** Shellsanity is now a toggle (on by default) in its own group under Favorsanity, with the checks per
  month in the new Beach Checks per Month (1-20, default 3; yaml `shellsanity: 5` -> `beach_checks_per_month: 5`,
  `shellsanity: 0` -> `shellsanity: false`).
- **Breaking:** Filler Bells Percent is now Loan Credit Percent (yaml `filler_bells_percent` ->
  `loan_credit_percent`).
- **Breaking:** Museum names now use the game's spelling (lowercase but proper nouns), like every other game item:
  "Museum: tricera skull", "Catch bass", "Donate T-rex tail", "Dig up amber" (were "Museum: Tricera Skull", "Catch
  Bass", ...). Yamls naming them (start inventory, local items, excluded locations, ...) need the new spelling.
- **Breaking:** Item names: the school desk, bus stop and spring medal you can actually get now have the plain
  names ("Catalog: school desk", was "Catalog: school desk (0x3208)"); the game's unobtainable copies are "school
  desk (unused)", "bus stop (unused)", "spring medal (unused)", "fall medal (unused)" and "scary painting (unused)".
- **Breaking:** Item names: no more id numbers in names ("axe (0x223d)" etc.): worn axe 1-7, design umbrella 1-8,
  golden net/axe/shovel/rod present, exercise card (1 stamp)-(12 stamps), spirit x2-x5, organizer (diary), NES grab
  bag, Legend of Zelda (Disk System). The bass instrument is "bass (instrument)" (was "bass (furniture)"), the bass
  fish model "bass (furniture)" like the other fish models.
- Critter Odds / Fossil Odds Dynamic: wanted bugs, fish and fossils are 6 times as likely (was 4). Normalized and
  Dynamic: in the river's lake acre the lake-only fish (giant catfish, brook trout) get 3/4 of the spawns, at the
  waterfall the large char does (they were competing with every river fish there).
- Critter Odds Normalized / Dynamic: an acre without a bug now spawns one at least half the time (vanilla winter
  17%, spring nights about 20%, November 15-22%); busier times unchanged.
- Museumsanity without the Museum goal: no museum donation items in the pool any more (more filler instead), and
  the museum works as in vanilla: your donations fill it, Blathers takes anything not on display yet, and each
  donation still sends its donate check (also for things donated while disconnected or by another player in town).
  With the Museum goal nothing changes.
- Loansanity: with a loan paid off but the next Progressive House not here yet, Nook greets you with "I'm still
  waiting on the building permit" instead of his plain greeting (sale days keep the sale greeting).
- Settings > AP can be used from the title screen as soon as the slot connects (or the offline json loads), not
  only after Start. Until then the AP tab is shown grayed out instead of hidden.
- First run creates `ap_config.ini` next to the game. A missing, unfilled or broken config (or offline json) no
  longer stops the game with an error box: the title screen status says what to fix (`EDIT ap_config.ini: fill in
  host and slotname`, `... offline: file not found`, ...). Spaces around `=` now work (`host = ...`).
- Versions: a seed made for a newer client is refused with "Seed needs a newer client" (update the game), and a
  save written by a newer version stops the game with a message before it's touched. Older seeds, yamls and saves
  keep working from here on.
- Pause menu: Catalog, Bugs, Fish and Shells moved into a new "AP" page, right under Resume (greyed until a save
  is loaded), with a Back entry at its bottom.
- Settings > Video: no more Resolution row (and no "Keep this resolution?" prompt). Fullscreen always uses the
  desktop resolution, Borderless fills the screen, and in Windowed the game remembers the size you drag the window
  to (`window_width` / `window_height` in `settings.ini`, default 640x480). Render scale is the quality setting.
- MSAA is off by default (Auto already smooths edges) and now applies right away, no restart. An existing
  `settings.ini` keeps its value.
- New installs: Borderless acres is off and Mr. Resetti is disabled by default (Settings > Gameplay; an existing
  settings.ini keeps its values). Settings > AP: "Easier catching" is now "Easier critters".
- Tool letters break the line after the sender's name ("<player>\nsent your fishing rod!"), like the Bells and
  furniture letters.
- Options page: new "Goal" group with Goal, Museum Goal Percent and Catalog Goal Percent (moved out of the
  Museumsanity / Catalogsanity groups; yaml keys unchanged).
- Options page: new "Matters of Money" group (loan amounts, Loan Credit Percent; they apply without Loansanity
  too), above Loansanity.
- Clearer generation error when no check is doable at the start (names Availability All / Starting Tool for
  museum checks, Shops Always Open for a Morning start).
- Offline: the json's readme and the setup guide say which options are only read on a save's first load (the
  Settings > AP ones) and which always follow the file.
- Docs: README settings and command line brought up to date (Render scale, no Resolution, debug-only
  `--time` / `--date`), offline mode links the setup guide; game info covers Fossil Loans, the AP pause page,
  Hidden Item Hints, the Extra Bells default (60,000) and a new "Updating" section.
- Example yamls moved to `docs/example_yamls/` (linked from the game info page) and checked by the tests.
- Menu backgrounds and screen transitions grab the screen on the GPU (no CPU readback stall).
