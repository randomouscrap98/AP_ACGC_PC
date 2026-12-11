// pc/src/pc_ap_museumsanity.c: config, item -> museum slot, display bit sync,
// received count, donate and find checks, senders, no Museum goal, fossil spawns.
#include "test.h"
#include "../../pc/src/pc_ap_museumsanity.c"
#include "../../pc/src/pc_ap_critter_data.c"
#include "tables_0_5_0.h"

// fake DLL: received items with their senders, checked locations
static int64_t t_items[32];
static int t_senders[32];
static int t_item_count;
static int64_t t_checked[32];
static int t_checked_n;
size_t ap_getitemcount(void) { return t_item_count; }
int64_t ap_getitem(size_t idx) { return idx < (size_t)t_item_count ? t_items[idx] : -1; }
int ap_getitem_sender(size_t idx) { return idx < (size_t)t_item_count ? t_senders[idx] : -1; }
int ap_location_checked(int64_t id) {
  for (int i = 0; i < t_checked_n; i++) if (t_checked[i] == id) return 1;
  return 0;
}
int ap_item_count(int64_t id) {
  int n = 0;
  for (int i = 0; i < t_item_count; i++) n += t_items[i] == id;
  return n;
}
// ap_locations_checked: the batch form of the stub above
void ap_locations_checked(const int64_t* ids, size_t n, uint8_t* out) {
  for (size_t i = 0; i < n; i++) out[i] = (uint8_t)ap_location_checked(ids[i]);
}

static void give(int cat, int idx, int sender) {
  t_items[t_item_count] = PC_AP_ITEM_MUSEUM_BASE + PC_AP_MUSEUM_SLOT(cat, idx);
  t_senders[t_item_count] = sender;
  t_item_count++;
}

static int t_goal = AP_GOAL_MUSEUM; // Museum goal on unless a test turns it off

static void make(pc_ap_museumsanity* m, int on, int fossil, int bug, int fish) {
  static ap_slotdata sd;
  memset(&sd, 0, sizeof(sd));
  sd.goal = t_goal;
  sd.museumsanity = on;
  sd.fossil_checks = fossil;
  sd.bug_checks = bug;
  sd.fish_checks = fish;
  sd.museum_goal_count = 42;
  t_tables_fill(&sd);
  pc_ap_museumsanity_init(m, &sd);
}

static void test_init(void) {
  pc_ap_museumsanity m;
  memset(&m, 0x55, sizeof(m)); // init must not leave garbage
  make(&m, 0, 1, 3, 2); // museumsanity off: every category vanilla
  for (int c = 0; c < mMmd_CATEGORY_NUM; c++) CHECK(!pc_ap_museumsanity_active(&m, c));
  CHECK(m.goal_count == 0);

  make(&m, 1, 1, 3, 0);
  CHECK(m.checks[mMmd_CATEGORY_FOSSIL] == AP_MUSEUM_FIND);
  CHECK(m.checks[mMmd_CATEGORY_INSECT] == (AP_MUSEUM_FIND | AP_MUSEUM_DONATE));
  CHECK(!pc_ap_museumsanity_active(&m, mMmd_CATEGORY_FISH));   // off = vanilla
  CHECK(!pc_ap_museumsanity_active(&m, mMmd_CATEGORY_ART));    // paintings: always disabled for now
  CHECK(!pc_ap_museumsanity_active(&m, -1) && !pc_ap_museumsanity_active(&m, mMmd_CATEGORY_NUM));
  CHECK(m.goal_count == 42);
}

static void test_slot_of(void) {
  int cat = -1, idx = -1;
  CHECK(pc_ap_museumsanity_slot_of(FTR_START(FTR_DIN_TRIKERA_HEAD), &cat, &idx) && cat == mMmd_CATEGORY_FOSSIL && idx == 0);
  CHECK(pc_ap_museumsanity_slot_of(FTR_END(FTR_DIN_TRILOBITE), &cat, &idx) && cat == mMmd_CATEGORY_FOSSIL && idx == 24);
  CHECK(pc_ap_museumsanity_slot_of(FTR_START(FTR_SUM_ART01) + 1, &cat, &idx) && cat == mMmd_CATEGORY_ART && idx == 0);
  CHECK(pc_ap_museumsanity_slot_of(FTR_START(FTR_SUM_ART15), &cat, &idx) && cat == mMmd_CATEGORY_ART && idx == 14);
  CHECK(pc_ap_museumsanity_slot_of(ITM_INSECT00, &cat, &idx) && cat == mMmd_CATEGORY_INSECT && idx == 0);
  CHECK(pc_ap_museumsanity_slot_of(ITM_INSECT_START + 39, &cat, &idx) && cat == mMmd_CATEGORY_INSECT && idx == 39);
  CHECK(pc_ap_museumsanity_slot_of(ITM_FISH00, &cat, &idx) && cat == mMmd_CATEGORY_FISH && idx == 0);
  CHECK(pc_ap_museumsanity_slot_of(ITM_FISH_START + 39, &cat, &idx) && cat == mMmd_CATEGORY_FISH && idx == 39);
  cat = idx = -1;
  CHECK(!pc_ap_museumsanity_slot_of(ITM_SPIRIT0, &cat, &idx));  // spirit: not a museum bug
  CHECK(!pc_ap_museumsanity_slot_of(ITM_FISH_END, &cat, &idx)); // one past the last fish
  CHECK(!pc_ap_museumsanity_slot_of(ITM_FOSSIL, &cat, &idx));   // unknown fossil
  CHECK(!pc_ap_museumsanity_slot_of(EMPTY_NO, &cat, &idx));
  CHECK(cat == -1 && idx == -1);
}

static void test_sync(void) {
  pc_ap_museumsanity m;
  mMmd_info_c info;
  make(&m, 1, 0, 1, 2); // fossils vanilla, bugs journal, fish museum
  memset(&info, 0x33, sizeof(info)); // stale codes everywhere
  t_item_count = 0;
  give(mMmd_CATEGORY_FISH, 3, 5);
  give(mMmd_CATEGORY_FISH, 3, 6);    // duplicate: counted once
  give(mMmd_CATEGORY_INSECT, 0, 2);
  give(mMmd_CATEGORY_INSECT, 39, 2);
  give(mMmd_CATEGORY_FOSSIL, 5, 2);  // inactive category: ignored
  t_items[t_item_count++] = PC_AP_ITEM_MUSEUM_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_FISH, 40); // no such fish
  t_items[t_item_count++] = 0x10001; // some other item

  CHECK(pc_ap_museumsanity_sync(&m, &info) == 3);
  CHECK(pc_ap_museumsanity_received(&m) == 3);
  int counts[mMmd_CATEGORY_NUM];
  CHECK(pc_ap_museumsanity_received_per_category(&m, counts) == 3);
  CHECK(counts[mMmd_CATEGORY_FISH] == 1 && counts[mMmd_CATEGORY_INSECT] == 2);
  CHECK(counts[mMmd_CATEGORY_FOSSIL] == 0 && counts[mMmd_CATEGORY_ART] == 0);
  CHECK(pc_ap_museumsanity_size(mMmd_CATEGORY_FOSSIL) == 25 && pc_ap_museumsanity_size(4) == 0);
  CHECK(mMmd_FISH_BIT(info, 3) == mMmd_DONATOR_PLAYER1);
  CHECK(mMmd_FISH_BIT(info, 2) == mMmd_DONATOR_NONE && mMmd_FISH_BIT(info, 39) == mMmd_DONATOR_NONE);
  CHECK(mMmd_INSECT_BIT(info, 0) == mMmd_DONATOR_PLAYER1 && mMmd_INSECT_BIT(info, 39) == mMmd_DONATOR_PLAYER1);
  CHECK(mMmd_INSECT_BIT(info, 1) == mMmd_DONATOR_NONE && mMmd_INSECT_BIT(info, 38) == mMmd_DONATOR_NONE);
  int n = 0;
  for (int i = 0; i < mMmd_FISH_NUM; i++) n += mMmd_FISH_BIT(info, i) != 0;
  CHECK(n == 1);
  // inactive categories keep whatever was there
  CHECK(mMmd_FOSSIL_BIT(info, 5) == 3 && mMmd_FOSSIL_BIT(info, 0) == 3);
  CHECK(mMmd_ART_BIT(info, 0) == 3);
  // nothing past the 40 fish/bugs is touched (byte 20 = indices 40, 41)
  CHECK(info.fish_bit[20] == 0x33 && info.insect_bit[20] == 0x33);

  // sync again after nothing changed: same bits
  mMmd_info_c again = info;
  pc_ap_museumsanity_sync(&m, &again);
  CHECK(memcmp(&again, &info, sizeof(info)) == 0);
}

