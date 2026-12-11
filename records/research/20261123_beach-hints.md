# Beach hints

User idea 2026-11-23: now and then an item washes up on the town beach; picking it up hints one of the player's own
locations. Design decisions below are the user's (2026-11-23). Item choice: pi research pending
(brief `ignore/pi-briefs/2026-11-23_beach_hint_item.md`, report `ignore/pi-report_beach_hint.md`).

## Decisions
1. **Option:** yaml/apworld option in the default options group (per seed, slot_data, not changeable in game),
   "Beach Hint Percentage" 0-100, default 10 (0 = off; changed 2026-11-23 from default off): hint count = that %
   of the player's own location count, fixed at generation, stored in slot_data.
2. **Hint:** the client sends LocationScouts with `create_as_hint=2` (free, real server hint: Hints tab, other
   trackers).
3. **Target:** uniform random among the player's own locations that are unchecked and not already hinted. Own game
   only.
4. **Pickup feedback:** no game toast (server hints already show one). Second yaml option "Beach Hint Gives Letter", default on: a letter
   from AP goes into the pocket letter slots, built like the other AP letters (`pc_ap_mail_build`, sender "AP",
   slot stationery, body <= 192 ASCII chars). Body: `<Player>'s\n<item (truncated)>\ncan be found at:\n<location
   (truncated)>`. Refusal (pickup refused at once, no animation, "can't do that" sound, item stays): not connected,
   or letter option on and pocket letters full. Letter option off: only not connected.
5. **Disconnected:** can't pick it up (same refusal as full letters). No banking.
6. **Runs out:** when the hint count is reached or no eligible location is left, whichever comes first; no more
   spawns after that. A scroll still on the beach then vanishes silently on pickup.
7. **Spawn:** 3% of shell spawns (coconuts are 2%), via the beach shell path; at most one on the
   beach at a time; under Timesanity it follows time played like shells.
8. **Offline / compat:** AP only (offline forced-off list). New slot_data keys, missing = off. Hints delivered
   counted in the save sidecar.
9. **GC:** the game can't scout; mailbox addition (v5): game requests a hint, client scouts and returns the text.

