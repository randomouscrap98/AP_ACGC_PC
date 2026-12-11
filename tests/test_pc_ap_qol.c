// pc/src/pc_ap_qol.c: each QoL getter reads the right source (Settings > AP values, Settings > Gameplay
// (g_pc_settings), or slot_data for the logic ones), Easier Critter Catch amounts, cockroach clearing.
#include "test.h"
#include "../../pc/src/pc_ap_qol.c"

common_data_t common_data;

// stubs: slot_data, Settings > AP values
static ap_slotdata t_sd;
const ap_slotdata* ap_getslotdata(void) { return &t_sd; }
static int t_set[PC_AP_SET_NUM];
int pc_ap_setting(int id) { return t_set[id]; }
PCSettings g_pc_settings;
// Churn clod stubs: a fixed fqrand sequence, flat ground at y 5, effect calls recorded
#include <math.h>
static f32 t_rand_seq[8]; static int t_rand_i;
f32 fqrand(void) { return t_rand_seq[t_rand_i++ % 8]; }
f32 sin_s(s16 a) { return sinf(a * (3.14159265f / 32768.0f)); }
f32 cos_s(s16 a) { return cosf(a * (3.14159265f / 32768.0f)); }
f32 mCoBG_GetBgY_OnlyCenter_FromWpos2(xyz_t pos, f32 ofs) { (void)pos; return 5.0f + ofs; }
static int t_fx_n, t_fx_id; static xyz_t t_fx_pos; static s16 t_fx_angle, t_fx_arg1;
static void t_effect_make(int id, xyz_t pos, int prio, s16 angle, GAME* game, u16 item, s16 arg0, s16 arg1) {
  (void)prio; (void)game; (void)item; (void)arg0;
  t_fx_n++; t_fx_id = id; t_fx_pos = pos; t_fx_angle = angle; t_fx_arg1 = arg1;
}
static eEC_EffectControl_Clip_c t_effect_clip;

// m_room_type.c's mapping (all 4 facings of one furniture share the index)
int mRmTp_FtrItemNo2FtrIdx(mActor_name_t item) {
  if (!ITEM_IS_FTR(item)) return 0;
  return ITEM_NAME_GET_TYPE(item) == NAME_TYPE_FTR0 ? (item - FTR0_START) >> 2 : 0x400 + ((item - FTR1_START) >> 2);
}

static void reset(void) {
  memset(&t_sd, 0, sizeof(t_sd));
  memset(t_set, 0, sizeof(t_set));
  memset(&g_pc_settings, 0, sizeof(g_pc_settings));
}

// Getters fed by a Settings > AP toggle: on only with that setting, whatever slot_data says
static void test_settings_getters(void) {
  static const struct { int id; int (*get)(void); } cases[] = {
    { PC_AP_SET_NO_WEEDS, pc_ap_qol_no_weeds },
    { PC_AP_SET_MORE_FAVORS, pc_ap_qol_more_favors },
    { PC_AP_SET_VILLAGERS_DONT_LEAVE, pc_ap_qol_villagers_dont_leave },
    { PC_AP_SET_VILLAGERS_NEVER_SLEEP, pc_ap_qol_villagers_never_sleep },
    { PC_AP_SET_NO_FALLING_STALKS, pc_ap_qol_no_falling_stalks },
    { PC_AP_SET_SKIP_HRA_TALK, pc_ap_qol_skip_hra_talk },
    { PC_AP_SET_SHOP_NEVER_SELLS_OUT, pc_ap_qol_shop_never_sells_out },
  };
  const int n = (int)(sizeof(cases) / sizeof(cases[0]));
  for (int i = 0; i < n; i++) {
    reset();
    t_sd.valid = 1;
    CHECK(!cases[i].get());
    t_set[cases[i].id] = 1;
    CHECK(cases[i].get());
    // another setting doesn't turn it on
    t_set[cases[i].id] = 0;
    t_set[cases[(i + 1) % n].id] = 1;
    CHECK(!cases[i].get());
  }
}

// Getters fed by a Settings > Gameplay toggle (global, not per save): on only with that toggle, never from
// Settings > AP
static void test_gameplay_getters(void) {
  static const struct { int* set; int (*get)(void); } cases[] = {
    { &g_pc_settings.no_fishing_trash, pc_ap_qol_no_fishing_trash },
    { &g_pc_settings.short_shop_talk, pc_ap_qol_short_shop_talk },
    { &g_pc_settings.hidden_bug_hints, pc_ap_qol_hidden_bug_hints },
    { &g_pc_settings.hidden_item_hints, pc_ap_qol_hidden_item_hints },
  };
  const int n = (int)(sizeof(cases) / sizeof(cases[0]));
  for (int i = 0; i < n; i++) {
    reset();
    t_sd.valid = 1;
    for (int id = 0; id < PC_AP_SET_NUM; id++) t_set[id] = 1;
    CHECK(!cases[i].get());
    *cases[i].set = 1;
    CHECK(cases[i].get());
    // another toggle doesn't turn it on
    *cases[i].set = 0;
    *cases[(i + 1) % n].set = 1;
    CHECK(!cases[i].get());
  }
}

