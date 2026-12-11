# PAL languages: our own (port + AP) text (2026-10-16)

Part of the PAL languages item (plan.md "PAL languages"; disc/text research in [`other_roms.md`](20261014_other-roms.md)).
Question: every English string the port and the AP glue add or patch, and how to localize it.
Counts are a scripted literal scan of `pc/src`, `apclient/src`, `src/` TARGET_PC blocks, hand-filtered
(log/ini/printf strings dropped). Treat them as approximate. PAL text checks were run with
`ignore/claude/tools/pal_probe/ptext.py` (cached PAL + US text, all 5 languages).

## 1. Inventory (player-visible)

Render path: **F** = game font atlas through `pc_text_draw` (`pc_menu_fixtext`: ASCII only, every byte
>= 128 becomes `?`, `pc/src/pc_menu_util.c:119`). **M** = message engine / letter (game charset bytes,
via `pc_ap_text_to_game`, which also uses fixtext, `pc/src/pc_ap_strings.c:24`). **OS** = native dialog.

| Area | Where | Strings | Words | Path |
|---|---|---|---|---|
| ROM message patches | `pc/src/pc_ap_strings.c:152-214` | 6 number needles, ~10 English text needles, 1 inserted phrase ("Excuse me...") | ~25 | M |
| Kapp'n island msg cut | `src/game/m_msg_main.c_inc:357-369` (12410/12620) | 0 (cuts at button-wait code) | 0 | M |
| Letters | `pc_ap_mail.c:31` header "Dear ," (name at byte 5); goal letter `pc_ap_logic.c:74`; tool letters `pc_ap_tools.c:14,81-89` (3 templates + "net/fishing rod/shovel/tool"); loan letter + sender default from slot_data (`apclient/src/ap_slotdata.cpp:113,115`, apworld `town_generation.py:29-30`); `PC_AP_MAIL_SENDER "AP"` (`pc/include/pc_ap_mail.h:18`) | ~11 | ~50 | M |
| Item name "AP Shell <Mon>" | `pc_ap_shellsanity.c:63-77`, article forced AN `src/game/m_item_name.c:588-593` | 1 + 12 month abbr. | 3 | M (16-byte item slot) |
| Toasts (exe) | `pc_ap_logic.c:450,452,837,944`; `pc_pause_menu.c:150-184` | 10 | ~45 | F |
| Toasts (DLL, server events) | `apclient/src/ap_archipelago.cpp:400-410` ("X completed their goal!", "Hint: ...", "X found their Y", "X sent Y to Z"); reasons `:28,292,338` | 4 templates + 3 | ~25 | F |
| Overlay status + tracker | `pc_ap_overlay.c:64-100,200-317` (WAITING/JOINING/..., "Museum", "Favors", "Loans Paid", "Months", "Mn Dy Ev Ni", "Nt Rd Sv", ...) | ~25 | ~50 | F |
| Pause menu | `pc_pause_menu.c:102-110,356,373-376` | ~14 | ~30 | F |
| Date & Time page | `pc_ap_time_menu.c:117-221` (months, weekdays, slots, "Year/Month/Day/Hour", AM/PM, "%s %d, %d", confirm page) | ~15 own + 23 names | ~60 | F |
| Bugs / Fish page | `pc_ap_critter_menu.c:22-31,158-259` (10 pass names = AP item names, "Acre Score", "Town Rating", "found") | ~10 own + 12 months + 10 pass names | ~50 | F |
| Shells / Catalog pages | `pc_ap_shell_menu.c:11-57`, `pc_ap_catalog_menu.c:71-82` | ~6 + 12 months | ~15 | F |
| Settings menu (5 tabs, keybinds, confirms) | `pc_settings_menu.c:50-131,425-478,945-1135` (AP tab: 17 labels + 17 help lines `:79-116`) | ~110 | ~300 | F |
| Title menu | `src/actor/ac_animal_logo.c:837-838` ("Start Game", "Options", "Quit Game", "Connecting") | 4 | 6 | F |
| Editor typing hint | `src/game/m_editor_ovl.c:2580-2581` (raw `u8` literal through `mFont_SetLineStrings`) | 2 | 8 | font, no fixtext |
| Error boxes | `pc_main.c:457-477` (bad AP config, missing ROM), `pc_crash.c:414-422,520` | 4 + 3 titles | ~70 | OS |
| Sound test (dev) | `pc_sound_test.c:23`, `pc_sound_test_names.c` | 3 + 421 names | ~1200 | F |
| Server text | item/location/player names, refuse reasons (English, from the datapackage / other games) | n/a | n/a | F (toasts), M (plaque name, `pc_ap_logic.c:1158-1171`) |

Total our own player-facing text, sound test excluded: roughly 250-280 strings, ~800-900 words per language.
Not visible / out: `pc_ap_weather_name` (`pc_ap_weather.c:22`, no caller), model viewer, profiler, ini comments,
`pc_ap_settings.c` keys.

