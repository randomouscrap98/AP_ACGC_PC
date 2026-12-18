// pc/src/pc_ap_overlay.c: toast queue (pull from the DLL up to the max, expiry, toasts off drains
// the DLL, local toasts drop the oldest when full, fade), tracker text per mode, what gets drawn
// where (screen cover, NES, title/pause vs in game, submenus, offline). Drawing runs against
// recording stubs; time is a fake pc_ap_plat_ms.
#define PC_AP_VERSION "9.9.9"
#define PC_AP_VERSION_FULL "9.9.9-rc1" // shown; seeds still match the plain version
#include "test.h"
int pc_ap_radio_total(void) { return 0; }
int pc_ap_radio_goal(void) { return 0; }
int pc_ap_radio_listened_count(void) { return 0; }
int pc_ap_radio_received_count(void) { return 0; }
#include "../../pc/src/pc_ap_overlay.c"

common_data_t common_data;
PCSettings g_pc_settings;
int g_pc_paused, g_pc_nes_active;
int g_pc_render_w = PC_GC_WIDTH, g_pc_render_h = PC_GC_HEIGHT;
PcDebug g_pc_debug;

// time
static Uint32 t_ticks = 1000;
u32 pc_ap_plat_ms(void) { return t_ticks; }

// DLL stubs: config, connect state, slot_data, toast queue (FIFO)
static ap_config t_cfg;
static ap_connectstate t_cs;
static ap_slotdata t_sd;
const ap_config* ap_getconfig(void) { return &t_cfg; }
const ap_connectstate* ap_getconnectstate(void) { return &t_cs; }
const ap_slotdata* ap_getslotdata(void) { return &t_sd; }
int ap_roomplayer_valid(const ap_roomplayer* rp) { return rp->seed[0] != 0; }
static const char* t_queue[32];
static int t_q_head, t_q_tail;
int ap_pop_toast(char* buf, size_t len) {
  if (t_q_head == t_q_tail) return 0;
  snprintf(buf, len, "%s", t_queue[t_q_head++]);
  return 1;
}
static void queue(const char* s) { t_queue[t_q_tail++] = s; }
static int queued(void) { return t_q_tail - t_q_head; }

// facade stubs (tracker)
static int t_accepting = 1, t_loans, t_loans_paid, t_house_stage, t_houses, t_pending;
static int t_favors_total, t_favors_open = -1, t_favors_checked, t_favors_ahead;
static int t_cat_size[4], t_received, t_goal, t_checked[4], t_checks[4], t_fossils_available = -1;
static int t_critters_available[4] = { -1, -1, -1, -1 };
static int t_pools_total, t_pools_open, t_cat_goal, t_cat_registered;
static int t_frozen, t_months, t_slots, t_tools_on, t_tools;
int pc_ap_accepting(void) { return t_accepting; }
int pc_ap_loans_enabled(void) { return t_loans; }
int pc_ap_loan_amount(int loan) { return 1000 * (loan + 1); }
int pc_ap_house_stage(void) { return t_house_stage; }
int pc_ap_loans_paid(void) { return t_loans_paid; }
int pc_ap_houses_received(void) { return t_houses; }
int pc_ap_bells_pending(void) { return t_pending; }
int pc_ap_favors_total(void) { return t_favors_total; }
int pc_ap_favors_open(void) { return t_favors_open; }
int pc_ap_favors_checked(void) { return t_favors_checked; }
int pc_ap_favors_ahead(void) { return t_favors_ahead; }
int pc_ap_museum_category_size(int cat) { return t_cat_size[cat]; }
int pc_ap_museum_received(int counts[4]) { return t_received; }
int pc_ap_museum_goal(void) { return t_goal; }
int pc_ap_museum_checked(int cat, int* total) { *total = t_checks[cat]; return t_checked[cat]; }
int pc_ap_museum_fossils_available(void) { return t_fossils_available; }
int pc_ap_museum_critters_available(int cat) { return t_critters_available[cat]; }
int pc_ap_catalog_pools_total(void) { return t_pools_total; }
int pc_ap_catalog_pools_open(void) { return t_pools_open; }
int pc_ap_catalog_goal(void) { return t_cat_goal; }
int pc_ap_catalog_registered(void) { return t_cat_registered; }
static int t_goals_done, t_ftr_placed[2], t_ftr_needed[2], t_basement;
int pc_ap_goal_done(int goal) { return (t_goals_done & goal) != 0; }
int pc_ap_ftr_goal_progress(int chess, int* placed, int* needed) {
  *placed = t_ftr_placed[chess];
  *needed = t_ftr_needed[chess];
  return t_basement;
}
static int t_trees_per_fruit, t_trees_left[5];
int pc_ap_trees_per_fruit(void) { return t_trees_per_fruit; }
int pc_ap_trees_left(int fruit) { return t_trees_left[fruit]; }
static int t_trees_owned = 0x1f, t_cat_items_open, t_cat_items_total;
int pc_ap_trees_fruit_owned(int fruit) { return (t_trees_owned >> fruit) & 1; }
int pc_ap_catalog_items_open(void) { return t_cat_items_open; }
int pc_ap_catalog_items_total(void) { return t_cat_items_total; }
static int t_shells_per_month, t_shells_left[12];
int pc_ap_shells_per_month(void) { return t_shells_per_month; }
int pc_ap_shells_left(int month) { return t_shells_left[month]; }
int pc_ap_time_frozen(void) { return t_frozen; }
int pc_ap_session_seconds(void) { return -1; }
int pc_ap_time_owned_months(void) { return t_months; }
int pc_ap_time_owned_slots(void) { return t_slots; }
int pc_ap_tools_in_pool(void) { return t_tools_on; }
int pc_ap_tools_received(void) { return t_tools; }

