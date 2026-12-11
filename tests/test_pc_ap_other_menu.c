// pc/src/pc_ap_other_menu.c (+ pc_menu_list.c): the "Other" page: which tabs show and in what order (Furniture Set /
// Chess Set goals, Radio, Shells, Trees), "< ... >" in the header only with more than one, left/right switching
// (wraps) with each tab's own enter, up/down scrolling on the tab's list, cancel back, and each tab drawn by its own
// page module under our header. Drawing runs against recording stubs.
#include "test.h"
#include "../../pc/src/pc_ap_other_menu.c"
#include "../../pc/src/pc_menu_list.c"

// facade stubs
static int t_set_count, t_chess, t_radio_total, t_shells, t_trees;
static int t_listened[PC_AP_RADIO_SONGS];
int pc_ap_ftr_set_count(void) { return t_set_count; }
int pc_ap_ftr_chess_on(void) { return t_chess; }
int pc_ap_radio_total(void) { return t_radio_total; }
int pc_ap_radio_song(int index) { return index; }
int pc_ap_radio_received(int song) { return song == 1; }
void pc_ap_radio_listened_songs(unsigned char* out) {
  for (int i = 0; i < PC_AP_RADIO_SONGS; i++) out[i] = (unsigned char)t_listened[i];
}
int pc_ap_shells_per_month(void) { return t_shells; }
int pc_ap_trees_per_fruit(void) { return t_trees; }

// "song <n>", padded with spaces as the game's names are
void mIN_copy_name_str(u8* str, mActor_name_t item) {
  char text[32];
  snprintf(text, sizeof(text), "song %d", (int)(item - ITM_MINIDISK_START));
  memset(str, CHAR_SPACE, mIN_ITEM_NAME_LEN);
  memcpy(str, text, strlen(text));
}

static GAME t_game;
static pc_ap_other_menu t_m;

// the tab modules: record which one was entered / drawn, and the header it got
static int t_ftr_enters, t_ftr_last_chess, t_shells_enters, t_trees_enters;
static int t_shells_enters_ok, t_trees_enters_ok;
static char t_ftr_header[32], t_shells_header[32], t_trees_header[32];

void pc_ap_ftr_menu_enter(pc_ap_ftr_menu* m, int chess) {
  t_ftr_enters++;
  t_ftr_last_chess = chess;
  pc_menu_list_set(&m->list, 2, 1, PC_AP_OTHER_MENU_ROWS);
}
void pc_ap_ftr_menu_draw_page(const pc_ap_ftr_menu* m, struct game_s* game, const char* header) {
  snprintf(t_ftr_header, sizeof(t_ftr_header), "%s", header);
}
void pc_ap_shell_menu_enter(pc_ap_shell_menu* m) {
  t_shells_enters++;
  t_shells_enters_ok = m == &t_m.shells;
  pc_menu_list_set(&m->list, 12, 1, 12);
}
void pc_ap_shell_menu_draw_page(const pc_ap_shell_menu* m, struct game_s* game, const char* header) {
  snprintf(t_shells_header, sizeof(t_shells_header), "%s", header);
}
void pc_ap_tree_menu_enter(pc_ap_tree_menu* m) {
  t_trees_enters++;
  t_trees_enters_ok = m == &t_m.trees;
  pc_menu_list_set(&m->list, 5, 1, 5); // the 5 fruit
}
void pc_ap_tree_menu_draw_page(const pc_ap_tree_menu* m, struct game_s* game, const char* header) {
  snprintf(t_trees_header, sizeof(t_trees_header), "%s", header);
}

