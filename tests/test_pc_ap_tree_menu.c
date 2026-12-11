// pc/src/pc_ap_tree_menu.c (+ pc_menu_list.c): Trees page: found / total per fruit and overall,
// star + white when a fruit is complete, "(Locked)" for fruit not received. Input lives on the Other page (pc_ap_other_menu.c).
// Drawing runs against recording stubs.
#include "test.h"
#include "../../pc/src/pc_ap_tree_menu.c"
#include "../../pc/src/pc_menu_list.c"

// facade stubs
static int t_per_fruit, t_left[5], t_owned;
int pc_ap_trees_per_fruit(void) { return t_per_fruit; }
int pc_ap_trees_left(int fruit) { return t_left[fruit]; }
int pc_ap_trees_fruit_owned(int fruit) { return (t_owned >> fruit) & 1; }

// drawing: record every text with its position and colour
typedef struct { char s[32]; f32 x, y; int r; } t_draw;
static t_draw t_drawn[64];
static int t_n;
static char t_status[32];
void pc_menu_dim_rect(struct graph_s* graph, int alpha) {}
void pc_menu_fixtext(char* text) {} // text stays ASCII
void pc_menu_draw_centered(struct game_s* game, const char* s, f32 y, int r, int g, int b, int a, f32 scale) {
  if (y == 30.0f) snprintf(t_status, sizeof(t_status), "%s", s); // pc_menu_list_draw's status line
}
void pc_menu_draw_left(struct game_s* game, const char* s, f32 x, f32 y, int r, int g, int b, int a, f32 scale) {
  if (t_n < 64) {
    snprintf(t_drawn[t_n].s, 32, "%s", s);
    t_drawn[t_n].x = x;
    t_drawn[t_n].y = y;
    t_drawn[t_n].r = r;
    t_n++;
  }
}
void pc_menu_draw_star(struct game_s* game, f32 x, f32 y, int r, int g, int b, int a, f32 scale) {
  pc_menu_draw_left(game, "*", x, y, r, g, b, a, scale);
}

static GAME t_game;
static pc_ap_tree_menu t_m;

static void draw(void) {
  t_n = 0;
  t_status[0] = 0;
  pc_ap_tree_menu_draw_page(&t_m, &t_game, "Trees");
}

// Texts drawn on fruit's line, joined with "|" (star, name, count)
static const char* line(int fruit) {
  static char out[96];
  f32 y = pc_menu_list_y(&t_m.list, fruit);
  out[0] = 0;
  for (int i = 0; i < t_n; i++) {
    if (t_drawn[i].y != y) continue;
    if (out[0]) strcat(out, "|");
    strcat(out, t_drawn[i].s);
  }
  return out;
}

static void test_counts(void) {
  t_per_fruit = 3;
  for (int f = 0; f < 5; f++) t_left[f] = 3;
  t_left[0] = 0; // apple done
  t_left[2] = 2; // pear 1 found
  t_owned = (1 << 0) | (1 << 2) | (1 << 3);
  pc_ap_tree_menu_enter(&t_m);
  CHECK(t_m.list.count == 5);
  draw();
  CHECK_STR(t_status, "4 / 15 found");
  CHECK_STR(line(0), "*|Apple|3 / 3");
  CHECK_STR(line(2), "Pear|1 / 3");
  CHECK_STR(line(3), "Peach|0 / 3");
  // not received yet: locked, named
  CHECK_STR(line(1), "Cherry|(Locked)");
  CHECK_STR(line(4), "Orange|(Locked)");
  // a found check shows its count even without the fruit (say, the fruit item came late)
  t_left[4] = 2;
  draw();
  CHECK_STR(line(4), "Orange|1 / 3");
}

int main(void) {
  test_counts();
  TEST_DONE();
}