// menus
static int t_settings_open, t_submenu_open;
int pc_settings_menu_active(void) { return t_settings_open; }
int pc_pause_menu_submenu_open(void) { return t_submenu_open; }

// drawing: record every box's text, its alpha, and full-screen dims
static char t_boxes[24][512];
static f32 t_alpha[24], t_box_x[24], t_box_y[24], t_marquee_width[24];
static int t_nbox, t_dims;
void pc_menu_set_font_matrix(struct graph_s* graph) {}
static f32 t_wide_set;
static int t_wide_calls;
void pc_menu_set_wide_offset(f32 offset) { t_wide_set = offset; t_wide_calls++; }
void pc_menu_dim_rect(struct graph_s* graph, int alpha) { t_dims++; }
f32 pc_span_width(const char* text, f32 scale) {
  f32 width = 0;
  for (; *text; text++) if ((unsigned char)*text >= ' ') width += 8 * scale;
  return width;
}
f32 pc_span_height(const char* text, f32 scale) { return 8.0f; }
f32 pc_span_boxtext_alpha(struct game_s* game, const char* text, f32 x, f32 y, f32 scale, f32 alpha) {
  if (t_nbox < 24) {
    snprintf(t_boxes[t_nbox], 512, "%s", text);
    t_alpha[t_nbox] = alpha;
    t_box_x[t_nbox] = x;
    t_box_y[t_nbox] = y;
    t_marquee_width[t_nbox] = -1;
    t_nbox++;
  }
  return 0.0f;
}
f32 pc_span_boxtext_marquee(struct game_s* game, const char* text, f32 x, f32 y, f32 scale,
                            f32 marquee_width, u32 now_ms) {
  int before = t_nbox;
  f32 h = pc_span_boxtext_alpha(game, text, x, y, scale, 1.0f);
  if (t_nbox > before) t_marquee_width[before] = marquee_width;
  return h;
}
f32 pc_span_boxtext(struct game_s* game, const char* text, f32 x, f32 y, f32 scale) {
  return pc_span_boxtext_alpha(game, text, x, y, scale, 1.0f);
}

static GAME t_game;
static GRAPH t_graph;
static Private_c t_priv;

