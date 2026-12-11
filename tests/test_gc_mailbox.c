// The GameCube mailbox header (gc/include/gc_ap_mailbox.h) as gc_client.py's H_* constants see it: this half
// writes every header field's offset to out/gc_mailbox.txt; gc/check_slotdata.py compares (run.sh).
// The PC compiler lays it out like MWCC: all u32 / char fields, no 8-byte types.
#include "test.h"
#include "gc_ap_mailbox.h"
#include <stddef.h>
#include <stdio.h>

#define OFS(field) fprintf(o, "%s %u\n", #field, (unsigned)offsetof(gc_ap_mailbox, field))

int main(void) {
  FILE* o = fopen("gc_mailbox.txt", "w");
  OFS(version); OFS(size); OFS(items_off); OFS(items_max); OFS(checked_off); OFS(checked_max); OFS(send_off);
  OFS(send_max); OFS(slotdata_off); OFS(slotdata_size); OFS(slotdata_len); OFS(toasts_off); OFS(toast_max);
  OFS(toast_len); OFS(names_off); OFS(name_max); OFS(name_len); OFS(game_tick); OFS(send_head); OFS(goal);
  OFS(toast_tail); OFS(client_tick); OFS(client_state); OFS(send_tail); OFS(item_count); OFS(checked_count);
  OFS(slotdata_ready); OFS(toast_head); OFS(team); OFS(slot); OFS(gset_off); OFS(gset_max); OFS(gset_game_gen);
  OFS(gset_client_gen); OFS(hint_off); OFS(hint_name_len); OFS(hint_req); OFS(hint_req_done); OFS(hint_eligible);
  OFS(diag_off); OFS(diag_size); OFS(log_off); OFS(log_max); OFS(log_len);
  // DeathLink (v7)
  OFS(death_off); OFS(death_max); OFS(death_name_len); OFS(death_cause_len); OFS(death_head); OFS(death_tail);
  OFS(death_req); OFS(death_req_off); OFS(death_req_len);
  OFS(seed); OFS(status); OFS(host); OFS(slotname);
  OFS(hint);
  OFS(death); OFS(death_cause);
  // gc_ap_diag: every fixed field as u32 words in order (gc_diag.FIELDS), log_head last
  fprintf(o, "diag_fixed %u\n", (unsigned)offsetof(gc_ap_diag, log));
  fprintf(o, "diag_log_head %u\n", (unsigned)offsetof(gc_ap_diag, log_head));
  fprintf(o, "diag_hang %u\n", (unsigned)offsetof(gc_ap_diag, hang));
  fprintf(o, "diag_crash_seq %u\n", (unsigned)offsetof(gc_ap_diag, crash_seq));
  fprintf(o, "diag_crash %u\n", (unsigned)offsetof(gc_ap_diag, crash));
  fprintf(o, "diag_play_tick %u\n", (unsigned)offsetof(gc_ap_diag, play_tick));
  fprintf(o, "diag_test %u\n", (unsigned)offsetof(gc_ap_diag, test));
  fprintf(o, "log_line %u\n", (unsigned)sizeof(gc_ap_diag_line));
  fprintf(o, "item_size %u\n", (unsigned)sizeof(gc_ap_item));
  fprintf(o, "death_size %u\n", (unsigned)sizeof(gc_ap_death));
  fprintf(o, "gset_num %u\n", (unsigned)GC_AP_GSET_NUM);
  fclose(o);
  CHECK(sizeof(gc_ap_item) == 8);
  CHECK(sizeof(gc_ap_death) == GC_AP_DEATH_NAME_LEN + GC_AP_DEATH_CAUSE_LEN);
  TEST_DONE();
}
