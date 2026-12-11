# Headless check of the GC client's Items / Checks tabs: gc_client_lists.py rows + the aplite (Textual) panes,
# against a fake client context. kvui isn't covered (no kivy wheels on the Alpine sandbox).
# Setup: uv venv -p ignore/out/claude_venv/sandbox/bin/python ignore/out/tabs_venv
#        VIRTUAL_ENV=ignore/out/tabs_venv uv pip install textual==8.2.8   (aplite's pin, aplite/requirements.txt)
# Run:   ignore/out/tabs_venv/bin/python tests/gc/client_tabs_check.py
import asyncio
import importlib.util
import os
import sys
import types
from collections import namedtuple

HERE = os.path.dirname(os.path.abspath(__file__))
APWORLD = os.path.normpath(os.path.join(HERE, "../../apworld/animal_crossing"))

# The apworld's modules as package "acgc" without its __init__ (which needs Archipelago)
pkg = types.ModuleType("acgc")
pkg.__path__ = [APWORLD]
sys.modules["acgc"] = pkg


def load(name):
    spec = importlib.util.spec_from_file_location(f"acgc.{name}", os.path.join(APWORLD, f"{name}.py"))
    mod = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = mod
    spec.loader.exec_module(mod)
    return mod


lists = load("gc_client_lists")
aplite = load("gc_client_aplite")
link_mod = load("gc_link")

NetworkItem = namedtuple("NetworkItem", "item location player flags")


class Names:
    def __init__(self, table):
        self.table = table

    def lookup_in_slot(self, code, slot=None):
        return self.table.get(code, f"Unknown {code}")


class FakeCtx:
    def __init__(self):
        self.slot = 1
        self.player_names = {1: "Me", 2: "Friend"}
        self.item_names = Names({10: "Progressive Catalog Pool", 11: "Extra Bells", 12: "Net"})
        self.location_names = Names({
            100: "Starting Loan 2", 101: "Starting Loan 10", 102: "Catalog: lamp", 103: "Catalog: chair",
            104: "Donate tricera skull", 105: "Favor 1", 500: "Friend's Place",
        })
        self.items_received = [NetworkItem(12, -2, 0, 0), NetworkItem(10, 500, 2, 1), NetworkItem(11, 103, 1, 0)]
        self.checked_locations = {103}
        self.missing_locations = {100, 101, 102, 104, 105}
        self.ram = self.mbox = None
        self.wii_status = ""
        self.link = link_mod.GameLink()


fails = []


def check(cond, what):
    print(("ok   " if cond else "FAIL ") + what)
    if not cond:
        fails.append(what)


# Lists
check(lists.group_of("Catalog: lamp") == "Catalog", "group before ':'")
check(lists.group_of("Starting Loan 12") == "Starting Loan", "group without trailing number")
check(lists.group_of("Donate tricera skull") == "Donate", "group first word")
check(lists.group_of("Loan12") == "Loan12", "number without space stays")
ctx = FakeCtx()
rows = lists.item_rows(ctx)
check([r.number for r in rows] == [3, 2, 1], "items newest first")
check(rows[2].sender == "Archipelago" and not rows[2].has_location and rows[2].location == "-", "server item")
check(rows[1].location == "Friend's Place" and rows[1].sender == "Friend", "item from another world")
groups = lists.check_groups(ctx)
check([g.name for g in groups] == ["Starting Loan", "Catalog", "Donate", "Favor"], "groups by first id")
check([c.name for c in groups[0].checks] == ["Starting Loan 2", "Starting Loan 10"], "checks by id")
check(groups[1].missing == 1 and len(groups[1].checks) == 2, "group counts")
check(lists.summary(groups) == "5 checks left of 6 (16.7%)", "summary: " + lists.summary(groups))

# Connection tab: name + colour per system, info rows
wii_mod = importlib.import_module("acgc.gc_wii")  # the copy gc_link / gc_client_lists use (load() makes another)
ctx = FakeCtx()
check(lists.link_title(ctx) == ("Game", lists.COLOR_DONE), f"looking: {lists.link_title(ctx)}")
check(lists.link_info(ctx)[0] == ("System", "looking on Dolphin or Wii"), f"looking info: {lists.link_info(ctx)}")
ctx.ram = object()  # DolphinRAM stand-in
check(lists.link_title(ctx) == ("Dolphin", lists.COLOR_DOLPHIN), "Dolphin")
check(("State", "waiting for the AP game") in lists.link_info(ctx), "Dolphin, no mailbox")
ctx.ram = wii_mod.NintendontRAM("192.168.3.185")
ctx.mbox = types.SimpleNamespace(addr=0x80ABC000)
ctx.link.connected_at = __import__("time").monotonic() - 125
info = dict(lists.link_info(ctx))
check(lists.link_title(ctx) == ("Wii", lists.COLOR_WII), "Wii")
check(info["System"] == "Wii at 192.168.3.185 (port 38291)" and info["State"] == "connected" and
      info["Mailbox"] == "80ABC000" and info["Connected for"] == "2 min 5 s", f"Wii info: {info}")