static void test_donate_check(void) {
  pc_ap_museumsanity m;
  make(&m, 1, 1, 1, 3); // fossils instant, bugs journal, fish both
  t_checked_n = 0;
  int64_t fish7 = PC_AP_LOC_DONATE_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_FISH, 7);
  CHECK(fish7 == 0x300C7);
  CHECK(pc_ap_museumsanity_donate_check(&m, mMmd_CATEGORY_FISH, 7) == fish7);
  t_checked[t_checked_n++] = fish7;
  CHECK(pc_ap_museumsanity_donate_check(&m, mMmd_CATEGORY_FISH, 7) == -1);  // already donated
  CHECK(pc_ap_museumsanity_donate_check(&m, mMmd_CATEGORY_INSECT, 7) == -1); // journal: refuse
  CHECK(pc_ap_museumsanity_donate_check(&m, mMmd_CATEGORY_FOSSIL, 7) == -1); // instant: refuse
  CHECK(pc_ap_museumsanity_donate_check(&m, mMmd_CATEGORY_ART, 7) == -1);    // inactive
  make(&m, 1, 2, 2, 0); // fossils vanilla, bugs museum
  CHECK(pc_ap_museumsanity_donate_check(&m, mMmd_CATEGORY_FOSSIL, 0) == PC_AP_LOC_DONATE_BASE);
  CHECK(pc_ap_museumsanity_donate_check(&m, mMmd_CATEGORY_INSECT, 1) == 0x30081);
  t_checked_n = 0;
}

static void test_find_check(void) {
  pc_ap_museumsanity m;
  make(&m, 1, 0, 1, 3); // fossils vanilla, bugs journal, fish both
  t_checked_n = 0;
  int64_t bug8 = PC_AP_LOC_FIND_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_INSECT, 8);
  CHECK(bug8 == 0x30188);
  CHECK(pc_ap_museumsanity_find_check(&m, mMmd_CATEGORY_INSECT, 8) == bug8);
  CHECK(pc_ap_museumsanity_find_check(&m, mMmd_CATEGORY_FISH, 39) == 0x301E7);
  t_checked[t_checked_n++] = bug8;
  CHECK(pc_ap_museumsanity_find_check(&m, mMmd_CATEGORY_INSECT, 8) == -1); // already caught
  // a donate check sent doesn't count as caught
  t_checked[t_checked_n++] = PC_AP_LOC_DONATE_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_FISH, 39);
  CHECK(pc_ap_museumsanity_find_check(&m, mMmd_CATEGORY_FISH, 39) == 0x301E7);
  CHECK(pc_ap_museumsanity_find_check(&m, mMmd_CATEGORY_FOSSIL, 0) == -1); // vanilla
  make(&m, 1, 0, 2, 0); // bugs museum only: no catch checks
  CHECK(pc_ap_museumsanity_find_check(&m, mMmd_CATEGORY_INSECT, 0) == -1);
  make(&m, 0, 0, 1, 1); // museumsanity off
  CHECK(pc_ap_museumsanity_find_check(&m, mMmd_CATEGORY_INSECT, 0) == -1);
  t_checked_n = 0;
}

static void test_sender(void) {
  pc_ap_museumsanity m;
  make(&m, 1, 0, 0, 2);
  t_item_count = 0;
  give(mMmd_CATEGORY_FISH, 1, 4);
  give(mMmd_CATEGORY_FISH, 1, 9); // duplicate: the first one counts
  give(mMmd_CATEGORY_INSECT, 2, 3); // bugs inactive
  CHECK(pc_ap_museumsanity_sender(&m, mMmd_CATEGORY_FISH, 1) == 4);
  CHECK(pc_ap_museumsanity_sender(&m, mMmd_CATEGORY_FISH, 2) == -1);
  CHECK(pc_ap_museumsanity_sender(&m, mMmd_CATEGORY_INSECT, 2) == -1);
  t_item_count = 0;
}

// Without the Museum goal: no donation items, vanilla display, donate checks from what's on display
static void test_no_museum_goal(void) {
  pc_ap_museumsanity m;
  t_goal = AP_GOAL_STATUE;
  make(&m, 1, 2, 1, 3); // fossils museum, bugs journal, fish both
  t_goal = AP_GOAL_MUSEUM;
  CHECK(!m.items && m.goal_count == 0);
  CHECK(pc_ap_museumsanity_active(&m, mMmd_CATEGORY_FISH) && !pc_ap_museumsanity_owns_display(&m, mMmd_CATEGORY_FISH));
  CHECK(pc_ap_museumsanity_find_check(&m, mMmd_CATEGORY_FISH, 0) >= 0); // checks still exist

  // received items (shouldn't exist) are ignored, the display is left alone
  t_item_count = 0;
  give(mMmd_CATEGORY_FISH, 3, 5);
  mMmd_info_c info;
  memset(&info, 0, sizeof(info));
  mMmd_FOSSIL_SET(info, 5, mMmd_DONATOR_DELETED_PLAYER);
  mMmd_FOSSIL_SET(info, 24, mMmd_DONATOR_PLAYER2);
  mMmd_INSECT_SET(info, 0, mMmd_DONATOR_PLAYER1); // bugs: no donate checks
  mMmd_FISH_SET(info, 4, mMmd_DONATOR_PLAYER1);
  mMmd_FISH_SET(info, 39, mMmd_DONATOR_PLAYER4);
  mMmd_info_c before = info;
  CHECK(pc_ap_museumsanity_sync(&m, &info) == 0);
  CHECK(memcmp(&before, &info, sizeof(info)) == 0);
  CHECK(pc_ap_museumsanity_received(&m) == 0);
  CHECK(pc_ap_museumsanity_sender(&m, mMmd_CATEGORY_FISH, 3) == -1);

  // every displayed thing of a donate category, in slot order, then -1 (also on a second call)
  int it = 0;
  CHECK(pc_ap_museumsanity_next_donated(&m, &info, &it) == PC_AP_LOC_DONATE_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_FOSSIL, 5));
  CHECK(pc_ap_museumsanity_next_donated(&m, &info, &it) == PC_AP_LOC_DONATE_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_FOSSIL, 24));
  CHECK(pc_ap_museumsanity_next_donated(&m, &info, &it) == PC_AP_LOC_DONATE_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_FISH, 4));
  CHECK(pc_ap_museumsanity_next_donated(&m, &info, &it) == PC_AP_LOC_DONATE_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_FISH, 39));
  CHECK(pc_ap_museumsanity_next_donated(&m, &info, &it) == -1);
  CHECK(pc_ap_museumsanity_next_donated(&m, &info, &it) == -1);

  // with the Museum goal the display is AP's: nothing sent from it
  make(&m, 1, 2, 1, 3);
  CHECK(m.items && pc_ap_museumsanity_owns_display(&m, mMmd_CATEGORY_FISH));
  it = 0;
  CHECK(pc_ap_museumsanity_next_donated(&m, &info, &it) == -1);
  // museumsanity off: nothing either
  make(&m, 0, 2, 1, 3);
  it = 0;
  CHECK(pc_ap_museumsanity_next_donated(&m, &info, &it) == -1);
  t_item_count = 0;
}

static void make_spawns(pc_ap_museumsanity* m, int on, int fossil, int avail, int odds) {
  static ap_slotdata sd;
  memset(&sd, 0, sizeof(sd));
  sd.museumsanity = on;
  sd.fossil_checks = fossil;
  sd.fossil_availability = avail;
  sd.fossil_odds = odds;
  // the default table: 0-5 autumn, 6-11 summer, 12-14 spring, 15-21 winter, 22-24 spring
  static const int seasons[25] = { 2,2,2,2,2,2, 1,1,1,1,1,1, 0,0,0, 3,3,3,3,3,3,3, 0,0,0 };
  memcpy(sd.fossil_seasons, seasons, sizeof(seasons));
  t_tables_fill(&sd);
  pc_ap_museumsanity_init(m, &sd);
}

// Pick counts over an even spread of r (n draws; n a multiple of the total weight)
static void pick_counts(const pc_ap_museumsanity* m, const u8* wanted, int month, int n, int counts[25]) {
  memset(counts, 0, 25 * sizeof(int));
  for (int i = 0; i < n; i++) {
    int idx = pc_ap_museumsanity_pick_fossil(m, wanted, month, (i + 0.5f) / n); // midpoints: no edge rounding
    if (idx >= 0 && idx < 25) counts[idx]++;
  }
}

static void test_fossil_init(void) {
  pc_ap_museumsanity m;
  make_spawns(&m, 0, 1, AP_FOSSIL_AVAIL_SEASON_LOCKED, AP_FOSSIL_ODDS_VANILLA); // museumsanity off: still set
  CHECK(m.fossil_availability == AP_FOSSIL_AVAIL_SEASON_LOCKED && m.fossil_odds == AP_FOSSIL_ODDS_VANILLA);
  CHECK(m.fossil_seasons[0] == 2 && m.fossil_seasons[24] == 0);
  CHECK(!pc_ap_museumsanity_instant_fossils(&m));
  make_spawns(&m, 1, 1, 0, 0);
  CHECK(pc_ap_museumsanity_instant_fossils(&m));
  make_spawns(&m, 1, 3, 0, 0);
  CHECK(pc_ap_museumsanity_instant_fossils(&m));
  make_spawns(&m, 1, 2, 0, 0); // vanilla: appraised by mail
  CHECK(!pc_ap_museumsanity_instant_fossils(&m));
}

