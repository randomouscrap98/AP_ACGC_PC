// pc/src/pc_ap_favorsanity.c: favors send the lowest unchecked open id (ids are slots, collects
// check any), banking (no open id / not connected), resending this save's ids, old sidecars
// (done -> banked), sidecar section (through the real pc_ap_state.c file code).
#include "test.h"
#define INI_IMPLEMENTATION
#include <ini.h>
#include "../../pc/src/pc_ap_state.c"
#include "../../pc/src/pc_ap_state_file.c"
#include "../../pc/src/pc_ap_favorsanity.c"

// fake DLL: checked favors (server or sent this session), by favor number
static u8 t_checked[PC_AP_FAVORS_MAX + 1];
int ap_location_checked(int64_t id) {
  int64_t n = id - PC_AP_LOC_FAVOR_BASE;
  return n >= 1 && n <= PC_AP_FAVORS_MAX && t_checked[n];
}
int ap_unchecked_count(int64_t first, int64_t last) {
  int n = 0;
  for (int64_t id = first; id <= last; id++) n += !ap_location_checked(id);
  return n;
}
int64_t ap_first_unchecked(int64_t first, int64_t last) {
  for (int64_t id = first; id <= last; id++) if (!ap_location_checked(id)) return id;
  return -1;
}
// what the facade does with a returned id
static void t_send(int64_t id) { t_checked[id - PC_AP_LOC_FAVOR_BASE] = 1; }

static ap_connectstate t_cs;
const ap_connectstate* ap_getconnectstate(void) { return &t_cs; }

// fake DLL: Progressive Favor Pools received
static int t_pools;
int ap_item_count(int64_t id) { return id == PC_AP_ITEM_PROGRESSIVE_FAVOR_POOL ? t_pools : 0; }

static void reset(void) {
  memset(t_checked, 0, sizeof(t_checked));
  t_pools = 0;
  t_cs.state = AP_CSTATE_CONNECTED;
}

static void make(pc_ap_favorsanity* f, int count, int per_pool) {
  static ap_slotdata sd;
  memset(&sd, 0, sizeof(sd));
  sd.favorsanity = count;
  sd.favors_per_pool = per_pool;
  pc_ap_favorsanity_init(f, &sd);
}

// One frame of the tick: every id next_check returns is sent; returns how many
static int t_tick(pc_ap_favorsanity* f) {
  int it = 0, n = 0;
  int64_t id;
  while ((id = pc_ap_favorsanity_next_check(f, &it)) >= 0) {
    t_send(id);
    n++;
  }
  return n;
}

static int64_t t_favor(pc_ap_favorsanity* f) {
  int64_t id = pc_ap_favorsanity_complete(f);
  if (id >= 0) t_send(id);
  return id;
}

static void test_init(void) {
  pc_ap_favorsanity f;
  memset(&f, 0x55, sizeof(f)); // init must not leave garbage
  make(&f, 3, 0);
  CHECK(f.count == 3 && f.banked == 0 && !f.sent[1] && f.old_done == -1);
  reset();
  CHECK(pc_ap_favorsanity_checked(&f) == 0 && pc_ap_favorsanity_open(&f) == 3);
  CHECK(pc_ap_favorsanity_ahead(&f) == 0);
  for (int n = 1; n <= 3; n++) t_checked[n] = 1;
  CHECK(pc_ap_favorsanity_ahead(&f) == 0); // all checked
  reset();
}

static void test_complete(void) {
  pc_ap_favorsanity f;
  reset();
  make(&f, 3, 0);
  CHECK(t_favor(&f) == PC_AP_LOC_FAVOR_BASE + 1);
  CHECK(t_favor(&f) == PC_AP_LOC_FAVOR_BASE + 2);
  CHECK(f.sent[1] && f.sent[2] && pc_ap_favorsanity_checked(&f) == 2);
  // Another player's collect checked 3: the next favor has nothing open, banked
  t_checked[3] = 1;
  CHECK(pc_ap_favorsanity_checked(&f) == 3);
  CHECK(t_favor(&f) == -1 && f.banked == 1 && !f.sent[3]);
}

