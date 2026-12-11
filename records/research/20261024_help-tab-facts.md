# Help tab facts (2026-10-24, code reading only)

Candidate facts for a "Help" tab in the AP text client (plan.md "Help tab in the text client"). Verified in code by a
research pass, spot-checked by Claude where marked; nothing seen in game. "(unverified)" = only partly confirmed.

## Bugs
- One bug roll per acre, when you enter an acre with no live bug; one species (or nothing) per roll. Sea acres between town and island: none. `src/actor/ac_set_ovl_insect.c:1078-1093`, `ac_insect_clip.c_inc:105`
- If an acre's list totals < 100, the remainder is "no bug". Winter (Dec-Feb) vanilla: pill bug 5 + mole cricket 10 + bagworm 2 -> ~83% of entries spawn nothing. `ac_set_ovl_insect.c:1706-1711, 755-759, 843-962`
- Town rating ranks 0/1/2 scale all bug weights x0.5/0.75/0.875. `ac_set_ovl_insect.c:1680-1735`
- Red dragonflies and fireflies come 6-8 at once; everything else alone. `ac_set_ovl_insect.c:23-65`
- No bug uses the outer 2 tiles of an acre. `ac_set_ovl_insect.c:1427, 1960`
- Tree bugs (cicadas, beetles, stag beetles, purple butterfly, bagworm, spider; cockroaches too) only on fully grown trees: plain, cedar, golden, money/furniture/lights trees, fruit trees only while bearing fruit. Never palms, bee trees, saplings, picked fruit trees. Rain doesn't matter. `ac_set_ovl_insect.c:1523-1545`
- Bagworm / spider hide in a tree: shake (only plain/cedar/golden with nothing in it) or chop it. One in a fruit/money tree only comes out by chopping (unverified). `bg_item_common.c_inc:1144-1148`, `ac_ins_mino.c:104-115, 190-200, 309-316`
- Cicadas / beetles fly off on tree shake or net/shovel/ball scare. `ac_ins_kabuto.c:160-176`, `ac_ins_semi.c:198-207`
- Flower bugs only on grown pansies/cosmos, never tulips. Ladybug, spotted ladybug, mantis: not in rain. Snail: rain only (thunderstorm = heavy rain counts, `m_kankyo_weather.c_inc:129-131`; snow doesn't). The acre needs at least one inner flower with nothing buried under it; then any inner flower can be used. `ac_set_ovl_insect.c:1417-1445, 1928-1929, 1960-1966`
- Butterflies (common, yellow, tiger): never in rain; on a flower, or flying free if the acre has no flowers. `ac_set_ovl_insect.c:1829-1851`
- Pill bug: under a plain rock (not the money rock); hit it with shovel/axe. `ac_set_ovl_insect.c:1937`, `ac_ins_dango.c:64-76`
- Mole cricket: underground on an empty diggable tile; dig that exact spot (chirp = vanilla hint). `ac_set_ovl_insect.c:1572-1584`, `ac_ins_kera.c:132`
- Pond skater: only acres with the river lake, or with no river/waterfall/sea (ponds). `ac_set_ovl_insect.c:1870-1890`
- Firefly: over any water tile. `ac_set_ovl_insect.c:1468-1475`
- Crickets / grasshopper need "bush" ground tiles; locusts grass, soil or bush ("bush" look in game unverified). `ac_set_ovl_insect.c:1452-1466`
- Candy or a spoiled turnip lying in the acre (not rain/snow) replaces the whole roll with ants/cockroaches. Ants only from those; outdoor cockroaches also on trees/flowers. `ac_set_ovl_insect.c:1178-1191, 2042-2048`
- Bees: not in the spawn tables. 6 AM update gives each of the 5 acre columns without a bee tree one; no month check. Shaking drops the hive + bee, the tree becomes normal. `m_all_grow_ovl.c:995-1012`, `bg_item_common.c_inc:1047, 1149-1155`
- House cockroaches can't be netted, only stomped (`ac_house_goki.c`).
- Bug nervousness: nearest moving thing within 3 tiles adds stress by how far it moved that frame; standing still calms. `ac_insect_move.c_inc:120-199`
- Not in this game: dung beetle, snowball, cicada shell.
- Tables: `l_insect_month` (`ac_set_ovl_insect.c:843`). Slots 23-4 (wraps), 4-8, 8-16, 16-17, 17-19, 19-23 (`include/ac_set_ovl_insect.h:70-80`). Next month's list blends in over a 5-day window starting 0-5 random days early (`ac_set_ovl_insect.c:1110-1175`).
- Island: one list all year (`ac_set_ovl_insect.c:761-840, 965`); island tree qualification unverified.

## Fish
- One roll per acre entry if no fish alive; river/sea acres or acres with a pond. Unfit fish rerolled; town rating scales like bugs. `ac_set_ovl_gyoei.c:1712-1742, 1343-1430`
- List per acre: touching the sea (incl. the river-mouth acre) = sea list; river acres (incl. lake, waterfall) = river list; other water = pond list. `ac_set_ovl_gyoei.c:2128-2154`
- Lake only: brook trout, giant catfish, giant snakehead. Waterfall tiles only: large char. `ac_set_ovl_gyoei.c:1300-1328, 1481-1487`
- Sea fish need deep water (not sand, depth >= 20). `ac_set_ovl_gyoei.c:1491-1513`
- Ponds: fish only Apr 1 - Sep 15; Sep 1-15 crawfish only. `ac_set_ovl_gyoei.c:1179-1192, 783-785`
- Salmon: Sep 1-15 only in the river-mouth beach acre, Sep 16-30 in normal river acres. `ac_set_ovl_gyoei.c:771-827, 1146-1159, 1315-1322`
- Jellyfish Aug 16-31 only, sea bass absent then (back Sep 16). `ac_set_ovl_gyoei.c:639-718, 777-781`
- Coelacanth: sea (or island) in rain, any month, never 9-16; snow doesn't count; weight 2 vs ~33 for the rest. `ac_set_ovl_gyoei.c:1966-1974`
- Shadow sizes `ac_gyoei_type.c_inc:8-55`. Shortest hook windows (~0.33 s): coelacanth, barred knifejaw; longest ~1.5 s. `ac_gyo_test.c:63-66`
- Trash replaces a fish 1 in 20, only with a free pocket slot. `ac_gyo_test.c:604-614`
- Scaring: running within ~2.75 tiles; axe/net/shovel hit within ~3.75 tiles. `ac_gyo_test.c:365-377`
- Tourney: lake/bridge/waterfall acres use the bass-only list on 75% of rolls. `ac_set_ovl_gyoei.c:1900-1921`
- Island: sea bass, red snapper, barred knifejaw, coelacanth in rain; no exclusives. `ac_set_ovl_gyoei.c:1127-1143`
- Tables `r_month`/`s_month`/`p_month` (`ac_set_ovl_gyoei.c:1146-1192`), split at day 15/16. Slots 21-4 (wraps), 4-9, 9-16, 16-21; morning and evening share a list (`include/ac_set_ovl_gyoei.h:26-29`, `ac_set_ovl_gyoei.c:91-96`). Same 5-day blend at each half-month.

## Fossils
- 6 AM tops the town up to 5 buried fossils, max one per acre column; never in acres with a player house, shrine, station, lake, dump. Undug ones stay. `m_museum.c:562-601, 478-485`, `m_all_grow_ovl.c:3148-3171`
- Only unidentified "fossil" is buried; identity rolled at mail appraisal (up to 3 replies per player). Vanilla: 50% single, 50% dinosaur part; repeats possible. `m_museum.c:69-77, 299-330, 358-363`, `m_shop.c:2021-2026`
- Blathers in person: separate dialogue for unidentified fossils (msg 0x2F65, text unchecked). `ac_npc_curator_move.c_inc:683`
- All buried things share one crack; mole crickets show none.
- Gyroids: rain -> fine weather buries up to 3 at the next 6 AM. `m_kankyo_weather.c_inc:495-497`, `m_all_grow_ovl.c:2483-2526`

## Shells
- Only wet-sand wave tiles on the 5 town beach acres (and island); max 4 per acre (20 total), lying shells count. `m_field_info.c:3010-3047`, `include/m_field_info.h:51-52`
- Game load refills to the cap; then one shell every 10 minutes (on minutes divisible by 10), never into your current acre; shells stay until picked up. `m_field_info.c:2995-3006, 3059, 3291-3310`
- 25% rare (conch, white scallop), else one of 6 common; island rare list includes coconuts. `m_field_info.c:3167-3215`

## Port changes
- Critter Odds normalized/dynamic: equal species shares, dynamic wanted x6; lake/waterfall-only fish 3/4 of their acre's rolls; bug lists floored at 50 of 100 (fixes empty winter). `pc_ap_museumsanity.c:421-526, 604-636`
- Bug Availability progressive: locked roll = nothing; no bee trees before Tree Bugs; town only. `pc_ap_museumsanity.c:691-701`, `m_all_grow_ovl.c:998-1002`, `pc_ap_logic.c:1443-1483`
- Fish Availability progressive (pass contents `museum_data.py:140-192`): locked roll = nothing; tourney basses need river items; town only. `pc_ap_museumsanity.c:555-578`, `pc_ap_logic.c:1423-1441`
- Fossil availability/odds replace the vanilla appraisal pick; progressive buries nothing before the first series item. `pc_ap_museumsanity.c:313-391`, `m_museum.c:568-573`
- Turnips Never Spoil: no spoiled-turnip ants/cockroaches. `m_all_grow_ovl.c:330-338, 3060-3065`
- Easier Critter Catch, No Fishing Trash, Hidden Bug Hints (10 tiles), Shellsanity 20%, coconuts 2%: see CLAUDE.local.md; refs `pc_ap_qol.c:78-111`, `pc_ap_logic.c:761-771`, `pc_ap_shells.c:5-11`.
- **Timesanity stops the 10-minute shell refill (Claude verified).** The frozen clock sits at HH:00:16, so
  `mFI_CheckSetShell` (`m_field_info.c:3003`, minute % 10 == 0) is always true, and `mFI_SetShell`'s `set_flag`
  latches after the first refill (`m_field_info.c:3306-3313`). The beach only refills on load (a new date via
  Date & Time reloads; an hour-only change doesn't). Matters for Shellsanity + Timesanity. Not decided whether to
  change it.
- Weather fixed per town + date (rain-only critters predictable). Island closed in AP: island facts offline only.

---
_Migrated from the legacy notes repository (research/help_tab_facts.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
