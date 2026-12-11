// pc/src/pc_ap_tools.c: which tools the game may hand out, mailing order and
// received-list index, letter text, sidecar section.
#include "test.h"
#define INI_IMPLEMENTATION
#include <ini.h>
#include "../../pc/src/pc_ap_state.c"
#include "../../pc/src/pc_ap_state_file.c"
#include "../../pc/src/pc_ap_tools.c"

// fake DLL: the received item list
static int64_t t_items[8];
static size_t t_nitems;
size_t ap_getitemcount(void) { return t_nitems; }
int64_t ap_getitem(size_t idx) { return idx < t_nitems ? t_items[idx] : -1; }
int ap_item_count(int64_t id) {
  int n = 0;
  for (size_t i = 0; i < t_nitems; i++) n += t_items[i] == id;
  return n;
}

static void make(pc_ap_tools* t, int enabled) {
  static ap_slotdata sd;
  memset(&sd, 0, sizeof(sd));
  sd.tools_in_pool = enabled;
  pc_ap_tools_init(t, &sd);
}

static void test_allowed(void) {
  pc_ap_tools t;
  memset(&t, 0x55, sizeof(t)); // init must not leave garbage
  make(&t, 1);
  CHECK(t.enabled == 1 && t.mailed == 0);
  t_nitems = 1;
  t_items[0] = ITM_ROD;
  CHECK(!pc_ap_tools_allowed(&t, ITM_NET));
  CHECK(!pc_ap_tools_allowed(&t, ITM_SHOVEL));
  CHECK(pc_ap_tools_allowed(&t, ITM_ROD));
  CHECK(pc_ap_tools_allowed(&t, ITM_AXE));     // not a pool tool
  CHECK(pc_ap_tools_allowed(&t, ITM_SAPLING));
  make(&t, 0); // option off: everything
  CHECK(pc_ap_tools_allowed(&t, ITM_NET));
}

static void test_owned(void) {
  pc_ap_tools t;
  make(&t, 1);
  t_nitems = 0;
  CHECK(pc_ap_tools_owned(&t) == 0);
  t_nitems = 3;
  t_items[0] = ITM_SHOVEL; t_items[1] = 0x10000; t_items[2] = ITM_NET;
  CHECK(pc_ap_tools_owned(&t) == 0x5); // net bit 0, shovel bit 2
  t_items[1] = ITM_ROD;
  CHECK(pc_ap_tools_owned(&t) == 0x7);
  make(&t, 0); // option off: still reports received ones
  CHECK(pc_ap_tools_owned(&t) == 0x7);
}

static void test_next_unmailed(void) {
  pc_ap_tools t;
  make(&t, 1);
  // received: something else, shovel, net, net again
  t_nitems = 4;
  t_items[0] = 0x10000; t_items[1] = ITM_SHOVEL; t_items[2] = ITM_NET; t_items[3] = ITM_NET;
  int it = 0;
  CHECK(pc_ap_tools_next_unmailed(&t, &it) == 2); // net first (bit order), first copy
  CHECK(pc_ap_tools_next_unmailed(&t, &it) == 1); // shovel
  CHECK(pc_ap_tools_next_unmailed(&t, &it) == -1);
  CHECK(pc_ap_tools_next_unmailed(&t, &it) == -1); // stays done

  pc_ap_tools_mark_mailed(&t, ITM_NET);
  pc_ap_tools_mark_mailed(&t, ITM_AXE); // not a pool tool: ignored
  CHECK(t.mailed == 1);
  it = 0;
  CHECK(pc_ap_tools_next_unmailed(&t, &it) == 1);
  CHECK(pc_ap_tools_next_unmailed(&t, &it) == -1);
  pc_ap_tools_mark_mailed(&t, ITM_SHOVEL);
  it = 0;
  CHECK(pc_ap_tools_next_unmailed(&t, &it) == -1);

  make(&t, 0); // option off: still mails (Starting Tool freebie)
  it = 0;
  CHECK(pc_ap_tools_next_unmailed(&t, &it) == 2);
}

static void test_letter(void) {
  char buf[64];
  pc_ap_tools_letter(buf, sizeof(buf), ITM_ROD, "Alice", 0);
  CHECK_STR(buf, "Alice\nsent your fishing rod!");
  pc_ap_tools_letter(buf, sizeof(buf), ITM_NET, "Alice", 1);
  CHECK_STR(buf, "You found your\nnet!");
  pc_ap_tools_letter(buf, sizeof(buf), ITM_SHOVEL, NULL, 0);
  CHECK_STR(buf, "Here's your\nshovel!");
}

static void test_sidecar(void) {
  pc_ap_tools t;
  make(&t, 1);
  t.mailed = 5;
  ini_t* ini = ini_create(NULL);
  pc_ap_tools_save(&t, ini);
  CHECK(pc_ap_state_write("tools.ini", ini));
  ini_destroy(ini);

  make(&t, 1);
  ini = pc_ap_state_read("tools.ini");
  CHECK(ini != NULL);
  pc_ap_tools_load(&t, ini);
  ini_destroy(ini);
  CHECK(t.mailed == 5);
  pc_ap_tools_load(&t, NULL); // missing sidecar: defaults
  CHECK(t.mailed == 0);
}

int main(void) {
  test_allowed();
  test_owned();
  test_next_unmailed();
  test_letter();
  test_sidecar();
  TEST_DONE();
}
