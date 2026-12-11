// pc/src/pc_ap_beach_hint.c: config/sidecar, spawn conditions, eligible pick, letter text + font-width truncation.
// To wire into tests: copy this file there (it includes test.h) and run run.sh test_pc_ap_beach_hint.
#include "test.h"
#define INI_IMPLEMENTATION
#include <ini.h>
#include "../../pc/src/pc_ap_state.c"
#include "../../pc/src/pc_ap_beach_hint.c"

// ASCII is already game charset; each character is 12 px (mFont_TEX_CHAR_WIDTH)
void pc_menu_fixtext(char* text) {}
int mFont_GetStringWidth(u8* str, int len, int cut) { return len * 12; }
static int t_width(const char* ascii) { return (int)strlen(ascii) * 12; }

static ap_slotdata make_sd(int count, int letter) {
  ap_slotdata sd;
  memset(&sd, 0, sizeof(sd));
  sd.valid = 1;
  sd.beach_hint_count = count;
  sd.beach_hint_letter = letter;
  return sd;
}

static void test_init(void) {
  ap_slotdata sd = make_sd(42, 1);
  pc_ap_beach_hint h;
  memset(&h, 0x55, sizeof(h));
  pc_ap_beach_hint_init(&h, &sd);
  CHECK(h.count == 42 && h.letter == 1);
  CHECK(h.delivered == 0 && h.pending == -1);

  memset(&sd, 0, sizeof(sd)); // no valid slot_data: off
  pc_ap_beach_hint_init(&h, &sd);
  CHECK(h.count == 0 && h.letter == 0 && h.pending == -1);
}

static void test_sidecar(void) {
  ini_t* ini = ini_create(NULL);
  pc_ap_beach_hint h = { 0 };
  pc_ap_beach_hint back;
  h.delivered = 7;
  h.pending = 0x12345;
  pc_ap_beach_hint_save(&h, ini);
  CHECK(pc_ap_ini_get_int(ini, "beach_hint", "delivered", -1) == 7);
  CHECK(pc_ap_ini_get_int(ini, "beach_hint", "pending", -1) == 0x12345);

  pc_ap_beach_hint_init(&back, &(ap_slotdata){ 0 });
  pc_ap_beach_hint_load(&back, ini);
  CHECK(back.delivered == 7 && back.pending == 0x12345);
  CHECK(!pc_ap_beach_hint_waiting(&back)); // an earlier session's request never blocks a pickup

  // Missing file/section/key = no scrolls delivered, no pending letter
  back.delivered = 3;
  back.pending = 9;
  pc_ap_beach_hint_load(&back, NULL);
  CHECK(back.delivered == 0 && back.pending == -1);
  ini_destroy(ini);
}

static void test_spawn(void) {
  pc_ap_beach_hint h = { 0 };
  h.count = 5;
  CHECK(pc_ap_beach_hint_spawn(&h, 0));
  CHECK(pc_ap_beach_hint_spawn(&h, 2));
  CHECK(!pc_ap_beach_hint_spawn(&h, 3));
  CHECK(!pc_ap_beach_hint_spawn(&h, 99));
  h.delivered = 4;
  CHECK(pc_ap_beach_hint_spawn(&h, 0));
  h.delivered = 5;
  CHECK(!pc_ap_beach_hint_spawn(&h, 0));
  h.count = 0;
  h.delivered = 0;
  CHECK(!pc_ap_beach_hint_spawn(&h, 0));

  // 3 of 100 rolls
  int hits = 0;
  h.count = 1;
  for (int roll = 0; roll < 100; roll++) hits += pc_ap_beach_hint_spawn(&h, roll);
  CHECK(hits == 3);
}

static void test_waiting(void) {
  pc_ap_beach_hint h = { 0 };
  h.pending = -1;
  CHECK(!pc_ap_beach_hint_waiting(&h));
  h.pending = 0x70001;
  h.wait = 0;
  CHECK(pc_ap_beach_hint_waiting(&h));
  h.wait = PC_AP_BEACH_HINT_WAIT_FRAMES; // waited long enough: pickups allowed again
  CHECK(!pc_ap_beach_hint_waiting(&h));
}

static void test_eligible(void) {
  const int64_t missing[] = { 1, 2, 3, 4, 5 };
  const int64_t hinted[] = { 2, 4, 99 };
  int64_t out[5];
  memset(out, 0, sizeof(out));
  CHECK(pc_ap_beach_hint_eligible(missing, 5, hinted, 3, out, 5) == 3);
  CHECK(out[0] == 1 && out[1] == 3 && out[2] == 5);
  // Count first; only max are written
  memset(out, 0, sizeof(out));
  CHECK(pc_ap_beach_hint_eligible(missing, 5, hinted, 3, out, 1) == 3);
  CHECK(out[0] == 1 && out[1] == 0);
  CHECK(pc_ap_beach_hint_eligible(missing, 5, hinted, 3, NULL, 0) == 3);
  CHECK(pc_ap_beach_hint_eligible(missing, 0, hinted, 3, out, 5) == 0);
  CHECK(pc_ap_beach_hint_eligible(missing, 5, NULL, 0, out, 5) == 5);
}

static void test_pick(void) {
  const int64_t ids[] = { 10, 20, 30 };
  CHECK(pc_ap_beach_hint_pick(ids, 3, 0) == 10);
  CHECK(pc_ap_beach_hint_pick(ids, 3, 1) == 20);
  CHECK(pc_ap_beach_hint_pick(ids, 3, 2) == 30);
  CHECK(pc_ap_beach_hint_pick(ids, 3, 3) == 10);
  CHECK(pc_ap_beach_hint_pick(ids, 3, -1) == 10);
  CHECK(pc_ap_beach_hint_pick(ids, 0, 0) == -1);
  CHECK(pc_ap_beach_hint_pick(NULL, 3, 0) == -1);
}

static void test_fit(void) {
  char out[64];
  pc_ap_beach_hint_fit("short", 192, t_width, out, sizeof(out));
  CHECK_STR(out, "short");
  // 16 chars of 12 px fit; the rest gets "..."
  pc_ap_beach_hint_fit("abcdefghijklmnopqrstuvwxyz", 192, t_width, out, sizeof(out));
  CHECK_STR(out, "abcdefghijklm...");
  CHECK(strlen(out) == 16);
  // Trailing spaces go before the "..."
  pc_ap_beach_hint_fit("abcdefghijklm     nopqrstu", 192, t_width, out, sizeof(out));
  CHECK(strlen(out) == 16 && strcmp(out + 13, "...") == 0);
}

static void test_body(void) {
  char body[193]; // MAIL_BODY_LEN + 1
  pc_ap_beach_hint_body("Player", "A very long item name here", "A very long location name here", body,
                        sizeof(body));
  CHECK_STR(body, "Player's\nA very long i...\ncan be found at:\nA very long l...");
  CHECK(body[0] != ' ');
  CHECK(strlen(body) <= 192);

  // The player name is cut to leave room for the "'s"
  pc_ap_beach_hint_body("AVeryLongPlayerNameIndeed", "Item", "Location", body, sizeof(body));
  CHECK_STR(body, "AVeryLongPl...'s\nItem\ncan be found at:\nLocation");
}

int main(void) {
  test_init();
  test_sidecar();
  test_spawn();
  test_waiting();
  test_eligible();
  test_pick();
  test_fit();
  test_body();
  TEST_DONE();
}
