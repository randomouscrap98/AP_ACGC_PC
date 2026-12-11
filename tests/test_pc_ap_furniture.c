// pc/src/pc_ap_furniture.c: set goal pieces (config, rotations, blocked until received), mailing order, letter
// text, counting pieces in the house (floors, table tops, rotations, reserved tiles), the two goals, sidecar.
#include "test.h"
#define INI_IMPLEMENTATION
#include <ini.h>
#include "../../pc/src/pc_ap_state.c"
#include "../../pc/src/pc_ap_state_file.c"
#include "../../pc/src/pc_ap_furniture.c"

// fake DLL: the received item list
static int64_t t_items[16];
static size_t t_nitems;
size_t ap_getitemcount(void) { return t_nitems; }
int64_t ap_getitem(size_t idx) { return idx < t_nitems ? t_items[idx] : -1; }
int ap_item_count(int64_t id) {
  int n = 0;
  for (size_t i = 0; i < t_nitems; i++) n += t_items[i] == id;
  return n;
}

#define CLASSIC_BED 0x1214      // classic bed
#define CLASSIC_WARDROBE 0x1004 // classic wardrobe
#define SPOOKY_WARDROBE 0x1000  // not a goal piece
#define T_PAWN_W FTR_START(FTR_NOG_PAWNW)
#define T_KING_B FTR_START(FTR_NOG_KINGB)

static void make(pc_ap_furniture* f, int goal) {
  static ap_slotdata sd;
  memset(&sd, 0, sizeof(sd));
  sd.goal = goal;
  sd.furniture_set_count = 2;
  sd.furniture_set_items[0] = CLASSIC_BED;
  sd.furniture_set_items[1] = CLASSIC_WARDROBE;
  pc_ap_furniture_init(f, &sd);
}

static void test_pieces(void) {
  pc_ap_furniture f;
  memset(&f, 0x55, sizeof(f)); // init must not leave garbage
  make(&f, 0);
  CHECK(f.set_count == 0 && !f.chess && f.mailed == 0); // goals off: slot_data's set ignored
  CHECK(!pc_ap_furniture_is_piece(&f, CLASSIC_BED));
  make(&f, AP_GOAL_FURNITURE_SET);
  CHECK(f.set_count == 2 && !f.chess);
  CHECK(pc_ap_furniture_is_piece(&f, CLASSIC_BED));
  CHECK(pc_ap_furniture_is_piece(&f, CLASSIC_BED + 3)); // any rotation
  CHECK(!pc_ap_furniture_is_piece(&f, T_PAWN_W));
  CHECK(!pc_ap_furniture_is_piece(&f, ITM_NET));
  make(&f, AP_GOAL_CHESS_SET);
  CHECK(f.set_count == 0 && f.chess);
  CHECK(pc_ap_furniture_is_piece(&f, T_PAWN_W) && pc_ap_furniture_is_piece(&f, T_KING_B + 1));

  // blocked until its AP item arrives (the item is the south-facing id)
  make(&f, AP_GOAL_FURNITURE_SET | AP_GOAL_CHESS_SET);
  t_nitems = 1;
  t_items[0] = T_PAWN_W;
  CHECK(pc_ap_furniture_blocked(&f, CLASSIC_BED));
  CHECK(!pc_ap_furniture_blocked(&f, T_PAWN_W));
  CHECK(!pc_ap_furniture_blocked(&f, T_PAWN_W + 2));
  CHECK(pc_ap_furniture_blocked(&f, T_KING_B));
  CHECK(!pc_ap_furniture_blocked(&f, SPOOKY_WARDROBE)); // not a goal piece
}

static void test_next_unmailed(void) {
  pc_ap_furniture f;
  make(&f, AP_GOAL_FURNITURE_SET | AP_GOAL_CHESS_SET);
  // received: something else, pawn, a non-goal piece, bed
  t_nitems = 4;
  t_items[0] = 0x10000; t_items[1] = T_PAWN_W; t_items[2] = SPOOKY_WARDROBE; t_items[3] = CLASSIC_BED;
  CHECK(pc_ap_furniture_next_unmailed(&f) == 1);
  pc_ap_furniture_mark_mailed(&f);
  CHECK(pc_ap_furniture_next_unmailed(&f) == 3);
  pc_ap_furniture_mark_mailed(&f);
  CHECK(pc_ap_furniture_next_unmailed(&f) == -1);
  make(&f, 0); // goals off: nothing is a piece
  CHECK(pc_ap_furniture_next_unmailed(&f) == -1);
}

