#include <string.h>
// pc/src/pc_ap_treesanity.c: tree item ids, location ids (apworld treesanity.py), checks left per
// fruit, AP items per tree (cap by what's on the ground), pickup order, Nook's sapling slots, the
// foreign fruit swap.
#include "test.h"
#include "../../pc/src/pc_ap_treesanity.c"

// stub: checked locations (server list + sent this session)
static int64_t t_checked[128]; static int t_checked_n;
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

static pc_ap_treesanity t_on(int per_fruit) {
  ap_slotdata sd;
  pc_ap_treesanity s;
  memset(&sd, 0, sizeof(sd));
  sd.valid = 1; sd.tree_per_fruit = per_fruit;
  pc_ap_treesanity_init(&s, &sd);
  t_checked_n = 0;
  return s;
}

static void t_send_all(int fruit, int per_fruit) {
  for (int k = 1; k <= per_fruit; k++) t_checked[t_checked_n++] = pc_ap_treesanity_location(fruit, k);
}

#define APPLE 0
#define CHERRY 1
#define PEAR 2
#define PEACH 3
#define ORANGE 4

static void test_ids(void) {
  // right after the 12 beach items (0x2531-0x253C), one per fruit
  CHECK(PC_AP_TREE_ITEM_START == 0x253D);
  CHECK(!pc_ap_treesanity_is_item(0x253C));
  CHECK(pc_ap_treesanity_is_item(0x253D) && pc_ap_treesanity_is_item(0x2541));
  CHECK(!pc_ap_treesanity_is_item(0x2542));
  CHECK(!pc_ap_treesanity_is_item(ITM_FOOD_APPLE));
  // treesanity.py: TREE_BASE_ID + fruit * 0x100 + k ("Tree: Apple 1" .. "Tree: Orange 20")
  CHECK(pc_ap_treesanity_location(APPLE, 1) == 0x60001);
  CHECK(pc_ap_treesanity_location(ORANGE, 20) == 0x60414);
  // the game's fruit order
  CHECK(ITM_FOOD_APPLE + CHERRY == ITM_FOOD_CHERRY && ITM_FOOD_APPLE + ORANGE == ITM_FOOD_ORANGE);
}

static void test_trees(void) {
  // only bearing fruit trees; the tree ids aren't in fruit order
  CHECK(pc_ap_treesanity_tree_fruit(TREE_APPLE_FRUIT) == APPLE);
  CHECK(pc_ap_treesanity_tree_fruit(TREE_CHERRY_FRUIT) == CHERRY);
  CHECK(pc_ap_treesanity_tree_fruit(TREE_PEAR_FRUIT) == PEAR);
  CHECK(pc_ap_treesanity_tree_fruit(TREE_PEACH_FRUIT) == PEACH);
  CHECK(pc_ap_treesanity_tree_fruit(TREE_ORANGE_FRUIT) == ORANGE);
  CHECK(pc_ap_treesanity_tree_fruit(TREE_APPLE_NOFRUIT_2) == -1);
  CHECK(pc_ap_treesanity_tree_fruit(TREE_PALM_FRUIT) == -1);
  CHECK(pc_ap_treesanity_tree_fruit(TREE) == -1);
  CHECK(pc_ap_treesanity_bare_tree(PEACH) == TREE_PEACH_NOFRUIT_2);
}

static void test_off(void) {
  ap_slotdata sd;
  pc_ap_treesanity s;
  memset(&sd, 0, sizeof(sd));
  sd.tree_per_fruit = 3; // no slot_data yet
  pc_ap_treesanity_init(&s, &sd);
  CHECK(pc_ap_treesanity_on_tree(&s, APPLE, 0) == 0);
  s = t_on(0); // Treesanity off
  CHECK(pc_ap_treesanity_left(&s, APPLE) == 0);
  CHECK(pc_ap_treesanity_on_tree(&s, APPLE, 0) == 0);
  // Nook still sells fruit the player has, 33% per plain sapling slot (Fruit Filler, the town's)
  CHECK(pc_ap_treesanity_shop_slot(&s, 0, 1 << PEAR, 0, 0) == ITM_FOOD_PEAR);
  CHECK(pc_ap_treesanity_shop_slot(&s, 1, 1 << PEAR, 32, 3) == ITM_FOOD_PEAR);
  CHECK(pc_ap_treesanity_shop_slot(&s, 0, 1 << PEAR, 33, 0) == ITM_SAPLING);
}

static void test_on_tree(void) {
  pc_ap_treesanity s = t_on(5);
  // at most 3 (one harvest), the rest wait for the next one
  CHECK(pc_ap_treesanity_on_tree(&s, PEAR, 0) == 3);
  // the ground's AP items count against the checks left: 5 left, 3 lying there = 2 on each tree
  CHECK(pc_ap_treesanity_on_tree(&s, PEAR, 3) == 2);
  CHECK(pc_ap_treesanity_on_tree(&s, PEAR, 5) == 0);
  CHECK(pc_ap_treesanity_on_tree(&s, PEAR, 9) == 0);
  // one check left (e.g. one drop got lost): 1 AP item and 2 pears
  t_send_all(PEAR, 4);
  CHECK(pc_ap_treesanity_left(&s, PEAR) == 1);
  CHECK(pc_ap_treesanity_on_tree(&s, PEAR, 0) == 1);
  // all sent: real fruit; other fruit unaffected
  t_checked[t_checked_n++] = pc_ap_treesanity_location(PEAR, 5);
  CHECK(pc_ap_treesanity_on_tree(&s, PEAR, 0) == 0);
  CHECK(pc_ap_treesanity_on_tree(&s, PEACH, 0) == 3);
}

