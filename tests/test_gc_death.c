// gc/gc_ap_backend.c DeathLink: ap_send_death (death_cause, then death_req++, the hint_req pattern) and
// ap_pop_death (the client's death ring, oldest first, a full ring skips ahead). The client half is gc_client.py's
// sync_death_req / push_deaths (gc/check_client_death.py).
// Run: run.sh test_gc_death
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


static void reset(void) {
  memset(&gc_ap_mbox_mem, 0, sizeof(gc_ap_mbox_mem));
}

static void test_send(void) {
  reset();
  CHECK(gc_ap_mbox.death_req == 0); // nothing since the game started
  ap_send_death("Alice was stung by a bee");
  CHECK(gc_ap_mbox.death_req == 1);
  CHECK_STR(gc_ap_mbox.death_cause, "Alice was stung by a bee");
  ap_send_death("Bob was stung by a bee");
  CHECK(gc_ap_mbox.death_req == 2);
  CHECK_STR(gc_ap_mbox.death_cause, "Bob was stung by a bee");
  // A wrap skips 0 ("no death since the game started")
  gc_ap_mbox.death_req = 0xFFFFFFFFu;
  ap_send_death("Eve drowned");
  CHECK(gc_ap_mbox.death_req == 1 && strcmp(gc_ap_mbox.death_cause, "Eve drowned") == 0);
  // No cause: still a death (the client sends an empty cause)
  gc_ap_mbox.death_req = 5;
  ap_send_death(NULL);
  CHECK(gc_ap_mbox.death_req == 6 && gc_ap_mbox.death_cause[0] == '\0');
  // Cut to the mailbox's length, zero-terminated
  reset();
  ap_send_death("0123456789012345678901234567890123456789012345678901234567890123456789");
  CHECK(gc_ap_mbox.death_req == 1);
  CHECK(strlen(gc_ap_mbox.death_cause) == GC_AP_DEATH_CAUSE_LEN - 1);
}

// The client's side: write ring entry `index`, then death_head
static void client_puts(u32 index, const char* source, const char* cause, u32 head) {
  snprintf(gc_ap_mbox.death[index % GC_AP_DEATH_MAX].source, GC_AP_DEATH_NAME_LEN, "%s", source);
  snprintf(gc_ap_mbox.death[index % GC_AP_DEATH_MAX].cause, GC_AP_DEATH_CAUSE_LEN, "%s", cause);
  gc_ap_mbox.death_head = head;
}

static void test_recv(void) {
  char source[32], cause[64];
  reset();
  CHECK(!ap_pop_death(source, sizeof(source), cause, sizeof(cause))); // nothing received
  client_puts(0, "Alice", "was stung by a bee", 1);
  CHECK(ap_pop_death(source, sizeof(source), cause, sizeof(cause)));
  CHECK_STR(source, "Alice");
  CHECK_STR(cause, "was stung by a bee");
  CHECK(gc_ap_mbox.death_tail == 1);
  CHECK(!ap_pop_death(source, sizeof(source), cause, sizeof(cause))); // the ring is empty again
  // Two at once: oldest first
  client_puts(1, "Bob", "drowned", 2);
  client_puts(2, "Eve", "fell", 3);
  CHECK(ap_pop_death(source, sizeof(source), cause, sizeof(cause)) && strcmp(source, "Bob") == 0);
  CHECK(ap_pop_death(source, sizeof(source), cause, sizeof(cause)) && strcmp(source, "Eve") == 0);
  CHECK(gc_ap_mbox.death_tail == 3);
  // Long text comes back cut (the trap toast's buffers are 32 / 64 anyway)
  reset();
  client_puts(0, "01234567890123456789012345678901234567890123456789", "cause", 1);
  CHECK(ap_pop_death(source, sizeof(source), cause, sizeof(cause)));
  CHECK(strlen(source) == sizeof(source) - 1);
  // NULL / zero-length buffers: still one death per call
  reset();
  client_puts(0, "Alice", "cause", 1);
  CHECK(ap_pop_death(NULL, 0, NULL, 0));
  CHECK(gc_ap_mbox.death_tail == 1);
}

static void test_full_ring(void) {
  char source[32], cause[64];
  u32 i;
  reset();
  // The client ran ahead: 6 written into a ring of 4 (the oldest 2 were overwritten)
  for(i = 0; i < 6; i++) {
    char name[8];
    snprintf(name, sizeof(name), "D%u", (unsigned)i);
    client_puts(i, name, "x", i + 1);
  }
  for(i = 2; i < 6; i++) {
    char want[8];
    snprintf(want, sizeof(want), "D%u", (unsigned)i);
    CHECK(ap_pop_death(source, sizeof(source), cause, sizeof(cause)));
    CHECK_STR(source, want);
  }
  CHECK(gc_ap_mbox.death_tail == 6);
  CHECK(!ap_pop_death(source, sizeof(source), cause, sizeof(cause)));
  // Wrapped counters compare as u32 differences: head 0 came after 0xFFFFFFFF
  reset();
  client_puts(0xFFFFFFFFu, "Wrap", "x", 0); // the client wrote entry 3, then its head wrapped to 0
  gc_ap_mbox.death_tail = 0xFFFFFFFFu;      // the game read everything before that one
  CHECK(ap_pop_death(source, sizeof(source), cause, sizeof(cause)));
  CHECK_STR(source, "Wrap");
  CHECK(gc_ap_mbox.death_tail == 0);
  // A wrapped skip: 10 behind, the ring holds 4
  reset();
  gc_ap_mbox.death_head = 2;
  gc_ap_mbox.death_tail = 0xFFFFFFF8u; // head - tail = 10
  client_puts(0xFFFFFFFEu, "Last", "x", 2); // (head - 4) % 4 = index 2
  CHECK(ap_pop_death(source, sizeof(source), cause, sizeof(cause)));
  CHECK_STR(source, "Last");
  CHECK(gc_ap_mbox.death_tail == 0xFFFFFFFFu); // skipped to head - 4, then read that one
}

static void test_header(void) {
  reset();
  CHECK(!gc_ap_mbox_mem.magic[0]);
  gc_ap_mailbox_frame();
  CHECK(gc_ap_mbox.version == 7);
  CHECK(gc_ap_mbox.death_off == (u32)((u8*)gc_ap_mbox_mem.death - (u8*)&gc_ap_mbox_mem));
  CHECK(gc_ap_mbox.death_max == GC_AP_DEATH_MAX);
  CHECK(gc_ap_mbox.death_name_len == GC_AP_DEATH_NAME_LEN);
  CHECK(gc_ap_mbox.death_cause_len == GC_AP_DEATH_CAUSE_LEN);
  CHECK(gc_ap_mbox.death_req_off == (u32)((u8*)gc_ap_mbox_mem.death_cause - (u8*)&gc_ap_mbox_mem));
  CHECK(gc_ap_mbox.death_req_len == GC_AP_DEATH_CAUSE_LEN);
  CHECK(gc_ap_mbox.death_head == 0 && gc_ap_mbox.death_tail == 0 && gc_ap_mbox.death_req == 0);
  CHECK(gc_ap_mbox.tail == GC_AP_TAIL);
}

int main(void) {
  test_send();
  test_recv();
  test_full_ring();
  test_header();
  TEST_DONE();
}
