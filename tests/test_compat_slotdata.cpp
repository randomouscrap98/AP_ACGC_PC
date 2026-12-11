// Backwards compat: every frozen release's slot_data (tests/compat/<release>/slot_data/*.json) must still
// upgrade + parse to the values that release's client read (compat/<release>/expected/*.txt, key=value). Only the
// keys in the expected file are compared, so struct fields added later don't make old fixtures churn. A failure is
// a bug, or a deliberate change: then edit that one expected file (reference.md "Versions"), or for a field
// the client stopped reading, list it in REMOVED_FIELDS.
// COMPAT_DUMP=<release>: write that release's expected files instead of checking (compat/freeze.sh does this).
// Every run also writes each blob's upgraded json to out/upgraded/<release>/ (cwd = out/): apworld/check_compat.py
// requires the Python upgrade (slot_data_upgrade.py) to give the same json.
#include "test.h"
#include "../../apclient/src/ap_log.cpp"
#include "../../apclient/src/ap_slotdata.cpp"
#include "../../pc/src/pc_ap_slotdata_parse.c" // the fill ap_slotdata_fill wraps

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

static const char* COMPAT_DIR = "../../../../tests/compat"; // tests run with cwd = ignore/out/tests/out

// Fields the client stopped reading on purpose: their lines in old expected files are skipped
static const char* REMOVED_FIELDS[] = {
  // 0.5.3: game settings now (Settings > Gameplay), not slot_data
  "no_cockroaches", "no_fishing_trash", "easier_critter_catch", "hidden_bug_hints", "hidden_item_hints",
  "short_shop_talk",
};

static bool removed_field(const std::string& key) {
  for (const char* k : REMOVED_FIELDS) {
    if (key == k) { return true; }
  }
  return false;
}

typedef std::vector<std::pair<std::string, std::string>> Fields;

static std::string ints(const unsigned char* v, int n) {
  std::string s;
  for (int i = 0; i < n; i++) { s += (i ? "," : "") + std::to_string(v[i]); }
  return s;
}

static std::string ints(const int* v, int n) {
  std::string s;
  for (int i = 0; i < n; i++) { s += (i ? "," : "") + std::to_string(v[i]); }
  return s;
}

static std::string ushorts(const unsigned short* v, int n) {
  std::string s;
  for (int i = 0; i < n; i++) { s += (i ? "," : "") + std::to_string(v[i]); }
  return s;
}

static std::string uchars(const unsigned char* v, int n) {
  std::string s;
  for (int i = 0; i < n; i++) { s += (i ? "," : "") + std::to_string(v[i]); }
  return s;
}

// Indices of the set entries (the npc flag arrays are mostly zero)
static std::string flags(const unsigned char* v, int n) {
  std::string s;
  for (int i = 0; i < n; i++) {
    if (v[i]) { s += (s.empty() ? "" : ",") + std::to_string(i); }
  }
  return s;
}