static void test_fossil_season(void) {
  pc_ap_museumsanity m;
  u8 wanted[25] = { 0 };
  int counts[25];
  make_spawns(&m, 0, 0, AP_FOSSIL_AVAIL_SEASON_LOCKED, AP_FOSSIL_ODDS_NORMALIZED);
  // month -> season: Mar-May spring, Jun-Aug summer, Sep-Nov autumn, Dec-Feb winter
  static const int season_of_month[12] = { 3, 3, 0, 0, 0, 1, 1, 1, 2, 2, 2, 3 };
  for (int month = 0; month < 12; month++) {
    int season = season_of_month[month];
    int in_season = 0;
    for (int i = 0; i < 25; i++) in_season += m.fossil_seasons[i] == season;
    pick_counts(&m, wanted, month, 840, counts);
    for (int i = 0; i < 25; i++) {
      if (m.fossil_seasons[i] == season) {
        CHECK(counts[i] == 840 / in_season); // uniform (840 divides by 6 and 7)
      } else {
        CHECK(counts[i] == 0);
      }
    }
  }
  // Wanted doesn't matter with normalized odds
  memset(wanted, 1, sizeof(wanted));
  wanted[12] = 0;
  pick_counts(&m, wanted, 3, 600, counts);
  CHECK(counts[12] == 100 && counts[22] == 100);
  // r at the edges stays in range
  CHECK(pc_ap_museumsanity_pick_fossil(&m, wanted, 3, 0.0f) == 12);
  CHECK(pc_ap_museumsanity_pick_fossil(&m, wanted, 3, 1.0f) == 24);
  CHECK(pc_ap_museumsanity_pick_fossil(&m, wanted, 3, 0.99999f) == 24);
  // Season locked + dynamic: wanted in-season ones boosted (April: 12-14, 22-24; 12 not wanted)
  make_spawns(&m, 0, 0, AP_FOSSIL_AVAIL_SEASON_LOCKED, AP_FOSSIL_ODDS_DYNAMIC);
  int total = 1 + 5 * PC_AP_SPAWN_BOOST;
  pick_counts(&m, wanted, 3, 100 * total, counts);
  CHECK(counts[12] == 100 && counts[13] == 100 * PC_AP_SPAWN_BOOST && counts[24] == 100 * PC_AP_SPAWN_BOOST);
  CHECK(counts[0] == 0 && counts[15] == 0);
  // A season with no fossils (bad slot_data): any fossil
  make_spawns(&m, 0, 0, AP_FOSSIL_AVAIL_SEASON_LOCKED, AP_FOSSIL_ODDS_NORMALIZED);
  for (int i = 0; i < 25; i++) m.fossil_seasons[i] = 0;
  pick_counts(&m, wanted, 6, 2500, counts);
  for (int i = 0; i < 25; i++) CHECK(counts[i] == 100);
}

static void test_fossil_vanilla_odds(void) {
  pc_ap_museumsanity m;
  u8 wanted[25];
  int counts[25];
  memset(wanted, 1, sizeof(wanted)); // ignored with vanilla odds
  // The game's: half the 5 singles (20-24), half the 20 parts -> weights 4 and 1, total 40
  make_spawns(&m, 0, 0, AP_FOSSIL_AVAIL_ALL, AP_FOSSIL_ODDS_VANILLA);
  pick_counts(&m, wanted, 5, 4000, counts);
  for (int i = 0; i < 20; i++) CHECK(counts[i] == 100);
  for (int i = 20; i < 25; i++) CHECK(counts[i] == 400);
  // Season locked + vanilla, April (12-14 parts, 22-24 singles): total 3 + 12
  make_spawns(&m, 0, 0, AP_FOSSIL_AVAIL_SEASON_LOCKED, AP_FOSSIL_ODDS_VANILLA);
  pick_counts(&m, wanted, 3, 1500, counts);
  CHECK(counts[12] == 100 && counts[22] == 400 && counts[0] == 0 && counts[20] == 0);
}

static void test_fossil_dynamic(void) {
  pc_ap_museumsanity m;
  u8 wanted[25] = { 0 };
  int counts[25];
  // Nothing wanted: every fossil equally likely, any month
  make_spawns(&m, 0, 0, AP_FOSSIL_AVAIL_ALL, AP_FOSSIL_ODDS_DYNAMIC);
  pick_counts(&m, wanted, 7, 2500, counts);
  for (int i = 0; i < 25; i++) CHECK(counts[i] == 100);
  // Wanted ones x PC_AP_SPAWN_BOOST (total 23 + 2 * boost units)
  wanted[0] = wanted[24] = 1;
  int total = 23 + 2 * PC_AP_SPAWN_BOOST;
  pick_counts(&m, wanted, 0, 100 * total, counts);
  CHECK(counts[0] == 100 * PC_AP_SPAWN_BOOST && counts[24] == 100 * PC_AP_SPAWN_BOOST);
  CHECK(counts[1] == 100 && counts[23] == 100);
}

static void give_series(int series) {
  t_items[t_item_count] = PC_AP_ITEM_FOSSIL_SERIES_BASE + series;
  t_senders[t_item_count] = 1;
  t_item_count++;
}

static void test_fossil_progressive(void) {
  pc_ap_museumsanity m;
  u8 wanted[25] = { 0 };
  int counts[25];
  t_item_count = 0;
  // Series per museum index: 3 each for Tricera .. Plesio, Mammoth 2, then the 5 singles
  CHECK(pc_ap_museumsanity_fossil_series(0) == 0 && pc_ap_museumsanity_fossil_series(5) == 1);
  CHECK(pc_ap_museumsanity_fossil_series(17) == 5 && pc_ap_museumsanity_fossil_series(18) == 6);
  CHECK(pc_ap_museumsanity_fossil_series(19) == 6 && pc_ap_museumsanity_fossil_series(20) == 7);
  CHECK(pc_ap_museumsanity_fossil_series(24) == 7 && pc_ap_museumsanity_fossil_series(25) == -1);
  // Without fossil checks (or museumsanity off, offline): all fossils, odds kept
  make_spawns(&m, 1, 0, AP_FOSSIL_AVAIL_PROGRESSIVE, AP_FOSSIL_ODDS_DYNAMIC);
  CHECK(m.fossil_availability == AP_FOSSIL_AVAIL_ALL && m.fossil_odds == AP_FOSSIL_ODDS_DYNAMIC);
  CHECK(pc_ap_museumsanity_fossil_available(&m) == -1);
  make_spawns(&m, 0, 3, AP_FOSSIL_AVAIL_PROGRESSIVE, AP_FOSSIL_ODDS_DYNAMIC);
  CHECK(m.fossil_availability == AP_FOSSIL_AVAIL_ALL);
  // Not progressive: everything open, no available count
  make_spawns(&m, 1, 3, AP_FOSSIL_AVAIL_ALL, AP_FOSSIL_ODDS_DYNAMIC);
  CHECK(pc_ap_museumsanity_fossil_open(&m, 0) && pc_ap_museumsanity_fossil_available(&m) == -1);
  CHECK(pc_ap_museumsanity_fossils_spawn(&m));
  // Nothing received: nothing open, nothing buried
  make_spawns(&m, 1, 3, AP_FOSSIL_AVAIL_PROGRESSIVE, AP_FOSSIL_ODDS_DYNAMIC);
  CHECK(m.fossil_availability == AP_FOSSIL_AVAIL_PROGRESSIVE);
  CHECK(!pc_ap_museumsanity_fossil_open(&m, 3) && !pc_ap_museumsanity_fossil_open(&m, 22));
  CHECK(pc_ap_museumsanity_fossil_available(&m) == 0);
  CHECK(!pc_ap_museumsanity_fossils_spawn(&m));
  // Singles received: only the 5 singles, equally likely
  give_series(PC_AP_FOSSIL_SERIES_SINGLE);
  CHECK(pc_ap_museumsanity_fossils_spawn(&m));
  CHECK(!pc_ap_museumsanity_fossil_open(&m, 3) && pc_ap_museumsanity_fossil_open(&m, 22));
  CHECK(pc_ap_museumsanity_fossil_available(&m) == 10); // find + donate
  pick_counts(&m, wanted, 0, 500, counts);
  for (int i = 0; i < 20; i++) CHECK(counts[i] == 0);
  for (int i = 20; i < 25; i++) CHECK(counts[i] == 100);
  // Any one series item is enough to start burying
  t_item_count = 0;
  give_series(1);
  CHECK(pc_ap_museumsanity_fossils_spawn(&m));
  // + Mammoth + singles: 10 open; wanted ones boosted as with dynamic
  give_series(6);
  give_series(PC_AP_FOSSIL_SERIES_SINGLE);
  CHECK(pc_ap_museumsanity_fossil_available(&m) == 20);
  wanted[3] = 1;   // T-rex skull
  wanted[0] = 1;   // Tricera skull: still closed
  int total = 9 + PC_AP_SPAWN_BOOST;
  pick_counts(&m, wanted, 0, 100 * total, counts);
  CHECK(counts[3] == 100 * PC_AP_SPAWN_BOOST && counts[4] == 100 && counts[5] == 100);
  CHECK(counts[18] == 100 && counts[19] == 100 && counts[20] == 100);
  CHECK(counts[0] == 0 && counts[6] == 0 && counts[17] == 0);
  // Progressive + vanilla odds: open parts 1, singles 4 (5 parts + 5 singles x 4 = 25)
  make_spawns(&m, 1, 3, AP_FOSSIL_AVAIL_PROGRESSIVE, AP_FOSSIL_ODDS_VANILLA);
  pick_counts(&m, wanted, 0, 2500, counts);
  CHECK(counts[3] == 100 && counts[19] == 100 && counts[24] == 400 && counts[0] == 0);
  // Find-only checks: one per open fossil
  make_spawns(&m, 1, AP_MUSEUM_FIND, AP_FOSSIL_AVAIL_PROGRESSIVE, AP_FOSSIL_ODDS_DYNAMIC);
  CHECK(pc_ap_museumsanity_fossil_available(&m) == 10);
  t_item_count = 0;
}