## Item (pi research 2026-11-23, report `ignore/pi-report_beach_hint.md`)
No bottle / message item exists. Candidates, all existing flat or ground quads with 32x32 CI4 textures, no new art
([looks](assets/2026-11-23_beach_hint_looks.png): envelope, fortune card, scroll, stationery):
1. **Envelope with wax seal** (`obj_letterT`, `src/data/model/obj_shop_letter.c`; pi's pick): flat floor quad, used in
   the post office / lost & found. Draw slot `bIT_DRAW_TYPE_90` is `{NULL, 1}` in all 4 bg_item variants, so it needs
   one shared draw-part include (shape of `pc_ap_beach_draw.c_inc`) + one line per variant. 30 units wide (tile 40).
2. Fortune card (`obj_item_omikuji`): same cost; look belongs to the New Year's slip.
3. Scroll (`obj_rollT`, town map look): cheapest, ground part already exists, no table edit; reads as a map.
4. Stationery: ground part exists; confusable with real stationery.
Plumbing: new ETC id at 0x2542 (next free after Shellsanity 0x2531-0x253C / Treesanity 0x253D-0x2541); type via the
existing `pc_ap_ground_item` hook in `mNT_get_itemTableNo`; spawn via `pc_ap_shell_item`; pickup via
`pc_ap_ground_pickup` (never pockets); name via the AP name hook. Own art instead: same quad + a hand-drawn CI4
texture (16 colours) through `pc/tools/ap/gen_ap_logo.py` (fixed to 16x16 today; the letter quad uses 32x32).
- Side finding: dropping a fortune slip / quest letter outdoors should be a NULL draw (slots 90 / 97 NULL, no check in
  `bg_item_common.c_inc` draw); nothing in the game drops one. Not run.
- Texture dumper: `dump_item_tex.py` (CI4 + RGB5A3, 8x8 GX tiles).

## Look (decided 2026-11-23, built)
User picked the scroll (town map look) with the AP shell icon on it (tilted 22°), direct colour:
[in game](assets/2026-11-23_beach_hint_ingame.png) (vanilla scroll, AP shell, AP scroll; render scene `ground_items`).
- Source sprite `pc/res/ap_scroll.png` (32x32, user may edit) -> `pc/tools/ap/gen_ap_logo.py` -> `pc/src/pc_ap_hint_logo.c`
  (RGB5A3 32x32, GX 4x4 tiles, big-endian, 2 KB; material = `obj_rollT_mat_model` without the TLUT; own quad =
  `obj_item_roll_v` x `HINT_SCALE` 0.8, user's pick).
- Id `PC_AP_HINT_ITEM` = `PC_AP_TREE_ITEM_END` (0x2542; an earlier note said 0x2545, wrong arithmetic), type `PC_AP_ITEM_TYPE_HINT` = beach type + 1 (`pc_ap_hint.h`);
  `bIT_DRAW_TYPE_AP_HINT` after `AP_BEACH` in the 4 bg_item enums + tables (`pc_ap_hint_draw.c_inc`, flags 1);
  `mNT_get_itemTableNo` hook. PC + GC build clean. Not yet: name, pickup, spawn, client scout, letter, options.
- render_check reference has no `ground_items` scene until the next `set-ref`.

## Open
- Truncation lengths per line (letter line width; names via `pc_menu_fixtext` for the charset).

## Flow (decided 2026-11-23, simplest)
- PC: the game picks uniformly among missing locations not in the server hint list (the DLL keeps both current:
  `_read_hints_` notify), calls one new DLL function `ap_hint_location(loc)` = `LocationScouts([loc], 2)`, stores
  `pending=loc` + `delivered++` in the sidecar. Each frame: pending and the hint for loc is in the hint list
  (it carries receiving player + item) -> letter into a free pocket slot (waits for one), pending cleared.
  No pre-scout, no LocationInfo handler. Reconnect: the hint arrives with the list.
- GC: same pick / scout / text in `gc_client.py`, mailbox v5 request + strings back.

## Built (stage 1, PC; pi 2026-11-23, Claude review)
- apworld `beach_hints.py` (count = round(% x `seed_locations()`), UT keeps the seed's values), options in
  `options.py`; slot_data v6 step gained the two keys (0.7.0 had already bumped to 6: rides along).
- DLL `ap_hint_location` (`ap_info.h`). Module `pc_ap_beach_hint.c` (pure: spawn, eligible, pick, letter body +
  font-width cut, sidecar `[beach_hint] delivered / pending`, sidecar v5); facade in `pc_ap_logic.c` behind the PC
  build define `PC_AP_BEACH_HINT` (unit tests of pc_ap_logic.c build without it: no DLL hint stubs). Refusal hook in
  `m_player_common.c_inc` (sound `NA_SE_41C`, the game's refused hand-over). Name "AP Hint (was "AP Scroll" until 2026-11-24)".
- Letter line width 192 px (`mBD_MAX_WIDTH`), names cut with "...", the player keeps its "'s"
  ([render](assets/2026-11-23_beach_hint_letter.png), scene `letter_hint`).
- Tests: `tests/test_pc_ap_beach_hint.c`, `tests/test_pc_ap_slotdata_beach_hint.c`; pi's live rig
  `ap_hint_rig` (port 38285): hint arrived in `ap_hint_get` (rerun by Claude: PASS).
- Not seen in game: spawn on the beach, pickup / refusal sound, letter arriving.

## Built (stage 2, GC; pi 2026-11-23, Claude review)
- One facade path: `pc_ap_beach_hint_client.h` = eligible count / request / poll; PC backend
  `pc/src/pc_ap_beach_hint_client.c` (DLL lists, uniform `RANDOM(n)` pick, `ap_hint_location`, poll = hint by location),
  GC backend `gc/gc_ap_beach_hint_client.c` (mailbox). Build define `AP_BEACH_HINT` (PC + GC; absent in the
  `pc_ap_logic.c` unit test, which has no backend stubs).
- Mailbox v5: header words `hint_off`, `hint_name_len`, `hint_req` (game ++ per pickup), `hint_req_done`,
  `hint_eligible` (client); section `hint[3][64]` (player, item, location; all "" = none eligible). Nintendont only
  scans the magic. GC `pending` = request generation: dropped when `hint_req` moved on (game restart) or after 30 s
  unanswered (client restart): a lost letter, never stuck or double counted.
- `gc_client.py` `sync_hints`: eligible count on change, `random.choice` over missing - hinted-by-us, scout
  create_as_hint=2, answer once the hint is in `stored_data["_read_hints_<team>_<slot>"]`.
- Review fixes (Claude): PC pick was `RANDOM(4096) % n` (not uniform) -> `RANDOM(n)` in the backend, `request(void)`;
  client stuck forever on a scout whose hint never came -> dropped when the game's `hint_req` moves on.
- Pickup in AC is B (`Player_actor_CheckController_forPickup`), so the refusal sound plays on B.
- Tests: `tests/test_gc_beach_hint.c` (23), `tests/gc/check_client_hints.py` (in run.sh, + stuck-scout case),
  `test_gc_mailbox.c` / `gc/check_slotdata.py` (43 header fields); Dolphin
  `gc_ap_e2e_beach.py` PASS (Claude rerun, Dolphin 2603a).
- Not seen: refusal paths, beach spawn roll in game, letter option off, real Wii, the user's Dolphin 2606a.

---
_Migrated from the legacy notes repository (research/beach_hints.md; first committed 2026-11-23). Original content preserved; links and paths adapted to this records layout._

_Code, test and tool paths mentioned above still live in the legacy notes repository; see the migration report for the pending code move._
