// pc/src/pc_planting.c: which empty squares get a planting mark (ground level + the neighbour rule of
// mAGrw_CheckNearTree), and the mark fade.
#include "test.h"
#include "../../pc/src/pc_planting.c"

// stubs: the game side (not reached by these tests)
common_data_t common_data;
PCSettings g_pc_settings;
GAME* gamePT;
mActor_name_t* mFI_UtNum2UtFG(int ut_x, int ut_z) { return NULL; }
int mFI_UtNum2CenterWpos(xyz_t* wpos, int ut_x, int ut_z) { return 0; }
int mFI_Wpos2UtNum(int* ut_x, int* ut_z, xyz_t wpos) { return 0; }
int mCoBG_Attribute2CheckPlant(u32 attr, const xyz_t* pos) { return -1; }
PLAYER_ACTOR* get_player_actor_withoutCheck(GAME_PLAY* play) { return NULL; }
void Matrix_put(MtxF* m) {}
Gfx* texture_z_light_fog_prim_bb_pal_opa(Gfx* gfx) { return gfx; }
Mtx* _Matrix_to_Mtx_new(GRAPH* graph) { return NULL; }
unsigned int pc_gbi_pack_runtime_ptr(uintptr_t addr, int is_ptr, const char* expr, const char* file, int line) { return 0; }

static void test_kind(void) {
  mActor_name_t none[4] = { EMPTY_NO, EMPTY_NO, EMPTY_NO, EMPTY_NO };
  mActor_name_t tree[4] = { EMPTY_NO, TREE, EMPTY_NO, EMPTY_NO };
  mActor_name_t sapling[4] = { EMPTY_NO, EMPTY_NO, TREE_APPLE_SAPLING, EMPTY_NO };
  mActor_name_t stump[4] = { TREE_STUMP002, EMPTY_NO, EMPTY_NO, EMPTY_NO };
  mActor_name_t flower[4] = { EMPTY_NO, EMPTY_NO, EMPTY_NO, ENV_START + 69 };

  // ground alone
  CHECK(pc_planting_kind(-1, 0, none) == PC_PLANTING_NONE); // can't plant (sand, water...)
  CHECK(pc_planting_kind(-1, 1, tree) == PC_PLANTING_NONE);
  CHECK(pc_planting_kind(mCoBG_PLANT0, 0, none) == PC_PLANTING_DIES);
  CHECK(pc_planting_kind(mCoBG_PLANT2, 0, none) == PC_PLANTING_STUNTED);
  CHECK(pc_planting_kind(mCoBG_PLANT3, 1, none) == PC_PLANTING_STUNTED);
  CHECK(pc_planting_kind(mCoBG_PLANT4, 0, none) == PC_PLANTING_NONE);
  // neighbours on good ground: a grown tree or stump always kills, a sapling only on odd squares
  CHECK(pc_planting_kind(mCoBG_PLANT4, 0, tree) == PC_PLANTING_DIES);
  CHECK(pc_planting_kind(mCoBG_PLANT4, 1, tree) == PC_PLANTING_DIES);
  CHECK(pc_planting_kind(mCoBG_PLANT4, 0, stump) == PC_PLANTING_DIES);
  CHECK(pc_planting_kind(mCoBG_PLANT4, 0, sapling) == PC_PLANTING_NONE);
  CHECK(pc_planting_kind(mCoBG_PLANT4, 1, sapling) == PC_PLANTING_DIES);
  CHECK(pc_planting_kind(mCoBG_PLANT4, 1, flower) == PC_PLANTING_NONE);
  // a killing neighbour wins over stunted ground
  CHECK(pc_planting_kind(mCoBG_PLANT2, 0, tree) == PC_PLANTING_DIES);
}

static void test_fade(void) {
  f32 a;

  // fades in over 12 frames (200 ms), holds, fades out
  a = pc_planting_fade(10, 20, 1, 6.0f);
  CHECK(a > 0.49f && a < 0.51f);
  CHECK(pc_planting_fade(10, 20, 1, 6.0f) == 1.0f);
  CHECK(pc_planting_fade(10, 20, 1, 6.0f) == 1.0f);
  a = pc_planting_fade(10, 20, 0, 3.0f);
  CHECK(a > 0.74f && a < 0.76f);
  CHECK(pc_planting_fade(10, 20, 0, 12.0f) == 0.0f);
  // drawn again next tick: keeps its alpha
  pc_planting_fade(11, 20, 1, 12.0f);
  s_tick++;
  CHECK(pc_planting_fade(11, 20, 0, 0.0f) == 1.0f);
  // not drawn for a tick (the square got an item): starts again from 0
  s_tick += 2;
  a = pc_planting_fade(11, 20, 1, 6.0f);
  CHECK(a > 0.49f && a < 0.51f);
  // the grid wraps every 16 squares: a far square that isn't shown leaves a near square's entry alone
  pc_planting_fade(3, 4, 1, 12.0f);
  CHECK(pc_planting_fade(3 + 16, 4, 0, 1.0f) == 0.0f);
  s_tick++;
  CHECK(pc_planting_fade(3, 4, 1, 0.0f) == 1.0f);
  // a shown square takes the entry over and starts from 0
  a = pc_planting_fade(3, 4 + 32, 1, 6.0f);
  CHECK(a > 0.49f && a < 0.51f);
  // outside the field
  CHECK(pc_planting_fade(-1, 0, 1, 6.0f) == 0.0f);
  CHECK(pc_planting_fade(0, PC_PLANTING_UT_Z, 1, 6.0f) == 0.0f);
}

int main(void) {
  test_kind();
  test_fade();
  TEST_DONE();
}