Reusable from the ROM text (localized for free once PAL text loads): month names (`mString_MONTH_START`,
`include/m_string_data.h:18`; checked: Gmn "Januar", Spn "enero"), weekdays (`mString_WEEKDAY_START`),
AM/PM, all game item names (catalog/critter pages already use `mIN_copy_name_str`). Note PAL `string.bin` nouns
start with a 19.10 gender tag (`80 08 13 00 0a ...`), so whatever loads them must strip it (converter's job).

## 2. Patches that depend on English content

Verified against PAL text (ptext.py): all 6 loan numbers sit in the same messages in every PAL language,
**including PAL English, with `.` as thousands separator** ("19.800", "148.000"). PAL English keeps every
short-shop-talk needle and Rover's "So,". Select code layout of 5138 (`72 73 71` choices) is the same in all 5.

| Patch | Ref | Depends on | PAL result | Replacement |
|---|---|---|---|---|
| Loan amounts (2078, 2107, 4222, 4226, 11954, 11963) | `pc_ap_strings.c:178-198`, `pc_comma_number :74` | needle "19,800" etc. + `,` formatting | needle missing in all PAL langs -> warn, vanilla amount shown (wrong price) | separator by text region: `.` for PAL (all 5), `,` for US. Index + number only, no words. Trivial |
| Drop "Set clock" (5138 + 40k) | `:102-123` | control codes only (7F 18 select, 7F 11/12 next) | works if the BMG converter emits the same US code bytes | none needed; add a check in the converter tests |
| Rover no-clock (10951) | `:125-135` | page clear code (neutral) + "So," -> "Excuse me..." (English) | page drop works; FR/IT/ES start with "Alors,"/"Ehi,"/... (fine but not reworded); DE has no "So," | per-language needle/replacement pair, or accept the no-op |
| Short shop talk (4249, 4237, 4259, 4250) | `:152-169` | English needles ("That's ", "The price", "It's a steal", "Would you like", "Well, no matter!", " Feel free") | silent no-op in FR/DE/IT/ES (pc_msg_cut leaves the message alone); PAL English OK | per-language needle tables (sentence order differs: Spn 4249 has item + price in one sentence, so "drop the item sentence" can't be cut there); code-anchored cuts only for the "It's a steal" page (from `7F04 CD 7F02` to `7F09`, same structure in Frn) |
| Kapp'n island cut (12410/12620) | `m_msg_main.c_inc:357-369` | button-wait code | works if converter maps `80 05 05 00 00` -> `7F 04` | none |
| Short shop follow-ups / ticket / island refusal | `ac_npc_shop_common.c:2495,2578`, `ac_npc_sendo_move.c_inc:1236` | message numbers only | indices line up in PAL (other_roms.md) | none |
| "AP Shell <Mon>" + article AN | `pc_ap_shellsanity.c:72`, `m_item_name.c:590` | English name + English article table | PAL engine (option c) wants a gender/article per item | per-language name; gender entry if grammar option c lands |
| Mail header "Dear ," + back_start 5 | `pc_ap_mail.c:31-32` | English salutation, hard offset | wrong language | per-language header, compute back_start from the string (index of the name gap) |
| Tool letters "your %s" | `pc_ap_tools.c:81-89` | English possessive + own tool names | DE dein/deine, FR ton/ta, ... | whole sentences per tool per language (3 tools x 3 cases), or tool name from the ROM item table + neutral phrasing |
| Toast "Bells" | `pc_ap_logic.c:450-452` | English currency | clochettes / Sternis / stelline / bayas | translate per language |
| Date strings | `pc_ap_time_menu.c:137-140,216` | US order "Month d, yyyy", 12 h AM/PM | PAL uses d/m order and 24 h (clock window drops am/pm, other_roms.md) | per-language format strings; 24 h for non-US |
| Fixed layout widths | settings label/value columns `pc_settings_menu.c:938-939` (lx 70, vx 200 => ~130 px labels), keybind columns `:1051`, catalog columns `pc_ap_catalog_menu.c:55`, toast/overlay clip 320 px `pc_spantext.c:7`, toast buffer 128 B `pc_ap_overlay.c:37` | English lengths | German labels likely overflow (guess) | measure label widths at runtime (pc_text_width) and place the value column after the widest label; check clipping per language |
| ASCII-only rendering | `pc_menu_fixtext` `pc_menu_util.c:119` | ASCII | any accented translation shows `?`; server names with UTF-8 too | map UTF-8 to game codes with the existing `pc_utf8_to_game_code` (`pc/src/pc_typing.c:37`, Latin-1 range already mapped) |

## 3. Message-engine features our strings use, and PAL grammar

- Patches edit ROM messages in place: number text, select/next-message codes (7F 18/17, 7F 11/12), page clear
  (7F 02), button wait (7F 04), DEMO_ORDER (7F 09) kept. All rely on the converter producing US code bytes.
- Free string 0 = AP sender name on museum plaques (`pc_ap_logic.c:1170`). If the PAL plaque line carries a
  free-string gender code (19.30), the sender name has no gender: first form (masculine). Not checked which
  plaque messages have it.
- Item name slot: "AP Shell <Mon>" is a real item name (16 bytes) used in "You got X" style messages; English
  article AN. Under grammar option a/b (other_roms.md) it just shows the indefinite form; under option c it
  needs a gender per language.
- Letters: plain text, no control codes; only header name gap (`header_back_start`). PAL ROM letters use gender
  codes (mail.bin 500 Frn/Gmn/Spn), ours wouldn't need them if phrased neutrally.
- Menus/overlay/toasts: not the message engine (own span/color codes `AP_CTRL_*`), so PAL grammar codes don't
  apply; only charset + length matter. Toasts mixing server English names into a translated sentence need
  neutral phrasing ("Received: X (from Y)") since articles/gender of foreign item names are unknown.
- Our player-visible text never inserts the player's gender; nothing needs 19.20.

## 4. Localization mechanism options

Language source: whichever PAL text set is loaded (disc/TGC choice belongs to the PAL text work); our strings
follow it, US disc = English.

- A) C string table: one file (e.g. `pc/src/pc_lang.c`), `enum` of string ids, `const char* [LANG][ID]`,
  `NULL` = English fallback. UTF-8 in source, converted by the fixtext replacement. Builds into the exe; changes
  need a rebuild. Simplest, typo-safe (ids checked by the compiler).
- B) External files next to the exe: `lang/fr.ini` (key = English id). Translators need no build; missing
  keys fall back to English; needs a loader + key list kept in sync; ships in the zip/AppImage.
