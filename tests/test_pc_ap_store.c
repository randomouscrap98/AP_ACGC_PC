// pc/src/pc_ap_store.c: Nook store target level per mode (one level at a time),
// sales clamp.
#include "test.h"
#include "../../pc/src/pc_ap_store.c"

// fake DLL: received Progressive Nook Store count
static int t_stores;
int ap_item_count(int64_t id) { return id == PC_AP_ITEM_PROGRESSIVE_NOOK_STORE ? t_stores : 0; }

static void make(pc_ap_store* s, int mode, int t0, int t1, int t2) {
  static ap_slotdata sd;
  memset(&sd, 0, sizeof(sd));
  sd.store_upgrades = mode;
  sd.store_thresholds[0] = t0;
  sd.store_thresholds[1] = t1;
  sd.store_thresholds[2] = t2;
  pc_ap_store_init(s, &sd);
}

static void test_vanilla(void) {
  pc_ap_store s;
  memset(&s, 0x55, sizeof(s)); // init must not leave garbage
  make(&s, AP_STORE_VANILLA, 0, 0, 0);
  CHECK(pc_ap_store_level(&s, 0, 999999, 999) == -1);
  u32 cap = 7;
  CHECK(pc_ap_store_sales_cap(&s, 0, &cap) == 0 && cap == 7);
  // uninitialized facade (zeroed g_ap) is vanilla too
  memset(&s, 0, sizeof(s));
  CHECK(pc_ap_store_level(&s, 0, 999999, 999) == -1);
}

static void test_items(void) {
  pc_ap_store s;
  make(&s, AP_STORE_PROGRESSIVE, 0, 0, 0);
  t_stores = 0;
  CHECK(pc_ap_store_level(&s, 0, 999999, 999) == 0); // sales/catalog don't matter
  t_stores = 1;
  CHECK(pc_ap_store_level(&s, 0, 0, 0) == 1);
  t_stores = 3;
  CHECK(pc_ap_store_level(&s, 0, 0, 0) == 1); // one renovation at a time
  CHECK(pc_ap_store_level(&s, 1, 0, 0) == 2);
  CHECK(pc_ap_store_level(&s, 2, 0, 0) == 3);
  CHECK(pc_ap_store_level(&s, 3, 0, 0) == 3);
  t_stores = 5; // more than 3 (start inventory + pool)
  CHECK(pc_ap_store_level(&s, 3, 0, 0) == 3);
  t_stores = 0;
  CHECK(pc_ap_store_level(&s, 2, 0, 0) == 2); // never goes down
  u32 cap = 0;
  CHECK(pc_ap_store_sales_cap(&s, 0, &cap) == 0); // vanilla clamp
}

static void test_sales(void) {
  pc_ap_store s;
  make(&s, AP_STORE_SALES, 15000, 40000, 75000);
  CHECK(pc_ap_store_level(&s, 0, 14999, 999) == 0);
  CHECK(pc_ap_store_level(&s, 0, 15000, 0) == 1);
  CHECK(pc_ap_store_level(&s, 0, 80000, 0) == 1);
  CHECK(pc_ap_store_level(&s, 1, 39999, 0) == 1);
  CHECK(pc_ap_store_level(&s, 1, 40000, 0) == 2);
  CHECK(pc_ap_store_level(&s, 2, 75000, 0) == 3);
  u32 cap = 0;
  CHECK(pc_ap_store_sales_cap(&s, 0, &cap) == 1 && cap == 15000);
  CHECK(pc_ap_store_sales_cap(&s, 1, &cap) == 1 && cap == 40000);
  CHECK(pc_ap_store_sales_cap(&s, 2, &cap) == 1 && cap == 75000);
  CHECK(pc_ap_store_sales_cap(&s, 3, &cap) == 1 && cap == 0xFFFFFFFF);
  // out of order thresholds: still one level at a time
  make(&s, AP_STORE_SALES, 50000, 20000, 75000);
  CHECK(pc_ap_store_level(&s, 0, 30000, 0) == 0);
  CHECK(pc_ap_store_level(&s, 0, 50000, 0) == 1);
  CHECK(pc_ap_store_level(&s, 1, 50000, 0) == 2);
}

static void test_catalog(void) {
  pc_ap_store s;
  make(&s, AP_STORE_CATALOG, 30, 70, 120);
  CHECK(pc_ap_store_level(&s, 0, 999999, 29) == 0); // sales don't matter
  CHECK(pc_ap_store_level(&s, 0, 0, 30) == 1);
  CHECK(pc_ap_store_level(&s, 1, 0, 200) == 2);
  CHECK(pc_ap_store_level(&s, 2, 0, 120) == 3);
  u32 cap = 0;
  CHECK(pc_ap_store_sales_cap(&s, 0, &cap) == 0);
}

int main(void) {
  test_vanilla();
  test_items();
  test_sales();
  test_catalog();
  TEST_DONE();
}
