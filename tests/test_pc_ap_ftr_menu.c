// pc/src/pc_ap_ftr_menu.c (+ pc_menu_list.c, pc_ap_furniture.c): Furniture Set / Chess Set pages:
// every piece listed, gray / white + star (received) / gold + key (in the house), chess
// "in house / needed" counters, "x / y found" status and the done messages, cancel goes back.
// Drawing runs against recording stubs; the house is a real mHm_hs_c.
#include "test.h"
#define INI_IMPLEMENTATION
#include <ini.h>
#include "../../pc/src/pc_ap_state.c"
#include "../../pc/src/pc_ap_state_file.c"
#include "../../pc/src/pc_ap_furniture.c"
#include "../../pc/src/pc_ap_ftr_menu.c"
#include "../../pc/src/pc_menu_list.c"

// fake DLL (pc_ap_furniture.c needs it, unused here)
size_t ap_getitemcount(void) { return 0; }
int64_t ap_getitem(size_t idx) { return -1; }
int ap_item_count(int64_t id) { return 0; }

#define CLASSIC_BED 0x1214
#define CLASSIC_WARDROBE 0x1004
#define T_PAWN_W FTR_START(FTR_NOG_PAWNW)
#define T_KING_B FTR_START(FTR_NOG_KINGB)

// facade stubs
static mActor_name_t t_set[2] = { CLASSIC_BED, CLASSIC_WARDROBE };
static mActor_name_t t_received[8];
static int t_nreceived;
static mHm_hs_c t_home;
static int t_no_home;
int pc_ap_ftr_set_count(void) { return 2; }
mActor_name_t pc_ap_ftr_set_piece(int i) { return t_set[i]; }
int pc_ap_ftr_received(mActor_name_t piece) {
  for (int i = 0; i < t_nreceived; i++) if (t_received[i] == piece) return 1;
  return 0;
}
struct home_s* pc_ap_my_home(void) { return t_no_home ? NULL : &t_home; }
// "bed", "wardrobe", "pawn", "king", else "piece", padded with spaces as the game's names are
void mIN_copy_name_str(u8* str, mActor_name_t item) {
  const char* s = item == CLASSIC_BED ? "bed" : item == CLASSIC_WARDROBE ? "wardrobe"
                : item == T_PAWN_W ? "pawn" : item == T_KING_B ? "king" : "piece";
  memset(str, CHAR_SPACE, mIN_ITEM_NAME_LEN);
  memcpy(str, s, strlen(s));
}

// drawing: record every text with its position and colour
typedef struct { char s[40]; f32 x, y; int r, g, b; } t_draw;
static t_draw t_drawn[64];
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
  if (t_n < 64) {
    snprintf(t_drawn[t_n].s, sizeof(t_drawn[t_n].s), "%s", s);
    t_drawn[t_n].x = x;
    t_drawn[t_n].y = y;
    t_drawn[t_n].r = r;
    t_drawn[t_n].g = g;
    t_drawn[t_n].b = b;
    t_n++;
  }
}

static GAME t_game;
static pc_ap_ftr_menu t_m;

static void draw(void) {
  t_n = 0;
  t_header[0] = t_status[0] = 0;
  pc_ap_ftr_menu_draw_page(&t_m, &t_game, t_m.chess ? "Chess Set" : "Furniture Set"); // the Other page passes this (with "< >" when it has more tabs)
}

// Texts drawn on line i, joined with "|"; star = "*", key = "K"
static const char* line(int i) {
  static char out[96];
  f32 y = pc_menu_list_y(&t_m.list, i);
  out[0] = 0;
  for (int k = 0; k < t_n; k++) {
    if (t_drawn[k].y != y) continue;
    if (out[0]) strcat(out, "|");
    char c = t_drawn[k].s[0];
    strcat(out, c == (char)CHAR_SYMBOL_STAR ? "*" : c == (char)CHAR_SYMBOL_KEY ? "K" : t_drawn[k].s);
  }
  return out;
}

// Colour of line i's name: 'g'ray, 'w'hite, 'o' = gold
static char colour(int i) {
  f32 y = pc_menu_list_y(&t_m.list, i);
  for (int k = 0; k < t_n; k++) {
    char c = t_drawn[k].s[0];
    if (t_drawn[k].y != y || c == (char)CHAR_SYMBOL_STAR || c == (char)CHAR_SYMBOL_KEY) continue;
    if (t_drawn[k].r == 150) return 'g';
    if (t_drawn[k].b == 255) return 'w';
    if (t_drawn[k].r == 255 && t_drawn[k].g == 215 && t_drawn[k].b == 0) return 'o';
  }
  return '?';
}

static void reset(void) {
  memset(&t_home, 0, sizeof(t_home));
  t_nreceived = 0;
  t_no_home = 0;
}

