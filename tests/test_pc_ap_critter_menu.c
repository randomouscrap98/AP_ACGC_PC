// pc/src/pc_ap_critter_menu.c (+ pc_ap_critter_data.c, pc_menu_list.c): Bugs/Fish pages:
// half pick, month paging (wraps, opens on the current month), locked months under
// Timesanity, one line per species of the month, line contents and colours, fish pass
// sections (Fish Availability). Spot checks of the generated data. Drawing runs against recording stubs.
#include "test.h"
#include "../../pc/src/pc_ap_critter_menu.c"
#include "../../pc/src/pc_ap_critter_data.c"
#include "../../pc/src/pc_menu_list.c"
#include "tables_0_5_0.h"
static pc_ap_critter_menu t_m;


common_data_t common_data;

// facade stubs
static int t_frozen, t_months, t_slots;
int pc_ap_time_frozen(void) { return t_frozen; }
int pc_ap_time_owned_months(void) { return t_months; }
int pc_ap_time_owned_slots(void) { return t_slots; }
static int t_status[PC_AP_CRITTER_NUM];
int pc_ap_critter_status(int cat, int idx) { return t_status[idx]; }
static int t_passes_on, t_passes_open = 0x1F; // bit p = pass p received
int pc_ap_fish_passes_on(void) { return t_passes_on; }
int pc_ap_fish_pass_open(int pass) { return !t_passes_on || (t_passes_open & (1 << pass)); }
static int t_bug_passes_on, t_bug_passes_open = 0x1F;
int pc_ap_bug_passes_on(void) { return t_bug_passes_on; }
int pc_ap_bug_pass_open(int pass) { return !t_bug_passes_on || (t_bug_passes_open & (1 << pass)); }
// The seed's tables (0.5.0)
int pc_ap_critter_passes(int cat, int idx) {
  return cat == mMmd_CATEGORY_FISH ? t_fish_passes[idx] : 1 << t_bug_passes[idx];
}
static int t_arachnophobia;
int pc_ap_critter_exists(int cat, int idx) {
  return !(t_arachnophobia && cat == mMmd_CATEGORY_INSECT && idx == aINS_INSECT_TYPE_SPIDER);
}
// m_field_assessment.c
static int t_rank;
int mFAs_GetFieldRank() { return t_rank; }
int l_good_block_num;
void mIN_copy_name_str(u8* str, mActor_name_t item) {
  memset(str, CHAR_SPACE, mIN_ITEM_NAME_LEN);
  memcpy(str, "bass", 4);
}
mActor_name_t mNT_FishIdx2FishItemNo(int idx) { return (mActor_name_t)(ITM_FISH_START + idx); }
lbRTC_day_t lbRTC_GetDaysByMonth(lbRTC_year_t year, lbRTC_month_t month) { return month == 9 ? 30 : 31; }

// drawing: record what's drawn left-aligned
static char t_drawn[64][64];
static int t_n, t_gold;
void pc_menu_dim_rect(struct graph_s* graph, int alpha) {}
void pc_menu_fixtext(char* text) {}
int pc_text_width(const char* s) { return (int)strlen(s) * 8; }
// Centered text (section lines) is recorded like left text
void pc_menu_draw_centered(struct game_s* game, const char* s, f32 y, int r, int g, int b, int a, f32 scale) {
  if (t_n < 64) snprintf(t_drawn[t_n++], 64, "%s", s);
}
void pc_menu_draw_left(struct game_s* game, const char* s, f32 x, f32 y, int r, int g, int b, int a, f32 scale) {
  if (t_n < 64) snprintf(t_drawn[t_n++], 64, "%s", s);
  if (r == 255 && g == 215) t_gold++;
}
void pc_menu_draw_star(struct game_s* game, f32 x, f32 y, int r, int g, int b, int a, f32 scale) {
  pc_menu_draw_left(game, "*", x, y, r, g, b, a, scale);
}
static int drawn(const char* s) {
  for (int i = 0; i < t_n; i++) if (strcmp(t_drawn[i], s) == 0) return 1;
  return 0;
}