// drawing: record every text with its position and colour
typedef struct { char s[32]; f32 x, y; int r; } t_draw;
static t_draw t_drawn[256];
static int t_n;
static char t_header[40], t_status[40];
void pc_menu_dim_rect(struct graph_s* graph, int alpha) {}
void pc_menu_fixtext(char* text) {} // text stays ASCII
int pc_text_width(const char* s) { return (int)strlen(s) * 8; }
void pc_menu_draw_centered(struct game_s* game, const char* s, f32 y, int r, int g, int b, int a, f32 scale) {
  if (y == 14.0f) snprintf(t_header, sizeof(t_header), "%s", s); // pc_menu_list_draw's header line
  if (y == 30.0f) snprintf(t_status, sizeof(t_status), "%s", s); // and its status line
}
void pc_menu_draw_left(struct game_s* game, const char* s, f32 x, f32 y, int r, int g, int b, int a, f32 scale) {
  if (t_n < 256) {
    snprintf(t_drawn[t_n].s, sizeof(t_drawn[t_n].s), "%s", s);
    t_drawn[t_n].x = x;
    t_drawn[t_n].y = y;
    t_drawn[t_n].r = r;
    t_n++;
  }
}
void pc_menu_draw_star(struct game_s* game, f32 x, f32 y, int r, int g, int b, int a, f32 scale) {
  pc_menu_draw_left(game, "*", x, y, r, g, b, a, scale);
}

static void reset(void) {
  t_set_count = t_chess = t_radio_total = t_shells = t_trees = 0;
  memset(t_listened, 0, sizeof(t_listened));
  t_ftr_enters = t_shells_enters = t_trees_enters = 0;
  t_ftr_last_chess = -1;
  t_ftr_header[0] = t_shells_header[0] = t_trees_header[0] = 0;
}

static void draw(void) {
  t_n = 0;
  t_header[0] = t_status[0] = 0;
  pc_ap_other_menu_draw(&t_m, &t_game);
}

// Index of the single text drawn as `text`, -1 if it isn't there (the star / key are their own texts)
static int drawn_index(const char* text) {
  for (int i = 0; i < t_n; i++) if (strcmp(t_drawn[i].s, text) == 0) return i;
  return -1;
}

static int drawn_red(const char* text) {
  int i = drawn_index(text);
  return i < 0 ? -1 : t_drawn[i].r;
}

static void test_no_tabs(void) {
  reset();
  CHECK(pc_ap_other_menu_on() == 0);
  pc_ap_other_menu_enter(&t_m);
  CHECK(t_m.tab_count == 0);
  CHECK(pc_ap_other_menu_input(&t_m, PC_MENU_UP) == PC_MENU_STAY);
  CHECK(pc_ap_other_menu_input(&t_m, PC_MENU_RIGHT) == PC_MENU_STAY);
  CHECK(pc_ap_other_menu_input(&t_m, PC_MENU_CANCEL) == PC_MENU_BACK);
  draw();
  CHECK(t_header[0] == 0); // nothing drawn (no list)
}

static void test_tab_order(void) {
  reset();
  t_set_count = 2;
  t_chess = 1;
  t_radio_total = 3;
  t_shells = 3;
  t_trees = 2;
  CHECK(pc_ap_other_menu_on() == 1);
  pc_ap_other_menu_enter(&t_m);
  CHECK(t_m.tab_count == 5);
  CHECK(t_m.tabs[0] == PC_AP_OTHER_TAB_FTR_SET);
  CHECK(t_m.tabs[1] == PC_AP_OTHER_TAB_CHESS);
  CHECK(t_m.tabs[2] == PC_AP_OTHER_TAB_RADIO);
  CHECK(t_m.tabs[3] == PC_AP_OTHER_TAB_SHELLS);
  CHECK(t_m.tabs[4] == PC_AP_OTHER_TAB_TREES);
  // the first tab is entered: the Furniture Set page
  CHECK(t_m.tab == 0);
  CHECK(t_ftr_enters == 1 && t_ftr_last_chess == 0);
  CHECK(t_m.radio_count == 3);
  CHECK_STR(t_m.radio_names[0], "song 0");
  CHECK_STR(t_m.radio_names[2], "song 2");
  draw();
  CHECK_STR(t_ftr_header, "< Furniture Set >"); // the page gets the header, it draws it
}

