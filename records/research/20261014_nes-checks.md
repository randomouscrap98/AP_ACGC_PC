# NES games as items + checks inside them (research 2026-10-14, for v5; was v4 before 0.3.1 became 0.4.0)

Two subagent sweeps (code + web); file:line from the code sweep, URLs from the web sweep. Not built.

## Items and ROMs (code)
- 19 NES furniture items, ftr 0x36A-0x37C, item id `0x1000 + ftr*4` = 0x1DA8..0x1DF0 (`include/m_ftr_def.h:883`).
  Item -> game number via `fFC_game_table` (`ac_famicom_common.c:85,93`) -> `current_famicom_rom` (`m_scene.c:580`)
  -> `famicom_init`; `select_game` (`famicom.cpp:1731`) takes the rom_no-th file of `famicom.arc` /FAMICOM/GAME by
  archive order; name/tags from `tags_table_table` (`famicom_nesinfo.cpp:425`).
- Order (COMMONnn -> game nn+1): 00 Clu Clu Land, 01 Balloon Fight, 02 Donkey Kong, 03 DK Jr Math, 04 Pinball,
  05 Tennis, 06 Golf, 07 Punch-Out, 08 Baseball, 09 Clu Clu Land D, 10 DK3, 11 DK Jr, 12 Soccer, 13 Excitebike,
  14 Wario's Woods, 15 Ice Climber, 16 Mario Bros, 17 Super Mario Bros, 18 Legend of Zelda.
- Vanilla sources: Event list (00,01,04,06: Redd, Saharah, Wendell, Gracie, board, tree, fishing prize); Lottery
  (02,03,05,13: raffle + same); Xmas card = Balloon Fight (`m_npc.c:1941`); birthday = Donkey Kong
  (`ac_present_demo_move.c_inc:7`); island only (08, 14; `m_shop.c:2330`); passwords 00-14 (`pswd_famicom_list.c`);
  15-18 (Ice Climber, Mario Bros, SMB, Zelda): no in-game source (SpecialPresent list never drawn; e-Reader/cheats).
  Punch-Out, CCL D, DK3, DK Jr, Soccer: passwords only. Island closed in AP -> Baseball / Wario's Woods passwords only.
- Not in Catalogsanity (not in the A/B/C lists, `gen_catalog_data.py:31`); the picker leaves Event/Lottery picks vanilla
  (`pc_ap_logic.c:471`).
- At `pc_fixnes_init` (`famicom.cpp:2356`) the game is `famicomCommon.rom_no` (1-19), also GID tags ("SM", "ZL").
  iNES header at `nesromp[0..15]`; CRC over `nesinfo_data_size` (not `nesrom_buffer_size`, padded). ROM file names /
  revisions unverified (no disc in the sandbox): hash them before trusting RAM maps.
