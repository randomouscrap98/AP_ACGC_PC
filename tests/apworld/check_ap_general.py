#!/usr/bin/env python3
# Archipelago's own test/general suite (from the ignore/Archipelago clone, not copied), run against our world: only
# Animal Crossing, Archipelago (AP's generic world) and APQuest (hardcoded in test_item_links_name_groups) stay
# registered, so tests that loop over every game only test ours. Run with run.sh (venv, cwd = ignore/Archipelago).
import sys
import unittest

from worlds.AutoWorld import AutoWorldRegister

KEEP = {"Animal Crossing", "Archipelago", "APQuest"}
# Not about our world: other games' ROM patch classes, and other worlds failing to load in Claude's sandbox
SKIP = {"test_patch_name_matches_game", "test_no_failed_world_loads"}

kept = {game: world for game, world in AutoWorldRegister.world_types.items() if game in KEEP}
AutoWorldRegister.world_types.clear()
AutoWorldRegister.world_types.update(kept)


def tests(suite):
    for test in suite:
        if isinstance(test, unittest.TestSuite):
            yield from tests(test)
        elif test.id().rsplit(".", 1)[-1] not in SKIP:
            yield test


suite = unittest.TestSuite(tests(unittest.defaultTestLoader.discover("test/general", top_level_dir=".")))
result = unittest.TextTestRunner(verbosity=1).run(suite)
sys.exit(0 if result.wasSuccessful() else 1)
