// apclient test rig: drives the real ap_client.dll through its C API against a live
// server (ap_rig.sh). Prints one line per check; exit code = number of failures.
// Run three times by the script: "ap_rig.exe" (main session), then "ap_rig.exe phase2", a fresh
// process (empty session state) against the same, still running server, then "ap_rig.exe phase3"
// (the server comes back on another seed of the same yaml).
//
// Sync with the script: the exe creates "req_<name>", the script does the action and
// creates "ack_<name>". Steps that need the script time out instead of hanging.
#include "ap_archipelago.h"
#include "ap_slotdata.h"

#include <stdio.h>
#include <string.h>
#include <windows.h>

#define ID_HOUSE    0x10000
#define ID_SMALLCREDIT 0x10300
#define ID_LOC_START1 0x10001 // location "Starting Loan 1"
#define ID_FAVOR      0x20000 // location "Favor n" = ID_FAVOR + n
#define ID_FAVOR_LAST (ID_FAVOR + 100)

static int fails = 0;

static void check(int ok, const char* what) {
  printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
  fflush(stdout);
  if (!ok) { fails++; }
}

// Poll the client until cond() or timeout. Returns cond()'s last value.
static int poll_until(int (*cond)(void), int timeout_ms) {
  for (int t = 0; t < timeout_ms; t += 10) {
    ap_poll();
    if (cond()) { return 1; }
    Sleep(10);
  }
  return cond();
}

// Keep polling for a while (lets late packets arrive)
static void poll_for(int ms) {
  for (int t = 0; t < ms; t += 10) { ap_poll(); Sleep(10); }
}

static int file_exists(const char* path) {
  FILE* f = fopen(path, "rb");
  if (f) { fclose(f); }
  return f != NULL;
}

// Ask the script to do something, keep the client polling until it's done
static int request(const char* name, int timeout_ms) {
  char req[64], ack[64];
  snprintf(req, sizeof(req), "req_%s", name);
  snprintf(ack, sizeof(ack), "ack_%s", name);
  FILE* f = fopen(req, "wb");
  if (f) { fclose(f); }
  for (int t = 0; t < timeout_ms; t += 10) {
    ap_poll();
    if (file_exists(ack)) { return 1; }
    Sleep(10);
  }
  printf("  (no %s from script)\n", ack);
  return 0;
}

// request() whose ack file says "ok" (script-side checks, e.g. on the server log)
static int request_ok(const char* name, int timeout_ms) {
  char ack[64], buf[8] = { 0 };
  if (!request(name, timeout_ms)) { return 0; }
  snprintf(ack, sizeof(ack), "ack_%s", name);
  FILE* f = fopen(ack, "rb");
  if (f) { fread(buf, 1, sizeof(buf) - 1, f); fclose(f); }
  return strncmp(buf, "ok", 2) == 0;
}

static int is_connected(void) { return ap_getconnectstate()->state == AP_CSTATE_CONNECTED; }
static int is_not_connected(void) { return !is_connected(); }
static int has_2_items(void) { return ap_getitemcount() >= 2; }
static int has_3_items(void) { return ap_getitemcount() >= 3; }

// Item list equals want[0..n)
static int items_are(const long long* want, int n) {
  if ((int)ap_getitemcount() != n) {
    printf("  (have %d items, want %d)\n", (int)ap_getitemcount(), n);
    return 0;
  }
  for (int i = 0; i < n; i++) {
    if (ap_getitem(i) != want[i]) {
      printf("  (item %d is 0x%llx, want 0x%llx)\n", i, (long long)ap_getitem(i), want[i]);
      return 0;
    }
  }
  return 1;
}

