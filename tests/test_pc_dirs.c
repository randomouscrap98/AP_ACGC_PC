// pc/src/pc_dirs.c: card paths, save root, mkdir_p, filename check, save backups + commit.
#include "test.h"
#include "../../pc/src/pc_dirs.c"

#include <sys/stat.h>

static int is_dir(const char* p) {
  struct stat st;
  return stat(p, &st) == 0 && (st.st_mode & S_IFDIR);
}

static void test_filename_safe(void) {
  // names the game actually uses
  CHECK(pc_card_filename_safe("DobutsunomoriP_MURA.gci"));
  CHECK(pc_card_filename_safe("DobutsunomoriP_F_SAVE~"));
  CHECK(pc_card_filename_safe("12345678901234567890123456789012")); // 32 = max
  // not device names
  CHECK(pc_card_filename_safe("CONSOLE"));
  CHECK(pc_card_filename_safe("COM0"));
  CHECK(pc_card_filename_safe("LPT10"));

  CHECK(!pc_card_filename_safe(NULL));
  CHECK(!pc_card_filename_safe(""));
  CHECK(!pc_card_filename_safe("123456789012345678901234567890123")); // 33
  CHECK(!pc_card_filename_safe("a..b"));
  CHECK(!pc_card_filename_safe("x/y"));
  CHECK(!pc_card_filename_safe("x\\y"));
  CHECK(!pc_card_filename_safe("a:b"));
  CHECK(!pc_card_filename_safe("a*b"));
  CHECK(!pc_card_filename_safe("a\tb"));
  CHECK(!pc_card_filename_safe("foo."));
  CHECK(!pc_card_filename_safe("foo "));
  CHECK(!pc_card_filename_safe("nul"));
  CHECK(!pc_card_filename_safe("nul.gci"));
  CHECK(!pc_card_filename_safe("Aux.txt"));
  CHECK(!pc_card_filename_safe("COM3"));
  CHECK(!pc_card_filename_safe("lpt9.x"));
}

static void test_paths(void) {
  char buf[PC_PATHSIZE];

  // set_root_ap: saves/ap_<seed>_<team>_<player>
  pc_card_dir_set_root_ap("abc", 0, 1);
  pc_save_root_file_out(buf, sizeof(buf), "f.ini");
  CHECK_STR(buf, "saves/ap_abc_0_1/f.ini");

  // force_root: every later set_root_ap uses that folder, whatever the seed (last: it can't be undone)
  pc_card_dir_force_root("tmp_dirs/root");
  pc_card_dir_set_root_ap("other", 0, 2);
  pc_card_dir_out(0, buf, sizeof(buf));
  CHECK_STR(buf, "tmp_dirs/root/card_a");
  pc_card_dir_out(1, buf, sizeof(buf));
  CHECK_STR(buf, "tmp_dirs/root/card_b");
  pc_card_dir_out(7, buf, sizeof(buf)); // unknown chan -> card_a
  CHECK_STR(buf, "tmp_dirs/root/card_a");
  pc_card_file_out(1, buf, sizeof(buf), "x.gci");
  CHECK_STR(buf, "tmp_dirs/root/card_b/x.gci");

  // set_root_ap creates both card dirs, parents included
  CHECK(is_dir("tmp_dirs/root/card_a"));
  CHECK(is_dir("tmp_dirs/root/card_b"));

  // truncates instead of overflowing
  {
    char small[8];
    pc_card_dir_out(0, small, sizeof(small));
    CHECK_STR(small, "tmp_dir");
  }
}

static void test_mkdir_p(void) {
  pc_mkdir_p("tmp_dirs/a/b/c");
  CHECK(is_dir("tmp_dirs/a/b/c"));
  pc_mkdir_p("tmp_dirs/a/b/c"); // already there, no harm
  CHECK(is_dir("tmp_dirs/a/b/c"));
  pc_mkdir_p("tmp_dirs\\w\\x"); // backslash separators
  CHECK(is_dir("tmp_dirs/w/x"));
  pc_mkdir_p("tmp_dirs/t/"); // trailing slash
  CHECK(is_dir("tmp_dirs/t"));
  pc_mkdir_p(""); // no crash
}

