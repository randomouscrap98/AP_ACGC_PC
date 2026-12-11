# Next steps (as of 2026-09-28)

Goal: close the loop end to end before adding more.

1. **Generate + connect for real.** The AC apworld has never been through Generate yet;
   everything since (items.py, QoL options) is only py_compile'd.
   `./ignore/ap_generate.sh`, `./ignore/ap_server.sh`, AP_GAMENAME = "Animal Crossing".
2. **slot_data -> C struct** in the connected handler (`apclient/src/pc_archipelago.cpp:82`),
   exported like `ap_getconnectstate()`. Show one value in the overlay (e.g. "town: Archi")
   to prove the options reach the game.
3. **Intro skip** per [`ignore/docs/archive/intro_skip_findings.md`](../research/20260928_intro-skip-findings.md) (hook `aNPS_setup_game_start`).
   First feature that changes the game, uses most options, felt on every test run.
4. **Per-room saves** keyed on `seed_name` (`get_seed()`) + slot; see
   [`ignore/docs/archive/room_id_and_single_villager.md`](../research/20260928_room-id-single-villager.md). Pairs with the skip (fresh town per new room).

After that: QoL toggles (flowers, cockroaches, weeds, shop hours) are quick wins; then the
real design work: what counts as a check, and how received items get delivered.

---
_Migrated from the legacy notes repository (archive/next_steps.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
