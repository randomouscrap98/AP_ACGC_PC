# DeathLink

Researched 2026-10-15 (plan.md "DeathLink", open questions 1-4). Read-only research, nothing built.

## 1. apclient / protocol / apworld

apclientpp (vendored, `apclient/lib/apclientpp/include/apclient.hpp`) has everything:
- Connect tags: `ConnectSlot(name, pw, items_handling, tags = {})` (:950-971). We call it without tags
  (`apclient/src/ap_archipelago.cpp:358`).
- `ConnectUpdate(send_items_handling, items_handling, send_tags, tags)` (:989-1006): needs only SOCKET_CONNECTED.
- `Bounce(data, games, slots, tags)` (:1064-1085): returns false below ROOM_INFO (dropped, not queued).
- `set_bounced_handler(std::function<void(const json&)>)` (:589); dispatched with the whole command (:1651-1652),
  so the handler reads `cmd["tags"]` and `cmd["data"]["time"/"source"/"cause"]`.
- `get_server_time()` (:1226-1232) "useful to filter deathlink".

Protocol (`ignore/Archipelago/docs/network protocol.md:775, :784-790`): tag "DeathLink"; data = `time` (unix
float), `cause` (optional, should contain the player name), `source` (slot name).
Server (`ignore/Archipelago/MultiServer.py:2149-2160`): Bounced goes to every endpoint of the team whose tags
intersect, **including the sender** -> filter our own echo. Not stored: deaths while the game is closed are lost.
Reference client (`ignore/Archipelago/CommonClient.py:736-757, :1089-1093`): send = Bounce tags ["DeathLink"]
with time/source/cause and remember `last_death_link`; receive = drop if `data.time == last_death_link`;
toggle = add/remove tag + ConnectUpdate.

Ordering problem: tags go in Connect, but slot_data (which says whether DeathLink is on) only arrives in
Connected. So: connect without tags, then in the slot_connected handler (`ap_archipelago.cpp:271`, runs on
every reconnect) `ConnectUpdate(false, 0, true, {"DeathLink"})` when `sd->death_link`.

apworld side (`ignore/Archipelago/Options.py:1495-1498` `class DeathLink(Toggle)`, `:1727` `DeathLinkMixin`):
worlds add `death_link: DeathLink` to their options dataclass and put it in slot_data, e.g. sm64ex
(`worlds/sm64ex/Options.py:201`, `__init__.py:210` as "DeathLink"), doom/heretic (`as_dict(..., "death_link")`).
Ours: `apworld/animal_crossing/options.py:967` (AnimalCrossingOptions; also an option group in world.py) +
`world.py:604` fill_slot_data `"death_link"`.

Proposed DLL API (`apclient/include/ap_archipelago.h`), plain C:
```c
// DeathLink (slot_data death_link): tag set on every connect via ConnectUpdate.
// Send a death; cause without the name (DLL builds "<alias> <cause>"). Dropped when not connected.
AP_API void ap_send_death(const char * cause);
// Oldest death received since the last call (our own echo filtered): 1 and fills source/cause, else 0
AP_API int ap_pop_death(char * source, size_t slen, char * cause, size_t clen);
```
plus `int death_link` in `ap_slotdata` (`ap_slotdata.h` / `ap_slotdata.cpp` fill). Echo filter: remember the
`time` we sent (CommonClient style). The bounced handler can also push a toast (`g_ap_toast`, :29).

Offline: `ap_start_offline` (`ap_archipelago.cpp:206-249`) forced-off list (:233-244) gets `sd->death_link = 0`.
(Also moot: offline returns before `g_ap` exists, :263.) Offline readme/json: AP-only, goes in the forced-off list.

## 2. Send hooks ("deaths" in GC AC)

Bee sting (the only real hazard):
- Bee actor requests the sting: `src/actor/ac_bee.c:182` (fly), `:259` (attack_wait), `:282` (attack) ->
  `mPlib_request_main_stung_bee_type1` (`src/game/m_player_lib.c:2280`, prio 25) ->
  `Player_actor_request_main_stung_bee_all` (`src/game/m_player_main_stung_bee.c_inc:1-18`; while fishing it only
  sets `relax_rod.bee_flag`, :5-9; refused in demo mode, :10).