// One line per ap_slotdata field. A new field gets a new line here (old expected files just don't list it)
static Fields dump(const ap_slotdata* sd) {
  Fields f;
#define D_INT(x) f.push_back({#x, std::to_string(sd->x)})
#define D_STR(x) f.push_back({#x, sd->x})
#define D_INTS(x, n) f.push_back({#x, ints(sd->x, n)})
  D_STR(player_name);
  D_STR(town_name);
  D_INT(house);
  D_INT(gender);
  D_INT(face);
  D_INT(starting_shirt);
  D_INT(town_fruit);
  D_INT(grass_shape);
  D_INT(train_station);
  D_INT(town_day);
  D_INT(letter_paper);
  D_STR(letter_sender);
  D_STR(loan_letter_text);
  f.push_back({"villager_blacklist", flags(sd->villager_blacklist, AP_NPC_NUM)});
  f.push_back({"starting_villagers", flags(sd->starting_villagers, AP_NPC_NUM)});
  f.push_back({"hourly_music", ints(sd->hourly_music, AP_HOUR_NUM)});
  D_INT(skip_intro);
  D_INT(shops_always_open);
  D_INT(global_storage);
  D_INT(no_weeds);
  D_INT(more_favors);
  D_INT(villagers_dont_leave);
  D_INT(villagers_never_sleep);
  D_INT(turnips_never_spoil);
  D_INT(arachnophobia);
  D_INT(no_falling_stalks);
  D_INT(skip_hra_talk);
  D_INT(shop_never_sells_out);
  D_INT(coconuts_wash_up);
  D_INT(normalized_time_travel);
  D_INT(river_bridge);
  D_INT(goal);
  D_INT(loansanity);
  D_INTS(loans, AP_LOAN_NUM);
  D_INTS(loan_checks, AP_LOAN_NUM);
  D_INT(favorsanity);
  D_INT(favors_per_pool);
  D_INT(tools_in_pool);
  D_INT(store_upgrades);
  D_INTS(store_thresholds, AP_STORE_LEVELS);
  D_INT(museumsanity);
  D_INT(bug_checks);
  D_INT(fish_checks);
  D_INT(fossil_checks);
  D_INT(painting_checks);
  D_INT(museum_goal_count);
  D_INT(critter_odds);
  D_INT(bug_availability);
  D_INT(fish_availability);
  D_INT(fossil_availability);
  D_INT(fossil_odds);
  D_INTS(fossil_seasons, AP_FOSSIL_NUM);
  D_INTS(bug_passes, AP_CRITTER_NUM);
  f.push_back({"fish_area_passes", ints(sd->fish_area_passes[0], AP_CRITTER_NUM * AP_FISH_AREA_NUM)});
  D_INTS(fossil_series, AP_FOSSIL_NUM);
  D_INT(timesanity);
  D_INT(starting_month);
  D_INT(starting_time);
  D_INT(start_year);
  D_INT(catalogsanity);
  D_INT(catalog_count);
  f.push_back({"catalog_items", ushorts(sd->catalog_items, sd->catalog_count)});
  f.push_back({"catalog_pool", uchars(sd->catalog_pool, sd->catalog_count)});
  D_INT(new_item_chance);
  D_INT(catalog_sources);
  D_INT(beach_per_month);
  D_INT(shellsanity_item_chance);
  D_INT(catalog_goal_count);
  D_INTS(bell_credits, AP_BELLCREDIT_NUM);
  D_INT(furniture_set_count);
  f.push_back({"furniture_set_items", ushorts(sd->furniture_set_items, sd->furniture_set_count)});
  D_STR(world_version);
  D_INT(valid);
#undef D_INT
#undef D_STR
#undef D_INTS
  return f;
}

// Upgrade + parse like the client's connected handler. Empty on a parse or upgrade failure.
static Fields load(const fs::path& path) {
  std::ifstream in(path, std::ios::binary);
  nlohmann::json j = nlohmann::json::parse(in, nullptr, false);
  if (!j.is_object() || !ap_slotdata_upgrade(j)) { return {}; }
  static ap_slotdata sd; // big (npc and catalog arrays)
  ap_slotdata_init(&sd);
  ap_slotdata_fill(&sd, j);
  return dump(&sd);
}

// Values are single-line (loan_letter_text's line breaks are escaped)
static std::string escape(const std::string& s) {
  std::string out;
  for (char c : s) {
    if (c == '\n') { out += "\\n"; } else if (c == '\\') { out += "\\\\"; } else { out += c; }
  }
  return out;
}

static void write_expected(const fs::path& release) {
  fs::create_directories(release / "expected");
  for (const auto& e : fs::directory_iterator(release / "slot_data")) {
    Fields f = load(e.path());
    CHECK(!f.empty());
    std::ofstream out(release / "expected" / (e.path().stem().string() + ".txt"), std::ios::binary);
    for (const auto& kv : f) { out << kv.first << "=" << escape(kv.second) << "\n"; }
  }
}

