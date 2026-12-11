// pc/src/pc_ap_money.c: Bell bag mailing order and received-list index, letter text, sidecar section.
#include "test.h"
#define INI_IMPLEMENTATION
#include <ini.h>
#include "../../pc/src/pc_ap_state.c"
#include "../../pc/src/pc_ap_state_file.c"
#include "../../pc/src/pc_ap_money.c"

// fake DLL: the received item list
static int64_t t_items[8];
static size_t t_nitems;
size_t ap_getitemcount(void) { return t_nitems; }
int64_t ap_getitem(size_t idx) { return idx < t_nitems ? t_items[idx] : -1; }

static void test_next_unmailed(void) {
  pc_ap_money m;
  memset(&m, 0x55, sizeof(m)); // init must not leave garbage
  pc_ap_money_init(&m);
  CHECK(m.mailed == 0);
  t_nitems = 0;
  CHECK(pc_ap_money_next_unmailed(&m) == -1);
  // received: something else, 10k, 1k (not a pool bag), 30k, 10k
  t_nitems = 5;
  t_items[0] = 0x10000; t_items[1] = ITM_MONEY_10000; t_items[2] = ITM_MONEY_1000;
  t_items[3] = ITM_MONEY_30000; t_items[4] = ITM_MONEY_10000;
  CHECK(pc_ap_money_next_unmailed(&m) == 1);
  CHECK(pc_ap_money_next_unmailed(&m) == 1); // not marked: same one
  pc_ap_money_mark_mailed(&m);
  CHECK(pc_ap_money_next_unmailed(&m) == 3);
  pc_ap_money_mark_mailed(&m);
  CHECK(pc_ap_money_next_unmailed(&m) == 4);
  pc_ap_money_mark_mailed(&m);
  CHECK(m.mailed == 3);
  CHECK(pc_ap_money_next_unmailed(&m) == -1);
}

static void test_letter(void) {
  char buf[64];
  pc_ap_money_letter(buf, sizeof(buf), "Alice", 0);
  CHECK_STR(buf, "Alice\nsent you some Bells!");
  pc_ap_money_letter(buf, sizeof(buf), "Alice", 1);
  CHECK_STR(buf, "You found\nsome Bells!");
  pc_ap_money_letter(buf, sizeof(buf), NULL, 0);
  CHECK_STR(buf, "Here are\nsome Bells!");
}

static void test_sidecar(void) {
  pc_ap_money m;
  pc_ap_money_init(&m);
  m.mailed = 7;
  ini_t* ini = ini_create(NULL);
  pc_ap_money_save(&m, ini);
  CHECK(pc_ap_state_write("money.ini", ini));
  ini_destroy(ini);

  pc_ap_money_init(&m);
  ini = pc_ap_state_read("money.ini");
  CHECK(ini != NULL);
  pc_ap_money_load(&m, ini);
  ini_destroy(ini);
  CHECK(m.mailed == 7);
  pc_ap_money_load(&m, NULL); // missing sidecar: defaults
  CHECK(m.mailed == 0);
}

int main(void) {
  test_next_unmailed();
  test_letter();
  test_sidecar();
  TEST_DONE();
}