static void reset(void) {
  memset(&t_sd, 0, sizeof(t_sd));
  memset(&t_cs, 0, sizeof(t_cs));
  memset(&common_data, 0, sizeof(common_data));
  t_q_head = t_q_tail = 0;
  s_toast_count = 0;
  s_screen_cover = 0;
  g_pc_ap_overlay_visible = 1;
  g_pc_paused = g_pc_nes_active = 0;
  g_pc_render_w = PC_GC_WIDTH;
  g_pc_render_h = PC_GC_HEIGHT;
  t_settings_open = t_submenu_open = 0;
  g_pc_settings.ap_toast_seconds = 10;
  g_pc_settings.ap_toast_max = 3;
  g_pc_settings.ap_status_always = 0;
  g_pc_settings.ap_tracker_always = 0;
  t_game.graph = &t_graph;
  common_data.now_private = &t_priv;
  t_nbox = t_dims = 0;
}

// Index of the first recorded box starting with prefix, -1 if none
static int box(const char* prefix) {
  for (int i = 0; i < t_nbox; i++) if (strncmp(t_boxes[i], prefix, strlen(prefix)) == 0) return i;
  return -1;
}

static void test_toast_queue(void) {
  reset();
  for (int i = 0; i < 5; i++) queue(i == 0 ? "a" : i == 1 ? "b" : i == 2 ? "c" : i == 3 ? "d" : "e");
  // pulls up to the max, the rest wait in the DLL; runs even without a game
  pc_ap_overlay_draw(NULL);
  CHECK(s_toast_count == 3 && queued() == 2);
  CHECK_STR(s_toasts[0].text, "a");
  CHECK(s_toasts[0].expires == t_ticks + 10000);
  // nothing expired yet: no room
  t_ticks += 9999;
  pc_ap_overlay_draw(NULL);
  CHECK(s_toast_count == 3 && queued() == 2);
  // expired: replaced by the waiting ones, oldest first
  t_ticks += 1;
  pc_ap_overlay_draw(NULL);
  CHECK(s_toast_count == 2 && queued() == 0);
  CHECK_STR(s_toasts[0].text, "d");
  CHECK_STR(s_toasts[1].text, "e");
  // toasts off: the DLL queue is drained and nothing shows
  queue("f");
  g_pc_settings.ap_toast_seconds = 0;
  pc_ap_overlay_draw(NULL);
  CHECK(s_toast_count == 0 && queued() == 0);
  pc_ap_overlay_toast("local");
  CHECK(s_toast_count == 0);
  // back on: "f" doesn't come back
  g_pc_settings.ap_toast_seconds = 10;
  pc_ap_overlay_draw(NULL);
  CHECK(s_toast_count == 0);
  // max above the slots is capped
  g_pc_settings.ap_toast_max = 99;
  for (int i = 0; i < 20; i++) queue("x");
  pc_ap_overlay_draw(NULL);
  CHECK(s_toast_count == _APO_TOAST_SLOTS && queued() == 20 - _APO_TOAST_SLOTS);
}

static void test_local_toast(void) {
  reset();
  char text[16];
  for (int i = 0; i < _APO_TOAST_SLOTS; i++) {
    snprintf(text, sizeof(text), "t%d", i);
    pc_ap_overlay_toast(text);
  }
  CHECK(s_toast_count == _APO_TOAST_SLOTS);
  // full: the oldest goes
  pc_ap_overlay_toast("new");
  CHECK(s_toast_count == _APO_TOAST_SLOTS);
  CHECK_STR(s_toasts[0].text, "t1");
  CHECK_STR(s_toasts[_APO_TOAST_SLOTS - 1].text, "new");
}

static void test_toast_alpha(void) {
  apo_toast t;
  t.born = 1000;
  t.expires = 11000;
  CHECK(apo_toast_alpha(&t, 1000) == 0.0f);   // fading in
  CHECK(apo_toast_alpha(&t, 1050) == 0.5f);
  CHECK(apo_toast_alpha(&t, 5000) == 1.0f);   // full
  CHECK(apo_toast_alpha(&t, 10750) == 0.5f);  // fading out
  CHECK(apo_toast_alpha(&t, 11000) == 0.0f);
}

static const char* tracker(void) {
  t_nbox = 0;
  pc_ap_draw_tracker(&t_game);
  return t_nbox == 1 ? t_boxes[0] : "(none)";
}