- C) Hybrid: English in C, other languages from optional files (B with A's fallback).
- Per-language message-patch data (needles, number separator, Rover reply) can't be plain strings for
  everyone: needles are tied to the ROM text and need a probe test per language (ptext.py) either way.
- Format strings with `%s/%d` in different orders (DE/FR word order): keep one `%s` per string or use
  positional pieces; snprintf has no portable positional args on MinGW (guess; msvcrt lacks `%1$s`).
- Who translates: user, community (AP Discord), machine draft + native review, or English-only for AP text.
  Decision, not researched.
- Apworld/docs: option docstrings (73, ~2.5k words, `apworld/animal_crossing/options.py`), `docs/setup_en.md`
  (480 words), `docs/game_info_en.md` (1.2k), `docs/FAQ.md` (300), `README.md` (650),
  `apclient/offline_example.json` + readme. AP webhost option pages are English-only; AP allows per-language
  setup/game-info pages. Item and location names must stay English (datapackage is shared with all games and
  trackers). Suggest: out of scope, maybe a translated setup guide later.
- Our own AC item names shown in toasts (e.g. "Museum: X", pass items) could be shown localized client-side for
  items of this game only (map id -> ROM item name); other games' items stay English. Mismatch with the English
  tracker/hints is the trade-off.

## 5. Effort (guesses)

- Fixtext UTF-8 mapping (reuse `pc_utf8_to_game_code`): 1-2 h.
- Loan number separator: <1 h. Months/weekdays/AM-PM from ROM strings, 24 h date: 2-4 h.
- String table infra (A) + converting ~250 call sites: 1-2 days. (B) adds ~0.5 day for loader + fallback.
- Short shop talk per-language needles + probe-based tests: ~1 day, plus per-language in-game checks.
- Mail header/tool letters/AP shell per language: 2-4 h plus translations.
- Layout (settings value column from measured labels, clipping review): 0.5-1 day.
- Translation: ~900 words x 4 languages; machine draft in minutes, review time unknown.
- Runtime check of every page in 5 languages: user's (Wine), maybe 1-2 h per language.

## Open decisions

1. Translate our AP/port text at all, or keep it English and only fix what breaks (loan separator, `?` for
   accents, short-shop-talk no-op)?
2. Mechanism: C table (A), external files (B) or hybrid (C)?
3. Who translates: user, community, machine draft + review?
4. Short Shop Talk in FR/DE/IT/ES: per-language needles, rewritten whole messages, or off (no-op) outside English?
5. Rover's "Excuse me..." in other languages: per-language reword or leave the page-drop only?
6. Server item names in toasts: English as sent, or localize this game's own items client-side?
7. Pass/pool names on pause pages (they mirror AP item names): translate, or keep English to match the tracker?
8. Settings menu and error boxes: in scope, or AP-facing text only (letters, toasts, pause pages)?
9. Date/time format: PAL style (d m y, 24 h) for every PAL language including PAL English?
10. Sound test, model viewer: stay English (dev tools)?
11. Apworld options/docs: out of scope, or a translated setup guide?
12. AP Shell item name gender: decide together with the grammar option (a/b/c in other_roms.md).

---
_Migrated from the legacy notes repository (research/pal_port_text.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