static void test_letter(void) {
  char buf[64];
  pc_ap_furniture_letter(buf, sizeof(buf), "Alice", 0);
  CHECK_STR(buf, "Alice\nsent you some furniture!");
  pc_ap_furniture_letter(buf, sizeof(buf), "Alice", 1);
  CHECK_STR(buf, "You found\nsome furniture!");
  pc_ap_furniture_letter(buf, sizeof(buf), NULL, 0);
  CHECK_STR(buf, "Here's some\nfurniture!");
}

static mHm_hs_c t_home;

static void test_count(void) {
  memset(&t_home, 0, sizeof(t_home));
  CHECK(pc_ap_furniture_count(&t_home, CLASSIC_BED) == 0);
  t_home.floors[mHm_ROOM_MAIN].layer_main.items[3][4] = CLASSIC_BED + 1;   // rotated
  t_home.floors[mHm_ROOM_MAIN].layer_main.items[3][5] = RSV_FE1F;          // its other tile
  t_home.floors[mHm_ROOM_BASEMENT].layer_main.items[0][0] = CLASSIC_BED;
  t_home.floors[mHm_ROOM_UPPER].layer_secondary.items[15][15] = CLASSIC_BED + 2; // table top
  t_home.floors[mHm_ROOM_UPPER].layer_storage1.items[1][1] = CLASSIC_BED;   // unused layer: not counted
  CHECK(pc_ap_furniture_count(&t_home, CLASSIC_BED) == 3);
  CHECK(pc_ap_furniture_count(&t_home, CLASSIC_BED + 3) == 3);
  CHECK(pc_ap_furniture_count(&t_home, T_PAWN_W) == 0);
}

static void test_goals(void) {
  pc_ap_furniture f;
  memset(&t_home, 0, sizeof(t_home));
  make(&f, 0);
  CHECK(pc_ap_furniture_set_done(&f, &t_home) && pc_ap_furniture_chess_done(&f, &t_home)); // off: done
  make(&f, AP_GOAL_FURNITURE_SET);
  t_home.floors[mHm_ROOM_MAIN].layer_main.items[1][1] = CLASSIC_BED;
  t_home.floors[mHm_ROOM_UPPER].layer_main.items[1][1] = CLASSIC_WARDROBE + 1;
  CHECK(!pc_ap_furniture_set_done(&f, &t_home)); // no basement
  t_home.flags.has_basement = 1;
  CHECK(pc_ap_furniture_set_done(&f, &t_home));
  t_home.floors[mHm_ROOM_MAIN].layer_main.items[1][1] = EMPTY_NO;
  CHECK(!pc_ap_furniture_set_done(&f, &t_home));
  CHECK(pc_ap_furniture_chess_done(&f, &t_home)); // chess off

  // chess: per-kind counts, spread over rooms and table tops
  make(&f, AP_GOAL_CHESS_SET);
  int n = 0;
  for (int k = 0; k < PC_AP_CHESS_KINDS; k++) {
    for (int c = 0; c < pc_ap_chess_needed[k]; c++, n++) {
      mHm_lyr_c* l = n % 2 ? &t_home.floors[mHm_ROOM_BASEMENT].layer_main : &t_home.floors[mHm_ROOM_MAIN].layer_secondary;
      l->items[n / 16][n % 16] = pc_ap_chess_pieces[k] + (n & 3);
    }
  }
  CHECK(n == 32);
  CHECK(pc_ap_furniture_chess_done(&f, &t_home));
  t_home.flags.has_basement = 0;
  CHECK(!pc_ap_furniture_chess_done(&f, &t_home));
  t_home.flags.has_basement = 1;
  // one pawn short
  for (int z = 0; z < 16; z++)
    for (int x = 0; x < 16; x++)
      for (int r = 0; r < mHm_ROOM_NUM; r++) {
        mActor_name_t* p = &t_home.floors[r].layer_main.items[z][x];
        if ((*p & ~3) == T_PAWN_W && n > 0) { *p = EMPTY_NO; n = 0; }
        p = &t_home.floors[r].layer_secondary.items[z][x];
        if ((*p & ~3) == T_PAWN_W && n > 0) { *p = EMPTY_NO; n = 0; }
      }
  CHECK(n == 0);
  CHECK(!pc_ap_furniture_chess_done(&f, &t_home));

  // a full-size set (Instruments, AP_FURNITURE_SET_MAX pieces): every piece counts, the last one too
  static const mActor_name_t instruments[] = { 0x10d8, 0x10dc, 0x10e0, 0x1168, 0x148c, 0x1480, 0x1484, 0x1488,
                                               0x1300, 0x11cc, 0x11c8, 0x114c, 0x11d0, 0x11f4, 0x133c };
  CHECK(sizeof(instruments) / sizeof(instruments[0]) == AP_FURNITURE_SET_MAX);
  static ap_slotdata sd;
  memset(&sd, 0, sizeof(sd));
  sd.goal = AP_GOAL_FURNITURE_SET;
  sd.furniture_set_count = AP_FURNITURE_SET_MAX;
  memset(&t_home, 0, sizeof(t_home));
  t_home.flags.has_basement = 1;
  for (int i = 0; i < AP_FURNITURE_SET_MAX; i++) {
    sd.furniture_set_items[i] = instruments[i];
    t_home.floors[mHm_ROOM_BASEMENT].layer_main.items[i][0] = instruments[i];
  }
  pc_ap_furniture_init(&f, &sd);
  CHECK(f.set_count == AP_FURNITURE_SET_MAX);
  CHECK(pc_ap_furniture_set_done(&f, &t_home));
  t_home.floors[mHm_ROOM_BASEMENT].layer_main.items[AP_FURNITURE_SET_MAX - 1][0] = EMPTY_NO;
  CHECK(!pc_ap_furniture_set_done(&f, &t_home));
}

