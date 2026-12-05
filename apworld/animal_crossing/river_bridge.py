# River Bridge: one useful item that gates Tortimer's 3rd river bridge (the weekly event roll in m_event.c,
# pc_ap_bridge_mode). Until it arrives he never offers to build one; with it he offers every day until a bridge
# exists, so refusing walks him to the next spot upstream (the vanilla placement walk) and the player picks the
# bridge's place. It takes the first filler slot, before Fruit Filler and the Extra Bells.
from BaseClasses import ItemClassification

RIVER_BRIDGE = "River Bridge"


def filler_items(world, free: int) -> list[str]:
    return [RIVER_BRIDGE] if world.options.river_bridge and free > 0 else []


def classify(world, name: str):
    # Useful, not filler: the bridge is a shortcut over the river
    return ItemClassification.useful if name == RIVER_BRIDGE else None


def slot_data(world) -> dict:
    return {"river_bridge": world.options.river_bridge.value}


ITEMS: dict[str, int] = {RIVER_BRIDGE: 0x10007}


# Unused hooks (world.py calls every hook of every feature)
LOCATIONS: dict[str, int] = {}


def setup(world) -> None:
    pass


def locations(world) -> list[str]:
    return []


def items(world) -> list[str]:
    return []


def precollected(world) -> list[str]:
    return []


def rules(world) -> None:
    pass