// Fossils pause page helpers: series open per series, display group, season of month
static void test_fossil_page(void) {
  pc_ap_museumsanity m;
  t_item_count = 0;
  make_spawns(&m, 1, 3, AP_FOSSIL_AVAIL_ALL, AP_FOSSIL_ODDS_DYNAMIC);
  CHECK(pc_ap_museumsanity_fossil_series_open(&m, 0) && pc_ap_museumsanity_fossil_series_open(&m, 7));
  make_spawns(&m, 1, 3, AP_FOSSIL_AVAIL_PROGRESSIVE, AP_FOSSIL_ODDS_DYNAMIC);
  CHECK(!pc_ap_museumsanity_fossil_series_open(&m, 6));
  give_series(6);
  CHECK(pc_ap_museumsanity_fossil_series_open(&m, 6) && !pc_ap_museumsanity_fossil_series_open(&m, 5));
  CHECK(pc_ap_museumsanity_fossil_series_open(&m, -1));
  // Group: the seed's series, the game's groups when missing
  m.fossil_series[0] = 4;
  m.fossil_series[1] = -1;
  CHECK(pc_ap_museumsanity_fossil_group(&m, 0) == 4 && pc_ap_museumsanity_fossil_group(&m, 1) == 0);
  CHECK(pc_ap_museumsanity_fossil_group(&m, 25) == -1);
  // Seasons: Mar-May spring .. Dec-Feb winter
  CHECK(pc_ap_museumsanity_season_of_month(0) == 3 && pc_ap_museumsanity_season_of_month(2) == 0);
  CHECK(pc_ap_museumsanity_season_of_month(7) == 1 && pc_ap_museumsanity_season_of_month(10) == 2);
  CHECK(pc_ap_museumsanity_season_of_month(11) == 3);
  t_item_count = 0;
}

static void test_fossil_wanted(void) {
  pc_ap_museumsanity m;
  mMmd_info_c info;
  u8 wanted[25];
  memset(&info, 0, sizeof(info));
  // Fossils not active: wanted while not on display
  make_spawns(&m, 1, 0, AP_FOSSIL_AVAIL_ALL, AP_FOSSIL_ODDS_DYNAMIC);
  info.fossil_bit[0] = 0x20; // fossil 1 donated by player 2, fossil 0 not
  info.fossil_bit[12] = 0x01; // fossil 24 donated by player 1
  pc_ap_museumsanity_fossil_wanted(&m, &info, wanted);
  CHECK(wanted[0] && !wanted[1] && wanted[2] && !wanted[24] && wanted[23]);
  // Instant: wanted while the dig check is unsent; display ignored
  make_spawns(&m, 1, 1, AP_FOSSIL_AVAIL_ALL, AP_FOSSIL_ODDS_DYNAMIC);
  t_checked_n = 0;
  t_checked[t_checked_n++] = PC_AP_LOC_FIND_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_FOSSIL, 0);
  pc_ap_museumsanity_fossil_wanted(&m, &info, wanted);
  CHECK(!wanted[0] && wanted[1] && wanted[24]);
  // Instant + donate: wanted while either is unsent
  make_spawns(&m, 1, 3, AP_FOSSIL_AVAIL_ALL, AP_FOSSIL_ODDS_DYNAMIC);
  t_checked[t_checked_n++] = PC_AP_LOC_DONATE_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_FOSSIL, 0);
  t_checked[t_checked_n++] = PC_AP_LOC_FIND_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_FOSSIL, 5);
  pc_ap_museumsanity_fossil_wanted(&m, &info, wanted);
  CHECK(!wanted[0] && wanted[5] && wanted[6]);
  // Vanilla checks: donate only
  make_spawns(&m, 1, 2, AP_FOSSIL_AVAIL_ALL, AP_FOSSIL_ODDS_DYNAMIC);
  pc_ap_museumsanity_fossil_wanted(&m, &info, wanted);
  CHECK(!wanted[0] && wanted[5]);
  t_checked_n = 0;
}

static void make_critters(pc_ap_museumsanity* m, int on, int bug, int fish, int spawns) {
  static ap_slotdata sd;
  memset(&sd, 0, sizeof(sd));
  sd.museumsanity = on;
  sd.bug_checks = bug;
  sd.fish_checks = fish;
  sd.critter_odds = spawns;
  t_tables_fill(&sd);
  pc_ap_museumsanity_init(m, &sd);
}

static int near(f32 a, f32 b) { return a - b < 0.001f && b - a < 0.001f; }

static void make_fish_passes(pc_ap_museumsanity* m, int on, int fish, int avail) {
  static ap_slotdata sd;
  memset(&sd, 0, sizeof(sd));
  sd.museumsanity = on;
  sd.fish_checks = fish;
  sd.fish_availability = avail;
  t_tables_fill(&sd);
  pc_ap_museumsanity_init(m, &sd);
}

static void test_fish_passes(void) {
  pc_ap_museumsanity m;
  t_item_count = 0;
  // Only with fish checks (else, and offline: all)
  make_fish_passes(&m, 1, AP_MUSEUM_FIND, AP_FISH_AVAIL_PROGRESSIVE);
  CHECK(m.fish_availability == AP_FISH_AVAIL_PROGRESSIVE);
  make_fish_passes(&m, 1, 0, AP_FISH_AVAIL_PROGRESSIVE);
  CHECK(m.fish_availability == AP_FISH_AVAIL_ALL && pc_ap_museumsanity_fish_pass_open(&m, 0));
  make_fish_passes(&m, 0, AP_MUSEUM_FIND, AP_FISH_AVAIL_PROGRESSIVE);
  CHECK(m.fish_availability == AP_FISH_AVAIL_ALL);

  // Row -> pass (the 0.5.0 table): river/waterfall/mouth by size, lake + ponds, sea; the killifish split by area;
  // whale/trash never gated
  make_fish_passes(&m, 1, AP_MUSEUM_FIND, AP_FISH_AVAIL_PROGRESSIVE);
  static const struct { int type, area, pass; } gated[] = {
    { aGYO_TYPE_BITTERLING, aSOG_SPAWN_AREA_RIVER, PC_AP_FISH_PASS_SMALL_RIVER },
    { aGYO_TYPE_CRUCIAN_CARP, aSOG_SPAWN_AREA_RIVER, PC_AP_FISH_PASS_MEDIUM_RIVER },
    { aGYO_TYPE_EEL, aSOG_SPAWN_AREA_RIVER, PC_AP_FISH_PASS_MEDIUM_RIVER },
    { aGYO_TYPE_CARP, aSOG_SPAWN_AREA_RIVER, PC_AP_FISH_PASS_LARGE_RIVER },
    { aGYO_TYPE_LARGE_CHAR, aSOG_SPAWN_AREA_WATERFALL, PC_AP_FISH_PASS_LARGE_RIVER },
    { aGYO_TYPE_SALMON2, aSOG_SPAWN_AREA_RIVER_MOUTH, PC_AP_FISH_PASS_LARGE_RIVER },
    { aGYO_TYPE_BROOK_TROUT, aSOG_SPAWN_AREA_POOL, PC_AP_FISH_PASS_POND },
    { aGYO_TYPE_KILLIFISH, aSOG_SPAWN_AREA_POND, PC_AP_FISH_PASS_POND },
    { aGYO_TYPE_KILLIFISH, aSOG_SPAWN_AREA_RIVER, PC_AP_FISH_PASS_SMALL_RIVER },
    { aGYO_TYPE_SEA_BASS, aSOG_SPAWN_AREA_SEA, PC_AP_FISH_PASS_SEA },
    { aGYO_TYPE_COELACANTH, aSOG_SPAWN_AREA_SEA, PC_AP_FISH_PASS_SEA },
  };
  for (int i = 0; i < (int)(sizeof(gated) / sizeof(gated[0])); i++) {
    int only_that = 1, all_others = 1;
    for (int p = 0; p < PC_AP_FISH_PASS_NUM; p++) {
      t_item_count = 0;
      t_items[t_item_count++] = PC_AP_ITEM_FISH_PASS_BASE + p;
      int open = pc_ap_museumsanity_fish_row_open(&m, gated[i].type, gated[i].area);
      if (p == gated[i].pass) { only_that = open; } else if (open) { all_others = 0; }
    }
    CHECK(only_that && all_others);
  }
  t_item_count = 0;
  CHECK(!pc_ap_museumsanity_fish_row_open(&m, aGYO_TYPE_KILLIFISH, aSOG_SPAWN_AREA_WATERFALL)); // never spawns there
  CHECK(pc_ap_museumsanity_fish_row_open(&m, aGYO_TYPE_WHALE, aSOG_SPAWN_AREA_OFFING));
  CHECK(pc_ap_museumsanity_fish_row_open(&m, aGYO_TYPE_EMPTY_CAN, aSOG_SPAWN_AREA_RIVER));
  // Every fish: all areas together = the 0.5.0 client's passes of that fish
  for (int i = 0; i < PC_AP_CRITTER_NUM; i++) CHECK(m.fish_passes[i] == t_fish_passes[i]);

  // Lock: Large River received only; closed rows keep their weight, area made invalid
  aSOG_gyoei_spawn_info_weight_f_c rows[4] = {
    { aGYO_TYPE_BITTERLING, aSOG_SPAWN_AREA_RIVER, 2.0f }, { aGYO_TYPE_CARP, aSOG_SPAWN_AREA_RIVER, 3.0f },
    { aGYO_TYPE_SEA_BASS, aSOG_SPAWN_AREA_SEA, 1.0f }, { aGYO_TYPE_WHALE, aSOG_SPAWN_AREA_OFFING, 1.0f },
  };
  aSOG_gyoei_spawn_info_weight_f_c r[4];
  t_items[t_item_count++] = PC_AP_ITEM_FISH_PASS_BASE + PC_AP_FISH_PASS_LARGE_RIVER;
  make_fish_passes(&m, 1, AP_MUSEUM_FIND, AP_FISH_AVAIL_PROGRESSIVE);
  memcpy(r, rows, sizeof(r));
  pc_ap_museumsanity_fish_lock(&m, r, 4);
  CHECK(r[0].spawn_area == aSOG_SPAWN_AREA_NUM && r[0].spawn_weight == 2.0f);
  CHECK(r[1].spawn_area == aSOG_SPAWN_AREA_RIVER && r[1].spawn_weight == 3.0f);
  CHECK(r[2].spawn_area == aSOG_SPAWN_AREA_NUM);
  CHECK(r[3].spawn_area == aSOG_SPAWN_AREA_OFFING); // whale left alone
  // All: untouched
  make_fish_passes(&m, 1, AP_MUSEUM_FIND, AP_FISH_AVAIL_ALL);
  memcpy(r, rows, sizeof(r));
  pc_ap_museumsanity_fish_lock(&m, r, 4);
  CHECK(memcmp(r, rows, sizeof(r)) == 0);
  CHECK(pc_ap_museumsanity_critter_available(&m, mMmd_CATEGORY_FISH, 0xFFF, 0xF) == -1);
  // Tracker open count: one per open fish (find only); a fish counts once even with two open passes
  make_fish_passes(&m, 1, AP_MUSEUM_FIND, AP_FISH_AVAIL_PROGRESSIVE);
  int large = 0, small_or_pond = 0;
  for (int i = 0; i < PC_AP_CRITTER_NUM; i++) {
    large += (t_fish_passes[i] >> PC_AP_FISH_PASS_LARGE_RIVER) & 1;
    small_or_pond += (t_fish_passes[i] & ((1 << PC_AP_FISH_PASS_SMALL_RIVER) | (1 << PC_AP_FISH_PASS_POND))) != 0;
  }
  CHECK(pc_ap_museumsanity_critter_available(&m, mMmd_CATEGORY_FISH, 0xFFF, 0xF) == large); // Large River held
  t_item_count = 0;
  t_items[t_item_count++] = PC_AP_ITEM_FISH_PASS_BASE + PC_AP_FISH_PASS_SMALL_RIVER;
  t_items[t_item_count++] = PC_AP_ITEM_FISH_PASS_BASE + PC_AP_FISH_PASS_POND;
  CHECK(pc_ap_museumsanity_critter_available(&m, mMmd_CATEGORY_FISH, 0xFFF, 0xF) == small_or_pond);
  for (int p = 0; p < PC_AP_FISH_PASS_NUM; p++) t_items[t_item_count++] = PC_AP_ITEM_FISH_PASS_BASE + p;
  CHECK(pc_ap_museumsanity_critter_available(&m, mMmd_CATEGORY_FISH, 0xFFF, 0xF) == PC_AP_CRITTER_NUM);
  t_item_count = 0;
}

