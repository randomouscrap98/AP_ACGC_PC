// pc/src/pc_ap_time_menu.c: Date & Time page input: rows, stepping, Change (same date = live
// hour, new date = confirm first), Back/cancel. Drawing isn't run.
#include "test.h"
#include "../../pc/src/pc_ap_time_menu.c"
static pc_ap_time_menu t_m;


// clock + facade stubs
static lbRTC_time_c t_clock;
void lbRTC_GetTime(lbRTC_time_c* time) { *time = t_clock; }
int lbRTC_IsEqualDate(lbRTC_year_t y, lbRTC_month_t m, lbRTC_day_t d, lbRTC_year_t y2, lbRTC_month_t m2, lbRTC_day_t d2) {
  return (y == y2 && m == m2 && d == d2) ? lbRTC_EQUAL : lbRTC_OVER;
}
static int t_requests;
static lbRTC_time_c t_request;
void pc_ap_time_request(const lbRTC_time_c* time) { t_requests++; t_request = *time; }
// steps: +-1 on the field (the real ones are tested in test_pc_ap_timesanity)
void pc_ap_time_step_year(lbRTC_time_c* t, int dir)  { t->year += dir; }
void pc_ap_time_step_month(lbRTC_time_c* t, int dir) { t->month += dir; }
void pc_ap_time_step_day(lbRTC_time_c* t, int dir)   { t->day += dir; }
void pc_ap_time_step_hour(lbRTC_time_c* t, int dir)  { t->hour += dir; }
// drawing (not run)
int pc_ap_timesanity_slot_of_hour(int hour) { return 0; }
int pc_ap_weather_of_date(const lbRTC_time_c* date, int* intensity_out) { *intensity_out = 0; return 0; }
void pc_menu_dim_rect(struct graph_s* graph, int alpha) {}
void pc_menu_row_colors(int selected, int* r, int* g, int* b, int* a) {}
void pc_menu_draw_centered(struct game_s* game, const char* s, f32 y, int r, int g, int b, int a, f32 scale) {}
void pc_menu_draw_left(struct game_s* game, const char* s, f32 x, f32 y, int r, int g, int b, int a, f32 scale) {}
void pc_menu_draw_two_choice(struct game_s* game, const char* left, const char* right, int sel, f32 y) {}
int pc_text_width(const char* s) { return 0; }

static void open_at(int year, int month, int day, int hour) {
  memset(&t_clock, 0, sizeof(t_clock));
  t_clock.year = year; t_clock.month = month; t_clock.day = day; t_clock.hour = hour; t_clock.min = 30;
  t_requests = 0;
  pc_ap_time_menu_enter(&t_m);
}

static void go_to(int row) {
  while (t_m.sel != row) pc_ap_time_menu_input(&t_m, PC_MENU_DOWN);
}

static void test_nothing_changed(void) {
  open_at(2026, 4, 1, 9);
  go_to(ROW_CHANGE);
  CHECK(pc_ap_time_menu_input(&t_m, PC_MENU_CONFIRM) == PC_MENU_RESUME);
  CHECK(t_requests == 0);
}

static void test_hour_only(void) {
  open_at(2026, 4, 1, 9);
  go_to(ROW_HOUR);
  pc_ap_time_menu_input(&t_m, PC_MENU_RIGHT);
  pc_ap_time_menu_input(&t_m, PC_MENU_RIGHT);
  CHECK(pc_ap_time_menu_input(&t_m, PC_MENU_CONFIRM) == PC_MENU_STAY); // a value row jumps to Change
  CHECK(t_m.sel == ROW_CHANGE && t_requests == 0);
  CHECK(pc_ap_time_menu_input(&t_m, PC_MENU_CONFIRM) == PC_MENU_RESUME);
  CHECK(t_requests == 1 && t_request.hour == 11 && t_request.day == 1 && t_request.min == 0);
}

static void test_new_date(void) {
  open_at(2026, 4, 1, 9);
  go_to(ROW_DAY);
  pc_ap_time_menu_input(&t_m, PC_MENU_RIGHT);
  go_to(ROW_CHANGE);
  // asks first, defaults to No
  CHECK(pc_ap_time_menu_input(&t_m, PC_MENU_CONFIRM) == PC_MENU_STAY);
  CHECK(t_m.confirm && t_m.confirm_sel == 0 && t_requests == 0);
  CHECK(pc_ap_time_menu_input(&t_m, PC_MENU_CONFIRM) == PC_MENU_STAY); // No: back on the page, date kept
  CHECK(!t_m.confirm && t_requests == 0 && t_m.pending.day == 2);
  // cancel on the confirm page also goes back to the page
  pc_ap_time_menu_input(&t_m, PC_MENU_CONFIRM);
  CHECK(pc_ap_time_menu_input(&t_m, PC_MENU_CANCEL) == PC_MENU_STAY && !t_m.confirm);
  // Yes
  pc_ap_time_menu_input(&t_m, PC_MENU_CONFIRM);
  pc_ap_time_menu_input(&t_m, PC_MENU_RIGHT);
  CHECK(t_m.confirm_sel == 1);
  CHECK(pc_ap_time_menu_input(&t_m, PC_MENU_CONFIRM) == PC_MENU_RESUME);
  CHECK(t_requests == 1 && t_request.day == 2 && t_request.hour == 9);
}

static void test_back(void) {
  open_at(2026, 4, 1, 9);
  go_to(ROW_MONTH);
  pc_ap_time_menu_input(&t_m, PC_MENU_LEFT);
  CHECK(t_m.pending.month == 3);
  CHECK(pc_ap_time_menu_input(&t_m, PC_MENU_CANCEL) == PC_MENU_BACK);
  go_to(ROW_BACK);
  pc_ap_time_menu_input(&t_m, PC_MENU_LEFT); // nothing to step on Back
  CHECK(pc_ap_time_menu_input(&t_m, PC_MENU_CONFIRM) == PC_MENU_BACK);
  CHECK(t_requests == 0);
  // reopening starts from the clock again
  pc_ap_time_menu_enter(&t_m);
  CHECK(t_m.pending.month == 4 && t_m.sel == ROW_YEAR);
  // rows wrap
  pc_ap_time_menu_input(&t_m, PC_MENU_UP);
  CHECK(t_m.sel == ROW_BACK);
}

int main(void) {
  test_nothing_changed();
  test_hour_only();
  test_new_date();
  test_back();
  TEST_DONE();
}
