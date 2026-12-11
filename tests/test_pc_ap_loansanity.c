// pc/src/pc_ap_loansanity.c: config copy, offer gating, check ids, loan letter,
// sidecar section (through the real pc_ap_state.c file code).
#include "test.h"
#define INI_IMPLEMENTATION
#include <ini.h>
#include "../../pc/src/pc_ap_state.c"
#include "../../pc/src/pc_ap_state_file.c"
#include "../../pc/src/pc_ap_loansanity.c"

// fake DLL item list
static int64_t t_items[8];
static int t_item_count;
int ap_item_count(int64_t id) {
  int n = 0;
  for (int i = 0; i < t_item_count; i++) if (t_items[i] == id) n++;
  return n;
}

static void make(pc_ap_loansanity* l) {
  static ap_slotdata sd;
  memset(&sd, 0, sizeof(sd));
  sd.loansanity = 1;
  int loans[] = { 17400, 148000, 49800, 398000, 798000 };
  int checks[] = { 1, 2, 0, 3, 1 };
  for (int k = 0; k < AP_LOAN_NUM; k++) { sd.loans[k] = loans[k]; sd.loan_checks[k] = checks[k]; }
  snprintf(sd.loan_letter_text, sizeof(sd.loan_letter_text), "Ready!");
  pc_ap_loansanity_init(l, &sd);
}

static void test_init(void) {
  pc_ap_loansanity l;
  memset(&l, 0x55, sizeof(l)); // init must not leave garbage
  make(&l);
  CHECK(l.enabled == 1 && l.letter_pending == 0);
  CHECK_STR(l.letter_text, "Ready!");
  CHECK(pc_ap_loansanity_amount(&l, 0) == 17400);
  CHECK(pc_ap_loansanity_amount(&l, 4) == 798000);
  CHECK(pc_ap_loansanity_amount(&l, -1) == 0);
  CHECK(pc_ap_loansanity_amount(&l, AP_LOAN_NUM) == 0);
}

static void test_offer(void) {
  pc_ap_loansanity l;
  make(&l);
  int64_t items[] = { 0x10001, PC_AP_ITEM_PROGRESSIVE_HOUSE, 0x10003, PC_AP_ITEM_PROGRESSIVE_HOUSE,
                      PC_AP_ITEM_PROGRESSIVE_HOUSE };
  memcpy(t_items, items, sizeof(items));
  t_item_count = 0;
  CHECK(pc_ap_loansanity_houses_received(&l) == 0);
  t_item_count = 4;
  CHECK(pc_ap_loansanity_houses_received(&l) == 2);
  CHECK(!pc_ap_loansanity_offer_allowed(&l, 2)); // as many houses as built
  t_item_count = 5;
  CHECK(pc_ap_loansanity_offer_allowed(&l, 2));
  t_item_count = 0;
  l.enabled = 0; // vanilla upgrades
  CHECK(pc_ap_loansanity_offer_allowed(&l, 2));
}

// All check ids for `paid` loans into ids; returns the count
static int all_checks(const pc_ap_loansanity* l, int paid, int64_t* ids) {
  int it = 0, n = 0;
  int64_t id;
  while ((id = pc_ap_loansanity_next_check(l, paid, &it)) >= 0 && n < 16) {
    ids[n++] = id;
  }
  return n;
}

static void test_checks(void) {
  pc_ap_loansanity l;
  int64_t ids[16];
  make(&l);
  CHECK(all_checks(&l, 0, ids) == 0);
  CHECK(all_checks(&l, 1, ids) == 1 && ids[0] == 0x10001);
  CHECK(all_checks(&l, 2, ids) == 3 && ids[1] == 0x11001 && ids[2] == 0x11002);
  // loan 2 has no checks; loan 3 has three
  CHECK(all_checks(&l, 4, ids) == 6 && ids[3] == 0x13001 && ids[5] == 0x13003);
  CHECK(all_checks(&l, 5, ids) == 7 && ids[6] == 0x14001);
  CHECK(all_checks(&l, 99, ids) == 7); // past the last loan
  // done stays done
  int it = 7;
  CHECK(pc_ap_loansanity_next_check(&l, 5, &it) == -1 && it == 7);
}

// Letter: only once due, kept until sent, dropped once its loan isn't the one owed
static void test_letter(void) {
  pc_ap_loansanity l;
  make(&l);
  CHECK(!pc_ap_loansanity_letter_update(&l, 1)); // not due

  pc_ap_loansanity_letter_due(&l, 1); // medium loan down to 100
  CHECK(l.letter_pending == 2);
  CHECK(pc_ap_loansanity_letter_update(&l, 1));
  CHECK(pc_ap_loansanity_letter_update(&l, 1)); // stays until sent
  pc_ap_loansanity_letter_sent(&l);
  CHECK(!pc_ap_loansanity_letter_update(&l, 1));

  // paid off before it went out: dropped, and stays dropped
  pc_ap_loansanity_letter_due(&l, 2);
  CHECK(!pc_ap_loansanity_letter_update(&l, 3));
  CHECK(l.letter_pending == 0);
  CHECK(!pc_ap_loansanity_letter_update(&l, 2));
}

static void test_sidecar(void) {
  pc_ap_loansanity l;
  make(&l);
  pc_ap_loansanity_letter_due(&l, 3);
  ini_t* ini = ini_create(NULL);
  pc_ap_loansanity_save(&l, ini);
  CHECK(pc_ap_state_write("loans.ini", ini));
  ini_destroy(ini);

  make(&l);
  CHECK(l.letter_pending == 0);
  ini = pc_ap_state_read("loans.ini");
  CHECK(ini != NULL);
  pc_ap_loansanity_load(&l, ini);
  ini_destroy(ini);
  CHECK(l.letter_pending == 4);

  // missing key: 0
  ini = ini_create(NULL);
  pc_ap_loansanity_load(&l, ini);
  ini_destroy(ini);
  CHECK(l.letter_pending == 0);
  CHECK(pc_ap_state_read("missing.ini") == NULL);
}

int main(void) {
  test_init();
  test_offer();
  test_checks();
  test_letter();
  test_sidecar();
  TEST_DONE();
}