- Requested every frame in `aBEE_attack` until the state starts, so the request is not a one-shot.
- One-shot points: `Player_actor_setup_main_Stung_bee` (:20-38, anim HATI1 + sting sound), and the swell moment
  `Player_actor_SearchAnimation_Stung_bee` (:77-82, frame 21 of HATI2): `mNpc_SetTalkBee()`,
  `player_bee_swell_flag = TRUE`, face swap. **Recommended hook: :78** (once per sting, after it surely landed).
- Then NOTICE_BEE (`m_player_main_notice_bee.c_inc`): message 0x17B4 (purple window, BGM_BEE_STUNG, :69-83).
- `player_bee_swell_flag` is not saved (common_data `include/m_common_data.h:263`); only cleared by
  `common_data_reinit` (`src/game/m_common_data.c:13`), i.e. trademark_init (`src/game/m_trademark.c:322`):
  quit to title, and also our Date & Time / Save reload (runs `pc_ap_time_reload_save` at :320 then reinit).
- Villagers comment on it: `npclist[].conversation_flags.beesting` (`m_npc.c:5102-5118`, cleared in
  `ac_quest_talk_greeting.c:519-522`).

Other candidates (all exist in GC):
- Pitfall: `Player_actor_setup_main_Fall_pitfall` (`m_player_main_fall_pitfall.c_inc:18`); triggered from
  `m_player_common.c_inc:6717` on a buried pitfall. Only from Pitfall seeds a player buries (no natural spawn
  found in the grow code; not exhaustively checked). Self-inflicted/rare.
- Mosquito bite: `Player_actor_setup_main_Stung_mosquito` (`m_player_main_stung_mosquito.c_inc:39`), from
  `ac_ins_ka.c:186`. No lasting effect, summer nights, common -> too frequent for a death.
- Shock (surprised): `m_player_main_shock.c_inc:19`; from cockroach (`ac_my_room_goki.c_inc:103`), bee tree shake
  (`m_player_main_shake_tree.c_inc:146`, precedes the sting) and axe on a bee tree (`m_player_main_swing_axe.c_inc:275`).
  Not a death.
- Resetti itself (quit without saving): detected at `pc/src/pc_m_card.c:775-783`. Thematic, but a received
  death also causes Resetti -> must not resend (loop).
- Not in GC AC: tarantula/scorpion (insect list `include/ac_insect_h.h:20-60` ends at spider/ant/mosquito;
  they came with Wild World), fainting. No falling into water.

## 3. Receive: Resetti on the next load

How Resetti works on PC:
- `Private_c.reset_code` (`include/m_private.h:232`) is in the player's save data (GCI).
- At game start `mCD_InitGameStart_bg` (`pc/src/pc_m_card.c:771-825`): if `reset_code != 0` -> `reset_flag =
  TRUE`, `reset_count++` (:775-783), unless birthday (clears it, :777-778), ZURUMODE2, or **our
  `g_pc_settings.disable_resetti`** (:779). Then it arms a new code (:787) and, for cond 1, writes the save to
  disk right away (:813-824). So **the on-disk save always has an armed code while playing**.
- Save side effects `pc_save_pre_write_side_effects` (`pc_m_card.c:239-268`): mode 0 (quit save) clears it
  (:247-248), mode 1 arms it (:255-256). Train travel clears it too (:1100, irrelevant for AP).
- `reset_flag` (common, `m_common_data.h:284`, not saved) -> player select exit queues `mAc_PROFILE_RESET_DEMO`
  (`src/actor/npc/ac_npc_p_sel2_talk.c_inc:520-521, :538-539`); cleared when Resetti leaves
  (`ac_reset_demo.c:116`). While set: no submenus (`m_submenu.c:274-288`), no bees (`m_player_lib.c:3636`), our
  Date & Time / Save blocked (`pc_ap_logic.c:791`). `reset_count` escalates: ==4 is the long lecture
  (`m_player_common.c_inc:4300-4314`, reset_type 3), mailbox/statue talk below 4 (`ac_mailbox_move.c_inc:36`,
  `ac_douzou_move.c_inc:244`).