static void test_tracker(void) {
  reset();
  // no slot_data yet, or not accepting (not the AP player's save)
  CHECK_STR(tracker(), "(none)"); // no tracker box
  t_sd.valid = 1;
  t_accepting = 0;
  CHECK_STR(tracker(), "(none)");
  t_accepting = 1;

  // nothing but credit
  t_pending = 250;
  CHECK_STR(tracker(), "Pending credit: 250");

  // Loansanity: stage 1 loan 2000, 500 owed
  t_loans = 1;
  t_loans_paid = 1;
  t_houses = 2;
  t_house_stage = 1;
  t_priv.inventory.loan = 500;
  CHECK_STR(tracker(), "Loans Paid: 1 / 5\nHouse Unlocks: 2 / 4\nLoan: 1500 / 2000\nPending credit: 250");
  t_loans = 0;

  // Favors: plain, then with pools (checked not capped: collects can check ids past the open pools)
  t_favors_total = 15;
  t_favors_checked = 4;
  CHECK_STR(tracker(), "Pending credit: 250\nFavors: 4 / 15");
  t_favors_open = 3;
  CHECK_STR(tracker(), "Pending credit: 250\nFavors: 4 / 3 / 15");
  // Desync: red +N after the numbers
  t_favors_ahead = 2;
  CHECK_STR(tracker(), "Pending credit: 250\nFavors: 4 / 3 / 15" AP_CTRL_RED " +2" AP_CTRL_WHITE);
  t_favors_open = -1;
  CHECK_STR(tracker(), "Pending credit: 250\nFavors: 4 / 15" AP_CTRL_RED " +2" AP_CTRL_WHITE);
  t_favors_ahead = 0;
  t_favors_total = 0;
  t_favors_open = -1;

  // Museum: per category with checks (the goal line is in the goal section, test_tracker_goals);
  // progressive fossils have 3 numbers
  t_cat_size[mMmd_CATEGORY_INSECT] = 40;
  t_cat_size[mMmd_CATEGORY_FOSSIL] = 25;
  t_received = 7;
  t_checked[mMmd_CATEGORY_INSECT] = 5;
  t_checks[mMmd_CATEGORY_INSECT] = 80;
  t_checked[mMmd_CATEGORY_FOSSIL] = 2;
  t_checks[mMmd_CATEGORY_FOSSIL] = 50;
  CHECK_STR(tracker(), "Pending credit: 250\nFossils: 2 / 50\nBugs: 5 / 80");
  t_fossils_available = 10;
  CHECK_STR(tracker(), "Pending credit: 250\nFossils: 2 / 10 / 50\nBugs: 5 / 80");
  t_critters_available[mMmd_CATEGORY_INSECT] = 16; // progressive bugs too
  CHECK_STR(tracker(), "Pending credit: 250\nFossils: 2 / 10 / 50\nBugs: 5 / 16 / 80");
  t_checked[mMmd_CATEGORY_INSECT] = 80; // all checks sent: still white (gold is for goals)
  CHECK_STR(tracker(), "Pending credit: 250\nFossils: 2 / 10 / 50\nBugs: 80 / 16 / 80");
  t_critters_available[mMmd_CATEGORY_INSECT] = -1;
  memset(t_cat_size, 0, sizeof(t_cat_size));

  // Catalog pools, catalog: in it / open-pool items / all items
  t_pools_total = 4;
  t_pools_open = 1;
  t_cat_registered = 12;
  t_cat_items_open = 40;
  t_cat_items_total = 160;
  CHECK_STR(tracker(), "Pending credit: 250\nCatalog Pools: 1 / 4\nCatalog: 12 / 40 / 160");
  t_pools_total = 0;

  // Treesanity: sent / checks of owned fruit / total over the 5 fruit
  t_trees_per_fruit = 3;
  for (int f = 0; f < 5; f++) t_trees_left[f] = 3;
  t_trees_left[0] = 1;
  t_trees_left[4] = 0;
  t_trees_owned = 0x11; // fruit 0 and 4
  CHECK_STR(tracker(), "Pending credit: 250\nTrees: 5 / 6 / 15");
  t_trees_owned = 0x1f;
  t_trees_per_fruit = 0;

  // Shellsanity: found / checks of owned months (all without Timesanity) / total
  t_shells_per_month = 2;
  for (int m = 0; m < 12; m++) t_shells_left[m] = 2;
  t_shells_left[0] = 0;
  t_shells_left[3] = 1;
  CHECK_STR(tracker(), "Pending credit: 250\nShells: 3 / 24 / 24");
  t_frozen = 1;
  t_months = 0x9; // Jan, Apr
  CHECK_STR(tracker(), "Pending credit: 250\nShells: 3 / 4 / 24\nMonths:" AP_CTRL_WHITE " J" AP_CTRL_GRAY "F"
            AP_CTRL_GRAY "M" AP_CTRL_WHITE "A" AP_CTRL_GRAY "M" AP_CTRL_GRAY "J" AP_CTRL_GRAY "J" AP_CTRL_GRAY "A"
            AP_CTRL_GRAY "S" AP_CTRL_GRAY "O" AP_CTRL_GRAY "N" AP_CTRL_GRAY "D" AP_CTRL_WHITE "\nHours:"
            AP_CTRL_GRAY " Mn" AP_CTRL_GRAY " Dy" AP_CTRL_GRAY " Ev" AP_CTRL_GRAY " Ni" AP_CTRL_WHITE);
  t_frozen = 0;
  t_months = 0;
  t_shells_per_month = 0;

  // Timesanity + tools: owned white, missing gray
  t_frozen = 1;
  t_months = 1 << 0;
  t_slots = (1 << 1) | (1 << 3);
  t_tools_on = 1;
  t_tools = 1 << 2;
  CHECK_STR(tracker(), "Pending credit: 250"
            "\nMonths:" AP_CTRL_WHITE " J" AP_CTRL_GRAY "F" AP_CTRL_GRAY "M" AP_CTRL_GRAY "A" AP_CTRL_GRAY "M"
            AP_CTRL_GRAY "J" AP_CTRL_GRAY "J" AP_CTRL_GRAY "A" AP_CTRL_GRAY "S" AP_CTRL_GRAY "O" AP_CTRL_GRAY "N"
            AP_CTRL_GRAY "D" AP_CTRL_WHITE
            "\nHours:" AP_CTRL_GRAY " Mn" AP_CTRL_WHITE " Dy" AP_CTRL_GRAY " Ev" AP_CTRL_WHITE " Ni" AP_CTRL_WHITE
            "\nTools:" AP_CTRL_GRAY " Nt" AP_CTRL_GRAY " Rd" AP_CTRL_WHITE " Sv" AP_CTRL_WHITE);

  t_frozen = t_tools_on = 0;
  t_pending = 0;
}