// Fresh process: what the DLL knows comes only from the server's checked list
static int phase2(void) {
  printf("== phase 2: new session, same server\n");
  ap_start();
  check(ap_getconnectstate()->state != AP_CSTATE_BADCONFIG, "ap_start");
  check(poll_until(is_connected, 30000), "connected");
  poll_for(500);
  check(ap_highest_checked(ID_FAVOR + 1, ID_FAVOR_LAST) == ID_FAVOR + 3,
        "highest favor from the server's checked list (Favor 3)");
  check(ap_highest_checked(ID_FAVOR + 1, ID_FAVOR + 2) == ID_FAVOR, "range excludes Favor 3: none");
  check(ap_highest_checked(ID_LOC_START1, ID_LOC_START1) == ID_LOC_START1, "Starting Loan 1 known too");
  check(ap_location_checked(ID_FAVOR + 3), "location_checked: Favor 3 from the server");
  check(ap_checked_generation() > 0, "checked_generation: up after the connect's checked list");
  check(!ap_location_checked(ID_FAVOR + 2), "location_checked: Favor 2 not checked");
  {
    // Batch form: Favor 3 / Loan 1 from the server's list, Favor 5 sent this session, Favor 2 neither
    static const int64_t ids[] = { ID_FAVOR + 3, ID_LOC_START1, ID_FAVOR + 5, ID_FAVOR + 2 };
    uint8_t out[4] = { 9, 9, 9, 9 };
    ap_send_location(ID_FAVOR + 5);
    ap_locations_checked(ids, 4, out);
    check(out[0] == 1 && out[1] == 1, "locations_checked: server's checked list");
    check(out[2] == 1, "locations_checked: sent this session");
    check(out[3] == 0, "locations_checked: unchecked = 0");
  }
  // Range forms (Shellsanity / Treesanity groups): Favor 2 unchecked, 3 from the server, 5 sent this session
  check(ap_unchecked_count(ID_FAVOR + 2, ID_FAVOR + 3) == 1, "unchecked_count: Favor 2 of 2-3");
  check(ap_first_unchecked(ID_FAVOR + 2, ID_FAVOR + 3) == ID_FAVOR + 2, "first_unchecked: Favor 2");
  check(ap_unchecked_count(ID_FAVOR + 3, ID_FAVOR + 3) == 0 && ap_first_unchecked(ID_FAVOR + 3, ID_FAVOR + 3) == -1,
        "range of a server-checked id: none");
  check(ap_unchecked_count(ID_FAVOR + 5, ID_FAVOR + 5) == 0, "unchecked_count: sent this session counts");
  check(ap_unchecked_count(ID_FAVOR + 3, ID_FAVOR + 2) == 0 && ap_first_unchecked(ID_FAVOR + 3, ID_FAVOR + 2) == -1,
        "empty range: 0 / -1");

  // Last: the goal makes the server release every remaining location
  printf("== goal\n");
  unsigned generation = ap_checked_generation();
  ap_send_goal();
  ap_send_goal();
  check(request_ok("expect_goal_1", 15000), "server got the goal once");
  poll_for(500);
  check(ap_highest_checked(ID_FAVOR + 1, ID_FAVOR_LAST) == ID_FAVOR + 7, "goal releases all: Favor 7 checked");
  check(ap_checked_generation() != generation, "checked_generation: changed by the release (RoomUpdate)");
  // Restarted server forgot it (no save): the client must resend it on connect
  request("restart", 60000);
  poll_until(is_not_connected, 5000);
  check(poll_until(is_connected, 60000), "reconnected");
  check(request_ok("expect_goal_2", 15000), "goal resent on reconnect");  ap_stop();
  printf("== %d failed\n", fails);
  return fails;
}

static int is_refused(void) { return ap_getconnectstate()->state == AP_CSTATE_SLOTREFUSED; }

// Server restarts on another seed under the same slot name: refused before joining, so a check
// queued while disconnected never reaches the new room
static int phase3(void) {
  printf("== phase 3: server comes back on another seed\n");
  ap_start();
  check(ap_getconnectstate()->state != AP_CSTATE_BADCONFIG, "ap_start");
  check(poll_until(is_connected, 30000), "connected (seed 1)");
  request("server_down", 30000);
  check(poll_until(is_not_connected, 10000), "disconnected");
  ap_send_location(ID_FAVOR + 4); // queued: not connected
  request("server_up_seed2", 60000);
  check(poll_until(is_refused, 60000), "refused on the new seed");
  check(strcmp(ap_getconnectstate()->last_refuse_reason, "Seed changed, restart") == 0, "reason: seed changed");
  check(request_ok("expect_favor4_0", 15000), "queued check not sent to the new room");
  ap_stop();
  printf("== %d failed\n", fails);
  return fails;
}

