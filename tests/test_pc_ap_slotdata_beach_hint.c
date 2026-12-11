// pc/src/pc_ap_slotdata_parse.c: the beach_hint_count / beach_hint_letter keys and their old-seed defaults.
// To wire into tests: copy this file there (it includes test.h) and run run.sh test_pc_ap_slotdata_beach_hint.
#include "test.h"
#define PC_AP_SD_NO_WARN
#include "../../pc/src/pc_ap_slotdata_parse.c"

static ap_slotdata parse(const char* json) {
  ap_slotdata sd;
  memset(&sd, 0, sizeof(sd));
  CHECK(pc_ap_slotdata_parse(json, (int)strlen(json), &sd));
  return sd;
}

int main(void) {
  ap_slotdata sd;

  // Missing (old seeds): off
  sd = parse("{}");
  CHECK(sd.valid == 1);
  CHECK(sd.beach_hint_count == 0 && sd.beach_hint_letter == 0);

  // As generated
  sd = parse("{\"beach_hint_count\": 42, \"beach_hint_letter\": 1}");
  CHECK(sd.beach_hint_count == 42 && sd.beach_hint_letter == 1);

  // 0 is a valid count (off); out of range / wrong type = the old-seed default
  sd = parse("{\"beach_hint_count\": -1, \"beach_hint_letter\": 2}");
  CHECK(sd.beach_hint_count == 0 && sd.beach_hint_letter == 0);
  sd = parse("{\"beach_hint_count\": \"12\", \"beach_hint_letter\": true}");
  CHECK(sd.beach_hint_count == 0 && sd.beach_hint_letter == 1);
  TEST_DONE();
}