// Goal section: half a line below the checks, one line per goal on, gold once that goal is done
static void test_tracker_goals(void) {
  reset();
  t_sd.valid = 1;
  t_accepting = 1;
  t_pending = 250;

  // Statue: Loans Paid moves down as Loan Goal; the loan lines stay on top
  t_sd.goal = AP_GOAL_STATUE;
  t_loans = 1;
  t_loans_paid = 5;
  t_houses = 4;
  t_house_stage = 1;
  t_priv.inventory.loan = 500;
  CHECK_STR(tracker(), "House Unlocks: 4 / 4\nLoan: 1500 / 2000\nPending credit: 250"
            AP_CTRL_GRAY PC_SPAN_RULELINE AP_CTRL_WHITE "Loan Goal: 5 / 5");
  t_goals_done = AP_GOAL_STATUE; // statue ordered
  t_loans = 0;
  CHECK_STR(tracker(), "Pending credit: 250" AP_CTRL_GRAY PC_SPAN_RULELINE AP_CTRL_WHITE AP_CTRL_GOLD "Loan Goal: 5 / 5" AP_CTRL_WHITE);
  t_goals_done = 0;

  // Museum, Catalog, Froggy Chair
  t_sd.goal = AP_GOAL_MUSEUM | AP_GOAL_CATALOG | AP_GOAL_FROGGY;
  t_received = 7;
  t_goal = 30;
  t_cat_registered = 12;
  t_cat_goal = 100;
  CHECK_STR(tracker(), "Pending credit: 250" AP_CTRL_GRAY PC_SPAN_RULELINE AP_CTRL_WHITE "Museum Goal: 7 / 30\nCatalog Goal: 12 / 100"
            "\nFroggy Chair: 0 / 1");
  t_goals_done = AP_GOAL_CATALOG | AP_GOAL_FROGGY;
  CHECK_STR(tracker(), "Pending credit: 250" AP_CTRL_GRAY PC_SPAN_RULELINE AP_CTRL_WHITE "Museum Goal: 7 / 30\n" AP_CTRL_GOLD
            "Catalog Goal: 12 / 100" AP_CTRL_WHITE "\n" AP_CTRL_GOLD "Froggy Chair: 1 / 1" AP_CTRL_WHITE);
  t_goals_done = 0;

  // Furniture / Chess Set: placed / needed, red X when all are placed but there's no basement
  t_sd.goal = AP_GOAL_FURNITURE_SET | AP_GOAL_CHESS_SET;
  t_ftr_placed[0] = 10;
  t_ftr_needed[0] = 10;
  t_ftr_placed[1] = 20;
  t_ftr_needed[1] = 32;
  t_basement = 0;
  CHECK_STR(tracker(), "Pending credit: 250" AP_CTRL_GRAY PC_SPAN_RULELINE AP_CTRL_WHITE "Furniture Set: 10 / 10" AP_CTRL_RED " X" AP_CTRL_WHITE
            "\nChess Set: 20 / 32");
  t_basement = 1;
  t_goals_done = AP_GOAL_FURNITURE_SET;
  CHECK_STR(tracker(), "Pending credit: 250" AP_CTRL_GRAY PC_SPAN_RULELINE AP_CTRL_WHITE AP_CTRL_GOLD "Furniture Set: 10 / 10" AP_CTRL_WHITE
            "\nChess Set: 20 / 32");
  t_goals_done = 0;
  t_sd.goal = 0;
  t_pending = 0;
}