static void test_pickup(void) {
  pc_ap_treesanity s = t_on(3);
  mActor_name_t cherry = PC_AP_TREE_ITEM_START + CHERRY;
  // next unsent check of the item's fruit, in order, then none
  CHECK(pc_ap_treesanity_pickup(&s, cherry) == pc_ap_treesanity_location(CHERRY, 1));
  t_checked[t_checked_n++] = pc_ap_treesanity_location(CHERRY, 1);
  t_checked[t_checked_n++] = pc_ap_treesanity_location(CHERRY, 3);
  CHECK(pc_ap_treesanity_pickup(&s, cherry) == pc_ap_treesanity_location(CHERRY, 2));
  t_checked[t_checked_n++] = pc_ap_treesanity_location(CHERRY, 2);
  CHECK(pc_ap_treesanity_pickup(&s, cherry) == -1);
  CHECK(pc_ap_treesanity_pickup(&s, PC_AP_BEACH_ITEM_START) == -1);
}

static void test_name(void) {
  char name[17];
  pc_ap_treesanity_name(PC_AP_TREE_ITEM_START, name, 16);
  CHECK(strcmp(name, "AP Apple        ") == 0);
  pc_ap_treesanity_name(PC_AP_TREE_ITEM_END - 1, name, 16);
  CHECK(strcmp(name, "AP Orange       ") == 0);
}

static void test_shop(void) {
  pc_ap_treesanity s = t_on(3);
  int apple_pear = (1 << APPLE) | (1 << PEAR);
  // checks left: slot 0 always one of the open fruit, the other slots saplings (roll ignored)
  CHECK(pc_ap_treesanity_shop_slot(&s, 0, apple_pear, 99, 0) == ITM_FOOD_APPLE);
  CHECK(pc_ap_treesanity_shop_slot(&s, 0, apple_pear, 99, 1) == ITM_FOOD_PEAR);
  CHECK(pc_ap_treesanity_shop_slot(&s, 0, apple_pear, 99, 2) == ITM_FOOD_APPLE); // pick wraps
  CHECK(pc_ap_treesanity_shop_slot(&s, 1, apple_pear, 0, 0) == ITM_SAPLING);
  // only fruit with checks left: apple done, so pear every time
  t_send_all(APPLE, 3);
  CHECK(pc_ap_treesanity_shop_slot(&s, 0, apple_pear, 99, 0) == ITM_FOOD_PEAR);
  CHECK(pc_ap_treesanity_shop_slot(&s, 0, apple_pear, 99, 1) == ITM_FOOD_PEAR);
  // fruit not owned never sells (peach has checks left but isn't available)
  CHECK(pc_ap_treesanity_shop_slot(&s, 0, 1 << APPLE, 99, 0) == ITM_SAPLING);
  // all done: each slot 33% (roll 0-32) one of the done fruit, else a sapling
  t_send_all(PEAR, 3);
  CHECK(pc_ap_treesanity_shop_slot(&s, 0, apple_pear, 0, 1) == ITM_FOOD_PEAR);
  CHECK(pc_ap_treesanity_shop_slot(&s, 2, apple_pear, 32, 0) == ITM_FOOD_APPLE);
  CHECK(pc_ap_treesanity_shop_slot(&s, 0, apple_pear, 33, 0) == ITM_SAPLING);
  CHECK(pc_ap_treesanity_shop_slot(&s, 0, 0, 0, 0) == ITM_SAPLING);
}

static void test_other_fruit(void) {
  // a received non-town fruit, never the town's own while there is one
  int have = (1 << APPLE) | (1 << PEACH) | (1 << ORANGE); // town apple
  CHECK(pc_ap_treesanity_other_fruit(have, APPLE, 0) == ITM_FOOD_PEACH);
  CHECK(pc_ap_treesanity_other_fruit(have, APPLE, 1) == ITM_FOOD_ORANGE);
  CHECK(pc_ap_treesanity_other_fruit(have, APPLE, 2) == ITM_FOOD_PEACH);
  // nothing received: the town fruit
  CHECK(pc_ap_treesanity_other_fruit(1 << CHERRY, CHERRY, 3) == ITM_FOOD_CHERRY);
  CHECK(pc_ap_treesanity_other_fruit(0, CHERRY, 3) == ITM_FOOD_CHERRY);
}

int main(void) {
  test_ids();
  test_trees();
  test_off();
  test_on_tree();
  test_pickup();
  test_name();
  test_shop();
  test_other_fruit();
  TEST_DONE();
}
