# "Museum Pass" gate (2026-10-15, code only)

[`plan.md`](../todo.md) "More logic gates" #2: Blathers refuses donations until the player has a "Museum Pass" AP item;
gates the donate checks only. Read in code, nothing tested. Line numbers: main repo at `72029db5`.

## Checks gated

- Modes are per category bits (`museum.py:11-12`, client `AP_MUSEUM_FIND/DONATE` `ap_slotdata.h:20-21`). "Donate X"
  locations exist only with the DONATE bit (`world.py:234`).
- Defaults (`options.py`): Museumsanity on (`:808`), Bug Checks = journal (`:824`, find only), Fish Checks =
  journal, Fossil Checks = instant (`:863`, find only), Painting Checks = disabled (`:953`).
  **At defaults there are 0 donate checks, so the pass gates nothing.**
- Per category when DONATE is on (counts from `museum_data.py`): bugs 40 (museum/both), fish 40 (museum/both),
  fossils 25 (vanilla/instant_donate), paintings 0 (not implemented). Max 105.
- Donate rules today = the find rules of the same thing (`set_museum_rule`/`add_museum_rule` `world.py:565-573`:
  timesanity spawn, passes, fossil series, tool). The pass would be one `add_rule` on every donate location on top.

## Donation paths in the game

1. **Blathers talk** (`ac_npc_curator_move.c_inc`):
   - Greeting `aCR_set_talk_info` (`:942`): msg by [completed][not_foreigner][not_first_talk][sleep]; residents go
     to `aCR_TALK_CHK_REQUEST`, foreigners just get a welcome (`:982-990`).
   - Msg 12112 (0x2F50) choices "Donate an item" / "What's this?" / "Nope" (`msg_dump`). `aCR_chk_request` (`:515`):
     CHOICE0 -> `aCR_TALK_MENU_OPEN_WAIT`; "What's this?" ends in 0x2F5F/0x2F60 choices, whose yes also goes to
     MENU_OPEN_WAIT (`aCR_chk_decide_to_donate2` `:560`). After a donation, "anything else?" (12134) comes back the
     same way.
   - `aCR_menu_open_wait` (`:581`) is the common step (msg 12130 "What no-doubt priceless item might you have for
     us today?" is on screen); the pocket menu opens two states later (`aCR_menu_close_wait_init` `:850`,
     `mSM_IV_OPEN_CURATOR`).
   - Pocket filter (PC_ENHANCEMENTS, on in `pc/CMakeLists.txt:48`): `mSM_check_item_for_curator`
     (`m_submenu.c:572`) shows only `ITM_FOSSIL` and items with `mMmd_GetDisplayInfo == CAN_DONATE`.
   - Reply by donator (`aCR_get_idx_to_donate_*` `:396-503`, our `pc_ap_museum_donator` macro `:211-216`), then
     `aCR_putaway_demo_end_wait_init` (`:870`) calls `mMmd_RequestMuseumDisplay`; the item leaves the pocket only if
     it returns TRUE. The thank-you text is already shown by then, so a refusal must happen before the menu.
2. **Mail to the museum**: `mMsm_SetRemailInfo` (`m_museum.c:189`): `mMmd_GetDisplayInfo` -> CANNOT_DONATE /
   ALREADY_DONATED letters return the item as the present (`:268-270`); CAN_DONATE calls `mMmd_RequestMuseumDisplay`
   and keeps it (return value ignored). Reachable for appraised fossils, bugs, fish (any item is processed).
   Unappraised `ITM_FOSSIL` is the appraisal path, not a museum slot (`pc_ap_museumsanity_slot_of` rejects it).

Our hooks already sit on both: `mMmd_GetDisplayInfo` -> `pc_ap_museum_display_info` (`m_museum_display.c:99`,
`pc_ap_logic.c:979`), `mMmd_RequestMuseumDisplay` -> `pc_ap_museum_request_display` (`m_museum_display.c:179`,
`pc_ap_logic.c:989`, sends the donate check). Both only act for active categories.

## Refusal line