static void draw(void) {
  t_nbox = t_dims = 0;
  pc_ap_overlay_draw(&t_game);
}

static void test_status_marquee_layout(void) {
  reset();
  g_pc_paused = 1;
  t_sd.valid = 1;
  strcpy(t_sd.world_version, PC_AP_VERSION);
  t_cs.state = AP_CSTATE_SLOTREFUSED;
  strcpy(t_cfg.slotname, "A rather long slot name");
  strcpy(t_cfg.host, "a-long-host-name.example");
  strcpy(t_cs.last_refuse_reason, "a long connection refusal reason");

  draw();
  int s = box(AP_CTRL_RED "ERROR:");
  int v = box(AP_CTRL_GREEN "v9.9.9-rc1");
  CHECK(s >= 0 && v >= 0 && t_marquee_width[s] > 0);
  f32 normal_version_width = pc_span_width(t_boxes[v], _APO_SCALE) + PC_SPAN_PAD_X * 2;
  CHECK(t_box_x[s] - PC_SPAN_PAD_X + t_marquee_width[s] + _APO_STATUS_VERSION_GAP ==
        t_box_x[v] - PC_SPAN_PAD_X);
  f32 normal_marquee_width = t_marquee_width[s];

  // A long compatible seed version plus DEBUG makes the version over three times its normal width.
  strcpy(t_sd.world_version, "0.5.0-123456789");
  g_pc_debug.enabled = 1;
  draw();
  s = box(AP_CTRL_RED "ERROR:");
  v = box("v9.9.9-rc1");
  CHECK(s >= 0 && v >= 0);
  CHECK(pc_span_width(t_boxes[v], _APO_SCALE) + PC_SPAN_PAD_X * 2 > normal_version_width * 3);
  CHECK(t_marquee_width[s] < normal_marquee_width);
  CHECK(t_box_x[s] - PC_SPAN_PAD_X + t_marquee_width[s] + _APO_STATUS_VERSION_GAP ==
        t_box_x[v] - PC_SPAN_PAD_X);
  g_pc_debug.enabled = 0;
}

