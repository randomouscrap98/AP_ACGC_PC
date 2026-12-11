# Archipelago Randomizer — Codebase Notes

Working notes on where the features in `randomizer_plan.txt` map onto this codebase, for
someone who knows Archipelago but is new to this repo. This is not a task list to execute
top-to-bottom — it's a map of "where things live" plus a suggested order of attack.

## 1. What this codebase actually is

This is **not** a from-scratch AC engine — it's the [ac-decomp](https://github.com/ACreTeam/ac-decomp)
full decompilation of GameCube Animal Crossing (USA), with a `pc/` layer added on top that
replaces GameCube-specific APIs (GX graphics, OSTime, controller pad, disc I/O, memory card)
with native equivalents (OpenGL, SDL2, real files). Everything under `src/` and `include/`
is a faithful reconstruction of the original game logic in C, largely already understood and
commented by the decomp community — struct field comments in this repo are frequently
accurate documentation, not guesses.

This matters for you in two ways:

- You have **source-level access** to every system the plan needs (friendship math, shop
  logic, calendar, mail). You aren't reverse engineering blind.
- The `pc/` layer is the right place for anything genuinely new and "hosty" (networking,
  a settings UI, a persistent client thread) rather than shoehorning it into the decomp'd
  `src/` game logic, which should stay close to the original for maintainability/patch
  purposes. Think of `src/` as the game engine you're scripting against, and `pc/` as
  where your mod's glue code lives.

## 2. The central save structure

Everything hangs off one struct: `Save_t` in `include/m_common_data.h:81`. This is the
entire save file, memory-card-sector aligned, containing per-player data, the town, all
villagers, the shop, post office, museum, etc. Skim it once — it's short and well-commented
(`include/m_common_data.h:81-174`).

The most important nested struct is `Private_c` (`struct private_s` in
`include/m_private.h:190`), one per player, holding wallet, loan, inventory, mail, catalog
completion bitfields, and quest state.

Runtime (non-saved) state lives in a wrapper (`common_data_t`) that embeds a `Save` plus
live objects like the villager NPC list and schedule — separate from what gets written to
the memory card. When you need "is the game currently running / where's the live state",
look for the global that holds this (search for `common_data` usage in `src/game`).

## 3. Plan goals → existing systems

### Payoff-house goal
- Loan amount: `Private_c.inventory.loan`, a `u32` at `include/m_private.h:204`.
- Repayment UI/logic: `include/m_repay_ovl.h`, `src/game/m_repay_ovl.c`.
- House size tiers (unlocked by paying off each loan level): `mHm_HOMESIZE_*` enum in
  `include/m_home_h.h`, tracked via `mHm_rmsz_c` inside each player's `mHm_hs_c` house
  struct (`Save_t.homes[PLAYER_NUM]`).
- **Location check hook idea:** watch for loan transitions (loan goes from nonzero to zero,
  or `mHm_rmsz_c.size_info`/`next_size` advancing) to fire an AP location check per tier.

### Bug/fish journal registration goal
- Per-species fish records: `include/m_fishrecord.h` (`mFR_record_c`), array
  `Save_t.fishRecord[mFR_RECORD_NUM]`.
- Museum donation/completion state: `include/m_museum.h` (`mMsm_record_c`, embedded per-player
  in `Private_c.museum_record`), plus overall exhibit state `include/m_museum_display.h`
  (`mMmd_info_c`, `Save_t.museum_display`).
- Completion flags already exist: `Private_c.complete_fish_insect_flags` bitfield
  (`include/m_private.h:234`) — bit0/bit2 track fish/insect completion. This is a gift:
  the game already computes "did you register everything," so a percentage-based goal is
  just reading how many bits are set across the record arrays vs. total species count.
- **Location check hook idea:** on each new donation (find where a record's "caught/donated"
  flag flips — likely in the museum deposit function `mMsm_DepositFossil` and its fish/bug
  equivalents in the same file), check thresholds and fire location checks per percentage
  milestone.

