// pc/src/pc_ap_go_mode.c: the "Go mode" checklist from plain inputs: one total per goal that isn't done, in goal
// order, the house chain once and only its next step, K.K. once all are met, "Done!" once the goal is sent.
#include "test.h"
#include "../../pc/src/pc_ap_go_mode.c"

// the game's helper, simplified: the test's loan amounts are below a million
void pc_comma_number(char* out, size_t maxsize, int number) {
  if (number >= 1000) {
    snprintf(out, maxsize, "%d,%03d", number / 1000, number % 1000);
  } else {
    snprintf(out, maxsize, "%d", number);
  }
}

static pc_ap_go_mode_line t_lines[PC_AP_GO_MODE_MAX];
static pc_ap_go_mode_in t_in;

static void base(int goals) {
  memset(&t_in, 0, sizeof(t_in));
  t_in.goals = goals;
}

// Texts of the built lines, joined with "|"
static const char* lines(void) {
  static char out[512];
  int n = pc_ap_go_mode_build(&t_in, t_lines, PC_AP_GO_MODE_MAX);
  out[0] = 0;
  for (int i = 0; i < n; i++) {
    if (i) strcat(out, "|");
    strcat(out, t_lines[i].text);
  }
  return out;
}

static void test_house_chain(void) {
  // Statue goal, Large loan (stage 3), 12,300 Bells still owed
  base(AP_GOAL_STATUE);
  t_in.house_stage = 3;
  t_in.loan = 12300;
  CHECK_STR(lines(), "Pay off loan 4 of 5 (12,300 Bells)");
  CHECK(t_lines[0].kind == PC_AP_GO_MODE_TODO);

  // Just built: loan 0 until Nook names the new one
  t_in.loan = 0;
  t_in.house_renew = 1;
  CHECK_STR(lines(), "Talk to Tom Nook about the house");

  // Upgrade ordered, next day
  t_in.house_renew = 0;
  t_in.house_ordered = 1;
  CHECK_STR(lines(), "Wait for your new house");
  CHECK(t_lines[0].kind == PC_AP_GO_MODE_TODO);

  // Basement ordered is a house order too
  t_in.house_ordered = 0;
  t_in.basement_ordered = 1;
  CHECK_STR(lines(), "Wait for your new house");

  // Loan paid, house item in hand: ask him
  t_in.basement_ordered = 0;
  t_in.house_offer_allowed = 1;
  CHECK_STR(lines(), "Ask Tom Nook to upgrade");

  // No Progressive House for it yet
  t_in.house_offer_allowed = 0;
  CHECK_STR(lines(), "Receive Progressive House (4 of 4)");
  CHECK(t_lines[0].kind == PC_AP_GO_MODE_TODO);

  // Upper house, all loans paid: the statue is ordered from him (the goal completes at the order)
  t_in.house_stage = 4;
  t_in.house_offer_allowed = 1;
  CHECK_STR(lines(), "Ask Tom Nook for your statue");
  t_in.statue_done = 1;
  CHECK_STR(lines(), "");

  // The chain shows once, shared with the set goals
  base(AP_GOAL_STATUE | AP_GOAL_FURNITURE_SET);
  t_in.house_stage = 1;
  t_in.loan = 100; // Bell Credits stop at the last 100
  t_in.set_count = 5;
  int n = pc_ap_go_mode_build(&t_in, t_lines, PC_AP_GO_MODE_MAX);
  int loans = 0;
  for (int i = 0; i < n; i++) {
    loans += strstr(t_lines[i].text, "Pay off loan") != NULL;
  }
  CHECK(loans == 1);
  CHECK(strstr(lines(), "Pay off loan 2 of 5 (100 Bells)") != NULL);
}

static void test_set_goals_chain(void) {
  // Set goal only: the basement is its chain. After it, no chain.
  base(AP_GOAL_FURNITURE_SET);
  t_in.set_count = 5;
  t_in.loan = 0;
  t_in.house_stage = 1;
  t_in.house_offer_allowed = 1;
  CHECK_STR(lines(), "Ask Tom Nook to upgrade");
  t_in.has_basement = 1;
  CHECK_STR(lines(), "");
}

static void test_museum(void) {
  base(AP_GOAL_MUSEUM);
  t_in.museum_goal = 40;
  t_in.museum_received = 35;
  CHECK_STR(lines(), "Receive 5 more museum items");
  CHECK(t_lines[0].kind == PC_AP_GO_MODE_TODO);
  t_in.museum_received = 40;
  CHECK_STR(lines(), "");
}

