// slot_data range checks (ap_slotdata_fill): out of range / wrong type = the key's default, in range = as given.
// The frozen-release values are covered by test_compat_slotdata.
// Upgrade steps: the shared cases in slot_data_upgrade_cases.json (check_compat.py runs them on the Python side).
#include "test.h"
#include "../../apclient/src/ap_log.cpp"
#include "../../apclient/src/ap_slotdata.cpp"
#include "../../pc/src/pc_ap_slotdata_parse.c" // the fill ap_slotdata_fill wraps

#include <fstream>

static ap_slotdata fill(const char* json) {
  ap_slotdata sd;
  memset(&sd, 0, sizeof(sd));
  ap_slotdata_fill(&sd, nlohmann::json::parse(json));
  return sd;
}

static void check_upgrade_cases(void) {
  std::ifstream in("../../../../tests/slot_data_upgrade_cases.json", std::ios::binary); // cwd = ignore/out/tests/out
  nlohmann::json cases = nlohmann::json::parse(in, nullptr, false);
  CHECK(cases.is_object() && cases["cases"].size() > 0);
  if (!cases.is_object()) { return; }
  for (const auto& c : cases["cases"]) {
    nlohmann::json sd = c["in"];
    int ok = ap_slotdata_apply_upgrades(sd, c["steps"], c["current"].get<int>());
    nlohmann::json got = ok ? sd : nlohmann::json(nullptr);
    t_count++;
    if (got != c["out"]) {
      t_fail++;
      printf("  FAIL upgrade case \"%s\": got %s, want %s\n", c["name"].get<std::string>().c_str(),
             got.dump().c_str(), c["out"].dump().c_str());
    }
  }
  // The real steps: a 0.5.0 seed (version 1) gets 0.5.1's keys
  nlohmann::json old = nlohmann::json::object();
  CHECK(ap_slotdata_upgrade(old));
  CHECK(old.value("fruit_filler", -1) == 0 && old.value("extra_bells", -1) == 6);
  CHECK(old.value("slot_data_version", 0) == AP_SLOTDATA_VERSION);
}

