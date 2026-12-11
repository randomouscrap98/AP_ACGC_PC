// pc/src/pc_ap_weather.c: the date roll (same town + date = same roll, 0-9, about even, towns
// differ), the rain day and weather names.
#include "test.h"
#include "../../pc/src/pc_ap_weather.c"

static void test_roll_same_date_same_roll(void) {
  CHECK(pc_ap_weather_roll(1234, 2026, 7, 4) == pc_ap_weather_roll(1234, 2026, 7, 4));
}

static void test_roll_range_and_spread(void) {
  int counts[10] = { 0 };
  int bad = 0;
  for(int year = 2026; year < 2036; year++) {
    for(int month = 1; month <= 12; month++) {
      for(int day = 1; day <= 28; day++) {
        int r = pc_ap_weather_roll(4321, year, month, day);
        if(r < 0 || r > 9) {
          bad++;
        } else {
          counts[r]++;
        }
      }
    }
  }
  CHECK(bad == 0);
  // 3360 rolls, 336 per value if even: allow +-25%
  for(int i = 0; i < 10; i++) {
    CHECK(counts[i] > 252 && counts[i] < 420);
  }
}

static void test_roll_towns_differ(void) {
  int same = 0;
  for(int day = 1; day <= 28; day++) {
    same += pc_ap_weather_roll(1, 2026, 6, day) == pc_ap_weather_roll(2, 2026, 6, day);
  }
  CHECK(same < 10); // about 3 by chance
}

static void test_rain_day(void) {
  CHECK(!pc_ap_weather_rain_day(1, 13));
  CHECK(pc_ap_weather_rain_day(2, 13));
  CHECK(pc_ap_weather_rain_day(11, 13));
  CHECK(!pc_ap_weather_rain_day(12, 13));
  CHECK(!pc_ap_weather_rain_day(6, 12));
  CHECK(!pc_ap_weather_rain_day(6, 14));
}

static void test_names(void) {
  CHECK_STR(pc_ap_weather_name(mEnv_WEATHER_CLEAR, mEnv_WEATHER_INTENSITY_LIGHT), "Clear");
  CHECK_STR(pc_ap_weather_name(mEnv_WEATHER_RAIN, mEnv_WEATHER_INTENSITY_LIGHT), "Rain");
  CHECK_STR(pc_ap_weather_name(mEnv_WEATHER_RAIN, mEnv_WEATHER_INTENSITY_HEAVY), "Thunderstorm");
  CHECK_STR(pc_ap_weather_name(mEnv_WEATHER_SNOW, mEnv_WEATHER_INTENSITY_LIGHT), "Snow");
  CHECK_STR(pc_ap_weather_name(mEnv_WEATHER_SNOW, mEnv_WEATHER_INTENSITY_HEAVY), "Blizzard");
  CHECK_STR(pc_ap_weather_name(mEnv_WEATHER_SAKURA, mEnv_WEATHER_INTENSITY_HEAVY), "Cherry blossoms");
}

int main(void) {
  test_roll_same_date_same_roll();
  test_roll_range_and_spread();
  test_roll_towns_differ();
  test_rain_day();
  test_names();
  TEST_DONE();
}
