# Suggested AP integration shape

The DLL owns the network state. The game side talks to it through a small C API in `pc_archipelago.h`:

- **Inbound:** `ap_pop_item(int64_t *item, int *player)` drains a queue that `items_received` fills, applying the dedup by `index`.
- **Outbound:** `ap_check_location(int64_t id)` and `ap_send_goal()`.
- **Status:** `ap_get_status()`, which the log viewer or a HUD can read.

Game code (where item and location IDs are defined) calls these at safe points, e.g. once per frame after `ap_poll`.

## Things to decide before writing handlers

1. The item and location ID scheme (must match the apworld) and which game events count as locations.
2. Where the last-applied `index` lives: in the save or in a sidecar file.
3. Which in-game effect each item has, and when it's safe to apply.
4. Whether the DLL reports errors through `ap_log` only, or also exposes a status enum.

## Notes

- `items_handling`: `0b001` other worlds, `0b010` own world, `0b100` starting inventory. Verified in `MultiServer.py` (setter ~line 260): `0b111` is valid; 0 means no items; bits 2/4 without bit 1 is an error.
- The server resends the full received-items list from index 0 on every connect. Persist the highest applied `index` and skip anything at or below it.
- Game name (`"Animal Crossing"`) must match the apworld exactly.

## Durability and re-reporting

- The client is in-memory only. `_checkQueue` (pending `LocationChecks`) and the last `StatusUpdate` are lost on exit. Only the uuid file is written to disk.
- `LocationChecks` queues while the state is below `SLOT_CONNECTED` and flushes on connect. It's not verified whether `StatusUpdate` is re-sent on connect.
- On connect the server sends `checked_locations` / `missing_locations`, exposed as `get_checked_locations()` / `get_missing_locations()`.
- So the game save is the source of truth. On every connect, diff the save's checked set against `get_checked_locations()` and re-send the difference (or simply all of it) with `LocationChecks`. Do the same for goal: keep a "goal reached" flag in the save and call `StatusUpdate(GOAL)` on each connect while it's set.
- Re-reporting is safe and is the standard pattern (CommonClient does it too). Verified against `ignore/Archipelago/MultiServer.py`: it filters reported locations against what it already has, so only new ones trigger items, "X found Y" messages and checks. Duplicates are ignored silently. The goal message is likewise printed only the first time.

## Verified against the AP server source (ignore/Archipelago/MultiServer.py)

- **Location dedup:** `register_location_checks` (~line 1218) subtracts already-checked locations. Only new ones send items, log/broadcast messages and send `RoomUpdate`. Unknown location IDs are silently dropped.
- **Goal:** `update_client_status` (~line 2315) never changes state once `CLIENT_GOAL`, and `on_goal_achieved` plus the completion message run only on the first transition. Re-sending `GOAL` is harmless.
- **uuid:** stored once (`ctx.client_ids[team, slot] = uuid`, ~line 1997) and never read anywhere. A changed uuid has no effect: no resync, refusal or lost progress. Everything is keyed by team/slot. The client's uuid is one per install (file `uuid`, slot 0), not per slot or session.
- **Items:** on every connect the server sends `ReceivedItems` with `index: 0` and the full list (~line 2017), then deltas with a running index (`send_new_items`, ~line 1154). Dedup by persisted `index` is required.
- **Connect reply** includes `checked_locations` and `missing_locations`, so diff-and-resend on connect works.

---
_Migrated from the legacy notes repository (archive/ap_integration_shape.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
