#include <string.h>
// pc/src/pc_ap_shellsanity.c: beach item ids, location ids (apworld locations.py), checks left per
// month, the wash-up roll and cap, pickup order.
#include "test.h"
#include "../../pc/src/pc_ap_shellsanity.c"

// stub: checked locations (server list + sent this session)
static int64_t t_checked[64]; static int t_checked_n;
int ap_location_checked(int64_t id) {
  for (int i = 0; i < t_checked_n; i++) if (t_checked[i] == id) return 1;
  return 0;
}
void ap_locations_checked(const int64_t* ids, size_t n, uint8_t* out) {
  for (size_t i = 0; i < n; i++) out[i] = (uint8_t)ap_location_checked(ids[i]);
}
// ap_unchecked_count / ap_first_unchecked: the range forms of the stub above
int ap_unchecked_count(int64_t first, int64_t last) {
  int n = 0;
  for (int64_t id = first; id <= last; id++) n += !ap_location_checked(id);
  return n;
}
int64_t ap_first_unchecked(int64_t first, int64_t last) {
  for (int64_t id = first; id <= last; id++) if (!ap_location_checked(id)) return id;
  return -1;
}

static pc_ap_shellsanity t_on(int per_month, int chance) {
  ap_slotdata sd;
  pc_ap_shellsanity s;
  memset(&sd, 0, sizeof(sd));
  sd.valid = 1; sd.beach_per_month = per_month; sd.shellsanity_item_chance = chance;
  pc_ap_shellsanity_init(&s, &sd);
  t_checked_n = 0;
  return s;
}

static void test_ids(void) {
  // free ids right after the ETC items (0x2500-0x2530), one per month
  CHECK(PC_AP_BEACH_ITEM_START == 0x2531);
  CHECK(!pc_ap_shellsanity_is_item(0x2530));
  CHECK(pc_ap_shellsanity_is_item(0x2531) && pc_ap_shellsanity_is_item(0x253C));
  CHECK(!pc_ap_shellsanity_is_item(0x253D));
  CHECK(!pc_ap_shellsanity_is_item(ITM_SHELL0));
  // locations.py: BEACH_BASE_ID + month * 0x100 + k ("Beach: January 1" .. "Beach: December 20")
  CHECK(pc_ap_shellsanity_location(0, 1) == 0x50001);
  CHECK(pc_ap_shellsanity_location(11, 20) == 0x50B14);
}

static void test_off(void) {
  ap_slotdata sd;
  pc_ap_shellsanity s;
  memset(&sd, 0, sizeof(sd));
  sd.beach_per_month = 3; sd.shellsanity_item_chance = 100; // no slot_data yet
  pc_ap_shellsanity_init(&s, &sd);
  CHECK(pc_ap_shellsanity_wash_up(&s, ITM_SHELL0, 0, 0, 0) == ITM_SHELL0);
  s = t_on(0, 100); // Shellsanity off
  CHECK(pc_ap_shellsanity_wash_up(&s, ITM_SHELL0, 0, 0, 0) == ITM_SHELL0);
  CHECK(pc_ap_shellsanity_left(&s, 0) == 0);
}

static void test_wash_up(void) {
  pc_ap_shellsanity s = t_on(3, 8);
  // roll 0-7 hits, 8+ keeps the shell
  CHECK(pc_ap_shellsanity_wash_up(&s, ITM_SHELL0, 4, 0, 0) == PC_AP_BEACH_ITEM_START + 4);
  CHECK(pc_ap_shellsanity_wash_up(&s, ITM_SHELL0, 4, 0, 7) == PC_AP_BEACH_ITEM_START + 4);
  CHECK(pc_ap_shellsanity_wash_up(&s, ITM_SHELL0, 4, 0, 8) == ITM_SHELL0);
  // cap: never more on the beach than checks left in the month
  CHECK(pc_ap_shellsanity_left(&s, 4) == 3);
  CHECK(pc_ap_shellsanity_wash_up(&s, ITM_SHELL0, 4, 2, 0) == PC_AP_BEACH_ITEM_START + 4);
  CHECK(pc_ap_shellsanity_wash_up(&s, ITM_SHELL0, 4, 3, 0) == ITM_SHELL0);
  t_checked[t_checked_n++] = pc_ap_shellsanity_location(4, 2);
  CHECK(pc_ap_shellsanity_left(&s, 4) == 2);
  CHECK(pc_ap_shellsanity_wash_up(&s, ITM_SHELL0, 4, 2, 0) == ITM_SHELL0);
  // other months unaffected
  CHECK(pc_ap_shellsanity_left(&s, 5) == 3);
}

static void test_pickup(void) {
  pc_ap_shellsanity s = t_on(3, 8);
  mActor_name_t june = PC_AP_BEACH_ITEM_START + 5;
  // next unsent check of the item's month, in order, then none
  CHECK(pc_ap_shellsanity_pickup(&s, june) == pc_ap_shellsanity_location(5, 1));
  t_checked[t_checked_n++] = pc_ap_shellsanity_location(5, 1);
  t_checked[t_checked_n++] = pc_ap_shellsanity_location(5, 3);
  CHECK(pc_ap_shellsanity_pickup(&s, june) == pc_ap_shellsanity_location(5, 2));
  t_checked[t_checked_n++] = pc_ap_shellsanity_location(5, 2);
  CHECK(pc_ap_shellsanity_pickup(&s, june) == -1);
  CHECK(pc_ap_shellsanity_pickup(&s, ITM_SHELL0) == -1);
}

static void test_name(void) {
  char name[17];
  pc_ap_shellsanity_name(PC_AP_BEACH_ITEM_START, name, 16);
  CHECK(strcmp(name, "AP Shell Jan    ") == 0);
  pc_ap_shellsanity_name(PC_AP_BEACH_ITEM_END - 1, name, 16);
  CHECK(strcmp(name, "AP Shell Dec    ") == 0);
}

int main(void) {
  test_ids();
  test_off();
  test_wash_up();
  test_pickup();
  test_name();
  TEST_DONE();
}