// Tracker progress: placed pieces capped per piece, basement ignored
static void test_progress(void) {
  pc_ap_furniture f;
  int placed, needed;
  memset(&t_home, 0, sizeof(t_home));
  make(&f, AP_GOAL_FURNITURE_SET | AP_GOAL_CHESS_SET);
  pc_ap_furniture_progress(&f, &t_home, 0, &placed, &needed);
  CHECK(placed == 0 && needed == 2);
  t_home.floors[mHm_ROOM_MAIN].layer_main.items[1][1] = CLASSIC_BED;
  t_home.floors[mHm_ROOM_MAIN].layer_main.items[1][3] = CLASSIC_BED; // a second bed doesn't count
  pc_ap_furniture_progress(&f, &t_home, 0, &placed, &needed);
  CHECK(placed == 1 && needed == 2);
  // chess: 32 pieces in all; 9 white pawns count as 8, one black king counts
  for (int i = 0; i < 9; i++) t_home.floors[mHm_ROOM_UPPER].layer_main.items[0][i] = T_PAWN_W;
  t_home.floors[mHm_ROOM_UPPER].layer_main.items[2][0] = T_KING_B;
  pc_ap_furniture_progress(&f, &t_home, 1, &placed, &needed);
  CHECK(placed == 9 && needed == 32);
}

static void test_sidecar(void) {
  pc_ap_furniture f;
  make(&f, AP_GOAL_CHESS_SET);
  f.mailed = 4;
  ini_t* ini = ini_create(NULL);
  pc_ap_furniture_save(&f, ini);
  CHECK(pc_ap_state_write("furniture.ini", ini));
  ini_destroy(ini);

  make(&f, AP_GOAL_CHESS_SET);
  ini = pc_ap_state_read("furniture.ini");
  CHECK(ini != NULL);
  pc_ap_furniture_load(&f, ini);
  ini_destroy(ini);
  CHECK(f.mailed == 4);
  pc_ap_furniture_load(&f, NULL); // missing sidecar: defaults
  CHECK(f.mailed == 0);
}

int main(void) {
  test_pieces();
  test_next_unmailed();
  test_letter();
  test_count();
  test_goals();
  test_progress();
  test_sidecar();
  TEST_DONE();
}
