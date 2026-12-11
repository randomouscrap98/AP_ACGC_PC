# AP framework notes (fill rules, other apworlds, protocol ideas)

Split out of the old `apworld.md` (2026-10-08). **Line numbers** (`file.c:123`) refer to the main repo at
commit **`9920d6f`** unless a section says otherwise; re-check against current code before relying on them.
Reference AP source: `ignore/Archipelago` (tag 0.6.7).

## Q1: Can the game have more items than checks?

Yes, in two different senses.

**Item types registered vs. checks.** `item_name_to_id` (the datapackage) can be much larger
than the location count. Only the per-seed *item pool* (what `create_items` puts in
`multiworld.itempool`) has to fit the locations. So we can register every AC item and pick a
subset per seed (by options, by random, by what the locations allow).

**Pool size vs. checks (per seed).** Fill is multiworld-wide (`Fill.py` `distribute_items_restrictive`):
- Too many *progression* items for the reachable locations: `FillError` "Not enough locations for
  progression items" (`Fill.py:610`), unless the host's panic method is `start_inventory`, which
  moves them to start inventory and adds filler instead (`Fill.py:~595`).
- Too many *non-progression* items: only a warning "Unable to place all items" (`Fill.py:666`),
  the extras are silently dropped. Per-player counts are only logged (`Fill.py:650-660`), so our
  extras can also land in another player's spare locations.
- Too few items (more locations than items): hard `FillError` "Unable to fill all locations".

Convention: a world creates exactly one item per location it adds, padding with filler
(`create_filler` / `get_filler_item_name`). Other ways to give "more items than checks":
- Start inventory (`multiworld.push_precollected`, or the player's `start_inventory` option): not placed, no location used.
- Trim the pool in `create_items` to the location count (drop lowest-value items first).
- Event items (locked, `code=None`) are free but don't reach the client as items; they're logic-only.

**Too many progression items: options.** Only items that logic rules actually check need the
progression classification; everything else can be `useful` or `filler`, which don't have this
problem. If progression still outnumbers checks: add checks, precollect some (start inventory),
or bundle several into one item (e.g. "Progressive X"). Other players' free locations count too
(fill is global), but a solo seed would fail, so don't rely on that.

**Overflow into other players' checks.** Mechanically it can work: progression is placed first,
anywhere reachable in the multiworld, and each of our extra items then pushes out one other
player's filler (dropped with a warning). Solo seeds or seeds with little filler fail. AP's own test
`test_item_count_equal_locations` (`test/general/test_items.py:73`) says items MUST equal
locations (solo, default options), so it's against convention and would not be accepted into
core AP. Fine for a private apworld, but fragile.

### Reference: Melee apworld lottery (random-source checks)

Read from `melee.apworld` 2.0.1 (PinkSwitch, unzipped in scratchpad only).
- **One location per specific trophy** ("Base Trophy Pool - Andross (64)", 137 lottery locations), not "N pulls".
  The client reads the save's trophy table and sends trophy X when its obtained bit (0x80) is set
  (`Client.py:ssbm_check_locations`), so it doesn't matter whether X came from the lottery or a 1-P pickup.
- **Pool tiers are regions:** Lottery Base (84), Adventure/Classic Clear (23), 200 Vs. Matches (16), Secret
  Characters (10), 250 Trophies (4). Option `lottery_pool_mode`: vanilla requirements (have Adventure+Classic,
  all secret characters, ...) or "Progressive Lottery Pool" x4 / one named upgrade item per tier; the client
  writes the unlocked tiers into game memory. Logic: `Lottery Base -> tier` exits with `Has(...)` rules
  (`Regions.py:80`).
- **Randomness is not modelled in logic:** every trophy in an unlocked tier counts as reachable; no exclusions
  found (`grep EXCLUDED` empty). Their mitigation is a client command `/rig <trophy>`: in the lottery menu,
  pay 30 coins and the next pull is that trophy (writes `TROPHY_RIG_ADDRESS`), limited to the current pool.
- **For us:** per-identity locations + "rig" works when the random source has a fixed set (e.g. specific items).
  Favors aren't like that (repeatable, random rewards), so count locations in order (above) fit better; the
  rig idea maps to letting the player pick/force the next favor kind.

### Required vs extra MacGuffins (Melee reference)

- Melee options `trophies_required` (default 100) + `extra_trophies`; all trophies in the pool are
  `progression_skip_balancing` (`Items.py:61`), goal = `HasGroupUnique("Trophies", N)`-style count.
- The world sizes its own pool: if trophies > locations - required items, it removes random extras first, then
  lowers `trophies_required`, with a warning (`generator_main.py:31-44`). Filler only pads what's left
  (`:109`). AP never decides "if there's room"; dropping by AP is only a fill-overflow fallback.
- For us: museum goal % -> required count; extras = the rest. In `create_items`: required + other progression
  first, then extras up to the free room, then filler. Extras as `progression_skip_balancing` (like Melee, any N
  of them satisfy the goal, more flexible) or `useful` (logic only guarantees the required ones; which ones are
  "extra" is arbitrary). `skip_balancing` keeps progression balancing from pulling 80+ MacGuffins early.

## Later: Ring Link (user, 2026-10-05; low priority, not v2)

Someone asked whether Ring Link is possible: https://archipelago.miraheze.org/wiki/Ring_Link
Planned to look at; nothing researched yet. From memory (check against the wiki): a Bounced packet with the
`RingLink` tag carrying a ring count delta, shared between every linked game, like DeathLink. In AC the obvious
match is Bells (wallet). To look at: protocol details and conversion rate, where to apply/take Bells safely
(`pc_ap_in_game`, as Bell Credits do), what happens when the wallet is full or empty, and whether it should be
a yaml option or a client setting.

---
_Migrated from the legacy notes repository (research/ap_framework.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