static GAME t_game;

// Line of museum index idx in the current month, -1 if not listed
static int line_of(int idx) {
  for (int i = 0; i < t_m.list.count; i++) {
    if (t_m.lines[i].kind == PC_AP_CRITTER_LINE_SPECIES && t_m.lines[i].value == idx) return i;
  }
  return -1;
}
static void draw_line(int idx) {
  t_n = t_gold = 0;
  pc_ap_critter_menu_line(&t_m, &t_game, line_of(idx));
}

enum { PIRANHA = 24, COELACANTH = 31, JELLYFISH = 35, SEA_BASS = 36, FIREFLY = 27, SNAIL = 32, COCKROACH = 28,
       BROOK_TROUT = 1, CARP = 2, BITTERLING = 14, KILLIFISH = 34 };

static void test_half(void) {
  u8 same[2] = { 3, 3 }, first[2] = { 5, 0 }, second[2] = { 0, 5 }, differ[2] = { 1, 2 };
  CHECK(pc_ap_critter_menu_half(same, 0xF) == -1);
  CHECK(pc_ap_critter_menu_half(first, 0xF) == 0);
  CHECK(pc_ap_critter_menu_half(second, 0) == 1);
  CHECK(pc_ap_critter_menu_half(differ, 0xF) == 0); // both reachable
  CHECK(pc_ap_critter_menu_half(differ, 0) == 0);   // neither
  CHECK(pc_ap_critter_menu_half(differ, 2) == 1);
  CHECK(pc_ap_critter_menu_half(differ, 1) == 0);
}

static void test_data(void) {
  CHECK(pc_ap_fish_data[COELACANTH].weather == PC_AP_WEATHER_RAIN_ONLY);
  CHECK(pc_ap_bug_data[SNAIL].weather == PC_AP_WEATHER_RAIN_ONLY);
  CHECK(pc_ap_bug_data[FIREFLY].weather == PC_AP_WEATHER_NO_RAIN);
  CHECK(pc_ap_bug_data[COCKROACH].weather == PC_AP_WEATHER_ANY);
  CHECK(pc_ap_fish_data[SEA_BASS].weather == PC_AP_WEATHER_ANY);
  // Sea bass: August first half, September second half (all slots)
  CHECK(pc_ap_fish_data[SEA_BASS].slots[7][0] == 0xF && pc_ap_fish_data[SEA_BASS].slots[7][1] == 0);
  CHECK(pc_ap_fish_data[SEA_BASS].slots[8][0] == 0 && pc_ap_fish_data[SEA_BASS].slots[8][1] == 0xF);
  // Firefly: June, Evening + Night, both halves
  CHECK(pc_ap_bug_data[FIREFLY].slots[5][0] == 0xC && pc_ap_bug_data[FIREFLY].slots[5][1] == 0xC);
  CHECK(pc_ap_bug_data[FIREFLY].slots[6][0] == 0);
}

