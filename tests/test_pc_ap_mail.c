// pc/src/pc_ap_mail.c: config from slot_data, letter fields, NULL home, full mailbox.
#include "test.h"
int pc_ap_kk_aircheck_ap(void) { return 0; }
#include "../../pc/src/pc_ap_strings.c"
#include "../../pc/src/pc_ap_mail.c"

// stubs for pc_ap_strings.c (game + facade)
static f32 t_fqrand; // returned by the fqrand stub
int pc_ap_loan_amount(int loan) { return 0; }
void pc_menu_fixtext(char* text) {} // text stays ASCII
void mem_clear(u8* dst, size_t size, u8 val) { memset(dst, val, size); }
void ap_log_write(const char* level, const char* fmt, ...) {}
int pc_ap_time_frozen(void) { return 0; }
int pc_ap_qol_short_shop_talk(void) { return 0; }
int pc_ap_house_permit_pending(void) { return 0; }

// game mail/private functions, reduced to what pc_ap_mail.c relies on
f32 fqrand(void) { return t_fqrand; }
int mMl_chk_mail_free_space(Mail_c* mail, int num) {
  for (int i = 0; i < num; i++) if (mail[i].content.font == 0xFF) return i;
  return -1;
}
void mMl_clear_mail(Mail_c* mail) { memset(mail, 0, sizeof(*mail)); mail->content.font = -1; }
void mMl_copy_mail(Mail_c* dst, Mail_c* src) { memcpy(dst, src, sizeof(*dst)); }
void mPr_CopyPersonalID(PersonalID_c* dst, PersonalID_c* src) { memcpy(dst, src, sizeof(*dst)); }
void mPr_ClearPersonalID(PersonalID_c* pid) { memset(pid, 0, sizeof(*pid)); }
void mPr_CopyPlayerName(u8* dst, u8* src) { memcpy(dst, src, PLAYER_NAME_LEN); }

static mHm_hs_c t_home;
static Private_c t_priv;

static void reset(void) {
  for (int i = 0; i < HOME_MAILBOX_SIZE; i++) mMl_clear_mail(&t_home.mailbox[i]);
  memset(&t_priv, 0, sizeof(t_priv));
  memcpy(t_priv.player_ID.player_name, "Tester  ", PLAYER_NAME_LEN);
  t_priv.player_ID.player_id = 0x1234;
}

static void make(pc_ap_mail* m) {
  static ap_slotdata sd;
  memset(&sd, 0, sizeof(sd));
  sd.valid = 1;
  snprintf(sd.letter_sender, sizeof(sd.letter_sender), "%s", "Archipelago");
  sd.letter_paper = 42;
  memset(m, 0x55, sizeof(*m)); // init must not leave garbage
  pc_ap_mail_init(m, &sd);
}

static void test_init(void) {
  pc_ap_mail m;
  make(&m);
  CHECK_STR(m.sender, "Archipelago");
  CHECK(m.paper == 42);
}

static void test_send(void) {
  pc_ap_mail m;
  make(&m);
  reset();
  t_home.mailbox[0].content.font = mMl_FONT_RECV; // slot 0 taken: goes in slot 1
  CHECK(pc_ap_mail_send(&m, &t_home, &t_priv, "Hi\nthere", 0x2345) == 1);

  Mail_c* mail = &t_home.mailbox[1];
  CHECK(memcmp(mail->content.header, "Dear ,", 6) == 0);
  CHECK(mail->content.header_back_start == 5);
  CHECK(memcmp(mail->content.body, "Hi", 2) == 0);
  CHECK(mail->content.body[2] == CHAR_NEW_LINE);
  CHECK(memcmp(mail->content.body + 3, "there", 5) == 0);
  CHECK(mail->content.body[8] == CHAR_SPACE);
  CHECK(memcmp(mail->content.footer, "Archipelago", 11) == 0);
  CHECK(mail->content.font == mMl_FONT_RECV);
  CHECK(mail->content.mail_type == mMl_TYPE_MAIL);
  CHECK(mail->content.paper_type == 42);
  CHECK(memcmp(&mail->header.recipient.personalID, &t_priv.player_ID, sizeof(PersonalID_c)) == 0);
  CHECK(mail->header.recipient.type == mMl_NAME_TYPE_PLAYER);
  CHECK(memcmp(mail->header.sender.personalID.player_name, "AP      ", PLAYER_NAME_LEN) == 0);
  CHECK(mail->header.sender.type == mMl_NAME_TYPE_MUSEUM);
  CHECK(mail->present == 0x2345);
  CHECK(t_home.mailbox[2].content.font == 0xFF); // only one slot used
}

static void test_not_delivered(void) {
  pc_ap_mail m;
  make(&m);
  reset();
  CHECK(pc_ap_mail_send(&m, NULL, &t_priv, "x", EMPTY_NO) == 0);
  CHECK(pc_ap_mail_send(&m, &t_home, NULL, "x", EMPTY_NO) == 0);
  CHECK(t_home.mailbox[0].content.font == 0xFF);

  for (int i = 0; i < HOME_MAILBOX_SIZE; i++) t_home.mailbox[i].content.font = mMl_FONT_RECV;
  static Mail_c before[HOME_MAILBOX_SIZE];
  memcpy(before, t_home.mailbox, sizeof(before));
  CHECK(pc_ap_mail_send(&m, &t_home, &t_priv, "x", EMPTY_NO) == 0);
  CHECK(memcmp(before, t_home.mailbox, sizeof(before)) == 0);
}

static void test_random_paper(void) {
  pc_ap_mail m;
  make(&m);
  m.paper = -1; // random_per_letter
  reset();
  static const f32 rolls[] = {0.0f, 0.5f, 0.999f};
  static const int want[] = {0, 32, 63};
  for (int i = 0; i < 3; i++) {
    t_fqrand = rolls[i];
    CHECK(pc_ap_mail_send(&m, &t_home, &t_priv, "x", EMPTY_NO) == 1);
    CHECK(t_home.mailbox[i].content.paper_type == want[i]);
  }
}

int main(void) {
  test_init();
  test_send();
  test_random_paper();
  test_not_delivered();
  TEST_DONE();
}