- Reference: Kapp'n (`ac_npc_sendo_move.c_inc:1236-1241`) swaps the talk request for a vanilla line (0x3074 =
  12404, his "scrape me barnacles") when `pc_ap_island_closed()` (`pc_ap_logic.c:280`).
- No fitting vanilla Blathers line (searched 12100-12200, 14970-14990): 12131 (0x2F63) "Changed your mind, have you?
  That's fine..." is the closest neutral end; 12132 "not an item we are currently collecting" needs an item and the
  return demo; 12120 mentions accepting "from residents".
- Custom text: possible via the message load hook (`m_msg_main.c_inc:371` -> `pc_ap_msg_patch`,
  `pc_ap_strings.c:169`), which today only does needle replacement; a full replacement of one message for one id
  needs a small addition (research [`house_and_text.md`](20261008_house-and-text.md) Q11). E.g. "Hoo! I'm afraid donations need a Museum Pass..."

## Proposed shape

apworld: option `Museum Pass` (Toggle); item "Museum Pass" (id 0x10007, next free in `AP_ITEM_NAME_TO_ID`
`items.py:2358`), progression, created only when museumsanity and some category has the DONATE bit (like the fish
passes, `world.py:242`); `add_rule(has "Museum Pass")` on every "Donate X" location; slot_data `museum_pass`.

Client (`pc_ap_museumsanity`): `pc_ap_museumsanity_pass_locked(m)` = option on and item not received; facade
`pc_ap_museum_closed()`. Then:
1. `pc_ap_museum_display_info`: locked + category has DONATE -> `mMmd_DISPLAY_CANNOT_DONATE` (pocket filter hides
   them; mail returns the item with the "can't accept" letter). Port-only.
2. `pc_ap_museum_request_display`: locked -> no send, `*taken = 0` (backstop). Port-only.
3. Talk refusal, one decomp hook in `aCR_menu_open_wait` (covers donate, "What's this?" and "anything else?"):
   ```c
   #ifdef TARGET_PC
       // AP Museum Pass: no pass, no donations
       if (pc_ap_museum_closed()) { mMsg_Set_continue_msg_num(msg_p, REFUSAL); talk_act = aCR_TALK_END_WAIT; }
   #endif
   ```
   (U) whether `mMsg_Set_continue_msg_num` at that point cleanly replaces the queued menu step; the pattern is used
   by `aCR_after_talk_start_wait` (`:504`). Alternative earlier site: CHOICE0 in `aCR_chk_request` (`:521`) plus
   `aCR_chk_decide_to_donate2` (`:566`), avoiding the "What item might you have?" line before the refusal.
   Without (3), the player only sees an empty-looking pocket menu (except unappraised fossils) and "Changed your
   mind?": works, but unclear.

Offline: museumsanity is forced off, so no pass. Foreign players can't donate anyway.

## Museum goal

The goal counts received donation **items** (`world.py:534`, client `museum_goal_count`), not donate checks, so the
pass doesn't gate the goal directly; only via fill if donation items land on donate locations (logic covers that).
Tracker: the overlay museum lines (`pc_ap_overlay.c:234-246`) could show "(needs Museum Pass)" for donate
categories.

## Open decisions

1. Worth it given **0 gated checks at defaults**? Only matters with Bug/Fish Checks museum/both or Fossil Checks
   vanilla/instant_donate (up to 105). Option default, and whether it auto-disables (item not created) without
   donate checks (suggested).
2. Refusal text: vanilla 12131 (no code) vs custom message (needs a full-replace path in `pc_ap_msg_patch`).
3. Hook site: `aCR_menu_open_wait` (one hook, 12130 shows first) vs the two choice handlers (two hooks, cleaner).
4. Mail path while locked: CANNOT_DONATE letter ("not collecting this") vs ALREADY_DONATED letter; both return the
   item.
5. Item classification: progression (gates locations); does a single pass undo the "fewer, bigger gates" goal only
   when donate modes are on? Check sphere impact with `sphere_report` once built.

---
_Migrated from the legacy notes repository (research/museum_pass.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