int main(int argc, char** argv) {
  if (argc > 1 && strcmp(argv[1], "phase2") == 0) { return phase2(); }
  if (argc > 1 && strcmp(argv[1], "phase3") == 0) { return phase3(); }
  static const long long start_items[] = { ID_HOUSE, ID_HOUSE };
  static const long long after_send[] = { ID_HOUSE, ID_HOUSE, ID_SMALLCREDIT };

  printf("== connect\n");
  ap_start();
  check(ap_getconnectstate()->state != AP_CSTATE_BADCONFIG, "ap_start");
  check(poll_until(is_connected, 30000), "connected");
  if (!is_connected()) {
    printf("  state %d, error \"%s\", refused \"%s\"\n", ap_getconnectstate()->state,
           ap_getconnectstate()->last_connect_error, ap_getconnectstate()->last_refuse_reason);
    return fails;
  }

  printf("== slot_data\n");
  ap_slotdata* sd = ap_getslotdata();
  check(sd->valid, "valid");
  check(strcmp(sd->player_name, "Rig") == 0, "player_name");
  check(strcmp(sd->town_name, "Rigtown") == 0, "town_name");
  check(sd->loans[0] == 11111 && sd->loans[1] == 22222 && sd->loans[2] == 33333 &&
        sd->loans[3] == 44444 && sd->loans[4] == 55555, "loans (in upgrade order)");
  check(sd->favorsanity == 7 && sd->favors_per_pool == 7, "favorsanity (1 pool of 7)");
  check(sd->goal == (AP_GOAL_STATUE | AP_GOAL_MUSEUM), "goal: Statue + Museum");
  check(sd->museumsanity == 1, "museumsanity");
  check(sd->bug_checks == (AP_MUSEUM_FIND | AP_MUSEUM_DONATE) && sd->fish_checks == AP_MUSEUM_DONATE &&
        sd->fossil_checks == AP_MUSEUM_FIND && sd->painting_checks == 0, "museum check modes");
  check(sd->museum_goal_count == 53, "museum_goal_count: ceil(105 items * 50%)");
  check(sd->critter_odds == AP_CRITTER_ODDS_NORMALIZED && sd->fossil_availability == AP_FOSSIL_AVAIL_ALL &&
        sd->fossil_odds == AP_FOSSIL_ODDS_DYNAMIC,
        "spawn modes");
  check(sd->fossil_seasons[0] == 2 && sd->fossil_seasons[12] == 0 && sd->fossil_seasons[24] == 0,
        "fossil_seasons (Tricera autumn, Ptera and Trilobite spring)");
  check(sd->catalogsanity == 1 && sd->catalog_count == 12 && sd->new_item_chance == 42, "catalogsanity, 3 x 4, 42%");
  check(sd->catalog_sources == (AP_CATALOG_SOURCE_LOST_FOUND | AP_CATALOG_SOURCE_WISP), "catalog_sources: Lost and Found + Wisp");
  {
    // Items are random per seed: pools in order (4 each), ids nonzero and distinct
    int ok = 1;
    for (int i = 0; i < sd->catalog_count; i++) {
      ok = ok && sd->catalog_pool[i] == i / 4 && sd->catalog_items[i] != 0;
      for (int j = 0; j < i; j++) ok = ok && sd->catalog_items[j] != sd->catalog_items[i];
    }
    check(ok, "catalog_pools flattened: pool index per item, distinct ids");
    printf("  catalog items: 0x%04X 0x%04X ... 0x%04X\n", sd->catalog_items[0], sd->catalog_items[1],
           sd->catalog_items[sd->catalog_count - 1]);
  }

  printf("== items\n");
  poll_until(has_2_items, 5000);
  poll_for(500);
  check(items_are(start_items, 2), "start_inventory on connect");

  request("send", 15000);
  poll_until(has_3_items, 5000);
  poll_for(500);
  check(items_are(after_send, 3), "/send appends one item");

  printf("== reconnect\n");
  // Server restarts without a save, so it only knows start_inventory again:
  // the list must be replaced (index 0), not appended to.
  request("restart", 60000);
  poll_until(is_not_connected, 5000);
  check(poll_until(is_connected, 60000), "reconnected");
  poll_until(has_2_items, 5000);
  poll_for(1000);
  check(items_are(start_items, 2), "full resend replaces the list");

  printf("== locations\n");
  // Single-player seed, so the location's item is ours: one more item each time the server
  // takes the check. The script waits for the expected count of server log lines, then
  // makes sure no extra ones follow.
  ap_send_location(ID_LOC_START1);
  ap_send_location(ID_LOC_START1); // repeat is harmless (the server would dedup anyway)
  check(request_ok("expect_loc_1", 15000), "server got the location once");
  poll_until(has_3_items, 5000);
  check(ap_getitemcount() == 3, "location's item received");
  check(ap_getitem_sender(2) == 1, "sender: our own slot (single player)");
  check(ap_getitem_sender(3) == -1, "sender: out of range = -1");
  {
    char name[32] = "";
    check(ap_player_name(1, name, sizeof(name)) && strcmp(name, "RigSlot") == 0, "player name of slot 1");
    check(ap_player_name(1, name, 4) && strcmp(name, "Rig") == 0, "player name truncated to len - 1");
  }
  printf("== highest checked\n");
  check(ap_highest_checked(ID_FAVOR + 1, ID_FAVOR_LAST) == ID_FAVOR, "no favors yet: first - 1");
  check(!ap_location_checked(ID_FAVOR + 3), "location_checked: Favor 3 not yet");
  ap_send_location(ID_FAVOR + 3);
  check(ap_highest_checked(ID_FAVOR + 1, ID_FAVOR_LAST) == ID_FAVOR + 3, "sent this session counts at once");
  check(ap_location_checked(ID_FAVOR + 3), "location_checked: sent this session counts at once");
  check(request_ok("expect_favor3_1", 15000), "server got Favor 3");
  {
    // Batch form: all sent this session (no server answer needed)
    static const int64_t ids[] = { ID_FAVOR + 2, ID_FAVOR + 3, ID_LOC_START1 };
    uint8_t out[4] = { 9, 9, 9, 9 };
    ap_locations_checked(ids, 3, out);
    check(out[0] == 0 && out[1] == 1 && out[2] == 1 && out[3] == 9, "locations_checked: session ids, n respected");
    ap_locations_checked(ids, 0, out + 3);
    check(out[3] == 9, "locations_checked: n = 0 writes nothing");
  }

  // Restarted server forgot both (no save): the client must resend them on connect
  request("restart", 60000);
  poll_until(is_not_connected, 5000);
  check(poll_until(is_connected, 60000), "reconnected");
  check(request_ok("expect_loc_2", 15000), "location resent on reconnect");
  check(request_ok("expect_favor3_2", 15000), "Favor 3 resent on reconnect");

  ap_stop();
  printf("== %d failed\n", fails);
  return fails;
}
