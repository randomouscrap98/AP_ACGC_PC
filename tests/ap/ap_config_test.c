// ap_config.ini handling of the real ap_client.dll (no server). Run by ap_config.sh in an empty dir.
#include <stdio.h>
#include <string.h>
#include "ap_archipelago.h"

static int fails = 0;
static void check(int ok, const char* what) {
  printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
  if (!ok) fails++;
}

static void write_file(const char* path, const char* text) {
  FILE* f = fopen(path, "wb");
  fputs(text, f);
  fclose(f);
}

// ap_start with this config ("" = no file), then expect state and (for BADCONFIG) the reason
static void run(const char* name, const char* config, int state, const char* reason) {
  const ap_connectstate* cs = ap_getconnectstate();
  char what[256];
  printf("== %s\n", name);
  remove(AP_CONFIGNAME);
  if (config[0]) write_file(AP_CONFIGNAME, config);
  ap_start();
  snprintf(what, sizeof(what), "state %d (got %d)", state, cs->state);
  check(cs->state == state, what);
  if (reason) {
    snprintf(what, sizeof(what), "reason \"%s\" (got \"%s\")", reason, cs->last_refuse_reason);
    check(strcmp(cs->last_refuse_reason, reason) == 0, what);
  }
}

int main(void) {
  const ap_config* cfg = ap_getconfig();
  FILE* f;

  run("missing file", "", AP_CSTATE_BADCONFIG, "fill in host and slotname");
  f = fopen(AP_CONFIGNAME, "rb");
  check(f != NULL, "template created");
  if (f) fclose(f);
  // the created template as it is
  ap_stop();
  ap_start();
  check(ap_getconnectstate()->state == AP_CSTATE_BADCONFIG &&
        strcmp(ap_getconnectstate()->last_refuse_reason, "fill in host and slotname") == 0,
        "unedited template: fill in host and slotname");
  ap_stop();

  run("spaces around =", "host = ws://localhost:1\nslotname = Me\npassword = \n", AP_CSTATE_CONNECTING, NULL);
  check(strcmp(cfg->host, "ws://localhost:1") == 0 && strcmp(cfg->slotname, "Me") == 0 && cfg->password[0] == 0,
        "host/slotname read, empty password");
  ap_stop();

  run("no password key", "host=ws://localhost:1\r\nslotname=Me\r\n", AP_CSTATE_CONNECTING, NULL);
  ap_stop();
  run("empty slotname", "host=ws://localhost:1\nslotname=\n", AP_CSTATE_BADCONFIG, "fill in host and slotname");
  run("no slotname", "host=ws://localhost:1\n", AP_CSTATE_BADCONFIG, "needs host and slotname, or offline");
  run("empty offline", "offline=\n", AP_CSTATE_BADCONFIG, "offline: empty");
  run("offline missing", "offline = nope.json\n", AP_CSTATE_BADCONFIG, "offline: file not found");
  write_file("bad.json", "{}");
  run("offline no seed", "offline=bad.json\n", AP_CSTATE_BADCONFIG,
      "offline: bad json or no seed");
  write_file("type.json", "{\"seed\": \"abc\", \"team\": \"x\"}");
  run("offline wrong type", "offline=type.json\n", AP_CSTATE_BADCONFIG, "offline: value of the wrong type");
  write_file("new.json", "{\"seed\": \"abc\", \"slot_data_version\": 9999}");
  run("offline newer", "offline=new.json\n", AP_CSTATE_BADCONFIG, "offline: needs a newer client");
  check(!ap_roomplayer_valid(&ap_getconnectstate()->roomplayer), "no session id");
  write_file("good.json", "{\"seed\": \"abc\"}");
  run("offline ok (commented host ignored)", ";host=x\noffline = good.json\n", AP_CSTATE_OFFLINE, NULL);
  check(strcmp(ap_getconnectstate()->roomplayer.seed, "abc") == 0, "seed from the file");
  ap_stop();

  // ap_start_offline straight from json text: no ap_config.ini read or created
  printf("== ap_start_offline\n");
  remove(AP_CONFIGNAME);
  check(ap_start_offline("{\"seed\": \"text\"}") == 0, "returns 0");
  check(ap_getconnectstate()->state == AP_CSTATE_OFFLINE, "offline");
  check(strcmp(ap_getconnectstate()->roomplayer.seed, "text") == 0, "seed from the text");
  f = fopen(AP_CONFIGNAME, "rb");
  check(f == NULL, "no ap_config.ini created");
  if (f) fclose(f);
  ap_stop();
  check(ap_start_offline("not json") != 0, "bad json: non-zero");
  check(ap_getconnectstate()->state == AP_CSTATE_BADCONFIG &&
        strcmp(ap_getconnectstate()->last_refuse_reason, "offline: bad json or no seed") == 0,
        "bad json: bad json or no seed");
  check(ap_start_offline("{\"seed\": \"again\"}") == 0 && ap_getconnectstate()->state == AP_CSTATE_OFFLINE &&
        ap_getconnectstate()->last_refuse_reason[0] == 0, "good after bad: offline, reason cleared");
  ap_stop();

  printf("== %d failed\n", fails);
  return fails;
}
