# Cosmetic randomization (songs, sound effects, colors), research 2026-10-16

User idea: shuffle BGM, SEs and colors per seed (slot_data) or per save. Code reading only, nothing run.
Line numbers: main repo at `6535ebc8`. `game64` = `src/static/jaudio_NES/game/game64.c_inc`.

## 1. Songs (BGM)

### How a song gets chosen
- Every song request goes through the BGM manager `m_bgm.c` (priority stack "ps", categories field-norm, field
  event, room, demo, fanfare, wipe, quiet...). Callers only push/delete entries
  (`mBGMPsComp_make_ps_fanfare/demo/happening/room/fieldSuddenEv`, `m_bgm.c:1981-2152`; ~30 call sites in
  `src/game/m_player_main_*`, `src/actor/*`).
- Hourly town music: `mBGMFieldNorm_bgm_num_get(hour)` (`m_bgm.c:1308`), table hour -> id 1..24.
- Shops: `mBGMRoom_make_scene_bgm_shop_get` (`m_bgm.c:480`): 44/37/38/39 (Nook 0-3), "closing soon" 79-82.
- Other rooms / events: `mBGMRoom_make_scene_bgm` (`:512`), field schedule events (`:886-1290`, New Year
  countdown, fireworks, ...), messages (`mMsg_bgm_num[]`, `m_msg_sound.c_inc:210/236`), K.K. live
  (`ac_mikanbox_clip.c_inc:149-154`, `bgm_no_proc`), Kapp'n (`ac_boat_demo_move.c_inc:294/323`), records in the
  house (`ac_my_room.c:1136/1158`, `make_ps_room(md_no)`).
- **One exit to the sound engine**: `mBGMPsComp_Start_main_inform_sound` (`m_bgm.c:1865`) ->
  `sAdo_BgmStart` / `sAdo_BgmCrossfadeStart` (`src/audio.c:50` / `:233`). Nothing else in `src/` calls them
  (only `pc_sound_test.c:69`).
- Engine: `Na_BgmStart` (`game64:1912`) buffers the id; `Sou_BgmStart` (`game64:1444`) plays
  `SEQ_TABLE[Sou_BgmTenkiConv(id)]` (`game64:125`, `:648`). The crossfade path (`Sou_SpecialRoutine06`,
  `game64:1557`) also calls `Sou_BgmTenkiConv` itself.

### Remap point
- **Recommended: `src/audio.c:50` and `:233`** (one `#ifdef TARGET_PC id = pc_cosmetic_bgm(id);` each). Below
  `m_bgm`, so its own id logic stays vanilla: `mBGM_check_MD` (`:241`), the talk-volume ignore list (`:251`),
  `mBGMPsComp_execute_bgm_num_get` (K.K. waits for "his" id, `ac_npc_totakeke_think.c_inc:32`), fanfare deletes by id.
  Above `Sou_BgmTenkiConv`, so weather variants follow the new id (snow/sakura are subtrack mute masks per hourly
  song `BGM_MUTE_TABLE_*[id-1]`; `sou_tenki == 1` swaps ids 1-24 for 0x45 BGM_RAIN, `game64:648-671`).
- Alternative: a remapped copy of `SEQ_TABLE` (port-only data). Rejected: the special id ranges in
  `Sou_BgmStart` (below) are checked on the id, not the sequence, so mixing groups would break silently.
- Sound test must bypass (it boots without a save; just only remap when a save/settings are loaded).

### Song ids (enum `include/audio_defs.h:346-532`, `SEQ_TABLE` decoded)
| ids | what | swap? |
|---|---|---|
| 1-24 | hourly town | **yes, among themselves** (best first target; weather masks follow) |
| 37-39, 44 / 79-82 | Nook shops / closing-soon versions | yes, as pairs (shop k <-> its late version) |
| 25, 26, 41, 45, 62, 88, 89, 91, 77 | Crazy Redd, fortune teller, post office x2, police box, museum, Able, island, igloo | yes, a "building" pool (guess: all loop) |
| 30, 36, 53-57, 61 | harvest, NY day, Halloween, Xmas eve, fireworks, cherry blossom, NY party/morning | probably; loops (guess) |
| 27, 28, 29, 60 | sports fair: aerobics, footrace, ball toss, tug of war | **no for 27** (NPC dance on rhythm, guess); others maybe |
| 31-35, 59 | New Year countdown 1h..now, wish | **no** (timed to the clock) |
| 40, 46, 66, 68, 73-76, 78, 65, 67 | dig/catch fanfare, save, Resetti x2, bee stung, chores done, debt paid, all bugs/fish, enter house, bee chase | jingle pool only (one-shots). Fanfares stay until the caller deletes them (`m_player_main_notice_net.c_inc:98/199` etc.), so a loop in a jingle slot plays until the message closes (ok); a jingle in a loop slot plays once then silence (bad) |
| 42-43, 47-52, 63-64, 70-72 | intro / train / title | skipped in AP; leave |
| 83-87 | Nintendo logo | **no**: not a sequence, `Sou_BgmStart` fires SE `NA_SE_16F+n` (`game64:1459`) |
| 92-121 | Kapp'n songs (+ 112-121 port-switched parts, `game64:1454`) | **no**: lyrics/2nd part are synced to the sequence |
| 128-182 | K.K. records (MD) | only among MD: `Sou_Na_BgmStart` zeroes group volume for MD (`game64:1537`), then the record player position sets it (`Na_MDPlayerPos`, `game64:3436`); a non-MD song would play at full volume everywhere |
| 192-249 | K.K. live (seq 0-57) | **no** recommended: show ends by staff-roll markers (`Na_StaffRollStart` `staff.c:17`, `section_chk_proc`), live <-> live would work technically but the record he gives (`ITM_MINIDISK_START + song`, `ac_npc_totakeke_talk.c_inc:35`) no longer matches what you heard; AP goal fires on start (`ac_mikanbox_clip.c_inc:154`), unaffected either way |
| 0, 58, 90, 108-111, 122-127 | silence, "hazure", unknown | leave |