### Villager portraits goal
- Villager identity + per-player relationship: `Animal_c` array `Save_t.animals[ANIMAL_NUM_MAX]`.
  Friendship-with-player value: `Anmmem_c.friendship` (`s8`, `include/m_npc.h:183`), one per
  player/villager pair (this is "animal memory," not to be confused with `Animal_c` itself —
  read the surrounding struct to see how memory blocks are addressed per player).
- Friendship API: `mNpc_AddFriendship()`, `mNpc_GetHighestFriendshipIdx()`,
  `mNpc_CheckFriendship()` in `src/game/m_npc.c`.
- Gift-on-friendship-increase logic lives around `src/game/m_npc.c:1360-1401`
  (`mNpc_SetPresentCloth`, `mNpc_GetRemailPresent`, which calls `mSP_SelectRandomItem_New`
  then `mNpc_AddFriendship`). This is your hook both for the "friendship multiplier" QoL
  option and the "increase gift chance up to 100%" QoL option — both look like they're a
  matter of scaling the amount passed to `mNpc_AddFriendship` and adjusting whatever
  probability check gates entry into the gift-selection branch.
- "Certain number of villager portraits" as a goal likely maps to friendship reaching a
  threshold that unlocks a photo (check `mNpc_CheckFriendship` callers for the photo-gift
  threshold constant).

### Nook catalog goal
- Catalog completion bitfields, all in `Private_c` (`include/m_private.h:239-244`):
  `furniture_collected_bitfield[43]`, `wall_collected_bitfield[3]`, `carpet_collected_bitfield[3]`,
  `paper_collected_bitfield[2]`, `music_collected_bitfield[2]`. Percent-complete is just
  popcount over these vs. total item count.
- Catalog mail-order items in flight: `catalog_orders[mPr_CATALOG_ORDER_NUM]`
  (`mPr_catalog_order_c`).
