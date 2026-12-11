# GameCube client: Items / Checks tabs

2026-11-20. Can the Python GC client (`apworld/animal_crossing/gc_client.py`) get the old ImGui client's Items
and Checks tabs in both aplite (ArchipelagoLite) and kvui, without changing aplite?

## Findings

- aplite source: `https://github.com/randomouscrap98/ArchipelagoLite` @ 625ae28 (2026-11-18), clone in
  `ignore/out/aplite_src/`.
- `aplite/tui.py:339` (`ClientApp.compose`): `for title, widget in getattr(self.ctx, "aplite_tabs", list)():` adds
  each pair as a `TabPane` after Archipelago/All, before Tracker/Hints. It's called once at compose, so a widget
  refreshes itself (aplite's Manual pane: `set_interval(tui.STATE_REFRESH, ...)` + a version counter,
  `aplite/manual.py:293, 336`). An `Input` with class `tab-search` gets Ctrl+F.
- Our client reaches it: aplite sets `Utils.gui_enabled = False` (`aplite/__main__.py:60`), so `main()` skips
  `run_gui()`, calls `ctx.run_cli()`, and aplite's replaced `console_loop` builds `ClientApp(ctx)`
  (`aplite/tui.py:561`). Upstream never calls `aplite_tabs`, so it's harmless there.
- kvui (AP 0.6.7): `GameManager.add_client_tab(title, widget)` (`kvui.py:989`), from a `make_gui()` subclass's `build()`.
- Import rule: kivy/kvui and textual imported only inside those methods (aplite has no kivy; a top-level
  `import kvui` breaks a client under aplite, see ArchipelagoLite `research/world-gui-tabs.md`).
- Old ImGui tabs to match (`apclient/src/ap_ui_lists.cpp`): Items = search + table #, Item, From, Location
  (newest first, item-class / player colours); Checks = search + "Show checked" + "N checks left of M (x%)" +
  collapsible groups "Name   N left of M" (group = text before ":", else name minus trailing number, else first
  word; by first location id), checked rows gray with a check mark.

## Design (built 2026-11-20)

- `gc_client_lists.py`: UI-free rows (item rows; check groups with the same grouping rule) from ctx
  (`items_received`, `checked_locations`, `missing_locations`, `item_names` / `location_names`, `player_names`)
  + a version key (counts) so views rebuild only on change.
- `gc_client_aplite.py`: Textual `ItemsPane` (search + DataTable) and `ChecksPane` (search + checkbox + summary +
  Tree); `ACGCContext.aplite_tabs()` imports it lazily.
- `gc_client_kvui.py`: `ACGCContext.make_gui()` -> GameManager subclass adding two tabs (search + list).

User decisions: kvui Checks = flat list with group header rows; simplified colours (item class, green unchecked /
gray checked); read-only. kvui reuses `UILog` (its `SelectableLabel` rows: tap copies) under an `ACGCList` subclass
(kv rule `scroll_y: 1`), and a `ResizableTextField` subclass sized by its own kv rule; checked rows gray without a
check mark (kivy's font may lack it).

Verified: `tests/gc/client_tabs_check.py` (lists + the aplite panes in a stand-in
TabbedContent, Textual 8.2.8 headless; screenshots to `ignore/out/gc/client_tabs/`), ALL OK; the client imports
under the AP venv and each hook imports its UI library only when called. Not verified: kvui (no kivy wheels on
musl; user checks by eye), real aplite ClientApp.

## Connection tab (2026-11-22)
- Third tab, named after the system: "Dolphin" (`4FC3F7`) / "Wii" (`FFB74D`) / "Game" (gray, looking). Info rows +
  a log of connection events from `gc_link.GameLink` (no Archipelago imports): status changes (also in the main
  log), link errors, sync timings every 30 s, on a Wii the kernel log's new lines. Lines also go to the client
  log file through Archipelago's file-only `FileLog` logger (`extra={"NoStream": True}`, as CommonClient does for
  server messages; aplite gives no tab to FileLog, kvui shows only "Client"). The client now calls
  `Utils.init_logging("AnimalCrossingGCClient")` like other clients (it had no log file before).
- Renaming: aplite via Textual's `TabbedContent.get_tab(pane id).label` (no aplite hook; falls back to "Game");
  kvui keeps the tab text "Game" (it switches screens by it) and sets the kv `MDNavigationItemLabel`'s text and
  `text_color_normal`. Rejected: changing `ctx.game` (sent in Connect, the server checks it), aplite's App title
  (not drawn on the client screen).
- Verified: client_tabs_check (titles, info rows, the aplite pane renaming itself, screenshots
  `ignore/out/gc/client_tabs/link_*.svg`), wii_check (GameLink + game_sync_task feeding it). kvui unverified (no
  kivy here). Dolphin blue on aplite's blue active-tab highlight is low contrast.

---
_Migrated from the legacy notes repository (research/gamecube_client_tabs.md; first committed 2026-11-20). Original content preserved; links and paths adapted to this records layout._

_Code, test and tool paths mentioned above still live in the legacy notes repository; see the migration report for the pending code move._