Not verified: which non-hourly ids loop vs end (ROM sequence data); listen with `--sound-test` Songs tab to
classify before building pools.

## 2. Sound effects

- Paths (`src/audio.c`): `sAdo_SysTrgStart` (`:57`, UI/system), `sAdo_OngenTrgStart` (`:135`, positioned),
  `sAdo_FloorTrgStart` (`:157`), walk (`:61-91`), level/loop SEs `sAdo_SysLevStart` / `sAdo_OngenPos`
  (`:117`, `:125`), voices `sAdo_VoiceSe` (`:97`), furniture instruments, rhythm.
- All **trigger** SEs end in `Sou_TrgStart` (`game64:800`): callers `Na_SysTrgStart` (`:1929`), `Sou_WalkSe`
  (`:1973`), `Sou_PosTrgStart` (`:3122`, from `Na_OngenTrgStart` `:3214` and floor `:3282`). One remap point:
  top of `Sou_TrgStart`, before the variant switch (`:814-843`, ids that get +rand&1 / +rand&3), so variants
  follow the new id. After `Na_SysTrgStart`'s id special cases (`NA_SE_KOKORO_TOGURU` debounce, `NA_SE_424`,
  `SENTAKU_KETTEI` timer, `:1939-1965`), which keeps them vanilla.
- Id layout: bits 12-15 flags (MONO -> subtrack 14, reverb, echo, singleton; `audio_defs.h:15-18`), bits 0-11
  the effect. Flags belong to the call site, not to a table: a remap should change only the low 12 bits and only
  inside groups called with the same flags (needs a call-site survey; open work).
- Footsteps (`NA_SE_FOOTSTEP_*`, `audio_defs.h:331`): the walk code adds +10/+20/+30/+40 to the id
  (`game64:1990-2006`), so footstep ids must stay out (or be remapped as whole blocks).
- Keep out (gameplay cues or clarity): menu cursor/confirm/cancel/page (0x000-0x03F area: `NA_SE_CURSOL`,
  `SENTAKU_*`, `PAGE_OKURI`, `MENU_*`), fish bobber nibble/bite `NA_SE_10B/10C` (`ac_uki_move.c_inc:535/598/858`),
  mole cricket `0x44/0x45`, cicada cries `SEMI*_CRY`, bee/mosquito buzz, money rock, tool hits that signal results
  (`AXE_HIT`, `SCOOP_*_HIT`), K.K./town tune notes `NA_SE_NOTE_*`, register/coin.
- Sensible pools: item/tool flavour (swings, eat, wear, drawers, furniture clean-up), ambient object sounds,
  fireworks `HANABI0-3`. Honest guess: SE shuffle mostly reads as "broken" rather than fun; a small "silly
  pool" of chosen ids is likelier to be enjoyed.
- Cheap extras: **town tune** (`mMld_SetDefaultMelody`, `src/game/m_melody.c:6`, 16 notes, called from new-town
  init `m_start_data_init.c:227`, `:336`): random tune per seed is one save write in `pc_ap_newgame_town`. Villager voices
  (`Na_VoiceSe(..., s16 voice, ...)` `game64:2557`): a voice remap may be possible, not traced.

## 3. Colors

### Cheap: data the game already picks (one save/runtime field)
- **Player house roof**: `homes[i].outlook_pal` / `next_outlook_pal`, 12 palettes (`m_home_h.h:58-70`, `:164-167`),
  new town sets house i -> palette i (`m_start_data_init.c:236-237`, `m_home.c:258`), drawn via
  `aSTR_PAL_MYHOME_A + pal` (`ac_my_house.c:164`). Write in `pc_ap_newgame_house` (`pc_ap_newgame.c:139`). Roof
  paint at Nook's still works.
- **Villager house roofs**: `npclist[].house_data.palette` from static `house_list[npc]` (`m_npc.c:2854`), used
  as `aSTR_PAL_HOUSE1_A + pal + shape*5` (`ac_house.c:220-222`): 5 palettes per shape. `npclist` is rebuilt at
  load, so a seeded remap there is not saved and stays stable (decomp hook).
- Station (`train_station` 0-14, existing), grass shape (existing), stationery (`letter_paper`, existing).

