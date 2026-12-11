// gc/gc_ap_backend.c ap_send_location: a sent id counts as checked at once (like the DLL), so one-shot sends
// (tree / beach pickups) before the server's confirmation take different ids (lost Pear 3, 2026-11-24)
#include "test.h"
#include "gc_ap_mailbox.h"

void* OSCachedToUncached(void* caddr) { return caddr; }

#include "../../gc/gc_ap_backend.c"

// The game's OS and card calls the backend uses; nothing here reaches them except as link symbols
void DCFlushRange(void* addr, u32 n) { (void)addr; (void)n; }
void OSReport(const char* fmt, ...) { (void)fmt; }
void gc_ap_diag_log(const char* fmt, ...) { (void)fmt; }
const char* gc_ap_card_title_refusal(void) { return NULL; }
void gc_ap_gsettings_frame(void) {}
int pc_ap_slotdata_parse(const char* json, int len, ap_slotdata* out) { (void)json; (void)len; (void)out; return 0; }


static void test_two_pickups_before_confirm(void) {
  // Pear 1..3 = 101..103; nothing confirmed by the server yet
  CHECK(ap_first_unchecked(101, 103) == 101);
  ap_send_location(ap_first_unchecked(101, 103));
  CHECK(ap_first_unchecked(101, 103) == 102);
  CHECK(ap_unchecked_count(101, 103) == 2);
  ap_send_location(ap_first_unchecked(101, 103));
  CHECK(gc_ap_mbox.send_head == 2);
  CHECK(gc_ap_mbox.send[0] == 101 && gc_ap_mbox.send[1] == 102);
}

static void test_repeat_not_queued(void) {
  // Repeating code (museum) sends the same id every tick: queued once, also after the client took it
  u32 head = gc_ap_mbox.send_head;
  ap_send_location(200);
  ap_send_location(200);
  CHECK(gc_ap_mbox.send_head == head + 1);
  gc_ap_mbox.send_tail = gc_ap_mbox.send_head;
  ap_send_location(200);
  CHECK(gc_ap_mbox.send_head == head + 1);
  CHECK(ap_location_checked(200));
}

static void test_full_ring_not_marked(void) {
  // A full ring drops the id unmarked, so a repeating sender gets it in later
  gc_ap_mbox.send_tail = gc_ap_mbox.send_head - GC_AP_SEND_MAX;
  ap_send_location(300);
  CHECK(!ap_location_checked(300));
  gc_ap_mbox.send_tail = gc_ap_mbox.send_head;
  ap_send_location(300);
  CHECK(ap_location_checked(300));
}

static void test_new_client_resends(void) {
  // A client takes 400 from the ring and dies before the server has it: a new client (client_tick from 1 again)
  // makes the repeating sender queue it once more
  gc_ap_mbox.client_tick = 50;
  gc_ap_mailbox_frame();
  ap_send_location(400);
  gc_ap_mbox.send_tail = gc_ap_mbox.send_head;
  gc_ap_mailbox_frame();
  ap_send_location(400);
  CHECK(gc_ap_mbox.send_head == gc_ap_mbox.send_tail); // same client: still counted as sent
  gc_ap_mbox.client_tick = 1;
  gc_ap_mailbox_frame();
  CHECK(!ap_location_checked(400));
  ap_send_location(400);
  CHECK(gc_ap_mbox.send_head == gc_ap_mbox.send_tail + 1);
}

int main(void) {
  memset(&gc_ap_mbox_mem, 0, sizeof(gc_ap_mbox_mem));
  test_two_pickups_before_confirm();
  test_repeat_not_queued();
  test_full_ring_not_marked();
  test_new_client_resends();
  TEST_DONE();
}
