// pc/src/pc_menu_repeat.c: fire on press, after the delay, then at the rate; release, switching, stalls.
#include "test.h"
#include "../../pc/src/pc_menu_repeat.c"

PCSettings g_pc_settings;
Uint64 SDL_GetTicks(void) { return 0; }

static pc_menu_repeat r;
static pc_menu_action at(pc_menu_action held, unsigned now) {
  return pc_menu_repeat_update(&r, held, now, 400, 70);
}

static void test_hold(void) {
  memset(&r, 0, sizeof(r));
  CHECK(at(PC_MENU_NONE, 0) == PC_MENU_NONE);
  CHECK(at(PC_MENU_DOWN, 1000) == PC_MENU_DOWN); // press: right away
  CHECK(at(PC_MENU_DOWN, 1016) == PC_MENU_NONE);
  CHECK(at(PC_MENU_DOWN, 1399) == PC_MENU_NONE); // still in the delay
  CHECK(at(PC_MENU_DOWN, 1400) == PC_MENU_DOWN); // first repeat
  CHECK(at(PC_MENU_DOWN, 1416) == PC_MENU_NONE);
  CHECK(at(PC_MENU_DOWN, 1469) == PC_MENU_NONE);
  CHECK(at(PC_MENU_DOWN, 1470) == PC_MENU_DOWN); // then at the rate
  CHECK(at(PC_MENU_DOWN, 1540) == PC_MENU_DOWN);
  // a stall: one step, then the rate from there (no burst)
  CHECK(at(PC_MENU_DOWN, 3000) == PC_MENU_DOWN);
  CHECK(at(PC_MENU_DOWN, 3016) == PC_MENU_NONE);
  CHECK(at(PC_MENU_DOWN, 3070) == PC_MENU_DOWN);
}

static void test_release_and_switch(void) {
  memset(&r, 0, sizeof(r));
  CHECK(at(PC_MENU_UP, 0) == PC_MENU_UP);
  CHECK(at(PC_MENU_NONE, 100) == PC_MENU_NONE); // release
  CHECK(at(PC_MENU_UP, 120) == PC_MENU_UP);     // quick second press fires at once
  CHECK(at(PC_MENU_UP, 500) == PC_MENU_NONE);   // delay counts from the new press
  CHECK(at(PC_MENU_UP, 520) == PC_MENU_UP);
  CHECK(at(PC_MENU_LEFT, 530) == PC_MENU_LEFT); // other direction: a new press
  CHECK(at(PC_MENU_LEFT, 600) == PC_MENU_NONE);
  CHECK(at(PC_MENU_LEFT, 930) == PC_MENU_LEFT);
}

static void test_wrap(void) {
  // SDL_GetTicks wraps after ~49 days
  memset(&r, 0, sizeof(r));
  CHECK(at(PC_MENU_DOWN, 0xFFFFFF00u) == PC_MENU_DOWN);
  CHECK(at(PC_MENU_DOWN, 0xFFFFFF10u) == PC_MENU_NONE);
  CHECK(at(PC_MENU_DOWN, 0x00000090u) == PC_MENU_DOWN); // 0x190 = 400 ms later
}

int main(void) {
  test_hold();
  test_release_and_switch();
  test_wrap();
  TEST_DONE();
}