### Medium: RAM palettes loaded by code (post-load hook, 16-entry RGB5A3)
- Player face/skin palette: `mPlib_change_player_face_pallet` (`m_player_lib.c:1271-1281`) copies from ROM into a
  RAM bank and already has a `TARGET_PC` byte-swap hook; a hue shift of chosen entries (hair?) fits there.
  Which entries are hair/eyes/skin: unknown, needs a dump. Sunburn picks other palettes (`:1002-1019`), same path.
- Player shirt palette: `mPlib_change_player_cloth` (`:1253-1267`), same pattern; but the shirt is an item, a
  recolor would make it differ from its icon/catalog (guess: not worth it).
- Villager body: `gDPLoadTLUT_Dolphin(gfx++, 15, 16, 1, draw_tex_p->palette)` (`ac_npc_draw.c_inc:278`) points
  at ROM data: needs a per-villager shifted copy (static buffer per npc, stable pointer for the TLUT cache,
  `pc_gx_texture.c:13-19`). Villager clothes: `:300/304`.

### Global (port renderer)
- Every CI4/CI8 palette goes through `build_palette` (`pc/src/pc_gx_texture.c:490`); the texture cache key
  includes the TLUT hash (`:81`, `:104`). A hue rotation there recolors all paletted textures at once, but not
  RGB5A3/CMPR/I4 textures or vertex/prim colours: likely an inconsistent look (guess, untested). Selective by
  TLUT hash is possible (texture pack already computes Dolphin hashes, `pc_texture_pack.c:1-6`) but needs a hash
  catalogue: overcomplicated for a cosmetic.
- Menu window colours are mostly `gsDPSetPrimColor/EnvColor` inside ROM display lists (few in code, e.g.
  `m_inventory_ovl.c:1190/1589-1605`); emu64 handles them globally (`emu64.c:4301/4363`), no per-menu hook.
  Port UI (pause menu, overlay, `pc_text_draw.c:175`) is our code: trivial to theme, but that is a setting, not
  randomization.
- Text colours in dialogue come from message data control codes; not worth touching.

## 4. Existing overlaps and how options reach the game

- Already cosmetic slot_data: `face`, `gender`, `house` (also picks the starting roof colour), `starting_shirt`,
  `town_fruit`, `grass_shape`, `train_station`, `town_day`, `letter_paper`, `letter_sender`
  (`apclient/include/ap_slotdata.h:59-75`). Parsed in `apclient/src/ap_slotdata.cpp:107-109` (pattern:
  `slot_data.value("key", default)`), applied in `pc/src/pc_ap_newgame.c:31-60` (hooks
  `m_start_data_init.c:38/399`, `ac_npc_guide_move.c_inc:839`). apworld side: `options.py:113-140`,
  `town_generation.py:47`.
- Per-save local settings: `pc_ap_settings.c` (`l_settings[]`, `saves/ap_.../ap_settings.ini`, seeded from
  slot_data on first load, AP tab in Settings). Cosmetics fit this better than slot_data: they never affect
  logic, the player can toggle/reroll, and offline mode gets them for free.
- Suggested shape: slot_data/offline json carries toggles + nothing else; the game derives permutations from a
  hash of the save's seed name (same idea as weather per town+date), so the apworld needs no tables.

## 5. Effort (all guesses)

| piece | guess |
|---|---|
| Hourly town music shuffle (1-24) + toggle | 0.5 day |
| Full BGM pools (buildings, events, jingles, shops) | +1-2 days, mostly listening/classifying with `--sound-test` |
| Random town tune | 1-2 h |
| Random player roof + villager roof palettes | 2-4 h |
| SE shuffle (call-site flag survey, exclusions, pools) | 2-3 days; risk of feeling broken |
| Villager body hue shift | 1-2 days (buffers, TLUT cache, check looks) |
| Player hair/skin recolor | 1 day + palette dump probe to find entries |
| Global CI hue shift ("chaos colours") | 0.5 day code, unknown look |

## Open decisions

1. slot_data (seeded by apworld) vs local per-save settings (AP tab, seeded from seed name)? Recommendation: local
   settings, slot_data only gives the initial toggles.
2. First scope: hourly music + town tune + roof colours (cheap, safe), or include SEs/villager colours now?
3. BGM pools: hourly-only, or the grouped pools from the table (needs a listening pass to confirm loops)?
4. Leave K.K. live/records and Kapp'n untouched (recommended), or shuffle within MD/live groups?
5. SE: skip entirely, a hand-picked "silly pool", or a full grouped shuffle with exclusions?
6. Decomp hooks needed (`src/audio.c` x2, `game64` `Sou_TrgStart`, `m_npc.c:2854`, `ac_npc_draw.c_inc:278`):
   all one-line `#ifdef TARGET_PC`; OK?
7. Colours: roofs only, or also villager/player palette shifts (and accept untested looks)?

See also: [`house_and_text.md`](20261008_house-and-text.md) (Nook upgrade flow incl. the roof colour choice, for player roof randomization).

---
_Migrated from the legacy notes repository (research/cosmetic_randomization.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