// The reported case: 15 favors in pools of 5, one pool item (10 open), favors 1-8
// sent, Favor 11 collected by another player's goal
static void test_collected_gap(void) {
  pc_ap_favorsanity f;
  reset();
  make(&f, 15, 5);
  t_pools = 1;
  for (int n = 1; n <= 8; n++) t_checked[n] = 1;
  t_checked[11] = 1;
  CHECK(pc_ap_favorsanity_open(&f) == 10 && pc_ap_favorsanity_checked(&f) == 9);
  CHECK(pc_ap_favorsanity_ahead(&f) == 1); // 11 past the gap at 9
  CHECK(t_tick(&f) == 0); // nothing banked: the gaps stay until favors fill them
  CHECK(t_favor(&f) == PC_AP_LOC_FAVOR_BASE + 9);
  CHECK(t_favor(&f) == PC_AP_LOC_FAVOR_BASE + 10);
  CHECK(pc_ap_favorsanity_checked(&f) == 11 && pc_ap_favorsanity_ahead(&f) == 0); // 1-11: no gap
  CHECK(t_favor(&f) == -1 && f.banked == 1); // pools full
  // Second pool item: the banked favor takes 12 (11 is checked), the next favor 13
  t_pools = 2;
  CHECK(t_tick(&f) == 3 && t_checked[12] && f.banked == 0); // resends 9, 10 + 12
  CHECK(t_favor(&f) == PC_AP_LOC_FAVOR_BASE + 13);
}

// Released ahead: 4 ids checked past the open pools, the tracker may pass open
static void test_checked_past_open(void) {
  pc_ap_favorsanity f;
  reset();
  make(&f, 15, 5);
  t_pools = 1;
  for (int n = 1; n <= 8; n++) t_checked[n] = 1;
  for (int n = 11; n <= 14; n++) t_checked[n] = 1;
  CHECK(pc_ap_favorsanity_checked(&f) == 12 && pc_ap_favorsanity_open(&f) == 10);
  CHECK(pc_ap_favorsanity_ahead(&f) == 4);
  CHECK(t_favor(&f) == PC_AP_LOC_FAVOR_BASE + 9);
}

static void test_banking(void) {
  pc_ap_favorsanity f;
  reset();
  make(&f, 15, 3);
  CHECK(t_favor(&f) == PC_AP_LOC_FAVOR_BASE + 1);
  CHECK(t_favor(&f) == PC_AP_LOC_FAVOR_BASE + 2);
  CHECK(t_favor(&f) == PC_AP_LOC_FAVOR_BASE + 3);
  CHECK(t_favor(&f) == -1 && t_favor(&f) == -1 && f.banked == 2);
  CHECK(t_tick(&f) == 3 && f.banked == 2); // resends 1-3 only (the DLL drops repeats)
  // Pool 2 opens: both banked go out, the next favor takes 6
  t_pools = 1;
  CHECK(t_tick(&f) == 5 && t_checked[4] && t_checked[5] && f.banked == 0);
  CHECK(t_favor(&f) == PC_AP_LOC_FAVOR_BASE + 6);
  // Not connected: the server's list may be stale, so bank; it goes out on reconnect
  t_cs.state = AP_CSTATE_RECONNECTING;
  CHECK(t_favor(&f) == -1 && f.banked == 1);
  CHECK(t_tick(&f) == 6 && f.banked == 1); // resends only
  t_cs.state = AP_CSTATE_CONNECTED;
  CHECK(t_tick(&f) == 6 && f.banked == 1); // pool 2 (4-6) full
  t_pools = 2;
  CHECK(t_tick(&f) == 7 && t_checked[7] && f.banked == 0);
  // More pool items than pools (start inventory): capped at count
  t_pools = 9;
  CHECK(pc_ap_favorsanity_open(&f) == 15);
}

// Saved while disconnected, quit, new session: the ids the save sent go out again
static void test_resend(void) {
  pc_ap_favorsanity f;
  reset();
  make(&f, 5, 0);
  f.sent[2] = f.sent[4] = 1;
  t_cs.state = AP_CSTATE_RECONNECTING; // resent even then (the DLL keeps them for the connect)
  CHECK(t_tick(&f) == 2 && t_checked[2] && t_checked[4] && !t_checked[1]);
}

