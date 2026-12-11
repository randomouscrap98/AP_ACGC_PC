// pc/src/pc_ap_villagers.c: blacklist + starting pool applied to npc_grow_list, starter pick.
#include "test.h"
#include "../../pc/src/pc_ap_villagers.c"
#include "../../src/data/npc/grow_list.c"

void ap_log_write(const char* level, const char* fmt, ...) { (void)level; (void)fmt; }

#include <stdlib.h>

// stubs: slot_data, RNG, log; looks table is fake (idx % 6) so personalities are easy to reason about
static ap_slotdata t_sd;
const ap_slotdata* ap_getslotdata(void) { return &t_sd; }
u8 npc_looks_table[NPC_NUM + 2];
f32 fqrand(void) { return (f32)(rand() % 10000) / 10000.0f; }
void OSReport(const char* fmt, ...) { (void)fmt; }

static s8 t_shipped[NPC_NUM];

static void reset(void) {
  memcpy(npc_grow_list, t_shipped, NPC_NUM);
  l_orig_saved = FALSE;
  memset(&t_sd, 0, sizeof(t_sd));
  t_sd.valid = 1;
}

static int can_live(int i) { return t_shipped[i] == mNpc_GROW_STARTER || t_shipped[i] == mNpc_GROW_MOVE_IN; }

// Mirror of mNpc_DecideLivingNpcMax's loop with the TARGET_PC hooks (m_npc.c); returns villagers placed
static int t_placed[NPC_NUM];
static int sim_decide(int count) {
  int perm[NPC_NUM];
  int i, j, tmp, placed = 0;
  int looks_bitfield = 0;
  for (i = 0; i < NPC_NUM; i++) perm[i] = i;
  for (i = NPC_NUM - 1; i > 0; i--) { j = rand() % (i + 1); tmp = perm[i]; perm[i] = perm[j]; perm[j] = tmp; }
  int any_looks = pc_ap_villagers_pick_starters(count);
  i = 0;
  while (count != 0) {
    if (i >= NPC_NUM) break;
    int idx = perm[i];
    if (npc_grow_list[idx] == mNpc_GROW_STARTER) {
      int looks = npc_looks_table[idx];
      if (any_looks || ((looks_bitfield >> looks) & 1) == 0) {
        looks_bitfield |= 1 << looks;
        t_placed[placed++] = idx;
        count--;
      }
    }
    i++;
  }
  return placed;
}

static int count_grow(int value) {
  int n = 0;
  for (int i = 0; i < NPC_NUM; i++) n += npc_grow_list[i] == value;
  return n;
}

static void test_no_blacklist(void) {
  reset();
  pc_ap_villagers_apply();
  CHECK(memcmp(npc_grow_list, t_shipped, NPC_NUM) == 0);
  CHECK(pc_ap_villagers_pick_starters(6) == FALSE);
  CHECK(memcmp(npc_grow_list, t_shipped, NPC_NUM) == 0);
}

static void test_invalid_slotdata(void) {
  reset();
  t_sd.villager_blacklist[0] = 1;
  t_sd.valid = 0;
  pc_ap_villagers_apply();
  CHECK(memcmp(npc_grow_list, t_shipped, NPC_NUM) == 0);
}

// Only one personality left: 6 starters, all of it, all different villagers
static void test_one_personality(void) {
  reset();
  for (int i = 0; i < NPC_NUM; i++) t_sd.villager_blacklist[i] = can_live(i) && npc_looks_table[i] != 2;
  pc_ap_villagers_apply();
  for (int i = 0; i < NPC_NUM; i++) {
    if (t_sd.villager_blacklist[i]) CHECK(npc_grow_list[i] == PC_AP_GROW_NEVER);
  }
  CHECK(sim_decide(6) == 6);
  for (int k = 0; k < 6; k++) {
    CHECK(npc_looks_table[t_placed[k]] == 2);
    for (int m = 0; m < k; m++) CHECK(t_placed[k] != t_placed[m]);
  }
}

// Every shipped starter of personality 0 blacklisted: a move-in of it still starts
static void test_individual_empties_starters(void) {
  reset();
  for (int i = 0; i < NPC_NUM; i++) t_sd.villager_blacklist[i] = t_shipped[i] == mNpc_GROW_STARTER && npc_looks_table[i] == 0;
  pc_ap_villagers_apply();
  CHECK(sim_decide(6) == 6);
  int seen = 0;
  for (int k = 0; k < 6; k++) {
    seen |= 1 << npc_looks_table[t_placed[k]];
    CHECK(!t_sd.villager_blacklist[t_placed[k]]);
  }
  CHECK(seen == 0x3F); // one of each personality, like vanilla
}

// Islanders can't be blacklisted (ignored, island keeps them); everything else stays
static void test_islander_ignored(void) {
  reset();
  int islander = -1;
  for (int i = 0; i < NPC_NUM && islander == -1; i++) if (t_shipped[i] == mNpc_GROW_ISLANDER) islander = i;
  CHECK(islander != -1);
  t_sd.villager_blacklist[islander] = 1;
  pc_ap_villagers_apply();
  CHECK(memcmp(npc_grow_list, t_shipped, NPC_NUM) == 0);
  CHECK(pc_ap_villagers_pick_starters(6) == FALSE);
}

