// pc/src/pc_ap_radiosanity.c: subset, listening timer + tick, music box sync, listened cache
#include "test.h"
#include "../../pc/src/pc_ap_radiosanity.c"

// DLL stubs: received items, the checked list and its generation
static int64_t t_items[8];
static size_t t_item_count;
static int64_t t_checked[8];
static int t_checked_count;
static unsigned t_gen;
static int t_lookups; // ap_locations_checked calls

size_t ap_getitemcount(void) { return t_item_count; }
int64_t ap_getitem(size_t idx) { return idx < t_item_count ? t_items[idx] : -1; }
int ap_location_checked(int64_t id) {
  for (int i = 0; i < t_checked_count; i++) if (t_checked[i] == id) return 1;
  return 0;
}
void ap_locations_checked(const int64_t* ids, size_t n, uint8_t* out) {
  t_lookups++;
  for (size_t i = 0; i < n; i++) out[i] = (uint8_t)ap_location_checked(ids[i]);
}
unsigned ap_checked_generation(void) { return t_gen; }

static pc_ap_radiosanity t_s;

static void setup(void) {
  static ap_slotdata sd;
  memset(&sd, 0, sizeof(sd));
  sd.valid = 1;
  sd.radiosanity = 1;
  sd.radio_count = 3;
  sd.radio_songs[0] = 2;
  sd.radio_songs[1] = 40;
  sd.radio_songs[2] = 54;
  pc_ap_radiosanity_init(&t_s, &sd);
  t_item_count = 0;
  t_checked_count = 0;
  t_gen = 1;
  t_lookups = 0;
}

static void test_tick(void) {
  setup();
  // 119 frames of song 40 at home: nothing yet, the 120th sends Radio: song 40
  for (int i = 0; i < PC_AP_RADIO_HEARD_FRAMES - 1; i++) CHECK(pc_ap_radiosanity_tick(&t_s, 40, PC_AP_RADIO_ROOM_HOME) == -1);
  CHECK(pc_ap_radiosanity_tick(&t_s, 40, PC_AP_RADIO_ROOM_HOME) == PC_AP_LOC_RADIO_BASE + 40);
  // Not in the subset, a villager's house without Aircheck, or not a house: never
  for (int i = 0; i < PC_AP_RADIO_HEARD_FRAMES; i++) {
    CHECK(pc_ap_radiosanity_tick(&t_s, 3, PC_AP_RADIO_ROOM_HOME) == -1);
  }
  for (int i = 0; i < PC_AP_RADIO_HEARD_FRAMES; i++) {
    CHECK(pc_ap_radiosanity_tick(&t_s, 2, PC_AP_RADIO_ROOM_VILLAGER) == -1);
  }
  t_s.aircheck = 1;
  for (int i = 0; i < PC_AP_RADIO_HEARD_FRAMES - 1; i++) pc_ap_radiosanity_tick(&t_s, 2, PC_AP_RADIO_ROOM_VILLAGER);
  CHECK(pc_ap_radiosanity_tick(&t_s, 2, PC_AP_RADIO_ROOM_VILLAGER) == PC_AP_LOC_RADIO_BASE + 2);
  // Already checked: nothing
  t_checked[t_checked_count++] = PC_AP_LOC_RADIO_BASE + 54;
  for (int i = 0; i < PC_AP_RADIO_HEARD_FRAMES; i++) {
    CHECK(pc_ap_radiosanity_tick(&t_s, 54, PC_AP_RADIO_ROOM_HOME) == -1);
  }
}

static void test_sync(void) {
  u32 box[2] = { 0, 0 };
  setup();
  t_items[t_item_count++] = PC_AP_RADIO_ITEM_START + 40; // subset
  t_items[t_item_count++] = PC_AP_RADIO_ITEM_START + 3;  // not in the subset: no bit
  t_items[t_item_count++] = 0x1234;                      // another item
  pc_ap_radiosanity_sync(&t_s, box);
  CHECK(box[0] == 0 && box[1] == (1u << (40 - 32)));
  CHECK(pc_ap_radiosanity_received(&t_s, box, 40));
  CHECK(!pc_ap_radiosanity_received(&t_s, box, 2));
  CHECK(!pc_ap_radiosanity_received(&t_s, NULL, 40));
  CHECK(pc_ap_radiosanity_received_count(&t_s, box) == 1);
}

static void test_listened_cache(void) {
  setup();
  t_checked[t_checked_count++] = PC_AP_LOC_RADIO_BASE + 2;
  CHECK(pc_ap_radiosanity_listened_count(&t_s) == 1);
  CHECK(pc_ap_radiosanity_listened(&t_s)[0] == 1 && pc_ap_radiosanity_listened(&t_s)[1] == 0);
  CHECK(t_lookups == 1); // the same generation: one lookup for all those calls
  t_checked[t_checked_count++] = PC_AP_LOC_RADIO_BASE + 54;
  t_gen++;
  CHECK(pc_ap_radiosanity_listened_count(&t_s) == 2 && t_lookups == 2);
  // A send from tick counts at once (no new generation needed)
  for (int i = 0; i < PC_AP_RADIO_HEARD_FRAMES; i++) {
    if (pc_ap_radiosanity_tick(&t_s, 40, PC_AP_RADIO_ROOM_HOME) >= 0) t_checked[t_checked_count++] = PC_AP_LOC_RADIO_BASE + 40;
  }
  CHECK(pc_ap_radiosanity_listened_count(&t_s) == 3);
}

static void test_kk(void) {
  setup();
  CHECK(pc_ap_radiosanity_kk_blocked(&t_s, 40) && t_s.aircheck_msg);
  CHECK(!pc_ap_radiosanity_kk_blocked(&t_s, 3) && !t_s.aircheck_msg);
}

// Song lists for --radio-owned / --radio-ap, and the test subset made from one
static void test_parse_songs(void) {
  u32 m[2];
  CHECK(pc_ap_radiosanity_parse_songs("all", m) && m[0] == 0xFFFFFFFFu && m[1] == 0x7FFFFFu);
  CHECK(pc_ap_radiosanity_parse_songs("0-10,20", m) && m[0] == (0x7FFu | (1u << 20)) && m[1] == 0);
  CHECK(pc_ap_radiosanity_parse_songs("54", m) && m[0] == 0 && m[1] == (1u << 22));
  CHECK(pc_ap_radiosanity_parse_songs("31-32", m) && m[0] == (1u << 31) && m[1] == 1);
  CHECK(!pc_ap_radiosanity_parse_songs("55", m));
  CHECK(!pc_ap_radiosanity_parse_songs("5-2", m));
  CHECK(!pc_ap_radiosanity_parse_songs("1,,2", m));
  CHECK(!pc_ap_radiosanity_parse_songs("x", m));
  CHECK(!pc_ap_radiosanity_parse_songs("3-", m));
  setup();
  pc_ap_radiosanity_parse_songs("7,40-41", m);
  pc_ap_radiosanity_set_subset(&t_s, m);
  CHECK(t_s.count == 3 && pc_ap_radiosanity_song(&t_s, 0) == 7 && pc_ap_radiosanity_song(&t_s, 2) == 41);
  CHECK(pc_ap_radiosanity_has(&t_s, 40) && !pc_ap_radiosanity_has(&t_s, 2));
}

int main(void) {
  test_parse_songs();
  test_tick();
  test_sync();
  test_listened_cache();
  test_kk();
  TEST_DONE();
}