static void make_bug_passes(pc_ap_museumsanity* m, int on, int bugs, int avail) {
  static ap_slotdata sd;
  memset(&sd, 0, sizeof(sd));
  sd.museumsanity = on;
  sd.bug_checks = bugs;
  sd.bug_availability = avail;
  t_tables_fill(&sd);
  pc_ap_museumsanity_init(m, &sd);
}

static void test_bug_passes(void) {
  pc_ap_museumsanity m;
  t_item_count = 0;
  // Only with bug checks (else, and offline: all)
  make_bug_passes(&m, 1, AP_MUSEUM_DONATE, AP_BUG_AVAIL_PROGRESSIVE);
  CHECK(m.bug_availability == AP_BUG_AVAIL_PROGRESSIVE && !pc_ap_museumsanity_bug_pass_open(&m, 0));
  make_bug_passes(&m, 1, 0, AP_BUG_AVAIL_PROGRESSIVE);
  CHECK(m.bug_availability == AP_BUG_AVAIL_ALL && pc_ap_museumsanity_bug_pass_open(&m, 0));
  make_bug_passes(&m, 0, AP_MUSEUM_DONATE, AP_BUG_AVAIL_PROGRESSIVE);
  CHECK(m.bug_availability == AP_BUG_AVAIL_ALL);

  // The seed's tables count, not built-in ones: spider moved to Ground Bugs, crucian carp (Medium) to Large
  // River Fish (its river rows follow), a missing entry needs nothing
  {
    static ap_slotdata sd;
    memset(&sd, 0, sizeof(sd));
    sd.museumsanity = 1;
    sd.bug_checks = sd.fish_checks = AP_MUSEUM_FIND;
    sd.bug_availability = AP_BUG_AVAIL_PROGRESSIVE;
    sd.fish_availability = AP_FISH_AVAIL_PROGRESSIVE;
    t_tables_fill(&sd);
    sd.bug_passes[aINS_INSECT_TYPE_SPIDER] = PC_AP_BUG_PASS_GROUND;
    sd.bug_passes[aINS_INSECT_TYPE_BAGWORM] = -1;
    for (int a = 0; a < AP_FISH_AREA_NUM; a++) sd.fish_area_passes[aGYO_TYPE_CRUCIAN_CARP][a] = 1 << PC_AP_FISH_PASS_LARGE_RIVER;
    pc_ap_museumsanity_init(&m, &sd);
    t_items[t_item_count++] = PC_AP_ITEM_BUG_PASS_BASE + PC_AP_BUG_PASS_TREE;
    t_items[t_item_count++] = PC_AP_ITEM_FISH_PASS_BASE + PC_AP_FISH_PASS_MEDIUM_RIVER;
    aSOI_insect_spawn_info_f_c bugs[3] = { { aINS_INSECT_TYPE_SPIDER, 0, 1.0f }, { aINS_INSECT_TYPE_SPIDER, 0, 1.0f },
                                           { aINS_INSECT_TYPE_BAGWORM, 0, 1.0f } };
    bugs[1].type = aINS_INSECT_TYPE_BROWN_CICADA; // still Tree Bugs
    pc_ap_museumsanity_bug_lock(&m, bugs, 3, 0);
    CHECK(bugs[0].spawn_area == aSOI_SPAWN_AREA_NOTHING && bugs[1].spawn_area == 0 && bugs[2].spawn_area == 0);
    aSOG_gyoei_spawn_info_weight_f_c fish[1] = { { aGYO_TYPE_CRUCIAN_CARP, aSOG_SPAWN_AREA_RIVER, 1.0f } };
    pc_ap_museumsanity_fish_lock(&m, fish, 1);
    CHECK(fish[0].spawn_area == aSOG_SPAWN_AREA_NUM); // Medium River no longer opens it
    t_items[t_item_count++] = PC_AP_ITEM_FISH_PASS_BASE + PC_AP_FISH_PASS_LARGE_RIVER;
    fish[0].spawn_area = aSOG_SPAWN_AREA_RIVER;
    pc_ap_museumsanity_fish_lock(&m, fish, 1);
    CHECK(fish[0].spawn_area == aSOG_SPAWN_AREA_RIVER);
    t_item_count = 0;
  }

  // Generated table spot checks, 8/8/7/10/7 bugs per pass
  CHECK(t_bug_passes[aINS_INSECT_TYPE_BEE] == PC_AP_BUG_PASS_TREE);
  CHECK(t_bug_passes[aINS_INSECT_TYPE_GIANT_BEETLE] == PC_AP_BUG_PASS_BEETLE);
  CHECK(t_bug_passes[aINS_INSECT_TYPE_SNAIL] == PC_AP_BUG_PASS_FLOWER);
  CHECK(t_bug_passes[aINS_INSECT_TYPE_COCKROACH] == PC_AP_BUG_PASS_GROUND);
  CHECK(t_bug_passes[aINS_INSECT_TYPE_POND_SKATER] == PC_AP_BUG_PASS_FLYING);
  int per[PC_AP_BUG_PASS_NUM] = { 0 };
  for (int i = 0; i < PC_AP_CRITTER_NUM; i++) per[t_bug_passes[i]]++;
  CHECK(per[0] == 8 && per[1] == 8 && per[2] == 7 && per[3] == 10 && per[4] == 7);

  // Lock: Beetles received only; closed rows keep their weight, area "nothing"; spirit untouched
  aSOI_insect_spawn_info_f_c rows[3] = {
    { aINS_INSECT_TYPE_GIANT_BEETLE, aSOI_SPAWN_AREA_ON_TREE, 2.0f },
    { aINS_INSECT_TYPE_ROBUST_CICADA, aSOI_SPAWN_AREA_ON_TREE, 3.0f },
    { aINS_INSECT_TYPE_SPIRIT, aSOI_SPAWN_AREA_FLYING, 1.0f },
  };
  aSOI_insect_spawn_info_f_c r[3];
  t_items[t_item_count++] = PC_AP_ITEM_BUG_PASS_BASE + PC_AP_BUG_PASS_BEETLE;
  make_bug_passes(&m, 1, AP_MUSEUM_DONATE, AP_BUG_AVAIL_PROGRESSIVE);
  memcpy(r, rows, sizeof(r));
  pc_ap_museumsanity_bug_lock(&m, r, 3, 0);
  CHECK(r[0].spawn_area == aSOI_SPAWN_AREA_ON_TREE && r[0].weight == 2.0f);
  CHECK(r[1].spawn_area == aSOI_SPAWN_AREA_NOTHING && r[1].weight == 3.0f);
  CHECK(r[2].spawn_area == aSOI_SPAWN_AREA_FLYING);
  // Unwant: closed ones lose "wanted"
  u8 wanted[PC_AP_CRITTER_NUM];
  memset(wanted, 1, sizeof(wanted));
  pc_ap_museumsanity_bug_unwant_locked(&m, wanted, 0);
  CHECK(wanted[aINS_INSECT_TYPE_GIANT_BEETLE] && !wanted[aINS_INSECT_TYPE_ROBUST_CICADA]);
  // All: untouched
  make_bug_passes(&m, 1, AP_MUSEUM_DONATE, AP_BUG_AVAIL_ALL);
  memcpy(r, rows, sizeof(r));
  pc_ap_museumsanity_bug_lock(&m, r, 3, 0);
  CHECK(memcmp(r, rows, sizeof(r)) == 0);
  memset(wanted, 1, sizeof(wanted));
  pc_ap_museumsanity_bug_unwant_locked(&m, wanted, 0);
  CHECK(wanted[aINS_INSECT_TYPE_ROBUST_CICADA]);
  CHECK(pc_ap_museumsanity_critter_available(&m, mMmd_CATEGORY_INSECT, 0xFFF, 0xF) == -1);
  // Tracker open count: Beetles only = 8 bugs x 1 check (donate); both modes = 2 per bug
  make_bug_passes(&m, 1, AP_MUSEUM_DONATE, AP_BUG_AVAIL_PROGRESSIVE);
  CHECK(pc_ap_museumsanity_critter_available(&m, mMmd_CATEGORY_INSECT, 0xFFF, 0xF) == 8);
  make_bug_passes(&m, 1, AP_MUSEUM_FIND | AP_MUSEUM_DONATE, AP_BUG_AVAIL_PROGRESSIVE);
  CHECK(pc_ap_museumsanity_critter_available(&m, mMmd_CATEGORY_INSECT, 0xFFF, 0xF) == 16);
  CHECK(pc_ap_museumsanity_critter_available(&m, mMmd_CATEGORY_FISH, 0xFFF, 0xF) == -1); // fish not progressive
  t_item_count = 0;
  CHECK(pc_ap_museumsanity_critter_available(&m, mMmd_CATEGORY_INSECT, 0xFFF, 0xF) == 0);
  for (int p = 0; p < PC_AP_BUG_PASS_NUM; p++) t_items[t_item_count++] = PC_AP_ITEM_BUG_PASS_BASE + p;
  CHECK(pc_ap_museumsanity_critter_available(&m, mMmd_CATEGORY_INSECT, 0xFFF, 0xF) == 2 * PC_AP_CRITTER_NUM);
  // Timesanity: only bugs catchable in an owned month + slot count (May nights here, expected from the
  // same table the pause pages use); nothing without months or without slots
  int may_night = 0;
  for (int i = 0; i < PC_AP_CRITTER_NUM; i++) {
    may_night += ((pc_ap_bug_data[i].slots[4][0] | pc_ap_bug_data[i].slots[4][1]) & (1 << 3)) != 0;
  }
  CHECK(may_night > 0 && may_night < PC_AP_CRITTER_NUM);
  CHECK(pc_ap_museumsanity_critter_available(&m, mMmd_CATEGORY_INSECT, 1 << 4, 1 << 3) == 2 * may_night);
  CHECK(pc_ap_museumsanity_critter_available(&m, mMmd_CATEGORY_INSECT, 0, 0xF) == 0);
  CHECK(pc_ap_museumsanity_critter_available(&m, mMmd_CATEGORY_INSECT, 0xFFF, 0) == 0);
  t_item_count = 0;
}