static void test_switch(void) {
  reset();
  t_set_count = 2;
  t_chess = 1;
  t_shells = 3;
  pc_ap_other_menu_enter(&t_m);
  CHECK(t_m.tab_count == 3);
  // right: the Chess Set page (its own kind)
  CHECK(pc_ap_other_menu_input(&t_m, PC_MENU_TAB_RIGHT) == PC_MENU_STAY);
  CHECK(t_m.tabs[t_m.tab] == PC_AP_OTHER_TAB_CHESS);
  CHECK(t_ftr_enters == 2 && t_ftr_last_chess == 1);
  draw();
  CHECK_STR(t_ftr_header, "< Chess Set >");
  // right: Shells, entered through its own page
  CHECK(pc_ap_other_menu_input(&t_m, PC_MENU_RIGHT) == PC_MENU_STAY);
  CHECK(t_m.tabs[t_m.tab] == PC_AP_OTHER_TAB_SHELLS);
  CHECK(t_shells_enters == 1 && t_shells_enters_ok);
  CHECK(t_m.shells.list.count == 12);
  draw();
  CHECK_STR(t_shells_header, "< Shells >");
  // right wraps to the first tab, left back past it to the last
  CHECK(pc_ap_other_menu_input(&t_m, PC_MENU_RIGHT) == PC_MENU_STAY);
  CHECK(t_m.tabs[t_m.tab] == PC_AP_OTHER_TAB_FTR_SET);
  CHECK(t_ftr_enters == 3 && t_ftr_last_chess == 0);
  CHECK(pc_ap_other_menu_input(&t_m, PC_MENU_TAB_LEFT) == PC_MENU_STAY);
  CHECK(t_m.tabs[t_m.tab] == PC_AP_OTHER_TAB_SHELLS);
  CHECK(t_shells_enters == 2);
  CHECK(pc_ap_other_menu_input(&t_m, PC_MENU_CANCEL) == PC_MENU_BACK);
}

static void test_trees_tab(void) {
  reset();
  t_trees = 2;
  pc_ap_other_menu_enter(&t_m);
  CHECK(t_m.tab_count == 1);
  CHECK(t_trees_enters == 1 && t_trees_enters_ok);
  draw();
  CHECK_STR(t_trees_header, "Trees"); // one tab: no arrows
}

static void test_radio(void) {
  reset();
  t_radio_total = 55;
  t_listened[2] = 1;
  pc_ap_other_menu_enter(&t_m);
  CHECK(t_m.tab_count == 1);
  draw();
  CHECK_STR(t_header, "Radio"); // one tab: no arrows
  CHECK_STR(t_status, "1 / 55 listened");
  // not received, not listened: the name only (gray); received: white + a star; listened: gold + the key
  char star[2] = { (char)CHAR_SYMBOL_STAR, 0 };
  char key[2] = { (char)CHAR_SYMBOL_KEY, 0 };
  CHECK(drawn_index("song 0") >= 0);
  CHECK(drawn_red("song 0") == 150); // PC_COL_MISSING
  CHECK(drawn_index(star) >= 0 && drawn_red(star) == 255); // song 1, PC_COL_HAVE
  CHECK(drawn_red("song 1") == 255);
  CHECK(drawn_index(key) >= 0 && drawn_red(key) == 255); // song 2, PC_COL_DONE (gold)
  CHECK(t_drawn[drawn_index(key)].x < t_drawn[drawn_index("song 2")].x); // the key hangs left of the name
  // 55 songs in two columns: 28 rows, 12 visible
  CHECK(pc_ap_other_menu_input(&t_m, PC_MENU_DOWN) == PC_MENU_STAY);
  CHECK(t_m.radio.scroll == 1);
  CHECK(pc_ap_other_menu_input(&t_m, PC_MENU_UP) == PC_MENU_STAY);
  CHECK(t_m.radio.scroll == 0);
  // left/right on a single tab stay
  CHECK(pc_ap_other_menu_input(&t_m, PC_MENU_RIGHT) == PC_MENU_STAY);
  CHECK(t_m.tab == 0);
  CHECK(pc_ap_other_menu_input(&t_m, PC_MENU_LEFT) == PC_MENU_STAY);
  CHECK(t_m.tab == 0);
}

int main(void) {
  test_no_tabs();
  test_tab_order();
  test_switch();
  test_trees_tab();
  test_radio();
  TEST_DONE();
}
