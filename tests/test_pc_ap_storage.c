// pc/src/pc_ap_storage.c: put/take rules, compacting, limits, per-player sidecar round trip.
#include "test.h"
#define INI_IMPLEMENTATION
#include <ini.h>
#include "../../pc/src/pc_ap_state.c"
#include "../../pc/src/pc_ap_state_file.c"
#include "../../pc/src/pc_ap_storage.c"

static pc_ap_storage s;
static Private_c priv;

static void t_reset(int turnips_ok) {
  ap_slotdata sd;
  memset(&sd, 0, sizeof(sd));
  sd.global_storage = 1;
  sd.turnips_never_spoil = turnips_ok;
  memset(&s, 0x55, sizeof(s)); // init must not leave garbage
  pc_ap_storage_init(&s, &sd);
  memset(&priv, 0, sizeof(priv));
}

static void test_init(void) {
  t_reset(1);
  CHECK(s.mode == PC_AP_STORAGE_INDOORS && s.turnips_ok == 1);
  for(int p = 0; p < PLAYER_NUM; p++) {
    CHECK(s.count[p] == 0);
  }
}

static void test_allowed(void) {
  t_reset(0);
  CHECK(pc_ap_storage_allowed(&s, ITM_FOOD_APPLE, mPr_ITEM_COND_NORMAL));
  CHECK(!pc_ap_storage_allowed(&s, EMPTY_NO, mPr_ITEM_COND_NORMAL));
  CHECK(!pc_ap_storage_allowed(&s, ITM_FOOD_APPLE, mPr_ITEM_COND_PRESENT));
  CHECK(!pc_ap_storage_allowed(&s, ITM_FOOD_APPLE, mPr_ITEM_COND_QUEST));
  CHECK(!pc_ap_storage_allowed(&s, ITM_KABU_10, mPr_ITEM_COND_NORMAL));
  CHECK(!pc_ap_storage_allowed(&s, ITM_KABU_SPOILED, mPr_ITEM_COND_NORMAL));
  CHECK(pc_ap_storage_allowed(&s, ITM_KABU_END, mPr_ITEM_COND_NORMAL)); // next category
  t_reset(1);
  CHECK(pc_ap_storage_allowed(&s, ITM_KABU_100, mPr_ITEM_COND_NORMAL));
}

static void test_put_take(void) {
  t_reset(0);
  priv.inventory.pockets[0] = ITM_FOOD_APPLE;
  priv.inventory.pockets[3] = ITM_FOOD_PEAR;
  priv.inventory.pockets[4] = ITM_FOOD_CHERRY;
  priv.inventory.item_conditions = mPr_SET_ITEM_COND(0, 4, mPr_ITEM_COND_PRESENT);
  priv.inventory.pockets[5] = ITM_KABU_50;

  CHECK(pc_ap_storage_put(&s, 1, &priv, 1) == PC_AP_STORAGE_EMPTY);
  CHECK(pc_ap_storage_put(&s, 1, &priv, 4) == PC_AP_STORAGE_NOT_ALLOWED); // present
  CHECK(pc_ap_storage_put(&s, 1, &priv, 5) == PC_AP_STORAGE_NOT_ALLOWED); // turnips
  CHECK(priv.inventory.pockets[4] == ITM_FOOD_CHERRY && priv.inventory.pockets[5] == ITM_KABU_50);
  CHECK(pc_ap_storage_put(&s, 1, &priv, -1) == PC_AP_STORAGE_NOT_ALLOWED);
  CHECK(pc_ap_storage_put(&s, 1, &priv, mPr_POCKETS_SLOT_COUNT) == PC_AP_STORAGE_NOT_ALLOWED);
  CHECK(pc_ap_storage_put(&s, PLAYER_NUM, &priv, 0) == PC_AP_STORAGE_NOT_ALLOWED);

  CHECK(pc_ap_storage_put(&s, 1, &priv, 3) == PC_AP_STORAGE_OK);
  CHECK(pc_ap_storage_put(&s, 1, &priv, 0) == PC_AP_STORAGE_OK);
  CHECK(priv.inventory.pockets[0] == EMPTY_NO && priv.inventory.pockets[3] == EMPTY_NO);
  CHECK(s.count[1] == 2 && s.items[1][0] == ITM_FOOD_APPLE && s.items[1][1] == ITM_FOOD_PEAR); // newest first
  CHECK(s.count[0] == 0);

  // Take the first: goes to the first empty pocket (0), normal condition, the rest moves up
  priv.inventory.item_conditions = mPr_SET_ITEM_COND(priv.inventory.item_conditions, 0, mPr_ITEM_COND_QUEST);
  CHECK(pc_ap_storage_take(&s, 1, &priv, 0) == PC_AP_STORAGE_OK);
  CHECK(priv.inventory.pockets[0] == ITM_FOOD_APPLE);
  CHECK(mPr_GET_ITEM_COND(priv.inventory.item_conditions, 0) == mPr_ITEM_COND_NORMAL);
  CHECK(mPr_GET_ITEM_COND(priv.inventory.item_conditions, 4) == mPr_ITEM_COND_PRESENT); // others untouched
  CHECK(s.count[1] == 1 && s.items[1][0] == ITM_FOOD_PEAR);
  CHECK(pc_ap_storage_take(&s, 1, &priv, 1) == PC_AP_STORAGE_EMPTY);
  CHECK(pc_ap_storage_take(&s, 0, &priv, 0) == PC_AP_STORAGE_EMPTY); // other player's storage is empty

  // Pockets full: take refuses, storage unchanged
  for(int i = 0; i < mPr_POCKETS_SLOT_COUNT; i++) {
    if(priv.inventory.pockets[i] == EMPTY_NO) priv.inventory.pockets[i] = ITM_FOOD_ORANGE;
  }
  CHECK(pc_ap_storage_take(&s, 1, &priv, 0) == PC_AP_STORAGE_FULL);
  CHECK(s.count[1] == 1);
}