// Too few allowed (apworld stops this): no read past the table, places what it can
static void test_not_enough(void) {
  reset();
  int left = 0;
  for (int i = 0; i < NPC_NUM; i++) {
    t_sd.villager_blacklist[i] = can_live(i);
    if (can_live(i) && left < 3) { t_sd.villager_blacklist[i] = 0; left++; }
  }
  pc_ap_villagers_apply();
  CHECK(sim_decide(6) == 3);
}

// Applying again starts from the shipped list (another blacklist, or none)
static void test_reapply(void) {
  reset();
  for (int i = 0; i < NPC_NUM; i++) t_sd.villager_blacklist[i] = can_live(i) && npc_looks_table[i] == 1;
  pc_ap_villagers_apply();
  sim_decide(6);
  memset(t_sd.villager_blacklist, 0, sizeof(t_sd.villager_blacklist));
  pc_ap_villagers_apply();
  CHECK(memcmp(npc_grow_list, t_shipped, NPC_NUM) == 0);
}

// Picking again (another new town) still leaves exactly count starters
static void test_pick_twice(void) {
  reset();
  t_sd.villager_blacklist[0] = 1;
  pc_ap_villagers_apply();
  pc_ap_villagers_pick_starters(6);
  pc_ap_villagers_pick_starters(6);
  CHECK(count_grow(mNpc_GROW_STARTER) == 6);
  CHECK(count_grow(PC_AP_GROW_NEVER) == 1);
}

static int placed_has(int n, int idx) {
  for (int k = 0; k < n; k++) if (t_placed[k] == idx) return 1;
  return 0;
}

// First n villagers (in index order) that can live in town
static void first_villagers(int* out, int n) {
  for (int i = 0, k = 0; i < NPC_NUM && k < n; i++) if (can_live(i)) out[k++] = i;
}

// Small pool, no blacklist: both always start, the other 4 fill the missing personalities
static void test_small_pool(void) {
  int v[2];
  for (int run = 0; run < 50; run++) {
    reset();
    first_villagers(v, 2);
    t_sd.starting_villagers[v[0]] = 1;
    t_sd.starting_villagers[v[1]] = 1;
    pc_ap_villagers_apply();
    CHECK(sim_decide(6) == 6);
    CHECK(placed_has(6, v[0]) && placed_has(6, v[1]));
  }
  // same personality twice: kept both, the others still fill 4 more personalities
  reset();
  int same[2], k = 0;
  for (int i = 0; i < NPC_NUM && k < 2; i++) if (can_live(i) && npc_looks_table[i] == 3) same[k++] = i;
  t_sd.starting_villagers[same[0]] = 1;
  t_sd.starting_villagers[same[1]] = 1;
  pc_ap_villagers_apply();
  CHECK(sim_decide(6) == 6);
  CHECK(placed_has(6, same[0]) && placed_has(6, same[1]));
  int seen = 0;
  for (k = 0; k < 6; k++) seen |= 1 << npc_looks_table[t_placed[k]];
  CHECK(__builtin_popcount(seen) == 5 && (seen & (1 << 3))); // 5 personalities: one left out
}

// Big pool: every starter comes from it, spread over its personalities
static void test_big_pool(void) {
  int v[10];
  for (int run = 0; run < 50; run++) {
    reset();
    first_villagers(v, 10);
    for (int k = 0; k < 10; k++) t_sd.starting_villagers[v[k]] = 1;
    pc_ap_villagers_apply();
    CHECK(sim_decide(6) == 6);
    int seen = 0;
    for (int k = 0; k < 6; k++) {
      CHECK(t_sd.starting_villagers[t_placed[k]]);
      seen |= 1 << npc_looks_table[t_placed[k]];
    }
    CHECK(seen == 0x3F); // first 10 by index cover all 6 personalities with the fake looks table
  }
}

// In both lists: the blacklist wins (never starts, never moves in)
static void test_blacklist_beats_pool(void) {
  int v[2];
  reset();
  first_villagers(v, 2);
  t_sd.starting_villagers[v[0]] = 1;
  t_sd.starting_villagers[v[1]] = 1;
  t_sd.villager_blacklist[v[0]] = 1;
  pc_ap_villagers_apply();
  CHECK(npc_grow_list[v[0]] == PC_AP_GROW_NEVER);
  CHECK(sim_decide(6) == 6);
  CHECK(!placed_has(6, v[0]) && placed_has(6, v[1]));
}

int main(void) {
  srand(1234);
  for (int i = 0; i < NPC_NUM; i++) npc_looks_table[i] = i % mNpc_LOOKS_NUM;
  memcpy(t_shipped, npc_grow_list, NPC_NUM);
  test_no_blacklist();
  test_invalid_slotdata();
  test_one_personality();
  test_individual_empties_starters();
  test_islander_ignored();
  test_not_enough();
  test_reapply();
  test_pick_twice();
  test_small_pool();
  test_big_pool();
  test_blacklist_beats_pool();
  TEST_DONE();
}