// Logic options straight from slot_data (not in Settings > AP), only once it's valid
static void test_slot_data_getters(void) {
  reset();
  t_sd.turnips_never_spoil = 1;
  t_sd.shops_always_open = 1;
  t_sd.skip_intro = 2;
  CHECK(!pc_ap_qol_turnips_never_spoil() && !pc_ap_qol_shops_always_open() && !pc_ap_qol_skip_intro());
  t_sd.valid = 1;
  CHECK(pc_ap_qol_turnips_never_spoil() && pc_ap_qol_shops_always_open() && pc_ap_qol_skip_intro());
  // settings don't feed them
  reset();
  t_sd.valid = 1;
  for (int id = 0; id < PC_AP_SET_NUM; id++) t_set[id] = 1;
  CHECK(!pc_ap_qol_turnips_never_spoil() && !pc_ap_qol_shops_always_open());
  // skip_intro: only "train and job" (2) skips; 0 off, 1 is unused by the apworld
  t_sd.skip_intro = 0;
  CHECK(!pc_ap_qol_skip_intro());
  t_sd.skip_intro = 1;
  CHECK(!pc_ap_qol_skip_intro());
}

static void test_easier_critter_catch(void) {
  reset();
  CHECK(pc_ap_qol_bite_window_bonus() == 0 && pc_ap_qol_bug_stress_scale() == 1.0f && pc_ap_qol_fish_run_scare());
  CHECK(!pc_ap_qol_sea_fish_face_shore());
  CHECK(pc_ap_qol_bee_speed_scale() == 1.0f);
  CHECK(pc_ap_qol_purple_butterfly_low() == 0);
  g_pc_settings.easier_critter_catch = 1;
  CHECK(pc_ap_qol_bite_window_bonus() == 60 && pc_ap_qol_bug_stress_scale() == 0.5f && !pc_ap_qol_fish_run_scare());
  CHECK(pc_ap_qol_sea_fish_face_shore());
  CHECK(pc_ap_qol_bee_speed_scale() == 0.5f);
  CHECK(pc_ap_qol_purple_butterfly_low() != 0);
}

static void test_cockroaches(void) {
  reset();
  for (int i = 0; i < PLAYER_NUM; i++) Save_Set(homes[i].goki.num, 5);
  Save_Set(island.cottage.goki.num, 3);
  pc_ap_qol_cockroaches(); // off: kept
  CHECK(Save_Get(homes[0].goki.num) == 5 && Save_Get(island.cottage.goki.num) == 3);
  g_pc_settings.no_cockroaches = 1;
  pc_ap_qol_cockroaches(); // on: every house and the island cottage
  for (int i = 0; i < PLAYER_NUM; i++) CHECK(Save_Get(homes[i].goki.num) == 0);
  CHECK(Save_Get(island.cottage.goki.num) == 0);
}

static void test_shop_follow_up(void) {
  CHECK(!pc_ap_qol_take_shop_follow_up());
  pc_ap_qol_set_shop_follow_up();
  CHECK(pc_ap_qol_take_shop_follow_up());
  CHECK(!pc_ap_qol_take_shop_follow_up()); // taken once
}

// Shop sparkle ring: only the totem poles, any facing; other furniture and non-furniture items not
static void test_sparkle_wide(void) {
  for (int idx = FTR_SUM_TOTEMP01; idx <= FTR_SUM_TOTEMP04; idx++) {
    for (int facing = 0; facing < 4; facing++) {
      CHECK(pc_ap_qol_sparkle_wide((mActor_name_t)(FTR0_START + (idx << 2) + facing)));
    }
  }
  CHECK(!pc_ap_qol_sparkle_wide((mActor_name_t)(FTR0_START + ((FTR_SUM_TOTEMP01 - 1) << 2))));
  CHECK(!pc_ap_qol_sparkle_wide((mActor_name_t)(FTR0_START + ((FTR_SUM_TOTEMP04 + 1) << 2))));
  CHECK(!pc_ap_qol_sparkle_wide(EMPTY_NO));
  CHECK(!pc_ap_qol_sparkle_wide(ITM_PAPER_START));
}