static void test_paging(void) {
  common_data.time.rtc_time.month = 9; // September
  pc_ap_critter_menu_enter(&t_m, mMmd_CATEGORY_FISH);
  CHECK(t_m.cat == mMmd_CATEGORY_FISH && t_m.month == 8 && !t_m.locked);
  CHECK_STR(t_m.names[0], "bass");
  CHECK(line_of(SEA_BASS) >= 0 && line_of(JELLYFISH) < 0 && line_of(PIRANHA) >= 0);
  // museum order
  for (int i = 1; i < t_m.list.count; i++) CHECK(t_m.lines[i].value > t_m.lines[i - 1].value);
  CHECK(t_m.month_count == t_m.list.count); // no sections without fish passes
  pc_ap_critter_menu_input(&t_m, PC_MENU_LEFT);
  CHECK(t_m.month == 7 && line_of(JELLYFISH) >= 0);
  for (int i = 0; i < 4; i++) pc_ap_critter_menu_input(&t_m, PC_MENU_RIGHT);
  CHECK(t_m.month == 11);
  pc_ap_critter_menu_input(&t_m, PC_MENU_RIGHT);
  CHECK(t_m.month == 0);
  pc_ap_critter_menu_input(&t_m, PC_MENU_LEFT);
  CHECK(t_m.month == 11);
  // scroll: one column, 11 lines
  int max = t_m.list.count > 11 ? t_m.list.count - 11 : 0;
  for (int i = 0; i < 50; i++) pc_ap_critter_menu_input(&t_m, PC_MENU_DOWN);
  CHECK(t_m.list.scroll == max && max > 0);
  pc_ap_critter_menu_input(&t_m, PC_MENU_RIGHT); // new month starts at the top
  CHECK(t_m.list.scroll == 0);
  // bugs
  common_data.time.rtc_time.month = 6;
  pc_ap_critter_menu_enter(&t_m, mMmd_CATEGORY_INSECT);
  CHECK(t_m.cat == mMmd_CATEGORY_INSECT && line_of(FIREFLY) >= 0);
}

static void test_locked(void) {
  t_frozen = 1;
  t_months = 1 << 8; // September only
  t_slots = 0x2;     // Day
  common_data.time.rtc_time.month = 9;
  pc_ap_critter_menu_enter(&t_m, mMmd_CATEGORY_FISH);
  CHECK(!t_m.locked && t_m.list.count > 0);
  pc_ap_critter_menu_input(&t_m, PC_MENU_LEFT);
  CHECK(t_m.locked && t_m.list.count == 0);
  t_n = 0;
  pc_ap_critter_menu_draw(&t_m, &t_game);
  CHECK(t_n == 4); // only the list's header and status + the two town rating texts, no rows
  pc_ap_critter_menu_input(&t_m, PC_MENU_RIGHT);
  CHECK(!t_m.locked);
  t_frozen = 0;
  t_months = t_slots = 0;
}

// Town rating line under the list, locked or not; spawn % from the env rate tables
static void test_rating(void) {
  common_data.time.rtc_time.month = 9;
  pc_ap_critter_menu_enter(&t_m, mMmd_CATEGORY_FISH);
  t_rank = 2;
  l_good_block_num = 4;
  t_n = 0;
  pc_ap_critter_menu_draw(&t_m, &t_game);
  CHECK(drawn("Acre Score: 4") && drawn("Town Rating: 2 (88%)"));
  t_rank = 6;
  l_good_block_num = 20;
  t_n = 0;
  pc_ap_critter_menu_draw(&t_m, &t_game);
  CHECK(drawn("Acre Score: 20") && drawn("Town Rating: 6 (100%)"));
  t_rank = 0;
  l_good_block_num = 0;
}

static void test_line(void) {
  common_data.time.rtc_time.month = 9;
  pc_ap_critter_menu_enter(&t_m, mMmd_CATEGORY_FISH);
  // Sea bass in September: second half only -> its slots + "16-30", gray, no star
  t_status[SEA_BASS] = 0;
  draw_line(SEA_BASS);
  CHECK(drawn("bass") && drawn("Mn") && drawn("Dy") && drawn("Ev") && drawn("Ni") && drawn("16-30"));
  CHECK(t_n == 6 && t_gold == 0);
  // Piranha in September: first half only (Dy + Ni), white + star
  t_status[PIRANHA] = 1;
  draw_line(PIRANHA);
  CHECK(drawn("Dy") && drawn("Ni") && !drawn("Mn") && !drawn("Ev") && drawn("1-15"));
  CHECK(t_n == 5 && t_gold == 0); // star, name, 2 slots, range
  // Coelacanth: same halves (no range), rain symbol, gold
  t_status[COELACANTH] = 2;
  draw_line(COELACANTH);
  char drop[2] = { (char)CHAR_SYMBOL_DROPLET, 0 };
  CHECK(drawn(drop) && !drawn("1-15") && !drawn("16-30"));
  CHECK(t_n == 6 && t_gold == 6); // star, name, Mn Ev Ni, droplet
  // Under Timesanity with only Day owned, Piranha still shows the first half (only one has slots)
  t_frozen = 1; t_months = 1 << 8; t_slots = 0x2;
  draw_line(PIRANHA);
  CHECK(drawn("1-15"));
  t_frozen = 0; t_months = t_slots = 0;
}

