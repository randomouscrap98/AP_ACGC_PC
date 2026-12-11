// Fish odds end to end for one real case (2026-11-09 report: "angelfish never spawns"): October night river
// table, Museumsanity fish Both, progressive fish (Medium River open, Small with and without, Large + Pond locked),
// dynamic odds; caught (find + donate sent): crucian carp, small bass, freshwater goby. The module calls run in
// pc_ap_fish_spawns' order; the pick is a copy of aSOG_gyoei_get_idx(_sub) + aSOG_gyoei_decide_gyoei
// (src/actor/ac_set_ovl_gyoei.c), town rating 3+ (env_rate 1). Prints how often each fish comes out.
#include "test.h"
#include "../../pc/src/pc_ap_museumsanity.c"
#include "../../pc/src/pc_ap_critter_data.c"
#include "tables_0_5_0.h"

// fake DLL: received items, checked locations
static int64_t t_items[8];
static int t_item_count;
static int64_t t_checked[16];
static int t_checked_n;
size_t ap_getitemcount(void) { return t_item_count; }
int64_t ap_getitem(size_t idx) { return idx < (size_t)t_item_count ? t_items[idx] : -1; }
int ap_getitem_sender(size_t idx) { (void)idx; return -1; }
int ap_location_checked(int64_t id) {
  for (int i = 0; i < t_checked_n; i++) if (t_checked[i] == id) return 1;
  return 0;
}
int ap_item_count(int64_t id) {
  int n = 0;
  for (int i = 0; i < t_item_count; i++) n += t_items[i] == id;
  return n;
}
void ap_locations_checked(const int64_t* ids, size_t n, uint8_t* out) {
  for (size_t i = 0; i < n; i++) out[i] = (uint8_t)ap_location_checked(ids[i]);
}

#define ROW(fish, area, weight) { aGYO_TYPE_##fish, aSOG_SPAWN_AREA_##area, weight }

// r_m10_t2 (ac_set_ovl_gyoei.c): October, aSOG_TIME_0 = 9 PM - 3:59 AM (r_begining_october[0])
static const aSOG_gyoei_spawn_info_weight_f_c l_oct_night[13] = {
  ROW(CRUCIAN_CARP, RIVER, 19), ROW(BROOK_TROUT, POOL, 10), ROW(CARP, RIVER, 15), ROW(KOI, RIVER, 1),
  ROW(CATFISH, RIVER, 5), ROW(SMALL_BASS, RIVER, 5), ROW(BASS, RIVER, 15), ROW(LARGE_BASS, RIVER, 5),
  ROW(BARBEL_STEED, RIVER, 10), ROW(DACE, RIVER, 10), ROW(GOLDFISH, RIVER, 1), ROW(FRESHWATER_GOBY, RIVER, 3),
  ROW(ANGELFISH, RIVER, 1),
};
#define N_ROWS 13

static u32 l_seed = 12345;
static f32 t_fqrand(void) { // xorshift32, [0, 1)
  l_seed ^= l_seed << 13;
  l_seed ^= l_seed >> 17;
  l_seed ^= l_seed << 5;
  return (l_seed >> 8) * (1.0f / 16777216.0f);
}

// aSOG_gyoei_place_check, US version
static int t_place_check(u8 area, u32 block) {
  switch (area) {
    case aSOG_SPAWN_AREA_WATERFALL: return (block & mRF_BLOCKKIND_WATERFALL) == mRF_BLOCKKIND_WATERFALL;
    case aSOG_SPAWN_AREA_POOL: return (block & mRF_BLOCKKIND_POOL) == mRF_BLOCKKIND_POOL;
    case aSOG_SPAWN_AREA_RIVER_MOUTH: return (block & mRF_BLOCKKIND_RIVER) == mRF_BLOCKKIND_RIVER;
    default: return 1;
  }
}

// aSOG_gyoei_get_idx_sub, env_rate 1
static int t_get_idx_sub(const aSOG_gyoei_spawn_info_weight_f_c* info, int* set, u32 block, int n) {
  f32 total = 0.0f;
  for (int i = 0; i < n; i++) if (!set[i]) total += info[i].spawn_weight;
  f32 selected = total * t_fqrand();
  f32 now = total;
  for (int i = 0; i < n; i++) {
    if (set[i]) continue;
    now -= info[i].spawn_weight;
    if (now < 0.0f) break;
    if (selected >= now) {
      set[i] = 1;
      return t_place_check(info[i].spawn_area, block) ? i : aGYO_TYPE_NUM;
    }
  }
  return aGYO_TYPE_INVALID;
}

// aSOG_gyoei_get_idx + aSOG_gyoei_decide_gyoei: fish type, or -1 = no fish this roll
static int t_pick(const aSOG_gyoei_spawn_info_weight_f_c* info, u32 block, int n) {
  int set[aGYO_TYPE_NUM] = { 0 };
  int idx = aGYO_TYPE_INVALID;
  for (int i = 0; i < n; i++) {
    idx = t_get_idx_sub(info, set, block, n);
    if (idx == aGYO_TYPE_INVALID || idx != aGYO_TYPE_NUM) break;
  }
  if (idx == aGYO_TYPE_INVALID || idx == aGYO_TYPE_NUM || info[idx].spawn_area >= aSOG_SPAWN_AREA_NUM) {
    return -1;
  }
  return info[idx].type;
}