// Churn clod: one half-size DIG_MUD 0-10 from the center on the ground; front_only keeps it on the +z side
static void test_churn_clod(void) {
  memset(&common_data, 0, sizeof(common_data));
  t_effect_clip.effect_make_proc = t_effect_make;
  common_data.clip.effect_clip = &t_effect_clip;
  int bad_radius = 0, bad_front = 0, bad_motion = 0, n = 0;
  for (int k = 0; k < 400; k++) {
    for (int i = 0; i < 8; i++) t_rand_seq[i] = (f32)((k * 37 + i * 101) % 997) / 997.0f;
    int front = k & 1;
    t_rand_i = 0; t_fx_n = 0;
    pc_ap_qol_churn_clod(NULL, 100.0f, 200.0f, front);
    n += t_fx_n;
    f32 dx = t_fx_pos.x - 100.0f, dz = t_fx_pos.z - 200.0f, r = sqrtf(dx * dx + dz * dz);
    bad_radius += r > 10.01f || t_fx_pos.y != 5.0f || t_fx_id != eEC_EFFECT_DIG_MUD;
    bad_front += front && dz < -0.01f;
    bad_motion += !(t_fx_arg1 & 0x4000) || (t_fx_arg1 & ~0x4000) < 3 || (t_fx_arg1 & ~0x4000) > 7; // no fast spray
  }
  CHECK(n == 400);
  CHECK(bad_radius == 0);
  CHECK(bad_front == 0);
  CHECK(bad_motion == 0);
}

// Insect spawn units: vanilla 2..13; Easier Critter Catch opens outer rows towards town acres, not the entry side,
// not within 4 units of the player
#define T_UT(m, x, z) (((m)[(z)] >> (x)) & 1)
static void test_insect_unit_mask(void) {
  unsigned short m[16];
  // Off: vanilla wherever the player is, even in the middle of a town acre
  reset();
  pc_ap_qol_insect_unit_mask(3, 3, 3, 3, 8, 8, m);
  for (int z = 0; z < 16; z++) {
    for (int x = 0; x < 16; x++) {
      CHECK(T_UT(m, x, z) == (x >= 2 && x <= 13 && z >= 2 && z <= 13));
    }
  }
  reset();
  g_pc_settings.easier_critter_catch = 1;
  // Middle acre, came in from the west (player at unit 1 of row 8): west side closed, others open
  pc_ap_qol_insect_unit_mask(3, 3, 2, 3, 1, 8, m);
  CHECK(!T_UT(m, 0, 0) && !T_UT(m, 1, 15));     // west column (corners too)
  CHECK(T_UT(m, 15, 8) && T_UT(m, 14, 0));      // east, a far corner
  CHECK(T_UT(m, 8, 0) && T_UT(m, 8, 15));       // north, south
  CHECK(T_UT(m, 2, 0) && T_UT(m, 2, 15));     // north/south rows next to the closed west columns
  CHECK(T_UT(m, 2, 8));                         // vanilla area next to the player stays (vanilla rule)
  // Distance: player in the middle of the north edge (came from the same acre, e.g. a building)
  pc_ap_qol_insect_unit_mask(3, 3, 3, 3, 8, 2, m);
  CHECK(!T_UT(m, 8, 0) && !T_UT(m, 6, 0) && !T_UT(m, 11, 1)); // dist 2, 2.8, 3.2
  CHECK(T_UT(m, 12, 0) && T_UT(m, 4, 0));                    // dist 4.5
  CHECK(T_UT(m, 8, 15));                                      // far side
  // Player still in the acre they came from (unit -1): distance counts from outside
  pc_ap_qol_insect_unit_mask(3, 3, 3, 2, 8, -1, m);
  CHECK(!T_UT(m, 8, 0) && !T_UT(m, 0, 0));      // north = entry side
  CHECK(T_UT(m, 0, 8) && T_UT(m, 15, 15));
  // Edges of the town: west of bx 1, north of bz 1, south of the beach (bz 6), east of bx 5 stay closed
  pc_ap_qol_insect_unit_mask(1, 1, 1, 1, 8, 8, m);
  CHECK(!T_UT(m, 0, 8) && !T_UT(m, 8, 0) && T_UT(m, 15, 8) && T_UT(m, 8, 15) && !T_UT(m, 0, 15));
  pc_ap_qol_insect_unit_mask(5, 6, 5, 6, 8, 8, m);
  CHECK(!T_UT(m, 15, 8) && !T_UT(m, 8, 15) && T_UT(m, 0, 8) && T_UT(m, 8, 0) && T_UT(m, 0, 0));
  // Island (outside the town range): vanilla
  pc_ap_qol_insect_unit_mask(2, 8, 2, 8, 8, 8, m);
  CHECK(!T_UT(m, 0, 8) && !T_UT(m, 15, 8) && !T_UT(m, 8, 0) && !T_UT(m, 8, 15) && T_UT(m, 2, 2));
}

int main(void) {
  test_settings_getters();
  test_gameplay_getters();
  test_slot_data_getters();
  test_easier_critter_catch();
  test_cockroaches();
  test_shop_follow_up();
  test_sparkle_wide();
  test_churn_clod();
  test_insect_unit_mask();
  TEST_DONE();
}