static void test_froggy(void) {
  base(AP_GOAL_FROGGY);
  CHECK_STR(lines(), "Find the froggy chair");
  CHECK(t_lines[0].kind == PC_AP_GO_MODE_TODO);
  t_in.froggy = 1;
  CHECK_STR(lines(), "");
}

static void test_catalog(void) {
  // The goal's total, whatever the open pools hold
  base(AP_GOAL_CATALOG);
  t_in.catalog_goal = 128;
  t_in.catalog_registered = 30;
  CHECK_STR(lines(), "Register 98 more catalog items");
  t_in.catalog_registered = 128;
  CHECK_STR(lines(), "");
}

static void test_sets(void) {
  // Pieces / copies missing from the house, received or not
  base(AP_GOAL_FURNITURE_SET);
  t_in.set_count = 10;
  t_in.set_left = 5;
  t_in.has_basement = 1;
  CHECK_STR(lines(), "Place 5 more set pieces");

  base(AP_GOAL_CHESS_SET);
  t_in.chess_on = 1;
  t_in.chess_left = 14;
  t_in.has_basement = 1;
  CHECK_STR(lines(), "Place 14 more chess pieces");
  t_in.chess_left = 0;
  CHECK_STR(lines(), "");
}

static void test_music(void) {
  base(AP_GOAL_RADIO);
  t_in.radio_goal = 10;
  t_in.radio_listened = 4;
  CHECK_STR(lines(), "Listen to 6 more songs");
  t_in.radio_listened = 10;
  CHECK_STR(lines(), "");
}

static void test_goals_left(void) {
  base(AP_GOAL_STATUE | AP_GOAL_MUSEUM | AP_GOAL_FURNITURE_SET | AP_GOAL_RADIO);
  t_in.museum_goal = 10;
  t_in.museum_received = 10; // done
  t_in.set_count = 5;
  t_in.set_left = 0;         // pieces done, but no basement yet
  t_in.radio_goal = 5;
  t_in.radio_listened = 1;
  CHECK(pc_ap_go_mode_goals_left(&t_in) == 3); // statue, set (basement), music
  t_in.has_basement = 1;
  t_in.statue_done = 1;
  t_in.radio_listened = 5;
  CHECK(pc_ap_go_mode_goals_left(&t_in) == 0);
}

static void test_kk_and_done(void) {
  // Everything done, not sent: K.K.'s Saturday night song sends the goal
  base(AP_GOAL_FROGGY);
  t_in.froggy = 1;
  t_in.goals_done = 1;
  CHECK_STR(lines(), "Listen to K.K. (Saturday night)");
  // Timesanity without Evening / Night: also a wait
  t_in.time_frozen = 1;
  t_in.slots_owned = 0x03; // Morning + Day
  CHECK_STR(lines(), "Listen to K.K. (Saturday night)|Need Evening or Night Hours for K.K.");
  t_in.slots_owned = 0x04; // Evening
  CHECK_STR(lines(), "Listen to K.K. (Saturday night)");
  // Instant Goal Release sends it by itself
  t_in.slots_owned = 0x03;
  t_in.instant_release = 1;
  CHECK_STR(lines(), "");
  // Sent: the one gold line
  t_in.instant_release = 0;
  t_in.goal_sent = 1;
  CHECK_STR(lines(), "Done!");
  CHECK(t_lines[0].kind == PC_AP_GO_MODE_DONE);

  // Goal order, no K.K. line before every goal is met
  base(AP_GOAL_FROGGY | AP_GOAL_MUSEUM);
  t_in.museum_goal = 10;
  t_in.museum_received = 9;
  CHECK_STR(lines(), "Receive 1 more museum items|Find the froggy chair");
}

static void test_order_and_limit(void) {
  base(AP_GOAL_FROGGY | AP_GOAL_MUSEUM | AP_GOAL_CATALOG);
  t_in.museum_goal = 10;
  t_in.museum_received = 1;
  t_in.catalog_goal = 10;
  t_in.catalog_registered = 1;
  CHECK_STR(lines(), "Receive 9 more museum items|Find the froggy chair|Register 9 more catalog items");
  // Cut at max
  int n = pc_ap_go_mode_build(&t_in, t_lines, 2);
  CHECK(n == 2);
  CHECK_STR(t_lines[1].text, "Find the froggy chair");

  // No goals: nothing to say
  base(0);
  CHECK_STR(lines(), "");
}

int main(void) {
  test_house_chain();
  test_set_goals_chain();
  test_museum();
  test_froggy();
  test_catalog();
  test_sets();
  test_music();
  test_goals_left();
  test_kk_and_done();
  test_order_and_limit();
  TEST_DONE();
}