// Arachnophobia: the spider never spawns (town and island, any availability), isn't wanted, has no checks
static void test_arachnophobia(void) {
  static ap_slotdata sd;
  pc_ap_museumsanity m;
  t_item_count = 0;
  memset(&sd, 0, sizeof(sd));
  sd.museumsanity = 1;
  sd.bug_checks = AP_MUSEUM_FIND | AP_MUSEUM_DONATE;
  sd.bug_availability = AP_BUG_AVAIL_ALL;
  t_tables_fill(&sd);
  pc_ap_museumsanity_init(&m, &sd);
  int total;
  CHECK(pc_ap_museumsanity_critter_exists(&m, mMmd_CATEGORY_INSECT, aINS_INSECT_TYPE_SPIDER));
  pc_ap_museumsanity_checked(&m, mMmd_CATEGORY_INSECT, &total);
  CHECK(total == 2 * PC_AP_CRITTER_NUM);

  sd.arachnophobia = 1;
  pc_ap_museumsanity_init(&m, &sd);
  CHECK(!pc_ap_museumsanity_critter_exists(&m, mMmd_CATEGORY_INSECT, aINS_INSECT_TYPE_SPIDER));
  CHECK(pc_ap_museumsanity_critter_exists(&m, mMmd_CATEGORY_FISH, aINS_INSECT_TYPE_SPIDER)); // fish 37 untouched
  CHECK(pc_ap_museumsanity_critter_exists(&m, mMmd_CATEGORY_INSECT, aINS_INSECT_TYPE_BAGWORM));
  pc_ap_museumsanity_checked(&m, mMmd_CATEGORY_INSECT, &total);
  CHECK(total == 2 * (PC_AP_CRITTER_NUM - 1));
  for (int island = 0; island < 2; island++) {
    aSOI_insect_spawn_info_f_c r[2] = { { aINS_INSECT_TYPE_SPIDER, aSOI_SPAWN_AREA_ON_TREE, 8.0f },
                                        { aINS_INSECT_TYPE_BAGWORM, aSOI_SPAWN_AREA_ON_TREE, 8.0f } };
    pc_ap_museumsanity_bug_lock(&m, r, 2, island);
    CHECK(r[0].spawn_area == aSOI_SPAWN_AREA_NOTHING && r[0].weight == 8.0f);
    CHECK(r[1].spawn_area == aSOI_SPAWN_AREA_ON_TREE);
    u8 wanted[PC_AP_CRITTER_NUM];
    memset(wanted, 1, sizeof(wanted));
    pc_ap_museumsanity_bug_unwant_locked(&m, wanted, island);
    CHECK(!wanted[aINS_INSECT_TYPE_SPIDER] && wanted[aINS_INSECT_TYPE_BAGWORM]);
  }
  // Progressive: the open count leaves it out too (all passes held)
  sd.bug_availability = AP_BUG_AVAIL_PROGRESSIVE;
  pc_ap_museumsanity_init(&m, &sd);
  for (int p = 0; p < PC_AP_BUG_PASS_NUM; p++) t_items[t_item_count++] = PC_AP_ITEM_BUG_PASS_BASE + p;
  CHECK(pc_ap_museumsanity_critter_available(&m, mMmd_CATEGORY_INSECT, 0xFFF, 0xF) == 2 * (PC_AP_CRITTER_NUM - 1));
  // Island: passes ignored, the spider still locked
  t_item_count = 0;
  aSOI_insect_spawn_info_f_c r[2] = { { aINS_INSECT_TYPE_SPIDER, aSOI_SPAWN_AREA_ON_TREE, 8.0f },
                                      { aINS_INSECT_TYPE_BAGWORM, aSOI_SPAWN_AREA_ON_TREE, 8.0f } };
  pc_ap_museumsanity_bug_lock(&m, r, 2, 1);
  CHECK(r[0].spawn_area == aSOI_SPAWN_AREA_NOTHING && r[1].spawn_area == aSOI_SPAWN_AREA_ON_TREE);
}