Consequence: quitting without saving after a received death already gives Resetti (vanilla). The only case to
handle is the player saving normally (mode 0) afterwards. Simplest: a pending-death flag (memory) makes mode 0
**keep the code armed** (skip :248), then clear the flag. Next load (incl. our pause Save / Date & Time reload:
mode 0 save at `pc_ap_logic.c:867`, then load through player select) -> Resetti. The code lives in the save
itself, so **no ap_state sidecar needed**: crash/quit before the next save -> the disk save is already armed
(:813-824). Only gap: a death received with no town loaded (title/player select) - apply at load instead
(force `reset_flag` at :775) or drop it.
Sidecar alternative (`pc_ap_save`/`pc_ap_load`, `pc_ap_logic.c:230-252`, written with every GCI,
`pc_m_card.c:409, :879`): `pending_resetti=1`, forced at :775. Same effect, more code.

Interactions:
- "Disable Resetti" on -> :779 suppresses it, death has no effect unless DeathLink bypasses the setting.
- Birthday clears the code (:777, :226) -> no Resetti that day.
- Pause "Save" = mode 0 + reload -> Resetti right after "Game saved" if a death is pending. Arguably correct
  ("next load"), but feels like the save punished you; toast should say a death is pending.
- Each death adds 1 to `reset_count` (permanent, escalates lectures). Multiworld deaths could pile up; option to
  not increment (or cap) for DeathLink. (Guess: counts above 4 just repeat the normal lecture - not checked.)

## 4. Immediate effect on receive

- Toast: trivial (DLL toast queue, e.g. "<source> died: <cause>"; `AP_CTRL_*` colours).
- Forced bee sting: feasible. `mPlib_request_main_stung_bee_type1((GAME*)play)` from `pc_ap_tick` needs no bee
  actor: the STUNG_BEE state runs on its own timers (stung -> swell at frame 21 -> notice_bee message ->
  wait, `m_player_main_stung_bee.c_inc:40-125`). Gives sting sound, swollen face until the next reload,
  "stung" message box + jingle, villagers mention it. Retry each frame until the request returns TRUE; gate like
  `pc_ap_time_change_allowed` (own town, outdoors, not intro/reset/Nook job, `mPlib_able_submenu_type1`).
  Must not send our own death for a forced sting (flag set before the request, cleared at the swell hook).
  Untested risks: indoors/other scenes (gate them out), mid-dialogue (demo mode refuses -> retry), fishing
  (only sets relax_rod.bee_flag; gate out or accept), message 0x17B4 text assumes a bee (fits).
- Instant Resetti now (not at load): not researched; the reset demo spawns from player select, so it would need a
  reload. Not recommended.

## Proposed shape

- apworld: `death_link: DeathLink` (default off) + slot_data `"death_link"`.
- DLL: `death_link` in slot_data; ConnectUpdate with ["DeathLink"] in slot_connected; `ap_send_death`,
  `ap_pop_death`, echo filter by time; offline forced off.
- Send: one-line hook at `m_player_main_stung_bee.c_inc:78` -> `pc_ap_on_bee_sting()`; sends unless the sting was
  forced by a received death. Cause e.g. "was stung by bees".
- Receive (`pc_ap_tick`): toast + force a sting when allowed + mark the death pending; mode-0 save keeps
  `reset_code` armed while pending (hook in `pc_save_pre_write_side_effects`, `pc_m_card.c:247`).
- Decomp touch: 1 line in `m_player_main_stung_bee.c_inc` (MWCC-safe `#ifdef TARGET_PC`); rest is port-side.

## Open decisions

1. Send triggers: bee sting only (recommended), or also pitfall / Resetti?
2. Receive: Resetti on next load + forced sting + toast (recommended), or a subset?
3. Does a DeathLink Resetti ignore the "Disable Resetti" setting?
4. Increment `reset_count` for DeathLink Resettis, or leave it alone (no escalation)?
5. Deaths received with no town loaded: apply at next load, or drop?
6. Several deaths before the next load: one Resetti total (recommended) or count them?

---
_Migrated from the legacy notes repository (research/deathlink.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
