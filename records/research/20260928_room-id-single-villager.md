# Room identity and single-villager notes (2026-09-28)

## Unique id for a room (per-room save files)

- The server's `RoomInfo` packet carries `seed_name`, unique per generated multiworld.
  apclientpp stores it: `client->get_seed()` (valid after room_info).
- After `Connected`: `get_player_number()` (slot) and `get_team_number()`.
- Suggested save key: `seed_name` + slot (+ team if you care).
- Re-hosting the same seed zip keeps the same `seed_name`, so a restarted/re-hosted
  room resumes the same save. (Edge case: two rooms hosted from the same zip look identical.)

## Disallowing multiple villagers (players) per town

Checked every `PLAYER_NUM` use in `src/`. Nothing is gated on having more than one
player; almost all of it is "for each player" loops.

What a solo player misses:

- Social stuff: letters to other residents, visiting their houses, Jingle's
  "talked to another player" lines (`ac_ev_santa`), Blanca listing resident names
  (`ac_npc_mask_cat2_move.c_inc`).
- Per-player repeats of freebies: each player gets their own Jingle present,
  daily money rock / shining spot (`m_all_grow_ovl.c`, `stone_pos`/`shine_pos` per player),
  birthday cards, museum mail, etc. Catalogs (`furniture_collected_bitfield` etc.)
  are per player, so extra characters never helped the main one's collection.
- Villager move-out choice: `mNpc_DecideRemoveAnimalNo_Friend` (`m_npc.c:3172`) counts
  players and prefers animals every player has met; with one player that's just you.

Bonus: blocking extra villagers also blocks "mule" characters farming duplicate
per-player freebies and passing them to the main character.

Not exhaustive beyond the `PLAYER_NUM` grep; visitors from other towns
(`player_no == PLAYER_NUM`) are a separate path.

---
_Migrated from the legacy notes repository (archive/room_id_and_single_villager.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