static void test_critter_wanted(void) {
  pc_ap_museumsanity m;
  mMmd_info_c info;
  u8 journal[PC_AP_CRITTER_NUM], wanted[PC_AP_CRITTER_NUM];
  memset(&info, 0, sizeof(info));
  memset(journal, 1, sizeof(journal));
  // Inactive (museumsanity off): wanted while missing from the journal or the museum
  make_critters(&m, 0, 0, 0, AP_CRITTER_ODDS_DYNAMIC);
  CHECK(m.critter_odds == AP_CRITTER_ODDS_DYNAMIC);
  info.fish_bit[0] = 0x11;  // fish 0 and 1 donated
  info.insect_bit[0] = 0x10; // bug 1 donated
  journal[1] = 0;            // fish/bug 1 not in the journal
  pc_ap_museumsanity_critter_wanted(&m, mMmd_CATEGORY_FISH, &info, journal, wanted);
  CHECK(!wanted[0] && wanted[1] && wanted[2]);
  pc_ap_museumsanity_critter_wanted(&m, mMmd_CATEGORY_INSECT, &info, journal, wanted);
  CHECK(wanted[0] && wanted[1] && wanted[2]);
  info.fish_bit[1] = 0x01;   // fish 2 donated, in the journal
  pc_ap_museumsanity_critter_wanted(&m, mMmd_CATEGORY_FISH, &info, journal, wanted);
  CHECK(!wanted[2]);
  // Active: wanted while catch or donate is unsent; journal and museum ignored
  make_critters(&m, 1, AP_MUSEUM_FIND | AP_MUSEUM_DONATE, AP_MUSEUM_FIND, AP_CRITTER_ODDS_DYNAMIC);
  t_checked_n = 0;
  t_checked[t_checked_n++] = PC_AP_LOC_FIND_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_FISH, 3);
  t_checked[t_checked_n++] = PC_AP_LOC_FIND_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_INSECT, 3);
  t_checked[t_checked_n++] = PC_AP_LOC_FIND_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_INSECT, 4);
  t_checked[t_checked_n++] = PC_AP_LOC_DONATE_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_INSECT, 4);
  pc_ap_museumsanity_critter_wanted(&m, mMmd_CATEGORY_FISH, &info, journal, wanted);
  CHECK(wanted[0] && !wanted[3]);
  pc_ap_museumsanity_critter_wanted(&m, mMmd_CATEGORY_INSECT, &info, journal, wanted);
  CHECK(wanted[3] && !wanted[4]); // 3: donate still unsent
  t_checked_n = 0;
}

static void test_critter_status(void) {
  pc_ap_museumsanity m;
  int fish = mMmd_CATEGORY_FISH, bug = mMmd_CATEGORY_INSECT;
  // Inactive: journal + museum display, either one = 1, both = 2
  make(&m, 0, 0, 0, 0);
  CHECK(pc_ap_museumsanity_critter_status(&m, fish, 0, 0, 0) == 0);
  CHECK(pc_ap_museumsanity_critter_status(&m, fish, 0, 1, 0) == 1);
  CHECK(pc_ap_museumsanity_critter_status(&m, fish, 0, 0, 1) == 1);
  CHECK(pc_ap_museumsanity_critter_status(&m, fish, 0, 1, 1) == 2);
  // Active: checks sent; journal and museum ignored. Fish find+donate, bugs donate only
  make(&m, 1, 0, AP_MUSEUM_DONATE, AP_MUSEUM_FIND | AP_MUSEUM_DONATE);
  t_checked_n = 0;
  CHECK(pc_ap_museumsanity_critter_status(&m, fish, 5, 1, 1) == 0);
  t_checked[t_checked_n++] = PC_AP_LOC_FIND_BASE + PC_AP_MUSEUM_SLOT(fish, 5);
  CHECK(pc_ap_museumsanity_critter_status(&m, fish, 5, 0, 0) == 1);
  t_checked[t_checked_n++] = PC_AP_LOC_DONATE_BASE + PC_AP_MUSEUM_SLOT(fish, 5);
  CHECK(pc_ap_museumsanity_critter_status(&m, fish, 5, 0, 0) == 2);
  CHECK(pc_ap_museumsanity_critter_status(&m, fish, 6, 1, 1) == 0); // other fish
  // donate only: a sent catch check doesn't count, never gold
  t_checked[t_checked_n++] = PC_AP_LOC_FIND_BASE + PC_AP_MUSEUM_SLOT(bug, 5);
  CHECK(pc_ap_museumsanity_critter_status(&m, bug, 5, 1, 1) == 0);
  t_checked[t_checked_n++] = PC_AP_LOC_DONATE_BASE + PC_AP_MUSEUM_SLOT(bug, 5);
  CHECK(pc_ap_museumsanity_critter_status(&m, bug, 5, 1, 1) == 1);
  t_checked_n = 0;
}

static void test_checked(void) {
  pc_ap_museumsanity m;
  int fish = mMmd_CATEGORY_FISH, bug = mMmd_CATEGORY_INSECT, fossil = mMmd_CATEGORY_FOSSIL;
  int total = -1;
  // Fossils off, bugs donate only, fish find+donate
  make(&m, 1, 0, AP_MUSEUM_DONATE, AP_MUSEUM_FIND | AP_MUSEUM_DONATE);
  t_checked_n = 0;
  CHECK(pc_ap_museumsanity_checked(&m, fossil, &total) == 0 && total == 0);
  CHECK(pc_ap_museumsanity_checked(&m, fish, &total) == 0 && total == 80);
  CHECK(pc_ap_museumsanity_checked(&m, bug, &total) == 0 && total == 40);
  t_checked[t_checked_n++] = PC_AP_LOC_FIND_BASE + PC_AP_MUSEUM_SLOT(fish, 0);
  t_checked[t_checked_n++] = PC_AP_LOC_DONATE_BASE + PC_AP_MUSEUM_SLOT(fish, 39);
  t_checked[t_checked_n++] = PC_AP_LOC_FIND_BASE + PC_AP_MUSEUM_SLOT(bug, 3);   // not a check: ignored
  t_checked[t_checked_n++] = PC_AP_LOC_DONATE_BASE + PC_AP_MUSEUM_SLOT(bug, 3);
  t_checked[t_checked_n++] = PC_AP_LOC_DONATE_BASE + PC_AP_MUSEUM_SLOT(fossil, 3); // inactive
  CHECK(pc_ap_museumsanity_checked(&m, fish, &total) == 2 && total == 80);
  CHECK(pc_ap_museumsanity_checked(&m, bug, &total) == 1 && total == 40);
  CHECK(pc_ap_museumsanity_checked(&m, fossil, &total) == 0 && total == 0);
  t_checked_n = 0;
}

static void test_fish_spawns(void) {
  pc_ap_museumsanity m;
  u8 wanted[PC_AP_CRITTER_NUM] = { 0 };
  // bass 2+2 (two rows), carp 4, salmon river mouth 1 + salmon 1, whale 5 (untouched)
  aSOG_gyoei_spawn_info_weight_f_c rows[6] = {
    { 10, 0, 2.0f }, { 10, 1, 2.0f }, { 2, 0, 4.0f },
    { aGYO_TYPE_SALMON2, 0, 1.0f }, { aGYO_TYPE_SALMON, 0, 1.0f }, { aGYO_TYPE_WHALE, 0, 5.0f },
  };
  aSOG_gyoei_spawn_info_weight_f_c r[6];
  // Vanilla: untouched
  make_critters(&m, 0, 0, 0, AP_CRITTER_ODDS_VANILLA);
  memcpy(r, rows, sizeof(r));
  pc_ap_museumsanity_fish_spawns(&m, wanted, r, 6);
  CHECK(memcmp(r, rows, sizeof(r)) == 0);
  // Normalized: total 10 over 3 species = 10/3 each; rows of a species keep their split
  make_critters(&m, 0, 0, 0, AP_CRITTER_ODDS_NORMALIZED);
  memcpy(r, rows, sizeof(r));
  pc_ap_museumsanity_fish_spawns(&m, wanted, r, 6);
  CHECK(near(r[0].spawn_weight + r[1].spawn_weight, 10.0f / 3) && near(r[0].spawn_weight, r[1].spawn_weight));
  CHECK(near(r[2].spawn_weight, 10.0f / 3));
  CHECK(near(r[3].spawn_weight, 10.0f / 6) && near(r[4].spawn_weight, 10.0f / 6));
  CHECK(r[5].spawn_weight == 5.0f);
  // Dynamic: normalized, carp wanted x6, total kept: shares 1 + 6 + 1 = 8 -> 10/8 each
  make_critters(&m, 0, 0, 0, AP_CRITTER_ODDS_DYNAMIC);
  wanted[2] = 1;
  memcpy(r, rows, sizeof(r));
  pc_ap_museumsanity_fish_spawns(&m, wanted, r, 6);
  CHECK(near(r[2].spawn_weight, 6 * 10.0f / 8));
  CHECK(near(r[0].spawn_weight, 10.0f / 16) && near(r[3].spawn_weight, 10.0f / 16));
  CHECK(near(r[0].spawn_weight + r[1].spawn_weight + r[2].spawn_weight + r[3].spawn_weight + r[4].spawn_weight, 10.0f));
  CHECK(r[5].spawn_weight == 5.0f);
  // Dynamic, all wanted = normalized
  memset(wanted, 1, sizeof(wanted));
  memcpy(r, rows, sizeof(r));
  pc_ap_museumsanity_fish_spawns(&m, wanted, r, 6);
  CHECK(near(r[0].spawn_weight + r[1].spawn_weight, 10.0f / 3) && near(r[2].spawn_weight, 10.0f / 3));
  CHECK(near(r[3].spawn_weight, 10.0f / 6) && r[5].spawn_weight == 5.0f);
  // Empty list: nothing happens
  pc_ap_museumsanity_fish_spawns(&m, wanted, r, 0);
}