- fixNES: `Main_Mem[0x800]` static (`pc/lib/fixnes/mem.c:33`) -> needs a getter; `pc_fixnes_frame` = one frame.
  `fm2play.c` is a no-op stub (no movie playback). Input: P1 only, `pc_fixnes_set_input`. Main RAM already copied
  every 2 frames for high scores (`pc_fixnes_sync_wram`). Battery saves (Zelda, Wario's Woods) go to a separate
  per-town file `DobutsunomoriP_F_SAVE.sav` (`famicom.cpp:2908-2985`), not the AC save.

## RAM maps and candidate checks (web; revisions unconfirmed, verify with a RAM probe)
Demo/attract mode is the main false-trigger risk: every check needs a "really playing" guard. Fallback idea:
require real pad input since the last title screen.
- SMB (Data Crystal "(JU) PRG0", disassembly gist 1wErt3r/4048722): OperMode $0770 (0 title/demo, 1 play,
  2 victory, 3 game over), world $075F, level $075C (0-based), score $07DD-$07E2. Checks: reach 1-2/2-1/4-1/8-1
  (with $0770==1), beat the game ($0770==2, unverified only in world 8), score >= 50,000.
- Zelda (core AP connector_tloz.lua, Rom.py; US PRG0 md5 337bd6f1a1163df31bf2633665589ab0): mode $0012 (5 play,
  0x13 ending), triforce $0671 bits, sword $0657, items $0657-$0666, hearts $066F high nibble. No gameplay demo.
  Checks: triforce pieces 1-8, sword levels, heart containers 5/8/12, raft/ladder/bow, beat Ganon.
- Donkey Kong (Data Crystal): demo $0058, zone $0053, loops $0054. Checks: clear 25m/75m, 1-2 loops, score.
- Balloon Fight (LuigiBlood disassembly, US): demo $003A, phase $003C, bonus $00C8, mode $0016. Checks: phases
  4/8/12, finish a bonus phase, Balloon Trip score.
- Ice Climber (cyneprepou4uk disassembly): demo $0053, mountain $0059 (selectable: count clears in a run, not the
  number), bonus $0362. Checks: clear 1/3/8 mountains in a run, vegetable in a bonus stage.
- Mario Bros (Data Crystal): phase $0041, bonus coins $04B5; no documented demo flag (probe needed).
- Excitebike: race/finish flags $004F/$0052; course, qualify result and demo flag undocumented (probe needed).
- TASVideos movies exist for SMB, Zelda, Excitebike, Balloon Fight, Mario Bros, Donkey Kong (must match AC's
  ROMs); unusable until fm2 playback is restored or a small input-feeding test harness is written.

## ROM identities (measured 2026-10-14, `ignore/claude/tools/nes_dump/nes_dump.py`)
Extracted from the user's disc (famicom.arc), headerless MD5 vs No-Intro (table via
gist.github.com/sethmlarson/1fa8c95b9f7afbdb85252e4d321b1d5b). All 18 iNES files match an entry (10 = Clu Clu Land D
is an FDS .qd, skipped). AC headers differ from the cartridge files, so compare headerless.
- Stock: Super Mario Bros. (World) (crc d445f698), Balloon Fight (USA) (401349a8), DK Jr. Math, Punch-Out!!, DK3,
  Golf, Soccer, Wario's Woods, Ice Climber.
- AC builds ("(Animal Crossing)" in No-Intro): Donkey Kong (World) (Rev 1) (9d779b08, 40 KB vs 24 KB cart), Zelda
  (USA) (Rev 1) (46e0d37d), Clu Clu Land, Pinball, Tennis, Baseball, DK Jr., Excitebike, Mario Bros.
- Slice 1: SMB + Balloon Fight maps/movies should fit as-is; Donkey Kong + Zelda need checking (Zelda AP = PRG0,
  ours is Rev 1 AC).

## Headless harness (built 2026-10-14, `ignore/claude/tests/nes/`)
`run.sh rom.nes [movie.fm2] [--frames N] [--watch a,b,..] [--every N]`: builds nes_harness.exe (includes the
port's real `pc/src/pc_nes_fixnes.c` + vendored fixNES, same flags as pc/CMakeLists.txt; mingw + wine), plays an
FCEUX .fm2 movie (port 0) and prints watched RAM bytes on change. fixNES already has `memGetMainMem()` (no
vendored change needed for RAM reads). Movies live in `ignore/out/tests/nes/movies/` (gitignored), from
`https://tasvideos.org/<id>M?handler=Download` (zip; retry on 503).
- fm2 column order is `RLDUTSBA` (T = Start, S = Select). fm2 romChecksum = base64 of the headerless MD5.
- fixNES blocks Left+Right / Up+Down (`pc/lib/fixnes/input.c:46`); FCEUX doesn't, and TAS movies use it (SMB
  frame 197). The harness builds a sed-patched copy without the block; the game keeps the original.
- Verified with SMB "warps" TAS 1715M (HappyLee, romChecksum = our ROM): plays through, $0770 0->1 at frame 42,
  world/level $075F/$075C 1-1 -> 1-2 -> 4-1 -> 4-2 -> 8-1..8-4, $0770 = 2 (victory) at frame 17867 in world 8.
  So the SMB RAM map and "beat the game = $0770==2 && $075F==7" hold. A frame-0 `|1|` (soft reset) in the movie
  makes no difference.

