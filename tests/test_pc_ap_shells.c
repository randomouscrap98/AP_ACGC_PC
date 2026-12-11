// pc/src/pc_ap_shells.c: Coconuts Wash Up (town only, 2% of shells, off = vanilla).
// The slot_data side is in test_pc_ap_logic (pc_ap_shell_item).
#include "test.h"
#include "../../pc/src/pc_ap_shells.c"

static void test_pick(void) {
  // town, option on: rolls 0-1 are coconuts, 2+ keep the shell
  CHECK(pc_ap_shells_pick(ITM_SHELL0, FALSE, TRUE, 0) == ITM_FOOD_COCONUT);
  CHECK(pc_ap_shells_pick(ITM_SHELL0, FALSE, TRUE, 1) == ITM_FOOD_COCONUT);
  CHECK(pc_ap_shells_pick(ITM_SHELL0, FALSE, TRUE, 2) == ITM_SHELL0);
  CHECK(pc_ap_shells_pick(ITM_SHELL5, FALSE, TRUE, 99) == ITM_SHELL5);
  // option off or island: always the game's pick
  CHECK(pc_ap_shells_pick(ITM_SHELL0, FALSE, FALSE, 0) == ITM_SHELL0);
  CHECK(pc_ap_shells_pick(ITM_SHELL6, TRUE, TRUE, 0) == ITM_SHELL6);
}

static void test_rate(void) {
  // every roll 0-99 once: exactly 2 coconuts
  int coconuts = 0;
  for (int roll = 0; roll < 100; roll++) {
    coconuts += pc_ap_shells_pick(ITM_SHELL0, FALSE, TRUE, roll) == ITM_FOOD_COCONUT;
  }
  CHECK(coconuts == 2);
}

int main(void) {
  test_pick();
  test_rate();
  TEST_DONE();
}
