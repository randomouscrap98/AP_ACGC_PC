// pc/src/pc_ap_catalog_menu.c: Catalog page: opens on the first unfinished pool, left/right
// wrap over the pools, up/down scroll clamped by rows of two, names trimmed, locked pools
// show no items. Drawing runs against counting stubs.
#include "test.h"
#include "../../pc/src/pc_ap_catalog_menu.c"
#include "../../pc/src/pc_menu_list.c"
static pc_ap_catalog_menu t_m;


// facade stubs: 3 pools, pool 0 = 30 items, pool 1 = 3, pool 2 locked
static int t_open = 2, t_first;
int pc_ap_catalog_pools_open(void) { return t_open; }
int pc_ap_catalog_pools_total(void) { return 3; }
int pc_ap_catalog_first_unfinished_pool(void) { return t_first; }
int pc_ap_catalog_pool_items(int pool, mActor_name_t* out, int max) {
  int n = pool == 0 ? 30 : pool == 1 ? 3 : 0;
  if (pool >= t_open) return 0;
  for (int i = 0; i < n && i < max; i++) out[i] = (mActor_name_t)(0x1000 + pool * 0x100 + i * 4);
  return n;
}
// "chair" padded with spaces, as the game's names are
void mIN_copy_name_str(u8* str, mActor_name_t item) {
  memset(str, CHAR_SPACE, mIN_ITEM_NAME_LEN);
  memcpy(str, "chair", 5);
}
// every 0x10 boundary item is in the catalog
int mSP_CollectCheck(mActor_name_t item) { return (item & 0xF) == 0; }

// drawing: count what's drawn
static int t_left, t_white_left;
void pc_menu_dim_rect(struct graph_s* graph, int alpha) {}
void pc_menu_fixtext(char* text) {}
void pc_menu_draw_centered(struct game_s* game, const char* s, f32 y, int r, int g, int b, int a, f32 scale) {}
void pc_menu_draw_left(struct game_s* game, const char* s, f32 x, f32 y, int r, int g, int b, int a, f32 scale) {
  t_left++;
  if (r == 255) t_white_left++;
}
void pc_menu_draw_star(struct game_s* game, f32 x, f32 y, int r, int g, int b, int a, f32 scale) {
  pc_menu_draw_left(game, "*", x, y, r, g, b, a, scale);
}

static GAME t_game;

static int drawn_left(int* white) {
  t_left = t_white_left = 0;
  pc_ap_catalog_menu_draw(&t_m, &t_game);
  *white = t_white_left;
  return t_left;
}

int main(void) {
  t_first = 1;
  pc_ap_catalog_menu_enter(&t_m);
  CHECK(t_m.pool == 1 && t_m.list.count == 3 && t_m.list.scroll == 0);
  CHECK_STR(t_m.names[0], "chair");
  pc_ap_catalog_menu_input(&t_m, PC_MENU_DOWN); // 2 rows: nothing to scroll
  CHECK(t_m.list.scroll == 0);

  // left/right wrap
  pc_ap_catalog_menu_input(&t_m, PC_MENU_RIGHT);
  CHECK(t_m.pool == 2 && t_m.list.count == 0); // locked
  pc_ap_catalog_menu_input(&t_m, PC_MENU_RIGHT);
  CHECK(t_m.pool == 0 && t_m.list.count == 30);
  pc_ap_catalog_menu_input(&t_m, PC_MENU_LEFT);
  CHECK(t_m.pool == 2);
  pc_ap_catalog_menu_input(&t_m, PC_MENU_RIGHT);

  // pool 0: 15 rows, 11 visible -> scroll 0..4
  for (int i = 0; i < 10; i++) pc_ap_catalog_menu_input(&t_m, PC_MENU_DOWN);
  CHECK(t_m.list.scroll == 4);
  pc_ap_catalog_menu_input(&t_m, PC_MENU_UP);
  CHECK(t_m.list.scroll == 3);
  for (int i = 0; i < 10; i++) pc_ap_catalog_menu_input(&t_m, PC_MENU_UP);
  CHECK(t_m.list.scroll == 0);

  // drawing: 22 visible items; collected (ids 0x1000, 0x1010, ... = every 4th) get a star too
  int white;
  CHECK(drawn_left(&white) == 22 + 6 && white == 12); // items 0,4,...,20: 6 stars + 6 names
  pc_ap_catalog_menu_input(&t_m, PC_MENU_DOWN);
  pc_ap_catalog_menu_input(&t_m, PC_MENU_DOWN);
  pc_ap_catalog_menu_input(&t_m, PC_MENU_DOWN);
  pc_ap_catalog_menu_input(&t_m, PC_MENU_DOWN); // items 8..29
  CHECK(drawn_left(&white) == 22 + 6 && white == 12); // 8,12,...,28

  // a new pool starts at the top
  pc_ap_catalog_menu_input(&t_m, PC_MENU_RIGHT);
  CHECK(t_m.pool == 1 && t_m.list.scroll == 0);

  // locked pool: nothing listed
  pc_ap_catalog_menu_input(&t_m, PC_MENU_RIGHT);
  CHECK(drawn_left(&white) == 0);

  TEST_DONE();
}
