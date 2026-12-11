// pc/src/pc_ap_credit.c: received credits, applying to the loan or savings,
// sidecar section (through the real pc_ap_state.c file code).
#include "test.h"
#define INI_IMPLEMENTATION
#include <ini.h>
#include "../../pc/src/pc_ap_state.c"
#include "../../pc/src/pc_ap_state_file.c"
#include "../../pc/src/pc_ap_credit.c"

// fake DLL item list
static int64_t t_items[8];
static int t_item_count;
int ap_item_count(int64_t id) {
  int n = 0;
  for (int i = 0; i < t_item_count; i++) if (t_items[i] == id) n++;
  return n;
}

// Received items worth `bells` in total (1000/3000/10000 tiers, plus houses to skip)
static void receive(int bells) {
  t_item_count = 0;
  t_items[t_item_count++] = 0x10000; // Progressive House: not a credit
  while (bells >= 10000) { t_items[t_item_count++] = PC_AP_ITEM_BELL_CREDIT + 2; bells -= 10000; }
  while (bells >= 3000)  { t_items[t_item_count++] = PC_AP_ITEM_BELL_CREDIT + 1; bells -= 3000; }
  while (bells >= 1000)  { t_items[t_item_count++] = PC_AP_ITEM_BELL_CREDIT; bells -= 1000; }
}

static void make(pc_ap_credit* c) {
  static ap_slotdata sd;
  memset(&sd, 0, sizeof(sd));
  sd.bell_credits[0] = 1000; sd.bell_credits[1] = 3000; sd.bell_credits[2] = 10000;
  pc_ap_credit_init(c, &sd);
}

static void test_received(void) {
  pc_ap_credit c;
  memset(&c, 0x55, sizeof(c)); // init must not leave garbage
  make(&c);
  CHECK(c.applied == 0);
  t_item_count = 0;
  CHECK(pc_ap_credit_received(&c) == 0);
  int64_t items[] = { 0x10000, PC_AP_ITEM_BELL_CREDIT, PC_AP_ITEM_BELL_CREDIT + 2,
                      PC_AP_ITEM_BELL_CREDIT + 3 }; // house and past the last tier: not credits
  memcpy(t_items, items, sizeof(items));
  t_item_count = 4;
  CHECK(pc_ap_credit_received(&c) == 11000);
  c.applied = 7000;
  CHECK(pc_ap_credit_pending(&c) == 4000);
}

static void test_apply(void) {
  pc_ap_credit c;
  Private_c priv;
  int to_savings;
  make(&c);
  memset(&priv, 0, sizeof(priv));

  // nothing received
  priv.inventory.loan = 5100;
  receive(0);
  CHECK(pc_ap_credit_apply(&c, &priv, 1, &to_savings) == 0);

  // loan: partly, then down to 100 (the rest waits)
  receive(3000);
  CHECK(pc_ap_credit_apply(&c, &priv, 1, &to_savings) == 3000 && !to_savings);
  CHECK(priv.inventory.loan == 2100 && c.applied == 3000);
  receive(13000);
  CHECK(pc_ap_credit_apply(&c, &priv, 1, &to_savings) == 2000 && !to_savings);
  CHECK(priv.inventory.loan == 100 && c.applied == 5000);
  CHECK(pc_ap_credit_pending(&c) == 8000);
  receive(13000);
  CHECK(pc_ap_credit_apply(&c, &priv, 1, &to_savings) == 0); // last 100 owed

  // paid, next loan not set yet (or renew: loan reads 0, not counted as paid)
  priv.inventory.loan = 0;
  receive(13000);
  CHECK(pc_ap_credit_apply(&c, &priv, 2, &to_savings) == 0);
  CHECK(priv.bank_account == 0 && c.applied == 5000);

  // last loan, last 100 owed: no savings
  priv.inventory.loan = 100;
  receive(13000);
  CHECK(pc_ap_credit_apply(&c, &priv, 4, &to_savings) == 0);

  // all loans paid: savings, up to the cap
  priv.inventory.loan = 0;
  receive(13000);
  CHECK(pc_ap_credit_apply(&c, &priv, 5, &to_savings) == 8000 && to_savings);
  CHECK(priv.bank_account == 8000 && c.applied == 13000);
  priv.bank_account = mPr_DEPOSIT_MAX - 7;
  receive(23000);
  CHECK(pc_ap_credit_apply(&c, &priv, 5, &to_savings) == 7);
  CHECK(priv.bank_account == mPr_DEPOSIT_MAX && c.applied == 13007);
  receive(23000);
  CHECK(pc_ap_credit_apply(&c, &priv, 5, &to_savings) == 0); // full
}

static void test_sidecar(void) {
  pc_ap_credit c;
  make(&c);
  c.applied = 12345;
  ini_t* ini = ini_create(NULL);
  pc_ap_credit_save(&c, ini);
  CHECK(pc_ap_state_write("credit.ini", ini));
  ini_destroy(ini);

  make(&c);
  ini = pc_ap_state_read("credit.ini");
  CHECK(ini != NULL);
  pc_ap_credit_load(&c, ini);
  ini_destroy(ini);
  CHECK(c.applied == 12345);
}

int main(void) {
  test_received();
  test_apply();
  test_sidecar();
  TEST_DONE();
}
