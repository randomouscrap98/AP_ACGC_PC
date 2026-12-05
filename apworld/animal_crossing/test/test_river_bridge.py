# River Bridge: one useful item that gates Tortimer's 3rd river bridge. It takes the first filler slot (before Fruit
# Filler and the Extra Bells), the client's m_event.c hook reads slot_data "river_bridge" (pc_ap_bridge_mode).
# Run from the Archipelago clone: python -m pytest worlds/animal_crossing/test -q
from BaseClasses import ItemClassification

from .. import river_bridge, slot_data_upgrade
from ..world import SLOT_DATA_VERSION
from . import AnimalCrossingTestBase


def find(world, name: str):
    return [item for item in world.multiworld.itempool if item.name == name]


class RiverBridgeDefaultTest(AnimalCrossingTestBase):
    """Default yaml: exactly one River Bridge item, useful, in the first filler slot"""

    run_default_tests = False
    options = {}

    def test_one_item(self):
        self.assertEqual(len(find(self.world, river_bridge.RIVER_BRIDGE)), 1)

    def test_classification(self):
        item = find(self.world, river_bridge.RIVER_BRIDGE)[0]
        self.assertEqual(item.classification, ItemClassification.useful)
        self.assertEqual(item.code, 0x10007)

    def test_first_filler_slot(self):
        # Right after the seed's own items, before Fruit Filler, the Extra Bells bags, the traps and the credits
        pool = self.world.multiworld.itempool
        self.assertEqual(pool[len(self.world.seed_pool_items())].name, river_bridge.RIVER_BRIDGE)

    def test_slot_data(self):
        slot_data = self.world.fill_slot_data()
        self.assertEqual(slot_data["river_bridge"], 1)
        self.assertEqual(slot_data["slot_data_version"], SLOT_DATA_VERSION)


class RiverBridgeOffTest(AnimalCrossingTestBase):
    """River Bridge off: no item, slot_data says 0 (vanilla Tortimer)"""

    run_default_tests = False
    options = {"river_bridge": False}

    def test_no_item(self):
        self.assertEqual(find(self.world, river_bridge.RIVER_BRIDGE), [])

    def test_slot_data(self):
        self.assertEqual(self.world.fill_slot_data()["river_bridge"], 0)


class RiverBridgeUpgradeTest(AnimalCrossingTestBase):
    """A 0.7.0-rc4 (7) seed doesn't know the key: upgrading adds it off (vanilla Tortimer)"""

    run_default_tests = False
    options = {"river_bridge": False}

    def test_v7_upgrade(self):
        old = {"slot_data_version": 7, "fruit_filler": 1, "arachnophobia": 0}
        new = slot_data_upgrade.upgrade(old, SLOT_DATA_VERSION)
        self.assertEqual(new["river_bridge"], 0)
        self.assertEqual(new["slot_data_version"], SLOT_DATA_VERSION)

    def test_current_kept(self):
        # A current seed's own value isn't overwritten
        new = slot_data_upgrade.upgrade({"slot_data_version": SLOT_DATA_VERSION, "river_bridge": 1},
                                        SLOT_DATA_VERSION)
        self.assertEqual(new["river_bridge"], 1)
