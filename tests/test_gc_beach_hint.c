// gc/gc_ap_beach_hint_client.c: the mailbox side of beach hints (eligible count, request counter, the answer read
// back). The client half (picking the location, scouting) is gc_client.py's sync_hints; the facade is pc_ap_logic.c.
// Run: run.sh test_gc_beach_hint
#include "test.h"
#include "gc_ap_mailbox.h"
#include "pc_ap_beach_hint.h"

// gc_ap_mbox is the CPU's uncached mirror of the mailbox: under TARGET_PC that's a pc_os.c function; here the
// mailbox is the test's own object, so there is nothing to translate
void* OSCachedToUncached(void* caddr) { return caddr; }

#include "../../gc/gc_ap_beach_hint_client.c"

// The mailbox is a .bss object in the game; here it is the test's, read and written directly (no uncached mirror)
gc_ap_mailbox gc_ap_mbox_mem;

static void reset(void) {
  memset(&gc_ap_mbox_mem, 0, sizeof(gc_ap_mbox_mem));
}

static void test_eligible(void) {
  reset();
  CHECK(pc_ap_beach_hint_eligible_count() == 0); // before the client wrote anything
  gc_ap_mbox.hint_eligible = 12;
  CHECK(pc_ap_beach_hint_eligible_count() == 12);
}

static void test_request(void) {
  int first, second;
  reset();
  first = pc_ap_beach_hint_request();
  CHECK(first == 1 && gc_ap_mbox.hint_req == 1);
  second = pc_ap_beach_hint_request();
  CHECK(second == 2 && gc_ap_mbox.hint_req == 2);
  // The counter never means "no request" (0): a wrap skips it
  gc_ap_mbox.hint_req = 0xFFFFFFFFu;
  CHECK(pc_ap_beach_hint_request() == 1 && gc_ap_mbox.hint_req == 1);
}

static void test_answer(void) {
  pc_ap_beach_hint_answer answer;
  int request;
  reset();
  request = pc_ap_beach_hint_request();
  gc_ap_mbox.game_tick = 10;
  CHECK(!pc_ap_beach_hint_poll(request, &answer)); // the client hasn't answered yet
  // The client writes the names, then hint_req_done
  snprintf(gc_ap_mbox.hint[0], GC_AP_HINT_NAME_LEN, "%s", "Beach10");
  snprintf(gc_ap_mbox.hint[1], GC_AP_HINT_NAME_LEN, "%s", "Progressive Catalog Pool Item");
  snprintf(gc_ap_mbox.hint[2], GC_AP_HINT_NAME_LEN, "%s", "Catalog: Furniture");
  gc_ap_mbox.hint_req_done = (u32)request;
  CHECK(pc_ap_beach_hint_poll(request, &answer));
  CHECK_STR(answer.player, "Beach10");
  CHECK_STR(answer.item, "Progressive Catalog Pool Item");
  CHECK_STR(answer.location, "Catalog: Furniture");
}

static void test_no_location(void) {
  pc_ap_beach_hint_answer answer;
  int request;
  reset();
  request = pc_ap_beach_hint_request();
  memset(&answer, 0x55, sizeof(answer));
  gc_ap_mbox.hint_req_done = (u32)request; // answered with nothing: no eligible location was left
  CHECK(pc_ap_beach_hint_poll(request, &answer));
  CHECK(answer.player[0] == '\0' && answer.item[0] == '\0' && answer.location[0] == '\0');
}

static void test_long_names(void) {
  pc_ap_beach_hint_answer answer;
  int request;
  reset();
  request = pc_ap_beach_hint_request();
  memset(gc_ap_mbox.hint, 'x', sizeof(gc_ap_mbox.hint)); // no zero anywhere in the mailbox
  gc_ap_mbox.hint_req_done = (u32)request;
  CHECK(pc_ap_beach_hint_poll(request, &answer));
  CHECK(strlen(answer.player) == GC_AP_HINT_NAME_LEN - 1);
  CHECK(strlen(answer.location) == GC_AP_HINT_NAME_LEN - 1);
}

static void test_lost(void) {
  pc_ap_beach_hint_answer answer;
  int request;
  reset();
  gc_ap_mbox.game_tick = 500;
  request = pc_ap_beach_hint_request(); // the game restarts: hint_req starts over at 0
  memset(&gc_ap_mbox_mem, 0, sizeof(gc_ap_mbox_mem));
  CHECK(pc_ap_beach_hint_poll(request, &answer)); // never waits on a previous session's request
  CHECK(answer.player[0] == '\0');

  // The client went away mid-request (it restarted): no answer, but the game gives up after GC_AP_HINT_WAIT_FRAMES
  reset();
  gc_ap_mbox.game_tick = 1000;
  request = pc_ap_beach_hint_request();
  gc_ap_mbox.game_tick = 1000 + GC_AP_HINT_WAIT_FRAMES;
  CHECK(!pc_ap_beach_hint_poll(request, &answer));
  gc_ap_mbox.game_tick = 1000 + GC_AP_HINT_WAIT_FRAMES + 1;
  CHECK(pc_ap_beach_hint_poll(request, &answer));

  // A request the game made later than this one is the one the client works on
  reset();
  gc_ap_mbox.game_tick = 2000;
  for(int i = 0; i < 7; i++) {
    gc_ap_mbox.game_tick++;
    request = pc_ap_beach_hint_request();
  }
  CHECK(request == 7 && gc_ap_mbox.hint_req == 7);
  gc_ap_mbox.game_tick++;
  CHECK(!pc_ap_beach_hint_poll(7, &answer));
  CHECK(pc_ap_beach_hint_poll(5, &answer)); // an older request the client never answered
  CHECK(answer.player[0] == '\0');
}

int main(void) {
  test_eligible();
  test_request();
  test_answer();
  test_no_location();
  test_long_names();
  test_lost();
  TEST_DONE();
}