- Catalog UI: `src/game/m_catalog_ovl.c`.
- Shop struct (inventory, level, upgrade progress): `include/m_shop.h` (`Shop_c`) —
  `shop_info.shop_level` (0 = Cranny … 3 = Nookington's), `sales_sum` tracks progress toward
  the next upgrade tier. **This is your hook for "Tom Nook store upgrades" as an item**:
  instead of letting `sales_sum` naturally cross the threshold, gate `shop_level` increments
  behind an AP-received item and force the level directly.

### Tools / "Nook won't sell until unlocked"
- Likely represented as flags in `Shop_c.items[]` (what's stocked) gated by some unlock
  bitfield, or hardcoded which SKUs appear at which shop level. You'll need to trace where
  `Shop_c.items` gets populated (probably a shop-restock function in `src/game/m_shop.c`)
  to see if there's already a per-item unlock check to hang an AP-received-item gate on, or
  whether you'll be adding a new unlock bitfield in save data (see §5).

### Time of day / day / month / weather / holidays being "locked" and advanced via an NPC hub
- Real time is read via `lbRTC_GetHardTime()` (wraps `OSGetTime()`) in `src/lb_rtc.c`,
  converted to game time by `lbRTC_GetGameTime()`. Live session clock state:
  `Time_c` struct in `include/m_common_data.h:44` (`rtc_time`, `now_sec`, `add_sec`,
  `rtc_crashed`).
- Calendar/holiday date math: `include/lb_reki.h`, `src/game/m_calendar.c` /
  `m_calendar_ovl.c` (functions like `lbRk_VernalEquinoxDay`, `lbRk_HarvestMoonDay`).
  Event triggering: `include/m_event.h`.
- Weather: `Save_t.weather` (byte: intensity nibble + type nibble).
- The PC port's CLI already has a `--time HOUR` override flag (see `README.md`), so there's
  precedent for detaching the clock from real time — that's a good existing example to read
  (`pc/src/pc_main.c` or wherever it's parsed) before building "Loyd" as a fuller override
  console.
- **Naming note (resolved):** there's no NPC literally named "Lloyd" in this GameCube-era
  build — that name comes from later entries. The character you mean (the gyroid stationed
  right outside your door) exists here too, internally as the **Haniwa** actor (haniwa =
  the Japanese clay figures gyroids are modeled on): `include/ac_haniwa.h`,
  `src/actor/ac_haniwa.c`, `src/actor/ac_haniwa_move.c_inc`, overlay code in
  `src/game/m_haniwa_ovl.c`. See §4a below — he's a strong fit for a randomizer menu hub.

## 4a. The Haniwa ("Lloyd") gyroid as a randomizer menu hub

This confirms your instinct — he's already built as a multi-purpose menu hub, not just a
decoration:

- `struct actor_haniwa_s` (`include/ac_haniwa.h:58`) holds `submenu_type` and `house_idx`,
  and his action enum (`enum haniwa_action`, same file) includes states like
  `aHNW_ACTION_TALK_WITH_MASTER`, `aHNW_ACTION_MENU_OPEN_WAIT`, `aHNW_ACTION_SAVE_CHECK` —
  he's simultaneously your save checkpoint, door greeter, and menu launcher.
- His actual dialogue tree lives in `src/actor/ac_haniwa_move.c_inc`. Look at
  `aHNW_talk_with_master()` (line ~270) and `aHNW_talk_with_master2()` (line ~306): these
  present a branching choice menu (`mChoice_CHOICE0`..`CHOICE3`) and, depending on the
  player's selection, either transition to another talk state or set
  `haniwa->submenu_type = mSM_OVL_HBOARD` (house expansion board) / `mSM_OVL_INVENTORY`
  (storage) before entering `aHNW_ACTION_MENU_OPEN_WAIT`, which calls
  `mSM_open_submenu(submenu, submenu_type, arg1, arg1)` (see `aHNW_menu_open_wait()`,
  line ~348) to actually launch the overlay.
- The submenu overlay system itself is generic: `include/m_submenu.h` defines an
  `mSM_OVL_*` enum (`mSM_OVL_HBOARD`, `mSM_OVL_REPAY`, `mSM_OVL_CALENDAR`,
  `mSM_OVL_MSCORE`, etc.) and each has its own overlay source file
  (`src/game/m_repay_ovl.c`, `src/game/m_calendar_ovl.c`, ...) implementing draw/input/state
  for that specific menu screen.

**Concrete plan for a randomizer menu:**
1. Add a new enum value, e.g. `mSM_OVL_ARCHIPELAGO`, to `include/m_submenu.h`.
2. Write a new overlay source/header pair (`m_archipelago_ovl.c`/`.h`) modeled closely on
   a simple existing overlay — `m_repay_ovl.c` (single numeric-ish interaction) or
   `m_calendar_ovl.c` (a list of selectable date-like options) are the closest shapes to
   "pick an unlocked month/time/day" or "view AP status." Register it in the submenu
   dispatch table alongside the others (wherever `mSM_OVL_HBOARD` etc. are wired to their
   overlay implementations — grep `mSM_OVL_HBOARD` for the dispatch/registration site).
3. Add one more `mChoice_CHOICEn` branch to `aHNW_talk_with_master()` or
   `aHNW_talk_with_master2()` (there's already room — these are 4-option menus with some
   slots reserved for "back"/"end conversation") that sets
   `haniwa->submenu_type = mSM_OVL_ARCHIPELAGO` and transitions to
   `aHNW_ACTION_MENU_OPEN_WAIT`, exactly like the existing `mSM_OVL_HBOARD` branch.
4. You'll also need a new dialogue message ID (see `msg_no[]` array and `MSG_2356`-style
   constants at the top of `ac_haniwa_move.c_inc`) and matching choice-menu text asset —
   check how existing choice prompts are defined/localized before adding your own, since
   message text in this game is asset-driven (message tables), not inline C strings.
5. This is also naturally where the "day skip with no unlocks" / "jump to an unlocked
   month or time of day" QoL feature from your plan belongs: model it as another Haniwa
   menu option that, once selected, directly manipulates `Time_c`/`Save_t.weather`/calendar
   state (§3, time section) rather than waiting for real time to pass.

## 4. Item delivery mechanism (the AP → game direction)

Good news: the mail system already supports "receive an arbitrary item asynchronously,"
which is exactly what an AP item receive needs.

- Mail data types: `include/m_mail.h` — `Mail_c` / `Mail_ct_c` (content, with a `present`
  field of type `mActor_name_t` — i.e. mail can carry an attached item), `Mail_hdr_c`
  (sender/recipient).
- Post office queue: `include/m_post_office.h`, `src/game/m_post_office.c` — `PostOffice_c`
  struct, `mPO_delivery_one_address()`, `mPO_delivery_all_address_proc()`.
- Existing precedent for "mail with an item, generated by game logic rather than a player
  action": villager thank-you gifts (`src/game/m_npc.c`, `mail->present`), museum donation
  completion mail (`mMsm_SendCompMail`), and mother's care packages
  (`mPr_mother_mail_info_c` / `mPr_mother_mail_data_c` in `m_private.h`).

**Suggested approach:** write a small function modeled on the mother-mail or museum-mail
senders that synthesizes a `Mail_c` with a given `mActor_name_t` item and injects it into
the post office queue. This becomes your single "give player this AP item" primitive,
called whenever your AP client thread (on the PC side) receives an item from the server.

## 5. Suggested architecture

1. **AP client lives entirely in `pc/`,** as a new source file (e.g. `pc/src/pc_archipelago.c`)
   running the AP session on its own thread (SDL2 is already a dependency, so
   `SDL_CreateThread` is available). It talks to the AP server and exposes a small
   thread-safe queue of "item received" / "location checks to send" events that the main
   game loop drains once per frame — do not touch `Save_t` directly from the network thread.
2. **A settings/connection UI:** `pc/src/pc_settings_menu.c` and `pc/src/pc_pause_menu.c`
   are your templates for adding a server address / slot name / password entry screen,
   consistent with how the existing PC-only settings (resolution, texture packs) are exposed.
3. **Location-check triggers stay in `src/`,** as small additions next to the systems in
   §3 (loan payoff, museum donation, friendship threshold, catalog bitfield updates, shop
   level-up) that call out to a thin bridge function you add (e.g. `mAP_NotifyCheck(id)`)
   which just enqueues to the PC-side network thread. Keep decomp'd files' changes minimal
   and clearly marked, since they're otherwise a 1:1 match with the original game — you'll
   want your diffs to be easy to re-review or upstream-merge-friendly.
4. **New unlock state (e.g. "which tools are unlocked," "which months are unlocked") needs
   a place to live in save data.** `Save_t` has some padding/reserved fields (e.g.
   `_0241A8[0x242A0 - 0x241A8]` at the end) but repurposing padding in a decomp'd struct is
   risky for save-compat and for keeping the struct layout meaningful. Prefer a **separate
   save file/section owned entirely by your mod** (new file in the `save/` directory,
   your own struct, your own load/save calls hooked into the existing save/load path) over
   growing `Save_t` — keeps the mod cleanly separable from the base decomp.

## 6. Suggested starting point

Given all of the above, a reasonable first slice that touches every layer without being
the whole project:

1. Add the AP client thread + a minimal connect screen (network plumbing, no game logic
   yet) — validates your Archipelago integration works standalone in this codebase.
2. Add the mail-injection primitive (§4) and wire a debug key/console command to give
   yourself an arbitrary item via mail — validates the "receive item" direction end to end.
3. Pick **one** location check family (loan payoff is probably simplest — one `u32` reaching
   zero, checked once) and wire it to fire a location check — validates the "send check"
   direction end to end.
4. Only after 1–3 work, expand to the richer goals (percentage-based museum/catalog goals,
   friendship-based location checks, the Pete/time-hub QoL menu).

## 7. Open questions worth deciding before or during implementation

- Multi-player save files: `Private_c` is `[PLAYER_NUM]` — do AP location checks apply
  per-save-slot or per-player-within-a-town? Decide this before wiring the loan/catalog
  hooks, since it changes whether you check one player's data or aggregate across `PLAYER_NUM`.
- Whether "Loyd" is meant to be Pete repurposed or a brand-new NPC/menu (see §3, time section).
- Where exactly the "tool unlock" gate belongs — needs one more read of the shop restock
  function in `src/game/m_shop.c` to see what already exists before deciding whether to
  extend an existing bitfield or add a new one.

---
_Migrated from the legacy notes repository (archive/archipelago_randomizer_notes.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
