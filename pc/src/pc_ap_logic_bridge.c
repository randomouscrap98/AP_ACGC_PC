// pc_ap_logic_bridge: the River Bridge item: Tortimer's 3rd river bridge offer (the weekly event roll in m_event.c).
// AP only: nothing is applied in game, the m_event.c hook just asks how often he may come.
// Part of the pc_ap_logic.c facade.
#include "pc_ap_logic_internal.h"
#include "ap_archipelago.h"
#include "ap_slotdata.h"

// 0 = vanilla (no valid slot_data, option off, offline), 1 = the option is on and the item isn't received yet,
// 2 = the item is received (he offers every day until a bridge exists)
int pc_ap_bridge_mode(void) {
  if(!ap_getslotdata()->river_bridge) {
    return 0;
  }
  return ap_item_count(PC_AP_ITEM_RIVER_BRIDGE) > 0 ? 2 : 1;
}