## TAS sync on the other slice games (2026-10-14)
- Donkey Kong (AC build) + Phil's 1352M (fm2 romChecksum 6d4a94c3..., stock Rev 1): desyncs. Game starts on time
  (Select frame 6, Start frame 7; lives $0404=3), Jumpman dies ~37 frames after moving (frame 531), never leaves
  25m ($0053=1). No offset -3..+10 helps. Cause unknown: AC build changes or fixNES timing (no stock ROM to compare).
- Zelda (AC build) + chatterbox "all items" 7565S (romChecksum d3f45393..., author: syncs on all US revisions):
  syncs through the title and the wooden sword ($0657=1 at frame 4008), then drifts (Link dies, $0012=0x11, frame
  6342). Mode $0012=5 in play confirmed.
- Balloon Fight: only 2-player TAS movies exist (4850M, BizHawk .bk2; older 4813S). fixNES has no player-2 input
  (`inputGetP2` returns nothing), so the harness would need P2 support (and bk2 parsing) first.
- So far only SMB (stock ROM) fully syncs. Options: short hand-made movies per check (enough to verify RAM
  conditions), test a stock-ROM TAS of another game to tell emulator vs AC-build differences apart, or rely on the
  user's in-game runs.

## Extra detail (from the 2026-10-14 sweeps, kept so it isn't re-researched)
- Related furniture: `FTR_KOB_DISKSYSTEM8` (0x1DF4) passes rom 0 = memory-card game picker (`ac_my_room.c:2114`;
  on PC `./nes_roms/*.nes`, sorted, `famicom.cpp:43-88,1277`); `FTR_HAYAKAWA_FAMICOM` (0x1FBC) passes 20 ("FDS LoZ").
- Input: `famicom.cpp:2520-2536` maps `wp->pads[0]` (X/Y = turbo A/B), player 1 only. Ordinary passwords reject NES
  items (`m_mail_password_check.c:1094-1096`); villagers refuse them (`m_npc.c:3103`); e-Reader card-E hit gives one
  of the first 8 (`m_npc.c:7055`); HUKUBUKURO_PRESENT branch (`m_tag_ovl.c:5168`) seems unused.
- SMB more: lives $075A, hard mode $076A, world-select flag $07FC (after beating it), AreaNumber $0760 (Data Crystal
  mislabels it "level"), score $07DD-$07E2 (one BCD digit per byte).
- Zelda more (AP connector_tloz.lua / Rom.py, Data Crystal): level $0010 (0 = overworld), room $00EB, raft $0660,
  ring $0662, ladder $0663, maps/compasses $0667-$066A, quest per slot $062D-$062F, room "item taken" bit 0x10:
  overworld $067F-$06FE, levels 1-6 $06FF-$077E, 7-9 $077F-$07FE. $0677-$067B are AP-patch-only (don't use).
  AP Zelda client sends goal on gameMode 19 (`Zelda1Client.py:274`).
- Donkey Kong more: P1 zone $0400, P1 lives $0404, P1 score $0025-$0027 (BCD).
- Balloon Fight more: P1 lives $0041, P1 score $0003-$0007 (tens digit first). Source: LuigiBlood disassembly
  (github.com/LuigiBlood/balloonfight_dis, BalloonFight_PRG.asm lines 47-55, 116).
- Ice Climber: lives $0020, game mode $0058, completed mountains $0056, bonus counter $0360, vegetable $0362, score
  $0F70-$0F73 (mirror of $0770). Mario Bros: lives $0048, Game A/B $003A, bonus state $04B0, score $0095-$0097.
  Excitebike: timer $0408-$040F (also $68/$69), score $0627-$062C, $00B0 = lane (not course).
- Sources: datacrystal.tcrf.net/wiki/<Game>/RAM_map, SMB disassembly gist 1wErt3r/4048722, cyneprepou4uk
  NES-Games-Disassembly (Ice Climber, Excitebike). TASVideos: SMB 1715M (syncs), DK 1352M, Zelda 7565S (all items,
  PRG1 page Games/12/Versions/View/3822), Balloon Fight 4850M (bk2) / 4813S, Excitebike (Lord_Tom), Mario Bros
  (Spikestuff 1P/2P); Ice Climber only user files.

---
_Migrated from the legacy notes repository (research/nes_checks.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