static void test_path_sanitize(void) {
  char p[64];
  strcpy(p, "saves/ap_12345678901234567890_0_1");
  pc_path_sanitize(p);
  CHECK_STR(p, "saves/ap_12345678901234567890_0_1"); // untouched
  strcpy(p, "saves/../x");
  pc_path_sanitize(p);
  CHECK_STR(p, "saves/__/x");
  strcpy(p, "C:\\a b.c*?");
  pc_path_sanitize(p);
  CHECK_STR(p, "C__a_b_c__");
  strcpy(p, "\xc3\xa9t\xc3\xa9"); // utf-8 bytes (high bit) too
  pc_path_sanitize(p);
  CHECK_STR(p, "__t__");
  p[0] = '\0';
  pc_path_sanitize(p);
  CHECK_STR(p, "");
}

// Save files for the commit tests: "<dir>/<name>[.bakN]" holding one short string ("" = missing)
static void put(const char* path, const char* text) {
  FILE* f = fopen(path, "wb");
  fputs(text, f);
  fclose(f);
}

static const char* get(const char* path) {
  static char buf[32];
  FILE* f = fopen(path, "rb");
  size_t n;
  if (f == NULL) return "";
  n = fread(buf, 1, sizeof(buf) - 1, f);
  fclose(f);
  buf[n] = 0;
  return buf;
}

static const char* bak(const char* path, int n) {
  static char p[64];
  snprintf(p, sizeof(p), "%s.bak%d", path, n);
  return get(p);
}

#define GCI "commit/gci"
#define GCI_TMP "commit/gci.tmp"
#define SIDE "commit/side"
#define SIDE_TMP "commit/side.tmp"

// One save: both temps written with text, then committed together
static int save_both(const char* text) {
  put(GCI_TMP, text);
  put(SIDE_TMP, text);
  return pc_save_commit(GCI_TMP, GCI, SIDE_TMP, SIDE);
}

// The GCI chain and the sidecar chain hold the same saves, slot by slot
static int chains_paired(void) {
  char a[32];
  int n;
  snprintf(a, sizeof(a), "%s", get(GCI));
  if (strcmp(a, get(SIDE)) != 0) return 0;
  for (n = 1; n <= PC_SAVE_MAX_BACKUPS; n++) {
    snprintf(a, sizeof(a), "%s", bak(GCI, n));
    if (strcmp(a, bak(SIDE, n)) != 0) return 0;
  }
  return 1;
}

static void test_save_commit(void) {
  pc_mkdir_p("commit");

  // First save: no backups yet
  CHECK(save_both("1"));
  CHECK_STR(get(GCI), "1");
  CHECK_STR(get(SIDE), "1");
  CHECK_STR(bak(GCI, 1), "");
  CHECK_STR(get(GCI_TMP), "");
  CHECK_STR(get(SIDE_TMP), "");

  // Rotation: newest in .bak1, the oldest falls off after PC_SAVE_MAX_BACKUPS
  CHECK(save_both("2"));
  CHECK(save_both("3"));
  CHECK(save_both("4"));
  CHECK(save_both("5"));
  CHECK_STR(get(GCI), "5");
  CHECK_STR(bak(GCI, 1), "4");
  CHECK_STR(bak(GCI, 3), "2");
  CHECK(chains_paired());

  // Main rename fails (its temp is missing): the last save is back in place, both chains still pair up
  put(SIDE_TMP, "6");
  CHECK(!pc_save_commit(GCI_TMP, GCI, SIDE_TMP, SIDE));
  CHECK_STR(get(GCI), "5");
  CHECK_STR(get(SIDE), "5");
  CHECK_STR(get(SIDE_TMP), "");
  CHECK(chains_paired());

  // Side rename fails: the save goes through, the sidecar is one save older (its .bak1 back in place)
  CHECK(save_both("7"));
  put(GCI_TMP, "8");
  CHECK(pc_save_commit(GCI_TMP, GCI, SIDE_TMP, SIDE));
  CHECK_STR(get(GCI), "8");
  CHECK_STR(get(SIDE), "7");

  // One file only
  put(GCI_TMP, "9");
  CHECK(pc_save_commit(GCI_TMP, GCI, NULL, NULL));
  CHECK_STR(get(GCI), "9");
  CHECK_STR(bak(GCI, 1), "8");
}

int main(void) {
  test_filename_safe();
  test_paths();
  test_mkdir_p();
  test_path_sanitize();
  test_save_commit();
  TEST_DONE();
}
