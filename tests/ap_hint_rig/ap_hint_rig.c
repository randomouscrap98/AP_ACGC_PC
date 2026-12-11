// ap_hint_location against a live server: connect, ask for a hint on a missing location, wait until it is in the
// DLL's hint list (create_as_hint=2). Exit code = failures. Run by run.sh next to it.
#include "ap_archipelago.h"
#include "ap_info.h"
#include "ap_slotdata.h"

#include <stdio.h>
#include <string.h>
#include <windows.h>

static int fails;

static void check(int ok, const char* what) {
  printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
  fflush(stdout);
  if (!ok) { fails++; }
}

static int connected(void) { return ap_getconnectstate()->state == AP_CSTATE_CONNECTED && ap_my_slot() != 0; }

static int poll_until(int (*cond)(void), int timeout_ms) {
  for (int t = 0; t < timeout_ms; t += 10) {
    ap_poll();
    if (cond()) { return 1; }
    Sleep(10);
  }
  return cond();
}

// 1 if a hint on location exists with this slot as finder
static int hinted(int64_t location, int me, ap_hint* out) {
  ap_hint h;
  for (size_t i = 0; ap_hint_get(i, &h); i++) {
    if (h.location == location && h.finding == me) {
      if (out != NULL) { *out = h; }
      return 1;
    }
  }
  return 0;
}

int main(void) {
  static int64_t missing[512];
  int me;
  int64_t location = -1;
  ap_hint hint;

  ap_start();
  check(ap_getconnectstate()->state != AP_CSTATE_BADCONFIG, "ap_start");
  check(poll_until(connected, 30000), "connected");
  if (!connected()) {
    printf("  state %d, error \"%s\", refused \"%s\"\n", ap_getconnectstate()->state,
           ap_getconnectstate()->last_connect_error, ap_getconnectstate()->last_refuse_reason);
    return 1;
  }
  me = ap_my_slot();
  check(me != 0, "slot number");

  size_t n = ap_location_ids(0, missing, 512);
  printf("  %u missing location(s)\n", (unsigned)n);
  check(n > 0, "missing locations");
  for (size_t i = 0; i < n && i < 512; i++) {
    if (!hinted(missing[i], me, NULL)) {
      location = missing[i];
      break;
    }
  }
  check(location >= 0, "a missing, unhinted location");
  if (location < 0) { ap_stop(); return fails; }
  printf("  0x%llx\n", (long long)location);

  check(!hinted(location, me, NULL), "not hinted before");
  check(ap_hint_location(location) == 1, "ap_hint_location sent");
  check(poll_until((int (*)(void))connected, 10), "still connected");
  // poll until the hint list has it (the server's _read_hints_ update)
  int seen = 0;
  for (int t = 0; t < 15000; t += 10) {
    ap_poll();
    if (hinted(location, me, &hint)) { seen = 1; break; }
    Sleep(10);
  }
  check(seen, "hint arrived in ap_hint_get");
  if (seen) {
    printf("  hint: receiving %d, item %lld, location %lld, found %d\n", hint.receiving,
           (long long)hint.item, (long long)hint.location, hint.found);
    check(hint.receiving == me && hint.location == location && hint.finding == me, "hint fields");
    check(hint.item != 0, "hint item");
    check(!hint.found, "a new hint is not found");
  }
  ap_stop();
  printf("== %d failed\n", fails);
  return fails;
}