static void test_fish_habitat(void) {
  pc_ap_museumsanity m;
  // giant catfish (lake) 1, brook trout (lake) 1, carp (river) 6, large char (waterfall) 2,
  // salmon (river mouth) 2, whale 5 (not a species row)
  aSOG_gyoei_spawn_info_weight_f_c rows[6] = {
    { aGYO_TYPE_GIANT_CATFISH, aSOG_SPAWN_AREA_POOL, 1.0f }, { aGYO_TYPE_BROOK_TROUT, aSOG_SPAWN_AREA_POOL, 1.0f },
    { aGYO_TYPE_CARP, aSOG_SPAWN_AREA_RIVER, 6.0f }, { aGYO_TYPE_LARGE_CHAR, aSOG_SPAWN_AREA_WATERFALL, 2.0f },
    { aGYO_TYPE_SALMON, aSOG_SPAWN_AREA_RIVER_MOUTH, 2.0f }, { aGYO_TYPE_WHALE, aSOG_SPAWN_AREA_OFFING, 5.0f },
  };
  aSOG_gyoei_spawn_info_weight_f_c r[6];
  // Vanilla: untouched
  make_critters(&m, 0, 0, 0, AP_CRITTER_ODDS_VANILLA);
  memcpy(r, rows, sizeof(r));
  pc_ap_museumsanity_fish_habitat(&m, r, 6, mRF_BLOCKKIND_RIVER | mRF_BLOCKKIND_POOL);
  CHECK(memcmp(r, rows, sizeof(r)) == 0);
  // Lake acre: lake fish 3/4 of 10 (catfish, trout, carp, salmon), split 1:1; carp + salmon 1/4 split 6:2;
  // large char rerolls here, whale isn't a species: untouched
  make_critters(&m, 0, 0, 0, AP_CRITTER_ODDS_NORMALIZED);
  memcpy(r, rows, sizeof(r));
  pc_ap_museumsanity_fish_habitat(&m, r, 6, mRF_BLOCKKIND_RIVER | mRF_BLOCKKIND_POOL);
  CHECK(near(r[0].spawn_weight, 3.75f) && near(r[1].spawn_weight, 3.75f));
  CHECK(near(r[2].spawn_weight, 1.875f) && near(r[4].spawn_weight, 0.625f));
  CHECK(r[3].spawn_weight == 2.0f && r[5].spawn_weight == 5.0f);
  // Waterfall acre: large char 3/4 of 10 (char, carp, salmon); lake rows reroll here
  memcpy(r, rows, sizeof(r));
  pc_ap_museumsanity_fish_habitat(&m, r, 6, mRF_BLOCKKIND_RIVER | mRF_BLOCKKIND_WATERFALL);
  CHECK(near(r[3].spawn_weight, 7.5f) && near(r[2].spawn_weight, 1.875f) && near(r[4].spawn_weight, 0.625f));
  CHECK(r[0].spawn_weight == 1.0f && r[1].spawn_weight == 1.0f);
  // Plain river acre: nothing unique, untouched
  memcpy(r, rows, sizeof(r));
  pc_ap_museumsanity_fish_habitat(&m, r, 6, mRF_BLOCKKIND_RIVER);
  CHECK(memcmp(r, rows, sizeof(r)) == 0);
  // Lake fish locked (pond pass not held): untouched, nothing moves
  make_critters(&m, 0, 0, 0, AP_CRITTER_ODDS_DYNAMIC);
  m.fish_availability = AP_FISH_AVAIL_PROGRESSIVE;
  t_item_count = 0;
  memcpy(r, rows, sizeof(r));
  pc_ap_museumsanity_fish_habitat(&m, r, 6, mRF_BLOCKKIND_RIVER | mRF_BLOCKKIND_POOL);
  CHECK(memcmp(r, rows, sizeof(r)) == 0);
}

static void test_fish_round(void) {
  // x100, nearest whole number, at least 1 if above 0; 0 stays 0 (unpickable rows stay unpickable)
  aSOG_gyoei_spawn_info_weight_f_c r[4] = {
    { aGYO_TYPE_CARP, aSOG_SPAWN_AREA_RIVER, 100.0f / 18 }, { aGYO_TYPE_KOI, aSOG_SPAWN_AREA_RIVER, 0.004f },
    { aGYO_TYPE_BASS, aSOG_SPAWN_AREA_RIVER, 0.0f }, { aGYO_TYPE_WHALE, aSOG_SPAWN_AREA_OFFING, 2.0f },
  };
  pc_ap_museumsanity_fish_round(r, 4);
  CHECK(r[0].spawn_weight == 556.0f && r[1].spawn_weight == 1.0f);
  CHECK(r[2].spawn_weight == 0.0f && r[3].spawn_weight == 200.0f);
}

static void test_insect_spawns(void) {
  pc_ap_museumsanity m;
  u8 wanted[PC_AP_CRITTER_NUM] = { 0 };
  // bug 0 weight 30, bug 5 weight 10, bug 6 weight 0 (impossible area, zeroed), nothing 20
  aSOI_insect_spawn_info_f_c rows[4] = {
    { 0, 0, 30.0f }, { 5, 0, 10.0f }, { 6, 0, 0.0f }, { aINS_INSECT_TYPE_NONE, 0, 20.0f },
  };
  aSOI_insect_spawn_info_f_c r[4];
  make_critters(&m, 0, 0, 0, AP_CRITTER_ODDS_NORMALIZED);
  memcpy(r, rows, sizeof(r));
  pc_ap_museumsanity_insect_spawns(&m, wanted, r, 4);
  CHECK(near(r[0].weight, 20.0f) && near(r[1].weight, 20.0f));
  CHECK(r[2].weight == 0.0f && r[3].weight == 20.0f); // zeroed stays zero, nothing untouched
  make_critters(&m, 0, 0, 0, AP_CRITTER_ODDS_DYNAMIC);
  wanted[5] = wanted[6] = 1;
  memcpy(r, rows, sizeof(r));
  pc_ap_museumsanity_insect_spawns(&m, wanted, r, 4);
  // shares 1 + 6 = 7 (bug 6 not in the list) -> 40/7 each
  CHECK(near(r[0].weight, 40.0f / 7) && near(r[1].weight, 6 * 40.0f / 7));
  CHECK(r[2].weight == 0.0f && r[3].weight == 20.0f);
  // Winter list (pill bug 5, mole cricket 10, bagworm 2 = 17 of 100): raised to 50
  aSOI_insect_spawn_info_f_c winter[3] = {
    { aINS_INSECT_TYPE_PILL_BUG, 0, 5.0f }, { aINS_INSECT_TYPE_MOLE_CRICKET, 0, 10.0f },
    { aINS_INSECT_TYPE_BAGWORM, 0, 2.0f },
  };
  aSOI_insect_spawn_info_f_c w[3];
  memset(wanted, 0, sizeof(wanted));
  memcpy(w, winter, sizeof(w));
  pc_ap_museumsanity_insect_spawns(&m, wanted, w, 3); // dynamic, nothing wanted: 50/3 each
  CHECK(near(w[0].weight, 50.0f / 3) && near(w[1].weight, 50.0f / 3) && near(w[2].weight, 50.0f / 3));
  wanted[aINS_INSECT_TYPE_BAGWORM] = 1;
  memcpy(w, winter, sizeof(w));
  pc_ap_museumsanity_insect_spawns(&m, wanted, w, 3); // bagworm x6: 6/8 of 50
  CHECK(near(w[2].weight, 37.5f) && near(w[0].weight, 6.25f));
  // Non-bug rows count toward the total, untouched: 17 bugs + spirit 23 -> bugs 27
  aSOI_insect_spawn_info_f_c sp[4] = { winter[0], winter[1], winter[2], { aINS_INSECT_TYPE_SPIRIT, 0, 23.0f } };
  make_critters(&m, 0, 0, 0, AP_CRITTER_ODDS_NORMALIZED);
  pc_ap_museumsanity_insect_spawns(&m, wanted, sp, 4);
  CHECK(near(sp[0].weight + sp[1].weight + sp[2].weight, 27.0f) && sp[3].weight == 23.0f);
  // Vanilla: untouched
  make_critters(&m, 0, 0, 0, AP_CRITTER_ODDS_VANILLA);
  memcpy(w, winter, sizeof(w));
  pc_ap_museumsanity_insect_spawns(&m, wanted, w, 3);
  CHECK(memcmp(w, winter, sizeof(w)) == 0);
}

int main(void) {
  test_init();
  test_slot_of();
  test_sync();
  test_donate_check();
  test_find_check();
  test_sender();
  test_no_museum_goal();
  test_fossil_init();
  test_fossil_season();
  test_fossil_dynamic();
  test_fossil_vanilla_odds();
  test_fossil_progressive();
  test_fossil_page();
  test_fossil_wanted();
  test_critter_wanted();
  test_critter_status();
  test_checked();
  test_fish_spawns();
  test_fish_habitat();
  test_fish_round();
  test_fish_passes();
  test_bug_passes();
  test_arachnophobia();
  test_insect_spawns();
  TEST_DONE();
}
