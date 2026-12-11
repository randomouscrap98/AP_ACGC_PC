// The shared C slot_data parser (pc/src/pc_ap_slotdata_parse.c) through both client paths:
//  - Python: what gc_client.py sends to the GC game (slot_data_upgrade.upgrade + json.dumps), written to out/sd_py/
//    by gc/slot_data_py.py before this test (run.sh);
//  - C++: what the DLL's ap_slotdata_fill hands over (ap_slotdata_upgrade + nlohmann dump()).
// Over every slot_data fixture (compat/*/slot_data, gc/slotdata_cases, apclient/offline_example.json) the two
// upgrades must give the same JSON and the two texts the same struct bytes through the C parser. Then the traps
// (escapes, duplicate keys, bad types, ranges) as assertions on the field values, and the 0 returns.
#include "test.h"
#include "../../apclient/src/ap_log.cpp"
#include "../../apclient/src/ap_slotdata.cpp"
#include "../../pc/src/pc_ap_slotdata_parse.c"

#include <cstddef>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace fs = std::filesystem;

static int g_sent = 0;     // fixtures the Python client sends (and whose structs were compared)
static int g_refused = 0;  // fixtures it refuses (slot_data newer than the client)

static std::string read_file(const fs::path& p) {
  std::ifstream in(p, std::ios::binary);
  return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

// ap_slotdata fields in struct order, for naming the first differing byte
struct Field { const char * name; size_t offset; };
#define F(n) { #n, offsetof(ap_slotdata, n) }
static const Field FIELDS[] = {
    F(player_name), F(town_name), F(house), F(gender), F(face), F(starting_shirt), F(town_fruit), F(grass_shape),
    F(train_station), F(town_day), F(letter_paper), F(letter_sender), F(loan_letter_text), F(villager_blacklist),
    F(starting_villagers), F(hourly_music), F(skip_intro), F(shops_always_open), F(global_storage), F(no_weeds),
    F(more_favors), F(villagers_dont_leave), F(villagers_never_sleep), F(turnips_never_spoil), F(arachnophobia),
    F(no_falling_stalks), F(skip_hra_talk), F(shop_never_sells_out), F(coconuts_wash_up), F(normalized_time_travel), F(river_bridge),
    F(goal), F(loansanity), F(loans), F(loan_checks), F(favorsanity), F(favors_per_pool), F(tools_in_pool), F(store_upgrades),
    F(store_thresholds), F(museumsanity), F(bug_checks), F(fish_checks), F(fossil_checks), F(painting_checks),
    F(museum_goal_count), F(critter_odds), F(bug_availability), F(fish_availability), F(fossil_availability),
    F(fossil_odds), F(fossil_seasons), F(bug_passes), F(fish_area_passes), F(fossil_series), F(timesanity),
    F(starting_month), F(starting_time), F(start_year), F(catalogsanity), F(catalog_count), F(catalog_items),
    F(catalog_pool), F(new_item_chance), F(catalog_sources), F(beach_per_month), F(shellsanity_item_chance),
    F(tree_per_fruit), F(catalog_goal_count), F(bell_credits), F(furniture_set_count), F(furniture_set_items),
    F(world_version), F(valid),
};

// Prints where two structs differ: the first byte, its field, that field's bytes from both
static void report_struct(const std::string& name, const ap_slotdata& a, const ap_slotdata& b) {
  const unsigned char* pa = (const unsigned char*)&a;
  const unsigned char* pb = (const unsigned char*)&b;
  size_t first = sizeof(ap_slotdata), diffs = 0, i;
  const Field* field = &FIELDS[0];
  for (i = 0; i < sizeof(ap_slotdata); i++) {
    if (pa[i] != pb[i]) {
      if (first == sizeof(ap_slotdata)) { first = i; }
      diffs++;
    }
  }
  for (const Field& f : FIELDS) {
    if (f.offset <= first) { field = &f; }
  }
  printf("  FAIL %s: %u bytes differ, from byte %u (%s):", name.c_str(), (unsigned)diffs, (unsigned)first,
      field->name);
  for (i = first; i < first + 8 && i < sizeof(ap_slotdata); i++) { printf(" %02x/%02x", pa[i], pb[i]); }
  printf("\n");
  t_fail++;
  t_count++;
}

// The first key the two upgrades disagree on (the stop condition: report the file + key, fix neither side)
static void report_json(const std::string& name, const nlohmann::json& py, const nlohmann::json& cpp) {
  std::string where = "(not a JSON object)";
  if (py.is_object() && cpp.is_object()) {
    for (const auto& kv : cpp.items()) {
      if (!py.contains(kv.key()) || py[kv.key()] != kv.value()) { where = kv.key(); break; }
    }
    for (const auto& kv : py.items()) {
      if (!cpp.contains(kv.key())) { where = kv.key(); break; }
    }
  }
  printf("  FAIL %s: the Python and C++ upgrades give different json, first differing key %s\n"
      "    python: %s\n    c++:    %s\n", name.c_str(), where.c_str(), py.dump().c_str(), cpp.dump().c_str());
  t_fail++;
  t_count++;
}

// Where the raw fixture is (cwd = ignore/out/tests/out) and where the Python half wrote it
static fs::path raw_path(const std::string& name) {
  if (name == "offline_example.json") { return "../../../../apclient/offline_example.json"; }
  return fs::path("../../../../tests") / name;
}

// One fixture: the Python text (sd_py/<name>) against the C++ path (raw file + ap_slotdata_upgrade + dump)
static void compare_fixture(const std::string& name, bool py_refused) {
  nlohmann::json raw = nlohmann::json::parse(read_file(raw_path(name)), nullptr, false);
  t_count++;
  if (raw.is_discarded() || !raw.is_object()) {
    printf("  FAIL %s: the raw fixture isn't a JSON object\n", name.c_str());
    t_fail++;
    return;
  }
  nlohmann::json cpp = raw;
  if (!ap_slotdata_upgrade(cpp)) {
    if (py_refused) {
      g_refused++;
      return;
    }
    printf("  FAIL %s: the C++ upgrade refuses it, the Python client sends it\n", name.c_str());
    t_fail++;
    return;
  }
  if (py_refused) {
    printf("  FAIL %s: the Python client refuses it, the C++ upgrade accepts it\n", name.c_str());
    t_fail++;
    return;
  }
  std::string py_text = read_file(fs::path("sd_py") / name);
  if (py_text.empty()) {
    printf("  FAIL %s: no sd_py/%s (run gc/slot_data_py.py first)\n", name.c_str(), name.c_str());
    t_fail++;
    return;
  }
  for (unsigned char c : py_text) {
    if (c >= 0x80) { // ensure_ascii: the game's parser only needs \uXXXX
      printf("  FAIL %s: the Python text isn't ASCII\n", name.c_str());
      t_fail++;
      return;
    }
  }
  nlohmann::json py = nlohmann::json::parse(py_text, nullptr, false);
  if (py.is_discarded()) {
    printf("  FAIL %s: the Python text isn't JSON\n", name.c_str());
    t_fail++;
    return;
  }
  if (py != cpp) { report_json(name, py, cpp); }
  ap_slotdata py_sd;
  ap_slotdata cpp_sd;
  memset(&py_sd, 0, sizeof(py_sd));
  memset(&cpp_sd, 0, sizeof(cpp_sd));
  int ok_py = pc_ap_slotdata_parse(py_text.data(), (int)py_text.size(), &py_sd);
  std::string cpp_text = cpp.dump();
  int ok_cpp = pc_ap_slotdata_parse(cpp_text.data(), (int)cpp_text.size(), &cpp_sd);
  t_count++;
  if (ok_py != 1 || ok_cpp != 1) {
    printf("  FAIL %s: the C parser refused one of them (python %d, c++ %d)\n", name.c_str(), ok_py, ok_cpp);
    t_fail++;
    return;
  }
  if (memcmp(&py_sd, &cpp_sd, sizeof(py_sd)) != 0) {
    report_struct(name, py_sd, cpp_sd);
    return;
  }
  g_sent++;
}

// Every fixture the Python half listed, in the same order
static void fixtures(void) {
  std::ifstream in("sd_py/manifest.txt");
  t_count++;
  if (!in) {
    printf("  FAIL no sd_py/manifest.txt: run.sh must run gc/slot_data_py.py before this test\n");
    t_fail++;
    return;
  }
  std::string name, status;
  while (in >> name >> status) {
    if (status == "sent" || status == "refused") {
      compare_fixture(name, status == "refused");
    } else {
      printf("  FAIL sd_py/manifest.txt: unknown status %s for %s\n", status.c_str(), name.c_str());
      t_fail++;
      t_count++;
    }
  }
}

static ap_slotdata fill(const char* json) {
  ap_slotdata sd;
  memset(&sd, 0, sizeof(sd));
  int ok = pc_ap_slotdata_parse(json, (int)strlen(json), &sd);
  CHECK(ok == 1);
  return sd;
}

static ap_slotdata fill_file(const char* path) {
  std::string text = read_file(path);
  ap_slotdata sd;
  memset(&sd, 0, sizeof(sd));
  int ok = pc_ap_slotdata_parse(text.data(), (int)text.size(), &sd);
  CHECK(ok == 1);
  return sd;
}

// Escapes, duplicate keys, wrong types and ranges: the field values the fill must end up with
static void trap_cases(void) {
  // nlohmann's escapes: \uXXXX, a surrogate pair -> 4-byte UTF-8, plus tab, quote and backslash
  {
    ap_slotdata sd = fill("{\"slot_data_version\": 6, \"player_name\": \"a\\u00dcb\\ud83d\\ude00c\", "
        "\"town_name\": \"x\\t\\\"y\\\\z\"}");
    CHECK_STR(sd.player_name, "a\xc3\x9c" "b\xf0\x9f\x98\x80"); // 8 of char[9]'s 9 bytes: "c" is cut
    CHECK_STR(sd.town_name, "x\t\"y\\z");
  }
  // \b \f \n \r and a 2-byte character
  {
    ap_slotdata sd = fill("{\"slot_data_version\": 6, \"letter_sender\": \"\\u20ac\\u20ac\", "
        "\"loan_letter_text\": \"a\\nb\\rc\\fd\\be\"}");
    CHECK_STR(sd.letter_sender, "\xe2\x82\xac\xe2\x82\xac");
    CHECK_STR(sd.loan_letter_text, "a\nb\rc\fd\be");
  }
  // snprintf truncation at size - 1 bytes, inside a multi-byte character
  {
    ap_slotdata sd = fill("{\"slot_data_version\": 6, \"world_version\": \"0123456789abcdef\\u00e4\"}");
    CHECK_STR(sd.world_version, "0123456789abcde");
  }
  // river_bridge: missing / not a number = 0 (vanilla Tortimer), 1 = the item gates him. trap_counts (Resetti's
  // Instant text gate): missing = 0s, negatives clamped to 0
  {
    CHECK(fill("{\"slot_data_version\": 8}").river_bridge == 0);
    CHECK(fill("{\"slot_data_version\": 8, \"river_bridge\": 1}").river_bridge == 1);
    CHECK(fill("{\"slot_data_version\": 8, \"river_bridge\": \"yes\"}").river_bridge == 0);
    CHECK(fill("{\"slot_data_version\": 8}").trap_counts[2] == 0);
    ap_slotdata sd = fill("{\"slot_data_version\": 8, \"trap_counts\": [0, 0, 3, -1, 0, 0, 0]}");
    CHECK(sd.trap_counts[2] == 3);
    CHECK(sd.trap_counts[3] == 0);
  }
  // Duplicate key: the last one wins (nlohmann's object, and jsmn finds it the same way)
  {
    ap_slotdata sd = fill("{\"slot_data_version\": 6, \"no_weeds\": 0, \"more_favors\": 1, \"no_weeds\": 1}");
    CHECK(sd.no_weeds == 1);
    CHECK(sd.more_favors == 1);
  }
  // The one-pass key index: an escaped spelling is the same key (the index decodes the key first, like the old
  // per-key scan did), for a scalar and for an array
  {
    ap_slotdata sd = fill("{\"slot_data_version\": 6, \"\\u0074\\u006f\\u0077\\u006e\\u005f\\u006e\\u0061\\u006d\\u0065\": "
        "\"esc\", \"\\u006c\\u006f\\u0061\\u006e\\u0073\": [1, 2, 3, 4, 5]}");
    CHECK_STR(sd.town_name, "esc");
    CHECK(sd.loans[0] == 1 && sd.loans[4] == 5);
  }
  // ... and two spellings are still one key: the last one in the text wins, whichever way it is written
  {
    ap_slotdata sd = fill("{\"slot_data_version\": 6, \"no_weeds\": 0, "
        "\"\\u006e\\u006f\\u005f\\u0077\\u0065\\u0065\\u0064\\u0073\": 1}");
    CHECK(sd.no_weeds == 1);
    sd = fill("{\"slot_data_version\": 6, \"\\u006e\\u006f\\u005f\\u0077\\u0065\\u0065\\u0064\\u0073\": 1, "
        "\"no_weeds\": 0}");
    CHECK(sd.no_weeds == 0);
  }
  // The last duplicate wins even when its value is unusable: a string / an out-of-range number gives the default
  {
    ap_slotdata sd = fill("{\"slot_data_version\": 6, \"face\": 3, \"face\": \"x\", \"house\": 3, \"house\": 9}");
    CHECK(sd.face == 0);  // "x" is not a number: the default (not the first 3)
    CHECK(sd.house == 0); // 9 is out of 0..3: the default (not the first 3)
    sd = fill("{\"slot_data_version\": 6, \"face\": \"x\", \"face\": 3}");
    CHECK(sd.face == 3);
  }
  // Near misses are not the key: case and whitespace count (the index matches the name byte for byte)
  {
    ap_slotdata sd = fill("{\"slot_data_version\": 6, \"No_Weeds\": 0, \"no_weeds \": 0, \"no_weed\": 0, "
        "\"\\u006e\\u006f\\u005f\\u0077\\u0065\\u0065\\u0064\\u0073\\u0020\": 0}");
    CHECK(sd.no_weeds == 1);
  }
  // A float inside hourly_music is not a song: the whole table stays 0 (the game's own themes)
  {
    ap_slotdata sd = fill("{\"slot_data_version\": 6, \"hourly_music\": [1, 2, 3.5, 4, 5, 6, 7, 8, 9, 10, 11, 12, "
        "13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24]}");
    for (int h = 0; h < AP_HOUR_NUM; h++) { CHECK(sd.hourly_music[h] == 0); }
  }
  // goal as a string: not an array -> the Statue default; an int array is read; start_year past the game's range
  {
    ap_slotdata sd = fill("{\"slot_data_version\": 6, \"loans\": [1, 2, 3, 4, 5], \"goal\": \"Statue\", "
        "\"start_year\": 2101}");
    CHECK(sd.goal == AP_GOAL_STATUE);
    CHECK(sd.loans[0] == 1 && sd.loans[4] == 5);
    CHECK(sd.start_year == 2001);
  }
  // fish_passes: "" = every area, a known area, an unknown area and an out-of-range fish are ignored
  {
    ap_slotdata sd = fill("{\"slot_data_version\": 6, \"fish_passes\": [[[0, \"\"], [39, \"pond\"], [40, \"sea\"], "
        "[1, \"nope\"]]]}");
    for (int a = 0; a < AP_FISH_AREA_NUM; a++) { CHECK(sd.fish_area_passes[0][a] == 1); }
    CHECK(sd.fish_area_passes[39][AP_FISH_AREA_POND] == 1);
    CHECK(sd.fish_area_passes[39][AP_FISH_AREA_RIVER] == 0);
    CHECK(sd.fish_area_passes[1][AP_FISH_AREA_SEA] == 0);
    CHECK(sd.fish_area_passes[2][AP_FISH_AREA_SEA] == 0);
  }
  // The GC client's bad_values.json: every range / type trap in one fixture (the old test compared these to the
  // C++ fill; now they are asserted)
  {
    ap_slotdata sd = fill_file("../../../../tests/gc/slotdata_cases/bad_values.json");
    CHECK(sd.skip_intro == 2);        // 7, out of 0..2
    CHECK(sd.gender == 1);            // true
    CHECK(sd.face == 0);              // "3"
    CHECK(sd.train_station == -1);    // valid
    CHECK(sd.town_day == 0);          // 32, out of 0..31
    CHECK(sd.loans[0] == 1 && sd.loans[1] == 45000 && sd.loans[2] == -1294967296 && sd.loans[3] == -5 &&
        sd.loans[4] == 80000);        // 3000000000 truncated to get<int>(); "x" keeps the default, missing = default
    CHECK(sd.loan_checks[0] == 1 && sd.loan_checks[1] == 2 && sd.loan_checks[2] == 0); // short list
    CHECK(sd.favorsanity == 0);       // favor_pools 101 -> 0, favors_per_pool 5
    CHECK(sd.favors_per_pool == 5);
    CHECK(sd.store_upgrades == AP_STORE_VANILLA); // 9, out of range
    CHECK(sd.museum_goal_count == 0); // -1
    CHECK(sd.fossil_seasons[0] == 3 && sd.fossil_seasons[1] == 2 && sd.fossil_seasons[2] == 1 &&
        sd.fossil_seasons[3] == 0 && sd.fossil_seasons[4] == 2); // & 3, the rest are the defaults
    CHECK(sd.bug_passes[0] == 0 && sd.bug_passes[1] == 4 && sd.bug_passes[2] == -1 && sd.bug_passes[3] == -1 &&
        sd.bug_passes[4] == -1 && sd.bug_passes[5] == 2 && sd.bug_passes[6] == -1); // 5 and up are pass-max 4
    CHECK(sd.fossil_series[0] == 7 && sd.fossil_series[1] == -1); // 8 = AP_FOSSIL_SERIES_NUM
    CHECK(sd.fish_area_passes[0][AP_FISH_AREA_RIVER] == 1);
    CHECK(sd.fish_area_passes[1][AP_FISH_AREA_SEA] == 1); // "" = every area
    CHECK(sd.fish_area_passes[5][AP_FISH_AREA_POND] == 4); // pass 2
    CHECK(sd.fish_area_passes[39][AP_FISH_AREA_LAKE] == 4);
    CHECK(sd.fish_area_passes[2][AP_FISH_AREA_SEA] == 0); // "ocean" is not an area
    CHECK(sd.villager_blacklist[0] == 1 && sd.villager_blacklist[235] == 1); // 236 = AP_NPC_NUM, -1, "x"
    CHECK(sd.catalog_count == 4);
    CHECK(sd.catalog_items[0] == 1 && sd.catalog_items[1] == 2 && sd.catalog_items[2] == 65535 &&
        sd.catalog_items[3] == 300);
    CHECK(sd.catalog_pool[0] == 0 && sd.catalog_pool[3] == 2);
    CHECK(sd.catalog_sources == (AP_CATALOG_SOURCE_FAVORS | AP_CATALOG_SOURCE_WISP)); // "Nope", 3 ignored
    CHECK(sd.furniture_set_count == 2 && sd.furniture_set_items[0] == 10 && sd.furniture_set_items[1] == 11);
    CHECK(sd.beach_per_month == 0); // 21 is past 20: the key's default (not clamped)
    CHECK(sd.tree_per_fruit == 20);
    CHECK(sd.bell_credits[0] == 500 && sd.bell_credits[1] == 0 && sd.bell_credits[2] == 0); // "9" is not a number
    CHECK(sd.goal == (AP_GOAL_STATUE | AP_GOAL_FROGGY | AP_GOAL_CHESS_SET)); // "Unknown" and 4 ignored
    CHECK(sd.start_year == 2100);
    CHECK(sd.timesanity == 0);        // false
    CHECK_STR(sd.world_version, "");  // missing
  }
}

// Input the parser can't use: 0, out untouched (so a caller can keep its own defaults)
static void zero_cases(void) {
  ap_slotdata sd;
  const char* not_object = "[1, 2]";
  const char* junk = "{\"a\": 1";
  const char* empty = "";
  memset(&sd, 0xAB, sizeof(sd));
  CHECK(pc_ap_slotdata_parse(not_object, (int)strlen(not_object), &sd) == 0);
  CHECK(pc_ap_slotdata_parse(junk, (int)strlen(junk), &sd) == 0);
  CHECK(pc_ap_slotdata_parse(empty, (int)strlen(empty), &sd) == 0);
  // more tokens than PC_AP_SD_MAX_TOKENS (a static array, so the limit is the buffer)
  std::string big = "{\"fossil_seasons\": [";
  for (int i = 0; i <= PC_AP_SD_MAX_TOKENS; i++) { big += i ? ", 0" : "0"; }
  big += "]}";
  CHECK(pc_ap_slotdata_parse(big.data(), (int)big.size(), &sd) == 0);
  CHECK(((unsigned char*)&sd)[0] == 0xAB);
}

// The key table behind the one-pass index: each entry matches its own name, and a document with all of them gets
// every one of them indexed (a duplicated table entry or a mis-typed length shows up here)
static void index_cases(void) {
  for (int i = 0; i < SD_TOP_KEY_NUM; i++) {
    CHECK(sd_top_key_index(sd_top_keys[i].name, sd_top_keys[i].len) == i);
    CHECK((int)strlen(sd_top_keys[i].name) == sd_top_keys[i].len);
    for (int j = 0; j < i; j++) {
      t_count++;
      if (sd_top_keys[j].len == sd_top_keys[i].len &&
          memcmp(sd_top_keys[j].name, sd_top_keys[i].name, (size_t)sd_top_keys[i].len) == 0) {
        printf("  FAIL sd_top_keys[%d] %s is also entry %d\n", i, sd_top_keys[i].name, j);
        t_fail++;
      }
    }
  }
  std::string doc = "{";
  for (int i = 0; i < SD_TOP_KEY_NUM; i++) {
    if (i) { doc += ", "; }
    doc += "\"" + std::string(sd_top_keys[i].name) + "\": 0";
  }
  doc += "}";
  ap_slotdata sd;
  memset(&sd, 0, sizeof(sd));
  CHECK(pc_ap_slotdata_parse(doc.data(), (int)doc.size(), &sd) == 1);
  for (int i = 0; i < SD_TOP_KEY_NUM; i++) {
    t_count++;
    if (sd_top_value[i] < 1) {
      printf("  FAIL sd_top_keys[%d] %s was not indexed\n", i, sd_top_keys[i].name);
      t_fail++;
    }
  }
}

int main(void) {
  fixtures();
  trap_cases();
  index_cases();
  zero_cases();
  printf("  %d fixture(s) sent by the Python client: same json and same bytes as the C++ path; %d refused "
      "(newer slot_data)\n", g_sent, g_refused);
  TEST_DONE();
}
