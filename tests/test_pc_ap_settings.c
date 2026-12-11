// pc/src/pc_ap_settings.c: slot_data start values, ini load (missing keys keep them,
// bad values clamped), save round trip, the menu's left/right stepping.
#include "test.h"
#define INI_IMPLEMENTATION
#include <ini.h>
#include "../../pc/src/pc_ap_state.c"
#include "../../pc/src/pc_ap_state_file.c"
#include "../../pc/src/pc_ap_settings.c"

static ap_slotdata t_sd;

static void make_sd(void) {
  memset(&t_sd, 0, sizeof(t_sd));
  t_sd.valid = 1;
  t_sd.no_falling_stalks = 1;
  t_sd.no_weeds = 0;
  t_sd.coconuts_wash_up = 1;
  t_sd.normalized_time_travel = 1;
  t_sd.critter_odds = AP_CRITTER_ODDS_DYNAMIC;
  t_sd.fossil_odds = AP_FOSSIL_ODDS_NORMALIZED;
  t_sd.new_item_chance = 50;
  t_sd.shellsanity_item_chance = 13;
}

static void test_init(void) {
  pc_ap_settings s;
  make_sd();
  pc_ap_settings_init(&s, &t_sd);
  CHECK(s.value[PC_AP_SET_NO_FALLING_STALKS] == 1);
  CHECK(s.value[PC_AP_SET_NO_WEEDS] == 0);
  CHECK(s.value[PC_AP_SET_COCONUTS_WASH_UP] == 1);
  CHECK(s.value[PC_AP_SET_NORMALIZED_TIME_TRAVEL] == 1);
  CHECK(s.value[PC_AP_SET_CRITTER_ODDS] == AP_CRITTER_ODDS_DYNAMIC);
  CHECK(s.value[PC_AP_SET_FOSSIL_ODDS] == AP_FOSSIL_ODDS_NORMALIZED);
  CHECK(s.value[PC_AP_SET_NEW_ITEM_CHANCE] == 50);
  CHECK(s.value[PC_AP_SET_SHELLSANITY_ITEM_CHANCE] == 13);

  // Out of range slot_data (offline json typo) is clamped
  t_sd.new_item_chance = 0;
  t_sd.shellsanity_item_chance = 500;
  t_sd.critter_odds = 7;
  pc_ap_settings_init(&s, &t_sd);
  CHECK(s.value[PC_AP_SET_NEW_ITEM_CHANCE] == PC_AP_SET_PERCENT_MIN);
  CHECK(s.value[PC_AP_SET_SHELLSANITY_ITEM_CHANCE] == PC_AP_SET_PERCENT_MAX);
  CHECK(s.value[PC_AP_SET_CRITTER_ODDS] == 0);

  // No slot_data yet (zeroed): toggles off, vanilla odds, percents at the minimum
  memset(&t_sd, 0, sizeof(t_sd));
  pc_ap_settings_init(&s, &t_sd);
  CHECK(s.value[PC_AP_SET_NO_FALLING_STALKS] == 0 && s.value[PC_AP_SET_NORMALIZED_TIME_TRAVEL] == 0);
  CHECK(s.value[PC_AP_SET_CRITTER_ODDS] == 0);
  CHECK(s.value[PC_AP_SET_NEW_ITEM_CHANCE] == PC_AP_SET_PERCENT_MIN);
}