int main(void) {
  check_upgrade_cases();
  // Missing keys: defaults
  ap_slotdata sd = fill("{}");
  CHECK(sd.skip_intro == 2);
  CHECK(sd.train_station == -1);
  CHECK(sd.starting_shirt == 16);
  CHECK(sd.no_weeds == 1);
  CHECK(sd.critter_odds == AP_CRITTER_ODDS_DYNAMIC);
  CHECK(sd.start_year == 2001);
  CHECK(sd.shellsanity_item_chance == 20);
  CHECK(sd.tree_per_fruit == 0);
  // Shuffle Hourly Music: missing / empty = all 0 (the game's themes)
  for (int h = 0; h < AP_HOUR_NUM; h++) CHECK(sd.hourly_music[h] == 0);
  {
    // 24 numbers as a json list, the first one replaced by `first`
    auto list = [](int first) {
      std::string l = "{\"hourly_music\": [" + std::to_string(first);
      for (int h = 1; h < AP_HOUR_NUM; h++) l += "," + std::to_string(AP_HOUR_NUM - h);
      return l + "]}";
    };
    // Reversed 24..1: kept as given
    ap_slotdata m = fill(list(AP_HOUR_NUM).c_str());
    for (int h = 0; h < AP_HOUR_NUM; h++) CHECK(m.hourly_music[h] == AP_HOUR_NUM - h);
    // Not a permutation: all 0. 23 twice, 0 and 25 out of range, too short, not a list
    std::string bad[] = { list(23), list(0), list(25), "{\"hourly_music\": [1, 2, 3]}", "{\"hourly_music\": \"x\"}" };
    for (const std::string& j : bad) {
      ap_slotdata z = fill(j.c_str());
      for (int h = 0; h < AP_HOUR_NUM; h++) CHECK(z.hourly_music[h] == 0);
    }
  }
  // Treesanity off: no checks, whatever the count
  CHECK(fill("{\"tree_checks_per_fruit\": 5}").tree_per_fruit == 0);

  // In range: as given (edges)
  sd = fill("{\"house\": 3, \"gender\": 1, \"face\": 7, \"train_station\": 14, \"town_day\": 31, \"letter_paper\": 63,"
            " \"nook_store_upgrades\": 3, \"fish_checks\": 3, \"starting_month\": 11, \"start_year\": 2100,"
            " \"favorsanity\": 1, \"favor_pools\": 4, \"favors_per_pool\": 2,"
            " \"shellsanity\": 1, \"beach_checks_per_month\": 20, \"catalog_goal_count\": 575,"
            " \"treesanity\": 1, \"tree_checks_per_fruit\": 20}");
  CHECK(sd.house == 3);
  CHECK(sd.gender == 1);
  CHECK(sd.face == 7);
  CHECK(sd.train_station == 14);
  CHECK(sd.town_day == 31);
  CHECK(sd.letter_paper == 63);
  CHECK(sd.store_upgrades == AP_STORE_CATALOG);
  CHECK(sd.fish_checks == (AP_MUSEUM_FIND | AP_MUSEUM_DONATE));
  CHECK(sd.starting_month == 11);
  CHECK(sd.start_year == 2100);
  CHECK(sd.favorsanity == 8);
  CHECK(sd.beach_per_month == 20);
  CHECK(sd.tree_per_fruit == 20);
  CHECK(sd.catalog_goal_count == AP_CATALOG_MAX);

  // Out of range: default, not wrapped (house 5 was 1 with % 4) or negative (gender -1 stayed -1)
  sd = fill("{\"house\": 5, \"gender\": -1, \"starting_shirt\": 17, \"train_station\": 15, \"town_day\": -3,"
            " \"no_weeds\": 2, \"critter_odds\": 3, \"start_year\": 1999, \"new_item_chance\": 101,"
            " \"favorsanity\": 1, \"favor_pools\": -2, \"favors_per_pool\": 3,"
            " \"shellsanity\": 1, \"beach_checks_per_month\": 21, \"shellsanity_item_chance\": -1,"
            " \"museum_goal_count\": -5, \"catalog_goal_count\": 576,"
            " \"treesanity\": 1, \"tree_checks_per_fruit\": 21}");
  CHECK(sd.house == 0);
  CHECK(sd.gender == 0);
  CHECK(sd.starting_shirt == 16);
  CHECK(sd.train_station == -1);
  CHECK(sd.town_day == 0);
  CHECK(sd.no_weeds == 1);
  CHECK(sd.critter_odds == AP_CRITTER_ODDS_DYNAMIC);
  CHECK(sd.start_year == 2001);
  CHECK(sd.new_item_chance == 0);
  CHECK(sd.favorsanity == 0);
  CHECK(sd.beach_per_month == 0);
  CHECK(sd.tree_per_fruit == 0);
  CHECK(sd.shellsanity_item_chance == 20);
  CHECK(sd.museum_goal_count == 0);
  CHECK(sd.catalog_goal_count == 0);

  // Wrong types: default instead of a parse exception; true/false are 1/0
  sd = fill("{\"house\": \"2\", \"face\": 1.5, \"no_weeds\": false, \"timesanity\": true, \"town_day\": 9999999999}");
  CHECK(sd.house == 0);
  CHECK(sd.face == 0);
  CHECK(sd.no_weeds == 0);
  CHECK(sd.timesanity == 1);
  CHECK(sd.town_day == 0);
  // Pass tables: missing = nothing needed (-1 / mask 0)
  sd = fill("{}");
  CHECK(sd.bug_passes[0] == -1 && sd.bug_passes[AP_CRITTER_NUM - 1] == -1);
  CHECK(sd.fish_area_passes[0][AP_FISH_AREA_RIVER] == 0 && sd.fossil_series[0] == -1);
  // Given: as is (fish lists -> bit masks); short lists and bad entries = nothing needed for those
  sd = fill("{\"bug_passes\": [4, 0, 5, -1, \"x\"], \"fossil_series\": [7, 8, 0],"
            // pass 0: fish 1 everywhere, fish 2 river only; pass 3: fish 2 pond; bad entries; pass 5 doesn't exist
            " \"fish_passes\": [[[1, \"\"], [2, \"river\"], [40, \"\"], [3, \"moon\"], [4], 5], [], 7,"
            " [[2, \"pond\"]], [], [[6, \"\"]]]}");
  CHECK(sd.bug_passes[0] == 4 && sd.bug_passes[1] == 0);
  CHECK(sd.bug_passes[2] == -1 && sd.bug_passes[3] == -1 && sd.bug_passes[4] == -1 && sd.bug_passes[5] == -1);
  CHECK(sd.fish_area_passes[1][AP_FISH_AREA_RIVER] == 0x01 && sd.fish_area_passes[1][AP_FISH_AREA_SEA] == 0x01);
  CHECK(sd.fish_area_passes[2][AP_FISH_AREA_RIVER] == 0x01 && sd.fish_area_passes[2][AP_FISH_AREA_POND] == 0x08);
  CHECK(sd.fish_area_passes[2][AP_FISH_AREA_LAKE] == 0 && sd.fish_area_passes[2][AP_FISH_AREA_WATERFALL] == 0);
  CHECK(sd.fish_area_passes[3][AP_FISH_AREA_RIVER] == 0 && sd.fish_area_passes[4][AP_FISH_AREA_RIVER] == 0);
  CHECK(sd.fish_area_passes[6][AP_FISH_AREA_RIVER] == 0); // pass 5 past AP_FISH_PASS_NUM
  CHECK(sd.fossil_series[0] == 7 && sd.fossil_series[1] == -1 && sd.fossil_series[2] == 0);
  CHECK(sd.fossil_series[AP_FOSSIL_NUM - 1] == -1);
  TEST_DONE();
}