// compat/<release>/tables.json (the client's own tables before they moved into slot_data, 0.5.0): every blob of
// that release must parse to exactly these, so those seeds keep their meaning whatever the apworld does later.
// Fish: per fish all areas together = its passes; a one-pass fish has it in every area; a fish with several (the
// killifish) has, in each area it's listed for, the pass the old client routed that area to (river areas: its
// river pass by size, lake/pond: Pond, sea: Sea).
static void check_tables(const fs::path& release) {
  std::ifstream in(release / "tables.json", std::ios::binary);
  if (!in) { return; }
  nlohmann::json t = nlohmann::json::parse(in);
  for (const auto& e : fs::directory_iterator(release / "slot_data")) {
    std::ifstream blob(e.path(), std::ios::binary);
    nlohmann::json j = nlohmann::json::parse(blob);
    CHECK(ap_slotdata_upgrade(j));
    static ap_slotdata sd;
    ap_slotdata_init(&sd);
    ap_slotdata_fill(&sd, j);
    int bad = 0;
    for (int i = 0; i < AP_CRITTER_NUM; i++) {
      int mask = 0, all = 0;
      for (int p : t["fish_passes"][i]) { mask |= 1 << p; }
      bad += sd.bug_passes[i] != t["bug_passes"][i].get<int>();
      for (int a = 0; a < AP_FISH_AREA_NUM; a++) {
        int got = sd.fish_area_passes[i][a];
        all |= got;
        int old = a <= AP_FISH_AREA_RIVER_MOUTH ? t["fish_river_passes"][i].get<int>() : a == AP_FISH_AREA_SEA ? 4 : 3;
        if (t["fish_passes"][i].size() == 1) { bad += got != mask; }
        else if (got) { bad += got != (1 << old); }
      }
      bad += all != mask;
    }
    for (int i = 0; i < AP_FOSSIL_NUM; i++) { bad += sd.fossil_series[i] != t["fossil_series"][i].get<int>(); }
    t_count++;
    if (bad) {
      t_fail++;
      printf("  FAIL %s: %d table entries differ from tables.json\n", e.path().filename().string().c_str(), bad);
    }
  }
}

// The upgraded json of every blob, for check_compat.py's comparison with the Python upgrade
static void write_upgraded(const fs::path& release) {
  fs::path dir = fs::path("upgraded") / release.filename();
  fs::create_directories(dir);
  for (const auto& e : fs::directory_iterator(release / "slot_data")) {
    std::ifstream in(e.path(), std::ios::binary);
    nlohmann::json j = nlohmann::json::parse(in);
    CHECK(ap_slotdata_upgrade(j));
    std::ofstream out(dir / e.path().filename(), std::ios::binary);
    out << j.dump(1) << "\n";
  }
}

static void check_release(const fs::path& release) {
  int blobs = 0;
  write_upgraded(release);
  for (const auto& e : fs::directory_iterator(release / "slot_data")) {
    std::string name = release.filename().string() + "/" + e.path().filename().string();
    std::map<std::string, std::string> got;
    for (const auto& kv : load(e.path())) { got[kv.first] = escape(kv.second); }
    std::ifstream want(release / "expected" / (e.path().stem().string() + ".txt"), std::ios::binary);
    t_count++;
    if (got.empty() || !want) {
      t_fail++;
      printf("  FAIL %s: %s\n", name.c_str(), got.empty() ? "doesn't upgrade/parse" : "no expected file");
      continue;
    }
    int bad = 0;
    std::string line;
    while (std::getline(want, line)) {
      size_t eq = line.find('=');
      std::string key = line.substr(0, eq), value = line.substr(eq + 1);
      if (removed_field(key)) { continue; }
      auto it = got.find(key);
      if (it == got.end() || it->second != value) {
        if (bad++ < 5) {
          printf("  FAIL %s: %s = \"%s\", want \"%s\"\n", name.c_str(), key.c_str(),
                 it == got.end() ? "(no such field)" : it->second.c_str(), value.c_str());
        }
      }
    }
    if (bad) { t_fail++; }
    blobs++;
  }
  printf("  %s: %d slot_data blobs\n", release.filename().string().c_str(), blobs);
}

int main(void) {
  const char* dump_release = getenv("COMPAT_DUMP");
  if (dump_release != NULL && dump_release[0]) {
    write_expected(fs::path(COMPAT_DIR) / dump_release);
    TEST_DONE();
  }
  int releases = 0;
  for (const auto& e : fs::directory_iterator(COMPAT_DIR)) {
    if (fs::exists(e.path() / "slot_data")) {
      check_release(e.path());
      check_tables(e.path());
      releases++;
    }
  }
  CHECK(releases > 0);
  // A seed from a newer client is refused, an old one without the key is version 1
  nlohmann::json newer = {{"slot_data_version", AP_SLOTDATA_VERSION + 1}};
  CHECK(!ap_slotdata_upgrade(newer));
  nlohmann::json old = nlohmann::json::object();
  CHECK(ap_slotdata_upgrade(old));
  TEST_DONE();
}