check(lists.COLOR_WII != lists.COLOR_DOLPHIN, "systems have different colours")
ctx.ram = ctx.mbox = None
ctx.link.connected_at = None

# aplite panes in a stand-in of aplite's client screen
from textual.app import App  # noqa: E402
from textual.widgets import Checkbox, DataTable, Input, Static, TabbedContent, TabPane, Tree  # noqa: E402


class Screen(App):
    def compose(self):
        with TabbedContent():
            for title, widget in ctx_tabs:
                with TabPane(title, id=f"tab-{title.lower()}"):
                    yield widget


async def main():
    global ctx_tabs
    ctx_tabs = aplite.tabs(ctx)
    app = Screen()
    async with app.run_test(size=(100, 30)) as pilot:
        await pilot.pause()
        table = app.query_one("#acgc-items", DataTable)
        check(table.row_count == 3, f"items table rows {table.row_count}")
        app.query_one("#acgc-items-search", Input).value = "bells"
        await pilot.pause()
        check(table.row_count == 1, "items search")
        ctx.items_received.append(NetworkItem(12, 104, 2, 0))
        app.query_one("#acgc-items-search", Input).value = ""
        await pilot.pause(0.7)
        check(table.row_count == 4, "new item shown")

        app.query_one(TabbedContent).active = "tab-checks"
        await pilot.pause()
        tree = app.query_one("#acgc-checks", Tree)
        names = [str(n.label).split("   ")[0] for n in tree.root.children]
        check(names == ["Starting Loan", "Catalog", "Donate", "Favor"], f"check groups {names}")
        check(len(tree.root.children[1].children) == 1, "checked hidden")
        summary = str(app.query_one("#acgc-checks-summary", Static).render())
        check("5 checks left of 6" in summary, "summary shown: " + summary)
        app.query_one("#acgc-checks-done", Checkbox).value = True
        await pilot.pause()
        cat = tree.root.children[1]
        check([str(n.label) for n in cat.children] == ["Catalog: lamp", "✓ Catalog: chair"], "show checked (by id)")
        cat.expand()
        app.query_one("#acgc-checks-search", Input).value = "loan 1"
        await pilot.pause()
        g = tree.root.children
        check(len(g) == 1 and g[0].is_expanded and len(g[0].children) == 1, "search filters + opens")
        app.query_one("#acgc-checks-search", Input).value = ""
        ctx.checked_locations.add(105)
        ctx.missing_locations.discard(105)
        await pilot.pause(0.7)
        check(app.query_one("#acgc-checks-done", Checkbox).value and len(tree.root.children) == 4, "refresh after check")
        app.save_screenshot("checks.svg", os.path.join(OUT))
        app.query_one(TabbedContent).active = "tab-items"
        await pilot.pause()
        app.save_screenshot("items.svg", os.path.join(OUT))

        # Connection tab: renames itself, info + log lines
        tc = app.query_one(TabbedContent)
        tc.active = "tab-game"
        await pilot.pause()
        check(str(tc.get_tab("tab-game").label) == "Game", "tab says Game while looking")
        ctx.link.add("Looking for game on Dolphin or Wii")
        ctx.ram = wii_mod.NintendontRAM("192.168.3.185")
        ctx.mbox = types.SimpleNamespace(addr=0x80ABC000)
        ctx.link.connected_at = __import__("time").monotonic() - 65
        ctx.link.add("Connected to the game in the Wii at 192.168.3.185")
        ctx.link.syncs = [0.08, 0.09, 0.3]
        ctx.link.add("timing: " + ctx.link.take_timing())
        ctx.link.add("kernel: client 192.168.3.10 connected")
        await pilot.pause(0.7)
        label = tc.get_tab("tab-game").label
        check(str(label) == "Wii", f"tab renamed: {label}")
        info = str(app.query_one("#acgc-link-info", Static).render())
        check("Wii at 192.168.3.185" in info and "1 min 5 s" in info and "median 90 ms" in info, f"info: {info}")
        log_lines = [str(l.text) for l in app.query_one("#acgc-link-log").lines]
        check(len(log_lines) == 4 and log_lines[-1].endswith("kernel: client 192.168.3.10 connected"),
              f"log lines: {log_lines}")
        app.save_screenshot("link_wii.svg", os.path.join(OUT))
        ctx.ram = object()
        await pilot.pause(0.7)
        check(str(tc.get_tab("tab-game").label) == "Dolphin", "renamed to Dolphin")
        app.save_screenshot("link_dolphin.svg", os.path.join(OUT))


OUT = os.path.normpath(os.path.join(HERE, "../../ignore/out/gc/client_tabs"))
os.makedirs(OUT, exist_ok=True)
asyncio.run(main())
print("ALL OK" if not fails else f"{len(fails)} FAILED")
sys.exit(1 if fails else 0)
