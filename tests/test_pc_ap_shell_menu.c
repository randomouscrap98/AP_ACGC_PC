// pc/src/pc_ap_shell_menu.c (+ pc_menu_list.c): Shells page: found / total per month and overall,
// star + white when a month is complete, "(Locked)" months under Timesanity. Input lives on the Other page (pc_ap_other_menu.c).
// Drawing runs against recording stubs.
#include "test.h"
#include "../../pc/src/pc_ap_shell_menu.c"
#include "../../pc/src/pc_menu_list.c"

// facade stubs
static int t_per_month, t_left[12], t_frozen, t_months;
int pc_ap_shells_per_month(void) { return t_per_month; }
int pc_ap_shells_left(int month) { return t_left[month]; }
int pc_ap_time_frozen(void) { return t_frozen; }
int pc_ap_time_owned_months(void) { return t_months; }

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
static pc_ap_shell_menu t_m;

static void draw(void) {
  t_n = 0;
  t_status[0] = 0;
  pc_ap_shell_menu_draw_page(&t_m, &t_game, "Shells");
}

// Texts drawn on month's line, joined with "|" (star, name, count)
static const char* line(int month) {
  static char out[96];
  f32 y = pc_menu_list_y(&t_m.list, month);
  out[0] = 0;
  for (int i = 0; i < t_n; i++) {
    if (t_drawn[i].y != y) continue;
    if (out[0]) strcat(out, "|");
    strcat(out, t_drawn[i].s);
  }
  return out;
}

// Colour (red channel) of month's name
static int name_r(int month) {
  f32 y = pc_menu_list_y(&t_m.list, month);
  for (int i = 0; i < t_n; i++) if (t_drawn[i].y == y && t_drawn[i].x == 86.0f) return t_drawn[i].r;
  return -1;
}

static void test_counts(void) {
  t_per_month = 3;
  t_frozen = 0;
  for (int m = 0; m < 12; m++) t_left[m] = 3;
  t_left[0] = 0; // January done
  t_left[5] = 2; // June 1 found
  pc_ap_shell_menu_enter(&t_m);
  CHECK(t_m.list.count == 12);
  draw();
  CHECK_STR(t_status, "4 / 36 found");
  CHECK_STR(line(0), "*|January|3 / 3");
  CHECK_STR(line(5), "June|1 / 3");
  CHECK_STR(line(11), "December|0 / 3");
  CHECK(name_r(0) == 255 && name_r(5) == 150);
}

static void test_locked(void) {
  // Timesanity: months not owned show "(Locked)", no count, no star even when complete
  t_per_month = 2;
  for (int m = 0; m < 12; m++) t_left[m] = 2;
  t_left[1] = 0; // February complete but locked
  t_left[2] = 0; // March complete and owned
  t_frozen = 1;
  t_months = 1 << 2;
  pc_ap_shell_menu_enter(&t_m);
  draw();
  CHECK_STR(line(1), "(Locked)");
  CHECK_STR(line(2), "*|March|2 / 2");
  CHECK(name_r(1) == 150);
  // the overall count still includes locked months
  CHECK_STR(t_status, "4 / 24 found");
  t_frozen = 0;
}

int main(void) {
  test_counts();
  test_locked();
  TEST_DONE();
}