// Count lines of a kind (value -1 = any)
static int count_lines(int kind, int value) {
  int n = 0;
  for (int i = 0; i < t_m.list.count; i++) {
    n += t_m.lines[i].kind == kind && (value < 0 || t_m.lines[i].value == value);
  }
  return n;
}

static void test_sections(void) {
  // Generated pass data: Bitterling small river, Carp large river, Brook Trout (lake) pond,
  // Killifish small river + pond, Sea Bass sea. 7/10/13/6/5 fish per pass.
  CHECK(t_fish_passes[BITTERLING] == 0x01 && t_fish_passes[CARP] == 0x04);
  CHECK(t_fish_passes[BROOK_TROUT] == 0x08 && t_fish_passes[KILLIFISH] == 0x09);
  CHECK(t_fish_passes[SEA_BASS] == 0x10);
  int per[5] = { 0 };
  for (int i = 0; i < PC_AP_CRITTER_NUM; i++) for (int p = 0; p < 5; p++) per[p] += (t_fish_passes[i] >> p) & 1;
  CHECK(per[0] == 7 && per[1] == 10 && per[2] == 13 && per[3] == 6 && per[4] == 5);

  // May (Killifish month), all passes open: 5 headers in pass order, each followed by its fish
  t_passes_on = 1;
  t_passes_open = 0x1F;
  common_data.time.rtc_time.month = 5;
  pc_ap_critter_menu_enter(&t_m, mMmd_CATEGORY_FISH);
  CHECK(count_lines(PC_AP_CRITTER_LINE_HEADER, -1) == 5 && count_lines(PC_AP_CRITTER_LINE_LOCKED, -1) == 0);
  int pass = -1, fish_lines = 0;
  for (int i = 0; i < t_m.list.count; i++) {
    if (t_m.lines[i].kind == PC_AP_CRITTER_LINE_HEADER) {
      CHECK(t_m.lines[i].value > pass);
      pass = t_m.lines[i].value;
    } else {
      CHECK(t_fish_passes[t_m.lines[i].value] & (1 << pass)); // under one of its passes
      fish_lines++;
    }
  }
  CHECK(count_lines(PC_AP_CRITTER_LINE_SPECIES, KILLIFISH) == 2); // both its sections
  CHECK(fish_lines == t_m.month_count + 1);                       // only Killifish twice
  int month_count = t_m.month_count;

  // Pond closed: its header + "(Locked)", no pond fish; Killifish still under Small River; count unchanged
  t_passes_open = 0x1F & ~0x08;
  pc_ap_critter_menu_enter(&t_m, mMmd_CATEGORY_FISH);
  CHECK(count_lines(PC_AP_CRITTER_LINE_HEADER, 3) == 1 && count_lines(PC_AP_CRITTER_LINE_LOCKED, 3) == 1);
  CHECK(count_lines(PC_AP_CRITTER_LINE_LOCKED, -1) == 1);
  int h = -1;
  for (int i = 0; i < t_m.list.count; i++) if (t_m.lines[i].kind == PC_AP_CRITTER_LINE_HEADER && t_m.lines[i].value == 3) h = i;
  CHECK(h >= 0 && t_m.lines[h + 1].kind == PC_AP_CRITTER_LINE_LOCKED);
  CHECK(line_of(BROOK_TROUT) < 0 && count_lines(PC_AP_CRITTER_LINE_SPECIES, KILLIFISH) == 1);
  CHECK(t_m.month_count == month_count);

  // Section lines drawn: "= Pond Fish =" header, "(Locked)"
  t_n = 0;
  pc_ap_critter_menu_section_line(&t_m, &t_game, h);
  pc_ap_critter_menu_section_line(&t_m, &t_game, h + 1);
  CHECK(drawn("= Pond Fish =") && drawn("(Locked)") && t_n == 2);

  // Every pass has fish all year in town (Goldfish, Crucian Carp, Carp, Brook Trout, Sea Bass)
  t_passes_open = 0x1F;
  for (int month = 1; month <= 12; month++) {
    common_data.time.rtc_time.month = month;
    pc_ap_critter_menu_enter(&t_m, mMmd_CATEGORY_FISH);
    CHECK(count_lines(PC_AP_CRITTER_LINE_HEADER, -1) == 5);
  }

  // Bugs: no sections from fish passes
  pc_ap_critter_menu_enter(&t_m, mMmd_CATEGORY_INSECT);
  CHECK(count_lines(PC_AP_CRITTER_LINE_HEADER, -1) == 0 && t_m.list.count == t_m.month_count);
  t_passes_on = 0;

  // Bug passes, July: sections in pass order, every bug once; Beetles closed -> "(Locked)", no beetles
  t_bug_passes_on = 1;
  t_bug_passes_open = 0x1F & ~(1 << PC_AP_BUG_PASS_BEETLE);
  common_data.time.rtc_time.month = 7;
  pc_ap_critter_menu_enter(&t_m, mMmd_CATEGORY_INSECT);
  CHECK(count_lines(PC_AP_CRITTER_LINE_HEADER, PC_AP_BUG_PASS_BEETLE) == 1);
  CHECK(count_lines(PC_AP_CRITTER_LINE_LOCKED, -1) == 1 && count_lines(PC_AP_CRITTER_LINE_LOCKED, PC_AP_BUG_PASS_BEETLE) == 1);
  CHECK(line_of(aINS_INSECT_TYPE_GIANT_BEETLE) < 0 && line_of(aINS_INSECT_TYPE_ROBUST_CICADA) >= 0);
  int bug_lines = count_lines(PC_AP_CRITTER_LINE_SPECIES, -1), beetles = 0;
  for (int i = 0; i < t_m.month_count; i++) beetles += t_bug_passes[t_m.month_species[i]] == PC_AP_BUG_PASS_BEETLE;
  CHECK(beetles > 0 && bug_lines == t_m.month_count - beetles);
  for (int i = 0; i < t_m.list.count; i++) {
    if (t_m.lines[i].kind == PC_AP_CRITTER_LINE_HEADER && t_m.lines[i].value == PC_AP_BUG_PASS_TREE) {
      t_n = 0;
      pc_ap_critter_menu_section_line(&t_m, &t_game, i);
      CHECK(drawn("= Tree Bugs ="));
    }
  }
  t_bug_passes_on = 0;
}

// Arachnophobia: July's spider row is gone (with and without bug passes), the rest stays
static void test_arachnophobia(void) {
  common_data.time.rtc_time.month = 7;
  pc_ap_critter_menu_enter(&t_m, mMmd_CATEGORY_INSECT);
  int with_spider = t_m.month_count;
  CHECK(line_of(aINS_INSECT_TYPE_SPIDER) >= 0);
  t_arachnophobia = 1;
  pc_ap_critter_menu_enter(&t_m, mMmd_CATEGORY_INSECT);
  CHECK(t_m.month_count == with_spider - 1 && line_of(aINS_INSECT_TYPE_SPIDER) < 0);
  t_bug_passes_on = 1;
  pc_ap_critter_menu_enter(&t_m, mMmd_CATEGORY_INSECT);
  CHECK(line_of(aINS_INSECT_TYPE_SPIDER) < 0 && line_of(aINS_INSECT_TYPE_ROBUST_CICADA) >= 0);
  t_bug_passes_on = 0;
  t_arachnophobia = 0;
}

int main(void) {
  test_half();
  test_data();
  test_paging();
  test_locked();
  test_line();
  test_rating();
  test_sections();
  test_arachnophobia();
  TEST_DONE();
}