static void test_widescreen_layout(void) {
  reset();
  g_pc_paused = 1;
  t_sd.valid = 1;
  strcpy(t_sd.world_version, PC_AP_VERSION);
  t_cs.state = AP_CSTATE_CONNECTED;
  strcpy(t_cfg.slotname, "Me");
  strcpy(t_cfg.host, "host");
  strcpy(t_cs.roomplayer.seed, "123");
  g_pc_render_w = 1000;
  g_pc_render_h = 419;
  g_pc_settings.screen_margin = 5;
  pc_ap_overlay_toast("hello");
  draw();

  f32 expected_offset = _APO_WIDTH * 0.5f *
      (((1000.0f / 419.0f) / ((f32)PC_GC_WIDTH / (f32)PC_GC_HEIGHT)) - 1.0f);
  f32 left = -expected_offset + _APO_EDGE_X + PC_SPAN_PAD_X;
  f32 right = _APO_WIDTH + expected_offset - _APO_EDGE_X;
  f32 top = _APO_EDGE_Y + PC_SPAN_PAD;
  f32 bottom = _APO_HEIGHT - _APO_EDGE_Y - PC_SPAN_PAD - 8.0f;
  int s = box(AP_CTRL_GREEN "CONNECTED: Me@host");
  int seed = box("SessionID: 123_0_0");
  int v = box(AP_CTRL_GREEN "v9.9.9-rc1");
  int tracker_box = box("Pending credit");
  int toast = box("hello");
  CHECK(s >= 0 && seed >= 0 && v >= 0 && tracker_box >= 0 && toast >= 0);
  CHECK(fabsf(apo_wide_offset() - expected_offset) < 0.001f);
  CHECK(fabsf(t_box_x[s] - left) < 0.001f && fabsf(t_box_y[s] - bottom) < 0.001f);
  CHECK(fabsf(t_box_x[seed] - left) < 0.001f);
  CHECK(fabsf(t_box_y[seed] - (bottom - PC_SPAN_LINE(_APO_SCALE) - PC_SPAN_PAD)) < 0.001f);
  CHECK(fabsf(t_box_x[v] + pc_span_width(t_boxes[v], _APO_SCALE) + PC_SPAN_PAD_X - right) < 0.001f);
  CHECK(fabsf(t_box_y[v] - bottom) < 0.001f);
  CHECK(fabsf(t_box_x[tracker_box] + pc_span_width(t_boxes[tracker_box], _APO_SCALE) + PC_SPAN_PAD_X - right) < 0.001f);
  CHECK(fabsf(t_box_y[tracker_box] - top) < 0.001f);
  CHECK(fabsf(t_box_x[toast] - left) < 0.001f && fabsf(t_box_y[toast] - top) < 0.001f);

  // 4:3 keeps the original bounds.
  g_pc_render_w = PC_GC_WIDTH;
  g_pc_render_h = PC_GC_HEIGHT;
  s_toast_count = 0;
  draw();
  s = box(AP_CTRL_GREEN "CONNECTED: Me@host");
  v = box(AP_CTRL_GREEN "v9.9.9-rc1");
  tracker_box = box("Pending credit");
  left = _APO_EDGE_X + PC_SPAN_PAD_X;
  right = _APO_WIDTH - _APO_EDGE_X;
  CHECK(apo_wide_offset() == 0.0f);
  CHECK(fabsf(t_box_x[s] - left) < 0.001f);
  CHECK(fabsf(t_box_x[v] + pc_span_width(t_boxes[v], _APO_SCALE) + PC_SPAN_PAD_X - right) < 0.001f);
  CHECK(fabsf(t_box_x[tracker_box] + pc_span_width(t_boxes[tracker_box], _APO_SCALE) + PC_SPAN_PAD_X - right) < 0.001f);
}