static void test_full(void) {
  t_reset(0);
  for(int i = 0; i < PC_AP_STORAGE_SLOTS; i++) {
    priv.inventory.pockets[0] = (mActor_name_t)(ITM_FOOD_APPLE + i % 5);
    CHECK(pc_ap_storage_put(&s, 2, &priv, 0) == PC_AP_STORAGE_OK);
  }
  priv.inventory.pockets[0] = ITM_FOOD_APPLE;
  CHECK(pc_ap_storage_put(&s, 2, &priv, 0) == PC_AP_STORAGE_FULL);
  CHECK(priv.inventory.pockets[0] == ITM_FOOD_APPLE && s.count[2] == PC_AP_STORAGE_SLOTS);
  // Newest first: index j holds put number SLOTS - 1 - j. Taking from the middle keeps the order
  CHECK(pc_ap_storage_take(&s, 2, &priv, 7) == PC_AP_STORAGE_OK);
  CHECK(s.count[2] == PC_AP_STORAGE_SLOTS - 1 && s.items[2][7] == ITM_FOOD_APPLE + (PC_AP_STORAGE_SLOTS - 1 - 8) % 5);
  CHECK(s.items[2][0] == ITM_FOOD_APPLE + (PC_AP_STORAGE_SLOTS - 1) % 5);
  CHECK(s.items[2][PC_AP_STORAGE_SLOTS - 2] == ITM_FOOD_APPLE + 0);
}

static void test_sidecar(void) {
  // All four players full (the biggest file) plus one short and one empty list
  t_reset(0);
  for(int p = 0; p < PLAYER_NUM; p++) {
    s.count[p] = PC_AP_STORAGE_SLOTS;
    for(int i = 0; i < PC_AP_STORAGE_SLOTS; i++) {
      s.items[p][i] = (mActor_name_t)(0x1000 + p * 0x400 + i);
    }
  }
  s.items[3][PC_AP_STORAGE_SLOTS - 1] = 0xFFFF;
  ini_t* ini = ini_create(NULL);
  pc_ap_storage_save(&s, ini);
  CHECK(pc_ap_state_write("storage.ini", ini));
  ini_destroy(ini);
  pc_ap_storage ref = s;
  t_reset(0);
  ini = pc_ap_state_read("storage.ini");
  CHECK(ini != NULL);
  pc_ap_storage_load(&s, ini);
  ini_destroy(ini);
  for(int p = 0; p < PLAYER_NUM; p++) {
    CHECK(s.count[p] == PC_AP_STORAGE_SLOTS);
    CHECK(memcmp(s.items[p], ref.items[p], sizeof(s.items[p])) == 0);
  }

  t_reset(0);
  s.count[1] = 2;
  s.items[1][0] = ITM_FOOD_APPLE;
  s.items[1][1] = ITM_FOOD_PEAR;
  ini = ini_create(NULL);
  pc_ap_storage_save(&s, ini);
  CHECK(pc_ap_ini_get_str(ini, PC_AP_STORAGE_SECTION, "player0") == NULL); // empty: no key
  CHECK(pc_ap_ini_get_str(ini, PC_AP_STORAGE_SECTION, "player1") != NULL);
  t_reset(0);
  pc_ap_storage_load(&s, ini);
  CHECK(s.count[0] == 0 && s.count[1] == 2 && s.items[1][0] == ITM_FOOD_APPLE && s.items[1][1] == ITM_FOOD_PEAR);
  ini_destroy(ini);

  // Missing file / section: empty. Junk: kept up to the first bad entry, zeros skipped
  t_reset(0);
  pc_ap_storage_load(&s, NULL);
  CHECK(s.count[0] == 0);
  ini = ini_create(NULL);
  pc_ap_ini_set_str(ini, PC_AP_STORAGE_SECTION, "player0", "2f00,0,1234,zz,5678");
  pc_ap_storage_load(&s, ini);
  CHECK(s.count[0] == 2 && s.items[0][0] == 0x2F00 && s.items[0][1] == 0x1234);
  ini_destroy(ini);
}

int main(void) {
  test_init();
  test_allowed();
  test_put_take();
  test_full();
  test_sidecar();
  TEST_DONE();
}