// What the facade does: start from slot_data, the file wins, missing keys keep slot_data
static void test_load_save(void) {
  pc_ap_settings s, back;
  ini_t* ini;
  make_sd();

  // First load: no file, slot_data values kept; written out, read back the same
  pc_ap_settings_init(&s, &t_sd);
  pc_ap_settings_load(&s, NULL);
  CHECK(s.value[PC_AP_SET_SHELLSANITY_ITEM_CHANCE] == 13);
  ini = ini_create(NULL);
  pc_ap_settings_save(&s, ini);
  CHECK(pc_ap_state_write("settings_test.ini", ini));
  ini_destroy(ini);
  ini = pc_ap_state_read("settings_test.ini");
  CHECK(ini != NULL);
  memset(&back, 0x55, sizeof(back));
  pc_ap_settings_load(&back, ini);
  ini_destroy(ini);
  CHECK(memcmp(&back, &s, sizeof(s)) == 0);

  // The player changed some; a server with other values doesn't win
  ini = ini_create(NULL);
  pc_ap_ini_set_int(ini, NULL, "no_falling_stalks", 0);
  pc_ap_ini_set_int(ini, NULL, "no_cockroaches", 0); // moved to Settings > Gameplay in 0.5.3: ignored
  pc_ap_ini_set_int(ini, NULL, "fossil_odds", AP_FOSSIL_ODDS_VANILLA);
  pc_ap_ini_set_int(ini, NULL, "new_item_chance", 85);
  pc_ap_ini_set_int(ini, NULL, "critter_odds", 9);       // hand-edited nonsense: clamped
  pc_ap_ini_set_int(ini, NULL, "shellsanity_item_chance", -4);
  pc_ap_settings_init(&s, &t_sd);
  pc_ap_settings_load(&s, ini);
  ini_destroy(ini);
  CHECK(s.value[PC_AP_SET_NO_FALLING_STALKS] == 0);
  CHECK(s.value[PC_AP_SET_FOSSIL_ODDS] == AP_FOSSIL_ODDS_VANILLA);
  CHECK(s.value[PC_AP_SET_NEW_ITEM_CHANCE] == 85);
  CHECK(s.value[PC_AP_SET_CRITTER_ODDS] == 0);
  CHECK(s.value[PC_AP_SET_SHELLSANITY_ITEM_CHANCE] == PC_AP_SET_PERCENT_MIN);
  // a key that left Settings > AP (0.5.3) isn't written back
  ini = ini_create(NULL);
  pc_ap_settings_save(&s, ini);
  CHECK(ini_find_property(ini, INI_GLOBAL_SECTION, "no_cockroaches", 0) == INI_NOT_FOUND);
  CHECK(ini_find_property(ini, INI_GLOBAL_SECTION, "no_falling_stalks", 0) != INI_NOT_FOUND);
  ini_destroy(ini);
  // missing keys (a setting added in a newer client): slot_data's
  CHECK(s.value[PC_AP_SET_COCONUTS_WASH_UP] == 1);
  CHECK(s.value[PC_AP_SET_NORMALIZED_TIME_TRAVEL] == 1);
}

static void test_step(void) {
  // toggles flip both ways
  CHECK(pc_ap_settings_step(PC_AP_SET_NO_WEEDS, 0, 1) == 1);
  CHECK(pc_ap_settings_step(PC_AP_SET_NO_WEEDS, 1, -1) == 0);
  // odds cycle
  CHECK(pc_ap_settings_step(PC_AP_SET_CRITTER_ODDS, 2, 1) == 0);
  CHECK(pc_ap_settings_step(PC_AP_SET_CRITTER_ODDS, 0, -1) == 2);
  CHECK(pc_ap_settings_step(PC_AP_SET_FOSSIL_ODDS, 1, 1) == 2);
  // percents: next multiple of 5, 1 .. 100
  int p = PC_AP_SET_SHELLSANITY_ITEM_CHANCE;
  CHECK(pc_ap_settings_step(p, 13, 1) == 15);
  CHECK(pc_ap_settings_step(p, 13, -1) == 10);
  CHECK(pc_ap_settings_step(p, 15, 1) == 20);
  CHECK(pc_ap_settings_step(p, 15, -1) == 10);
  CHECK(pc_ap_settings_step(p, 5, -1) == 1);
  CHECK(pc_ap_settings_step(p, 1, -1) == 1);
  CHECK(pc_ap_settings_step(p, 1, 1) == 5);
  CHECK(pc_ap_settings_step(p, 100, 1) == 100);
  CHECK(pc_ap_settings_step(p, 98, 1) == 100);
}

// Every key is a slot_data name the client reads (apclient/src/ap_slotdata.cpp)
static void test_keys(void) {
  for (int i = 0; i < PC_AP_SET_NUM; i++) {
    CHECK(pc_ap_settings_key(i) != NULL && pc_ap_settings_key(i)[0] != 0);
  }
  CHECK_STR(pc_ap_settings_key(PC_AP_SET_SHELLSANITY_ITEM_CHANCE), "shellsanity_item_chance");
}

int main(void) {
  test_init();
  test_load_save();
  test_step();
  test_keys();
  TEST_DONE();
}