static void test_draw_gating(void) {
  reset();
  t_sd.valid = 1;
  strcpy(t_sd.world_version, PC_AP_VERSION);
  t_cs.state = AP_CSTATE_CONNECTED;
  strcpy(t_cfg.slotname, "Me");
  strcpy(t_cfg.host, "host");
  strcpy(t_cs.roomplayer.seed, "123");

  // in game, defaults: nothing
  draw();
  CHECK(t_nbox == 0);
  // toasts show in game
  pc_ap_overlay_toast("hello");
  draw();
  CHECK(t_nbox == 1 && box("hello") == 0);
  s_toast_count = 0;

  // pause menu: status, seed, version, tracker
  g_pc_paused = 1;
  draw();
  CHECK(box(AP_CTRL_GREEN "CONNECTED: Me@host") >= 0 && box("SessionID: 123_0_0") >= 0);
  CHECK(box(AP_CTRL_GREEN "v9.9.9-rc1") >= 0 && box("Pending credit") >= 0 && t_nbox == 4);
  // a pause submenu or settings page: nothing but toasts
  t_submenu_open = 1;
  draw();
  CHECK(t_nbox == 0);
  t_submenu_open = 0;
  t_settings_open = 1;
  draw();
  CHECK(t_nbox == 0);
  t_settings_open = 0;
  // seed made with another compatible apworld version: white, its version in gray
  strcpy(t_sd.world_version, "0.5.0");
  draw();
  CHECK(box("v9.9.9-rc1" AP_CTRL_GRAY " (0.5.0)") >= 0);
  strcpy(t_sd.world_version, "1.2.0");
  draw();
  CHECK(box("v9.9.9-rc1" AP_CTRL_GRAY " (1.2.0)") >= 0);
  // from before 0.5.0 (the last breaking release) or without a version: red
  strcpy(t_sd.world_version, "0.4.1");
  draw();
  CHECK(box(AP_CTRL_RED "v9.9.9-rc1 (0.4.1)") >= 0);
  t_sd.world_version[0] = 0;
  draw();
  CHECK(box(AP_CTRL_RED "v9.9.9-rc1 (?)") >= 0);
  strcpy(t_sd.world_version, PC_AP_VERSION);
  // offline: plain status and version, no tracker
  t_cs.state = AP_CSTATE_OFFLINE;
  draw();
  CHECK(box("OFFLINE") >= 0 && box("v9.9.9-rc1") >= 0 && box("Pending credit") < 0);
  // bad or unfilled ap_config.ini: the reason, yellow
  t_cs.state = AP_CSTATE_BADCONFIG;
  strcpy(t_cs.last_refuse_reason, "fill in host and slotname");
  draw();
  CHECK(box(AP_CTRL_YELLOW "EDIT ap_config.ini: fill in host and slotname") >= 0);
  t_cs.last_refuse_reason[0] = 0;
  t_cs.state = AP_CSTATE_CONNECTED;
  g_pc_paused = 0;

  // "always" settings: status and tracker in game, no seed or version
  g_pc_settings.ap_status_always = 1;
  g_pc_settings.ap_tracker_always = 1;
  draw();
  CHECK(t_nbox == 2 && box(AP_CTRL_GREEN "CONNECTED") >= 0 && box("Pending credit") >= 0);
  // hidden overlay or NES: nothing
  g_pc_ap_overlay_visible = 0;
  draw();
  CHECK(t_nbox == 0);
  g_pc_ap_overlay_visible = 1;
  g_pc_nes_active = 1;
  draw();
  CHECK(t_nbox == 0);
  g_pc_nes_active = 0;
  // screen cover: one opaque dim, nothing else, even when hidden
  pc_ap_overlay_screen_cover(1);
  g_pc_ap_overlay_visible = 0;
  draw();
  CHECK(t_dims == 1 && t_nbox == 0);
  pc_ap_overlay_screen_cover(0);
  g_pc_ap_overlay_visible = 1;
  // toggle
  CHECK(pc_ap_overlay_toggle() == 0 && pc_ap_overlay_toggle() == 1);
}

int main(void) {
  test_toast_queue();
  test_local_toast();
  test_toast_alpha();
  test_tracker();
  test_tracker_goals();
  test_status_marquee_layout();
  test_widescreen_layout();
  test_draw_gating();
  TEST_DONE();
}
