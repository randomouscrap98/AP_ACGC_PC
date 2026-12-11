# Map divination (0.5.5)

Settings > Gameplay "Map divination" (`map_divination`, default on; `pc/src/pc_map_divination.c`). The town map's
acre bubble also shows a smile after residents who are home, `Dig Spots: N` (buried items: deposit bit + an item, i.e. the cracks: fossils, gyroids, player-buried; no hole check since collision isn't loaded indoors; 2026-10-31, was ITM_FOSSIL anywhere) and `Walking:` (villagers
outdoors there, wrapped, later rows indented). Two hooks in `src/game/m_map_ovl.c` (`mMP_set_win_dl`: bubble
segment; end of `mMP_set_dl`: text). Harness: `tests/ui_shot/map_run.py` (fake-data snippet in its header).

## The bubble
- The acre bubble is one quad with a 64x64 IA8 quarter-cloud texture mirrored both ways (`GX_MIRROR`), chosen by
  label count in `mMP_set_win_dl` via `ANIME_3_TXT_SEG`: 0 rows `kan_waku_w1T_model` (waku1a + waku1b stacked),
  1 `kan_win_wakuT_model` (waku2a), 2-4 `kan_waku_w2T..w4T_model` (waku3/4/5). Colour from `anime_4_txt + 0x58`
  (the map's colour segment), vertices `kan_waku_v` (x -142..2; 4 rows: y 48..-96, t 0..128).
- Model units = screen pixels (label offsets match screenshots); the clouds have transparent margins.
- waku5 (4 rows) has lobe valleys at texture rows 45 and 83 (mirror of 45): rows 45..83 = the middle lobe, which
  repeats seamlessly. Taller bubble = top cap (0..45) + N middle lobes + bottom cap (83..128). Top stays at the
  4-row bubble's. 2026-10-31 fix (user: cloud came loose from the tail): the tail is a separate fixed model
  (`kan_win_sakiT_model` in `kan_win_model2`), so the top cap must keep its vanilla size; stretching the bottom cap
  instead raised its side curves into the text. Now both caps keep their size, N = just enough lobes (ceil), each
  squeezed to fit but to no less than half height (more = points on both sides; the bubble grows a bit instead);
  less than the two caps = no lobes, caps at full size (bubble a bit taller than needed). Vertex y rounded, not
  truncated. Measured (real-town harness, outline masks): all our bubbles have the identical top; vanilla bubbles
  (acres with no extra rows) differ by up to ~1 game px per size (0-row lowest). User: leave vanilla ones (2026-10-31). Bubble tops per vanilla model (kan_waku_v): 2 rows 59,
  3 rows 55, 4 rows 48. Harness: map_run.py with the PC_MAP_DIV_TEST block, 0 / 1 / 3 walkers, all acres clean.
- Vanilla 4 rows end 67 px below the label base (19 + 4 x 12), 29 px above the bubble bottom: kept as the margin.
- Font: `mFont_GetStringWidth(..., cut = TRUE)` is the proportional width (FALSE = 12 per char). Names are padded
  with spaces (vanilla's scale counts them; the smile goes after the trimmed name). Smile = `CHAR_SYMBOL_SMILE` (191).

## Where villagers are (research, code-verified)
- The only per-villager "current acre" is `Common_Get(npclist[i]).position` (index = `Save_Get(animals[i])`);
  `move_actors` never lists town villagers. At boot everyone is at `house_position`.
- Off-screen movement: only `ac_set_npc_manager.c` (town scene only): `aSNMgr_walk_npc` moves the up to 5 walk-slot
  holders (`mNpcW_MAX`) one unit every 7 s toward a goal acre (shrine, an acre with a house, an empty acre, home);
  walkers never enter the player's acre on their own (spawned as guests at its edge). `aSNMgr_force_go_home` puts
  off-screen villagers whose schedule isn't FIELD back in their home acre, without touching `is_home`.
- Spawned villagers: `appear_flag` FALSE, `position` only written back when the actor goes away
  (`mNpc_RenewalSetNpc`), so in town use the live actor (`Actor_info_fgName_search(..., ACTOR_PART_NPC)`).
- `is_home` changes only when an actor walks in / out of the house, so an off-screen villager with an IN_HOUSE /
  SLEEP schedule can still be `is_home = FALSE` (until the player comes by): counted as home here
  (`mNPS_get_schedule_area(&animal->id)->current_type`; schedule slots aren't indexed like animals).
- Villagers never go inside other villagers' houses or the player's: "home" is only their own house.
- Indoors `mFI_Wpos2BlockNum` fails (g_fdinfo is the room): the acre is computed from the world position
  (`pos / mFI_BK_WORLDSIZE_*_F`, 1-based like blocks). Indoors the positions are the snapshot from leaving town.

## Unverified
- Real (not faked) walking villagers on the map: no harness run had any outdoors (new towns start with everyone at
  their house). The fake-data runs show the layout.

---
_Migrated from the legacy notes repository (research/map_divination.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