static void test_set(void) {
  reset();
  pc_ap_ftr_menu_enter(&t_m, 0);
  CHECK(t_m.list.count == 2);
  draw();
  CHECK_STR(t_header, "Furniture Set");
  CHECK_STR(t_status, "0 / 2 found");
  // nothing received: every name still shown, gray, no symbol
  CHECK_STR(line(0), "bed");
  CHECK_STR(line(1), "wardrobe");
  CHECK(colour(0) == 'g' && colour(1) == 'g');

  // received: white + star
  t_received[t_nreceived++] = CLASSIC_BED;
  draw();
  CHECK_STR(t_status, "1 / 2 found");
  CHECK_STR(line(0), "*|bed");
  CHECK(colour(0) == 'w');

  // in the house (rotated, on the upper floor): gold + key
  t_home.floors[mHm_ROOM_UPPER].layer_main.items[2][2] = CLASSIC_BED + 1;
  draw();
  CHECK_STR(line(0), "K|bed");
  CHECK(colour(0) == 'o');

  // all in, no basement yet
  t_received[t_nreceived++] = CLASSIC_WARDROBE;
  t_home.floors[mHm_ROOM_MAIN].layer_secondary.items[4][4] = CLASSIC_WARDROBE; // table top
  draw();
  CHECK_STR(t_status, "All in! Now build the basement");
  t_home.flags.has_basement = 1;
  draw();
  CHECK_STR(t_status, "All pieces are in your house!");

  // in the house without the AP item (shouldn't happen): still gold
  t_nreceived = 0;
  draw();
  CHECK(colour(1) == 'o');
}

static void test_chess(void) {
  reset();
  pc_ap_ftr_menu_enter(&t_m, 1);
  CHECK(t_m.list.count == PC_AP_CHESS_KINDS);
  CHECK(pc_menu_list_max_scroll(&t_m.list) == 0); // all 12 kinds on one screen
  draw();
  CHECK_STR(t_header, "Chess Set");
  CHECK_STR(t_status, "0 / 12 found");
  int pawn = 10, king = 7; // pc_ap_chess_pieces order
  CHECK_STR(line(pawn), "pawn|0 / 8");
  CHECK_STR(line(king), "king|0 / 1");

  // some pawns: white + star with the count, not gold until all 8
  t_received[t_nreceived++] = T_PAWN_W;
  for (int x = 0; x < 7; x++) t_home.floors[mHm_ROOM_BASEMENT].layer_main.items[0][x] = T_PAWN_W;
  draw();
  CHECK_STR(t_status, "1 / 12 found");
  CHECK_STR(line(pawn), "*|pawn|7 / 8");
  CHECK(colour(pawn) == 'w');
  t_home.floors[mHm_ROOM_MAIN].layer_main.items[5][5] = T_PAWN_W + 3;
  draw();
  CHECK_STR(line(pawn), "K|pawn|8 / 8");
  CHECK(colour(pawn) == 'o');
  // more than needed still reads as done
  t_home.floors[mHm_ROOM_MAIN].layer_main.items[5][6] = T_PAWN_W;
  draw();
  CHECK_STR(line(pawn), "K|pawn|9 / 8");

  // a full board
  t_home.flags.has_basement = 1;
  for (int k = 0; k < PC_AP_CHESS_KINDS; k++) {
    for (int n = 0; n < pc_ap_chess_needed[k]; n++) {
      t_home.floors[mHm_ROOM_UPPER].layer_main.items[k][n] = pc_ap_chess_pieces[k];
    }
  }
  draw();
  CHECK_STR(t_status, "All pieces are in your house!");
}

// x of the first text on line i starting with s
static f32 x_of(int i, const char* s) {
  f32 y = pc_menu_list_y(&t_m.list, i);
  for (int k = 0; k < t_n; k++) if (t_drawn[k].y == y && strncmp(t_drawn[k].s, s, strlen(s)) == 0) return t_drawn[k].x;
  return -1.0f;
}

static void test_layout(void) {
  // the names share one column, the chess counters another right after the longest name,
  // the block centered on screen (pc_text_width: 8 px per char in the stub)
  reset();
  t_received[t_nreceived++] = T_PAWN_W;
  pc_ap_ftr_menu_enter(&t_m, 1);
  draw();
  f32 name_x = x_of(0, "piece");
  CHECK(name_x > 0.0f && x_of(7, "king") == name_x && x_of(10, "pawn") == name_x);
  f32 count_x = x_of(0, "0 / 2");
  CHECK(count_x == x_of(10, "0 / 8"));
  f32 longest = 5 * 8 * 0.9f; // "piece"
  CHECK(count_x == name_x + longest + 16.0f);
  f32 block_w = longest + 16.0f + 5 * 8 * 0.9f; // star / key not counted
  CHECK(name_x == (320.0f - block_w) * 0.5f);
  CHECK(x_of(10, "\xb9") == name_x - 12.0f); // pawn's star hangs left
}

static void test_no_home(void) {
  // no house (shouldn't happen once a save is loaded): nothing in it, no crash
  reset();
  t_no_home = 1;
  pc_ap_ftr_menu_enter(&t_m, 1);
  draw();
  CHECK_STR(t_status, "0 / 12 found");
  CHECK_STR(line(0), "piece|0 / 2");
}

static void test_input(void) {
  CHECK(pc_ap_ftr_menu_input(&t_m, PC_MENU_CANCEL) == PC_MENU_BACK);
  CHECK(pc_ap_ftr_menu_input(&t_m, PC_MENU_UP) == PC_MENU_STAY);
  CHECK(pc_ap_ftr_menu_input(&t_m, PC_MENU_CONFIRM) == PC_MENU_STAY);
}

int main(void) {
  test_set();
  test_chess();
  test_layout();
  test_no_home();
  test_input();
  TEST_DONE();
}
