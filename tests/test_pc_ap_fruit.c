// pc/src/pc_ap_fruit.c: fruit mailing order and received-list index, letter text, sidecar section.
#include "test.h"
#define INI_IMPLEMENTATION
#include <ini.h>
#include "../../pc/src/pc_ap_state.c"
#include "../../pc/src/pc_ap_state_file.c"
#include "../../pc/src/pc_ap_fruit.c"

// fake DLL: the received item list
static int64_t t_items[8];
static size_t t_nitems;
size_t ap_getitemcount(void) { return t_nitems; }
int64_t ap_getitem(size_t idx) { return idx < t_nitems ? t_items[idx] : -1; }

static void test_next_unmailed(void) {
  pc_ap_fruit f;
  memset(&f, 0x55, sizeof(f)); // init must not leave garbage
  pc_ap_fruit_init(&f);
  CHECK(f.mailed == 0);
  t_nitems = 0;
  CHECK(pc_ap_fruit_next_unmailed(&f) == -1);
  // received: something else, apple, coconut (not a pool fruit), orange, a Bell bag, mushroom, cherry
  t_nitems = 7;
  t_items[0] = 0x10000; t_items[1] = ITM_FOOD_APPLE; t_items[2] = ITM_FOOD_COCONUT;
  t_items[3] = ITM_FOOD_ORANGE; t_items[4] = ITM_MONEY_10000; t_items[5] = ITM_FOOD_MUSHROOM;
  t_items[6] = ITM_FOOD_CHERRY;
  CHECK(pc_ap_fruit_next_unmailed(&f) == 1);
  CHECK(pc_ap_fruit_next_unmailed(&f) == 1); // not marked: same one
  pc_ap_fruit_mark_mailed(&f);
  CHECK(pc_ap_fruit_next_unmailed(&f) == 3);
  pc_ap_fruit_mark_mailed(&f);
  CHECK(pc_ap_fruit_next_unmailed(&f) == 6);
  pc_ap_fruit_mark_mailed(&f);
  CHECK(f.mailed == 3);
  CHECK(pc_ap_fruit_next_unmailed(&f) == -1);
}

static void test_letter(void) {
  char buf[64];
  pc_ap_fruit_letter(buf, sizeof(buf), "Alice", 0);
  CHECK_STR(buf, "Alice\nsent you some fruit!");
  pc_ap_fruit_letter(buf, sizeof(buf), "Alice", 1);
  CHECK_STR(buf, "You found\nsome fruit!");
  pc_ap_fruit_letter(buf, sizeof(buf), NULL, 0);
  CHECK_STR(buf, "Here is\nsome fruit!");
}

static void test_sidecar(void) {
  pc_ap_fruit f;
  pc_ap_fruit_init(&f);
  f.mailed = 3;
  ini_t* ini = ini_create(NULL);
  pc_ap_fruit_save(&f, ini);
  CHECK(pc_ap_state_write("fruit.ini", ini));
  ini_destroy(ini);

  pc_ap_fruit_init(&f);
  ini = pc_ap_state_read("fruit.ini");
  CHECK(ini != NULL);
  pc_ap_fruit_load(&f, ini);
  ini_destroy(ini);
  CHECK(f.mailed == 3);
  pc_ap_fruit_load(&f, NULL); // missing sidecar (0.5.0 save): defaults
  CHECK(f.mailed == 0);
}

int main(void) {
  test_next_unmailed();
  test_letter();
  test_sidecar();
  TEST_DONE();
}