static void caught(int fish) {
  t_checked[t_checked_n++] = PC_AP_LOC_FIND_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_FISH, fish);
  t_checked[t_checked_n++] = PC_AP_LOC_DONATE_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_FISH, fish);
}

// The report's state; returns angelfish / rolls for an acre of that kind
static f32 run_case(u32 block, const char* name, int small_open) {
  static ap_slotdata sd;
  pc_ap_museumsanity m;
  memset(&sd, 0, sizeof(sd));
  sd.goal = AP_GOAL_MUSEUM;
  sd.museumsanity = 1;
  sd.fish_checks = AP_MUSEUM_FIND | AP_MUSEUM_DONATE;
  sd.fish_availability = AP_FISH_AVAIL_PROGRESSIVE;
  sd.critter_odds = AP_CRITTER_ODDS_DYNAMIC;
  t_tables_fill(&sd);
  pc_ap_museumsanity_init(&m, &sd);
  t_item_count = 0;
  if (small_open) {
    t_items[t_item_count++] = PC_AP_ITEM_FISH_PASS_BASE + PC_AP_FISH_PASS_SMALL_RIVER;
  }
  t_items[t_item_count++] = PC_AP_ITEM_FISH_PASS_BASE + PC_AP_FISH_PASS_MEDIUM_RIVER;
  t_checked_n = 0;
  caught(aGYO_TYPE_CRUCIAN_CARP);
  caught(aGYO_TYPE_SMALL_BASS);
  caught(aGYO_TYPE_FRESHWATER_GOBY);

  // pc_ap_fish_spawns (pc_ap_logic.c), town, not the island
  aSOG_gyoei_spawn_info_weight_f_c rows[N_ROWS];
  memcpy(rows, l_oct_night, sizeof(rows));
  u8 journal[PC_AP_CRITTER_NUM] = { 0 }; // ignored with fish checks
  u8 wanted[PC_AP_CRITTER_NUM];
  mMmd_info_c info;
  memset(&info, 0, sizeof(info));
  pc_ap_museumsanity_critter_wanted(&m, mMmd_CATEGORY_FISH, &info, journal, wanted);
  CHECK(wanted[aGYO_TYPE_ANGELFISH] && !wanted[aGYO_TYPE_CRUCIAN_CARP]);
  pc_ap_museumsanity_fish_unwant_locked(&m, rows, N_ROWS, wanted);
  CHECK(wanted[aGYO_TYPE_ANGELFISH] && !wanted[aGYO_TYPE_CARP]);
  pc_ap_museumsanity_fish_spawns(&m, wanted, rows, N_ROWS);
  pc_ap_museumsanity_fish_habitat(&m, rows, N_ROWS, block);
  pc_ap_museumsanity_fish_round(rows, N_ROWS);
  pc_ap_museumsanity_fish_lock(&m, rows, N_ROWS);

  enum { ROLLS = 200000 };
  int count[aGYO_TYPE_NUM + 1] = { 0 }; // last = no fish
  for (int r = 0; r < ROLLS; r++) {
    int type = t_pick(rows, block, N_ROWS);
    count[type < 0 ? aGYO_TYPE_NUM : type]++;
  }
  printf("  %s acre, Small River %s, %d rolls:\n", name, small_open ? "open" : "locked", ROLLS);
  for (int i = 0; i < N_ROWS; i++) {
    int type = rows[i].type;
    printf("    type %2d weight %7.0f %s %5.1f%%\n", type, rows[i].spawn_weight,
           rows[i].spawn_area >= aSOG_SPAWN_AREA_NUM ? "locked" : "      ", 100.0f * count[type] / ROLLS);
  }
  printf("    no fish %5.1f%%\n", 100.0f * count[aGYO_TYPE_NUM] / ROLLS);
  return (f32)count[aGYO_TYPE_ANGELFISH] / ROLLS;
}

int main(void) {
  // Wanted: angelfish + goldfish (Small open, unsent): shares 11 x 1 + 2 x 6 = 23, angelfish 6/23
  f32 river = run_case(mRF_BLOCKKIND_RIVER, "river", 1);
  CHECK(river > 0.25f && river < 0.27f);
  // Lake acre: brook trout (lake row) locked = not an open lake row, no lake share; same odds
  f32 lake = run_case(mRF_BLOCKKIND_RIVER | mRF_BLOCKKIND_POOL, "lake", 1);
  CHECK(lake > 0.25f && lake < 0.27f);
  // Waterfall acre: no waterfall rows in the table; the locked brook trout row is an empty roll, no reroll
  f32 fall = run_case(mRF_BLOCKKIND_RIVER | mRF_BLOCKKIND_WATERFALL, "waterfall", 1);
  CHECK(fall > 0.25f && fall < 0.27f);
  // The report's real state (Small River locked): goldfish locked too, only angelfish wanted: 6/18;
  // locked rows (9 shares of 18) are empty rolls
  f32 locked = run_case(mRF_BLOCKKIND_RIVER, "river", 0);
  CHECK(locked > 0.32f && locked < 0.35f);
  TEST_DONE();
}