static void t_write(const char* text) {
  FILE* out = fopen("favors.ini", "w");
  fputs(text, out);
  fclose(out);
}

static void t_load(pc_ap_favorsanity* f) {
  ini_t* ini = pc_ap_state_read("favors.ini");
  CHECK(ini != NULL);
  pc_ap_favorsanity_load(f, ini);
  ini_destroy(ini);
}

static void t_save(const pc_ap_favorsanity* f) {
  ini_t* ini = ini_create(NULL);
  pc_ap_favorsanity_save(f, ini);
  CHECK(pc_ap_state_write("favors.ini", ini));
  ini_destroy(ini);
}

static void test_sidecar(void) {
  pc_ap_favorsanity f;
  reset();
  make(&f, 15, 0);
  f.banked = 7;
  f.sent[1] = f.sent[9] = f.sent[15] = 1;
  t_save(&f);
  make(&f, 15, 0);
  t_load(&f);
  CHECK(f.banked == 7 && f.sent[1] && f.sent[9] && f.sent[15] && !f.sent[2] && f.old_done == -1);
  // Nothing sent: empty list, loads back empty
  memset(f.sent, 0, sizeof(f.sent));
  t_save(&f);
  t_load(&f);
  CHECK(f.banked == 7 && !f.sent[1]);
  // Junk and out of range numbers are ignored
  t_write("version=4\n[favors]\nbanked=0\nsent=3,0,101,x,5\n");
  t_load(&f);
  CHECK(f.sent[3] && !f.sent[5] && !f.sent[0]);
}

// Sidecar v3 and older: [favors] done = favors done, Favor 1..done; past the open pools banked
static void test_old_sidecar(void) {
  pc_ap_favorsanity f;
  // The reported save: done 8, server 1-8 + collected 11: nothing banked
  reset();
  make(&f, 15, 5);
  t_pools = 1;
  t_write("version=3\n[favors]\ndone=8\n");
  t_load(&f);
  CHECK(f.old_done == 8 && f.banked == 0);
  for (int n = 1; n <= 8; n++) t_checked[n] = 1;
  t_checked[11] = 1;
  CHECK(t_tick(&f) == 0 && f.old_done == -1 && f.banked == 0);
  CHECK(t_favor(&f) == PC_AP_LOC_FAVOR_BASE + 9);

  // done 7 with 5 open, server has 1-5: 6 and 7 banked, go out when pool 2 opens
  reset();
  make(&f, 15, 5);
  t_write("version=3\n[favors]\ndone=7\n");
  t_load(&f);
  for (int n = 1; n <= 5; n++) t_checked[n] = 1;
  CHECK(t_tick(&f) == 0 && f.banked == 2);
  t_pools = 1;
  CHECK(t_tick(&f) == 2 && t_checked[6] && t_checked[7] && f.banked == 0);

  // Saved offline (server has 1 of done 3): 2 and 3 go out with the first tick
  reset();
  make(&f, 15, 0);
  t_write("version=3\n[favors]\ndone=3\n");
  t_load(&f);
  t_checked[1] = 1;
  CHECK(t_tick(&f) == 2 && t_checked[2] && t_checked[3] && f.banked == 0);

  // Not connected yet: worked out later; a save in between keeps the old key
  reset();
  make(&f, 15, 0);
  t_cs.state = AP_CSTATE_CONNECTING;
  t_write("version=3\n[favors]\ndone=4\n");
  t_load(&f);
  CHECK(t_tick(&f) == 0 && f.old_done == 4);
  t_save(&f);
  make(&f, 15, 0);
  t_load(&f);
  CHECK(f.old_done == 4 && f.banked == 0);

  // No sidecar (new town): nothing
  reset();
  make(&f, 15, 0);
  pc_ap_favorsanity_load(&f, NULL);
  CHECK(t_tick(&f) == 0 && f.banked == 0 && f.old_done == -1);
}

int main(void) {
  test_init();
  test_complete();
  test_collected_gap();
  test_checked_past_open();
  test_banking();
  test_resend();
  test_sidecar();
  test_old_sidecar();
  TEST_DONE();
}
