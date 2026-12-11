// pc/src/pc_outdoor_ftr.c: rotation and look-at units (the room's rules), piece units per shape, the sidecar
// format, Place (spot search, placeholders), what counts as an intact piece, pickup / drop / prune bookkeeping.
#include "test.h"
#include <math.h>
#define INI_IMPLEMENTATION
#include <ini.h>
#include "../../pc/src/pc_ap_state.c"
#include "../../pc/src/pc_ap_state_file.c"
#include "../../pc/src/pc_outdoor_ftr.c"

// --- stubs: the game side ---
common_data_t common_data;
static int s_island, s_foreigner, s_plain = 1;
static int s_bad_ux = -1, s_bad_uz = -1; // a unit that isn't placeable (water...)
static f32 s_high_x = 1e9f;              // units at or east of this x are a cliff step up
static PLAYER_ACTOR s_player;
static bIT_Clip_c s_bg_clip;

#define DESK (FTR0_START + 4 * 10)  // 1x1
#define CHAIR (FTR0_START + 4 * 11) // 1x1
#define BED (FTR0_START + 4 * 12)   // 1x2 (TYPEB_0)
#define TABLE (FTR0_START + 4 * 13) // 2x2 (TYPEC)
#define PAPER PC_OUTDOOR_FTR_PLACEHOLDER

int mFI_CheckInIsland(void) { return s_island; }
int mLd_PlayerManKindCheck(void) { return s_foreigner; }
int mRmTp_FtrItemNo2FtrIdx(mActor_name_t item) { return (item - FTR0_START) >> 2; }
int aMR_pc_CanDrawPlain(u16 ftr_no) { return s_plain; }
int aMR_pc_GetShape(u16 ftr_no) {
  return ftr_no == 12 ? aFTR_SHAPE_TYPEB_0 : ftr_no == 13 ? aFTR_SHAPE_TYPEC : aFTR_SHAPE_TYPEA;
}
void aMR_pc_DrawPlain(GAME* game, u16 ftr_no, const xyz_t* pos, s16 angle, const xyz_t* scale, FTR_ACTOR* rig) {}
void sAdo_OngenTrgStart(u16 id, const xyz_t* pos) {}
static int s_floor_se;
void sAdo_FloorTrgStart(u8 id, const xyz_t* pos) { s_floor_se++; }
f32 sinf_table(f32 x) { return sinf(x); }
static int s_rig, s_rig_ct, s_rig_play;
int aMR_pc_NeedsActor(u16 ftr_no) { return s_rig; }
static aFTR_PROFILE s_profile; // its contact_action makes a seat
static int s_has_profile;
const struct ftr_profile_s* aMR_pc_GetProfile(u16 ftr_no) { return s_has_profile ? &s_profile : NULL; }
s16 getCamera2AngleY(GAME_PLAY* play) { return 0; }
static int s_sat, s_sat_dir, s_sat_ftr;
static xyz_t s_sat_pos;
int mPlib_request_main_sitdown_type1(GAME* game, int direct, const xyz_t* pos_p, int ftr_no) {
  s_sat++;
  s_sat_dir = direct;
  s_sat_pos = *pos_p;
  s_sat_ftr = ftr_no;
  return TRUE;
}
static int s_allow;
int pc_outdoor_ftr_allowed(u16 ftr_no) { return s_allow; }
void aMR_pc_ActorDt(FTR_ACTOR* ftr_actor) {}
static int s_ct_switch = -2;
void aMR_pc_ActorCt(FTR_ACTOR* ftr_actor, u16 ftr_no, const xyz_t* pos, int rot, int switch_bit) {
  s_rig_ct++;
  s_ct_switch = switch_bit;
}
int aMR_pc_DefaultSwitch(u16 ftr_no) { return 1; }
void aMR_pc_ActorMove(FTR_ACTOR* ftr_actor, GAME* game) { s_rig_play++; }
f32 mCoBG_GetBgY_OnlyCenter_FromWpos2(xyz_t pos, f32 ground_dist) { return pos.x >= s_high_x ? 40.0f : 0.0f; }
static int s_col_ux = -1, s_col_uz = -1; // a column (tree...) on this unit
f32 mCoBG_Wpos2BgUtCenterHeight_AddColumn(xyz_t pos) {
  f32 y = mCoBG_GetBgY_OnlyCenter_FromWpos2(pos, 0.0f);
  return (int)(pos.x / 40.0f) == s_col_ux && (int)(pos.z / 40.0f) == s_col_uz ? y + 45.0f : y;
}
int mCoBG_CheckPlace(xyz_t pos) {
  return !((int)(pos.x / 40.0f) == s_bad_ux && (int)(pos.z / 40.0f) == s_bad_uz);
}
int mFI_UtNum2CenterWpos(xyz_t* wpos, int ut_x, int ut_z) {
  wpos->x = ut_x * 40.0f + 20.0f;
  wpos->y = 0.0f;
  wpos->z = ut_z * 40.0f + 20.0f;
  return TRUE;
}
int mFI_Wpos2UtNum(int* ut_x, int* ut_z, xyz_t wpos) {
  *ut_x = (int)(wpos.x / 40.0f);
  *ut_z = (int)(wpos.z / 40.0f);
  return TRUE;
}
// Acres of 16 units
int mFI_Wpos2BlockNum(int* bx, int* bz, xyz_t wpos) {
  *bx = (int)(wpos.x / 40.0f) / 16;
  *bz = (int)(wpos.z / 40.0f) / 16;
  return TRUE;
}
int mFI_SetFG_common(mActor_name_t item, xyz_t wpos, int update) {
  int ux, uz;
  mFI_Wpos2UtNum(&ux, &uz, wpos);
  *pc_outdoor_ftr_save_fg(ux, uz) = item;
  return TRUE;
}
PLAYER_ACTOR* get_player_actor_withoutCheck(GAME_PLAY* play) { return &s_player; }
// Same lookup as the room's aMR_GetPlayerLookAtUnit (tried in game; here only so placement has its real order)
void aMR_GetPlayerLookAtUnit(int* ut_x, int* ut_z, s16 angleY, int high_ofs) {
  static const s8 unit_offset[16][2] = {
    { 0, 1 }, { 1, 1 }, { 1, 1 }, { 1, 0 }, { 1, 0 }, { 1, -1 }, { 1, -1 }, { 0, -1 },
    { 0, -1 }, { -1, -1 }, { -1, -1 }, { -1, 0 }, { -1, 0 }, { -1, 1 }, { -1, 1 }, { 0, 1 },
  };
  static const int high_offset[8] = { 0, 2, -2, 4, -4, 6, -6, 8 };
  int idx = (((angleY >> 12) & 0xF) + high_offset[high_ofs & 7]) & 0xF;
  *ut_x += unit_offset[idx][0];
  *ut_z += unit_offset[idx][1];
}
s16 aMR_GetDustAngle(xyz_t* vec) { return 0; }
// bg_item's drop: the unit gets RSV_NO, the item lands later (t_place)
static int t_drop_entry(GAME* game, mActor_name_t item, int ux, int uz, s16 layer) {
  mActor_name_t* fg = pc_outdoor_ftr_save_fg(ux, uz);
  if(fg == NULL || *fg != EMPTY_NO) {
    return FALSE;
  }
  *fg = RSV_NO;
  return TRUE;
}

static mActor_name_t* fg(int ux, int uz) { return pc_outdoor_ftr_save_fg(ux, uz); }

static GAME_PLAY s_play; // only its NPC actor list is read (place)
static ACTOR s_npc;      // a villager: in the NPC list when t_npc is called

// A villager at x, z (world)
static void t_npc(f32 x, f32 z) {
  memset(&s_npc, 0, sizeof(s_npc));
  s_npc.world.position.x = x;
  s_npc.world.position.z = z;
  s_play.actor_info.list[ACTOR_PART_NPC].actor = &s_npc;
}

static void t_reset(void) {
  memset(&common_data, 0, sizeof(common_data));
  common_data.save.save.scene_no = SCENE_FG;
  common_data.clip.bg_item_clip = &s_bg_clip;
  s_bg_clip.player_drop_entry_proc = t_drop_entry;
  s_island = s_foreigner = 0;
  s_plain = 1;
  s_bad_ux = s_bad_uz = -1;
  s_high_x = 1e9f;
  memset(s_byes, 0, sizeof(s_byes));
  memset(&s_play, 0, sizeof(s_play));
  pc_outdoor_ftr_load(NULL);
}

// Player standing at the centre of unit ux, uz, looking along angle (0 = south / +z)
static void t_player(int ux, int uz, s16 angle) {
  s_player.actor_class.world.position.x = ux * 40.0f + 20.0f;
  s_player.actor_class.world.position.z = uz * 40.0f + 20.0f;
  s_player.actor_class.shape_info.rotation.y = angle;
}

// Place + the drop landing; returns the piece's index or -1
static int t_place(u16 item) {
  if(!pc_outdoor_ftr_place(&s_play, item)) {
    return -1;
  }
  *fg(s_pieces[s_count - 1].ux, s_pieces[s_count - 1].uz) = item;
  return s_count - 1;
}

static void test_rot(void) {
  // Facing the player (the room's rule): player looking south (angle 0) -> piece turned north
  CHECK(pc_outdoor_ftr_rot_from_angle(0) == mRmTp_DIRECT_NORTH);
  CHECK(pc_outdoor_ftr_rot_from_angle((s16)0x8000) == mRmTp_DIRECT_SOUTH); // looking north
  CHECK(pc_outdoor_ftr_rot_from_angle(0x4000) == mRmTp_DIRECT_WEST);       // looking east
  CHECK(pc_outdoor_ftr_rot_from_angle((s16)0xC000) == mRmTp_DIRECT_EAST);  // looking west
  CHECK(pc_outdoor_ftr_rot_from_angle(0x1000) == mRmTp_DIRECT_NORTH);      // a bit off still buckets
}

static void test_units(void) {
  int xs[4], zs[4];

  CHECK(pc_outdoor_ftr_units(aFTR_SHAPE_TYPEA, 2, 10, 10, xs, zs) == 1 && xs[0] == 10 && zs[0] == 10);
  // 1x2: rot 0 +x, 1 -z, 2 -x, 3 +z (B_0 / B_90 / B_180 / B_270)
  CHECK(pc_outdoor_ftr_units(aFTR_SHAPE_TYPEB_0, 0, 10, 10, xs, zs) == 2 && xs[1] == 11 && zs[1] == 10);
  pc_outdoor_ftr_units(aFTR_SHAPE_TYPEB_0, 1, 10, 10, xs, zs);
  CHECK(xs[1] == 10 && zs[1] == 9);
  pc_outdoor_ftr_units(aFTR_SHAPE_TYPEB_0, 2, 10, 10, xs, zs);
  CHECK(xs[1] == 9 && zs[1] == 10);
  pc_outdoor_ftr_units(aFTR_SHAPE_TYPEB_0, 3, 10, 10, xs, zs);
  CHECK(xs[1] == 10 && zs[1] == 11);
  // 2x2: anchor is the top left
  CHECK(pc_outdoor_ftr_units(aFTR_SHAPE_TYPEC, 1, 10, 10, xs, zs) == 4);
  CHECK(xs[0] == 10 && zs[0] == 10 && xs[3] == 11 && zs[3] == 11);
}

static void test_format(void) {
  pc_outdoor_ftr_piece p[2] = { { 53, 38, 2, 0x10fc, -1 }, { 51, 38, 1, 0x1158, -1 } };
  pc_outdoor_ftr_piece q[4];
  char buf[64];

  CHECK(pc_outdoor_ftr_format(p, 2, buf, sizeof(buf)));
  CHECK_STR(buf, "53:38:2:10fc,51:38:1:1158");
  CHECK(pc_outdoor_ftr_parse(buf, q, 4) == 2);
  CHECK(q[0].ux == 53 && q[0].uz == 38 && q[0].rot == 2 && q[0].item == 0x10fc);
  CHECK(q[1].ux == 51 && q[1].rot == 1 && q[1].item == 0x1158);
  // bad entries skipped, max respected, NULL / empty = none
  CHECK(pc_outdoor_ftr_parse("1:2:3:10fc,x,1:2:9:10fc,-1:2:0:10fc,4:5:0:1158", q, 4) == 2);
  CHECK(q[1].ux == 4 && q[1].item == 0x1158);
  CHECK(pc_outdoor_ftr_parse("1:2:3:10fc,4:5:0:1158", q, 1) == 1);
  CHECK(pc_outdoor_ftr_parse(NULL, q, 4) == 0);
  CHECK(pc_outdoor_ftr_parse("", q, 4) == 0);
}

static void test_place_1x1(void) {
  int i;

  t_reset();
  t_player(20, 20, 0); // looking south
  CHECK(pc_outdoor_ftr_place(&s_play, DESK));
  i = s_count - 1;
  CHECK(s_pieces[i].ux == 20 && s_pieces[i].uz == 21 && s_pieces[i].rot == mRmTp_DIRECT_NORTH);
  CHECK(*fg(20, 21) == RSV_NO);
  CHECK(!pc_outdoor_ftr_at(DESK, 20, 21)); // still falling: the item isn't there yet
  *fg(20, 21) = DESK;
  CHECK(pc_outdoor_ftr_at(DESK, 20, 21));
  CHECK(!pc_outdoor_ftr_at(DESK, 21, 21)); // other unit
  CHECK(!pc_outdoor_ftr_at(CHAIR, 20, 21)); // other item

  // The unit in front is taken: the next try (a diagonal)
  CHECK(t_place(CHAIR) >= 0);
  CHECK(s_pieces[s_count - 1].ux == 21 && s_pieces[s_count - 1].uz == 21);
  // Not placeable / a cliff step: skipped too
  t_reset();
  t_player(20, 20, 0);
  s_bad_ux = 20;
  s_bad_uz = 21;
  s_high_x = 21 * 40.0f;
  CHECK(t_place(DESK) >= 0 && s_pieces[0].ux == 19 && s_pieces[0].uz == 21);
}

// A villager on (or close to) a unit: skipped, like the player's own unit
static void test_place_npc(void) {
  int i;

  t_reset();
  t_player(20, 20, 0);
  t_npc(20 * 40.0f + 20.0f + 30.0f, 21 * 40.0f + 20.0f); // 30 east of (20, 21)'s centre: within 37
  CHECK(t_place(DESK) >= 0);
  i = s_count - 1;
  CHECK(!(s_pieces[i].ux == 20 && s_pieces[i].uz == 21));
  CHECK(!(s_pieces[i].ux == 21 && s_pieces[i].uz == 21)); // 10 from its centre too
  // Far enough (38 from (20, 21), 40+ from the rest): the unit in front as usual
  t_reset();
  t_player(20, 20, 0);
  t_npc(20 * 40.0f + 20.0f, 21 * 40.0f + 20.0f + 38.0f);
  CHECK(t_place(DESK) >= 0 && s_pieces[0].ux == 20 && s_pieces[0].uz == 21);
  // 2x2: any of its four units counts
  t_reset();
  t_player(20, 20, 0);
  t_npc(21 * 40.0f + 20.0f, 22 * 40.0f + 20.0f); // on (21, 22), the bottom right of the first try
  i = t_place(TABLE);
  CHECK(i >= 0 && !(s_pieces[i].ux == 20 && s_pieces[i].uz == 21));
}

// Nook's renovation clears units: a covered piece is forgotten, its placeholders emptied before the game keeps
// what's there (so only the furniture can reach the Lost & Found)
static void test_ground_cleared(void) {
  int i;

  t_reset();
  t_player(20, 20, 0);
  i = t_place(TABLE); // 2x2: (20, 21) anchor, papers on (21, 21) (20, 22) (21, 22)
  CHECK(i == 0 && s_count == 1);
  pc_outdoor_ftr_ground_cleared(21, 22); // a corner only
  CHECK(s_count == 0 && *fg(21, 22) == EMPTY_NO && *fg(21, 21) == EMPTY_NO && *fg(20, 22) == EMPTY_NO);
  CHECK(*fg(20, 21) == TABLE); // the anchor stays: a plain leaf
  // The anchor: the same (the game then keeps the TABLE itself)
  t_reset();
  t_player(20, 20, 0);
  t_place(TABLE);
  pc_outdoor_ftr_ground_cleared(20, 21);
  CHECK(s_count == 0 && *fg(21, 21) == EMPTY_NO && *fg(20, 21) == TABLE);
  // Not ours: nothing
  t_reset();
  t_player(20, 20, 0);
  t_place(TABLE);
  *fg(30, 30) = PAPER;
  pc_outdoor_ftr_ground_cleared(30, 30);
  CHECK(s_count == 1 && *fg(30, 30) == PAPER && *fg(21, 21) == PAPER);
}

// Collision: the anchor blocks from Place on (RSV_NO while the leaf falls), only for our pieces
static void test_blocks(void) {
  t_reset();
  t_player(20, 20, 0);
  CHECK(pc_outdoor_ftr_place(&s_play, BED));
  CHECK(*fg(20, 21) == RSV_NO && *fg(19, 21) == PAPER);
  CHECK(pc_outdoor_ftr_blocks(RSV_NO, 20, 21));  // falling: the anchor already blocks
  CHECK(pc_outdoor_ftr_blocks(PAPER, 19, 21));   // and the placeholder
  CHECK(!pc_outdoor_ftr_blocks(RSV_NO, 25, 25)); // anyone else's RSV_NO: no
  *fg(20, 21) = BED;                             // landed
  s_pieces[0].anim.state = PC_OUTDOOR_FTR_ANIM_BIRTH;
  CHECK(pc_outdoor_ftr_blocks(BED, 20, 21) && pc_outdoor_ftr_blocks(PAPER, 19, 21));
  // Landed but another RSV_NO there later (not ours any more): no
  *fg(20, 21) = RSV_NO;
  s_pieces[0].anim.state = PC_OUTDOOR_FTR_ANIM_NONE;
  CHECK(!pc_outdoor_ftr_blocks(RSV_NO, 20, 21));
}

static void test_place_big(void) {
  int i;

  // 1x2 looking south: rot north (2) -> the second unit is -x
  t_reset();
  t_player(20, 20, 0);
  i = t_place(BED);
  CHECK(i >= 0 && s_pieces[i].ux == 20 && s_pieces[i].uz == 21 && s_pieces[i].rot == 2);
  CHECK(*fg(20, 21) == BED && *fg(19, 21) == PAPER);
  CHECK(pc_outdoor_ftr_at(BED, 20, 21) && pc_outdoor_ftr_at(PAPER, 19, 21));

  // 2x2 looking south: the looked-at unit is the top left when that fits
  t_reset();
  t_player(20, 20, 0);
  i = t_place(TABLE);
  CHECK(i >= 0 && s_pieces[i].ux == 20 && s_pieces[i].uz == 21);
  CHECK(*fg(21, 21) == PAPER && *fg(20, 22) == PAPER && *fg(21, 22) == PAPER);
  // ... else another corner: (21, 21) blocked -> anchor (19, 21)
  t_reset();
  t_player(20, 20, 0);
  *fg(21, 21) = DESK;
  i = t_place(TABLE);
  CHECK(i >= 0 && s_pieces[i].ux == 19 && s_pieces[i].uz == 21);
  // Never on the player's unit (2x2 looking east from (20, 20): (21, 20) top left)
  t_reset();
  t_player(20, 20, 0x4000);
  i = t_place(TABLE);
  CHECK(i >= 0 && s_pieces[i].ux == 21 && s_pieces[i].uz == 20);
  // No room anywhere: refused, nothing changed
  t_reset();
  t_player(20, 20, 0);
  for(int x = 18; x <= 22; x++) {
    for(int z = 18; z <= 22; z++) {
      if(x != 20 || z != 20) {
        *fg(x, z) = DESK;
      }
    }
  }
  CHECK(!pc_outdoor_ftr_place(&s_play, BED) && s_count == 0);
}

static void test_intact(void) {
  int ax, az;

  t_reset();
  t_player(20, 20, 0);
  t_place(BED); // (20, 21) + paper (19, 21)
  // A placeholder overwritten: not a model any more (its leaf and the other papers show), pickup normal
  *fg(19, 21) = DESK;
  CHECK(!pc_outdoor_ftr_at(BED, 20, 21));
  CHECK(!pc_outdoor_ftr_anchor(20, 21, &ax, &az));
  *fg(19, 21) = PAPER;
  CHECK(pc_outdoor_ftr_anchor(19, 21, &ax, &az) && ax == 20 && az == 21); // any unit -> its anchor
  // A paper elsewhere isn't a placeholder
  *fg(30, 30) = PAPER;
  CHECK(!pc_outdoor_ftr_at(PAPER, 30, 30));
  // Only in the own town
  common_data.save.save.scene_no = SCENE_FG + 1;
  CHECK(!pc_outdoor_ftr_at(BED, 20, 21));
  common_data.save.save.scene_no = SCENE_FG;
  s_foreigner = 1;
  CHECK(!pc_outdoor_ftr_at(BED, 20, 21));
  s_foreigner = 0;
  s_island = 1;
  CHECK(!pc_outdoor_ftr_at(BED, 20, 21));
}

static void test_pickup_drop(void) {
  t_reset();
  t_player(20, 20, 0);
  t_place(TABLE); // anchor (20, 21)
  // Picked up (the game emptied the anchor): papers go, piece forgotten
  *fg(20, 21) = EMPTY_NO;
  pc_outdoor_ftr_picked_up(20, 21);
  CHECK(s_count == 0 && *fg(21, 21) == EMPTY_NO && *fg(20, 22) == EMPTY_NO && *fg(21, 22) == EMPTY_NO);
  // ... but not a unit that got something else meanwhile
  t_place(TABLE);
  *fg(21, 22) = DESK;
  *fg(20, 21) = EMPTY_NO;
  pc_outdoor_ftr_picked_up(20, 21);
  CHECK(*fg(21, 22) == DESK && *fg(21, 21) == EMPTY_NO);
  // A normal drop on an anchor (only possible once it's empty) forgets the piece
  t_reset();
  t_player(20, 20, 0);
  t_place(DESK);
  *fg(20, 21) = CHAIR;
  pc_outdoor_ftr_dropped(CHAIR, 20, 21);
  CHECK(s_count == 0);
  // On the island: not this town's units
  t_place(DESK);
  s_island = 1;
  pc_outdoor_ftr_dropped(CHAIR, 20, 21);
  pc_outdoor_ftr_picked_up(20, 21);
  CHECK(s_count == 1);
}

static void test_can_place(void) {
  t_reset();
  CHECK(pc_outdoor_ftr_can_place(DESK) && pc_outdoor_ftr_can_place(BED) && pc_outdoor_ftr_can_place(TABLE));
  CHECK(!pc_outdoor_ftr_can_place(ITM_NET)); // not furniture
  s_plain = 0; // unique code, not allow-listed: leaf only
  CHECK(!pc_outdoor_ftr_can_place(DESK));
  s_allow = 1; // allow-listed
  CHECK(pc_outdoor_ftr_can_place(DESK));
  s_allow = 0;
  s_plain = 1;
  s_island = 1;
  CHECK(!pc_outdoor_ftr_can_place(DESK));
  t_player(20, 20, 0);
  CHECK(!pc_outdoor_ftr_place(&s_play, DESK) && s_count == 0);
}

static void test_sidecar(void) {
  ini_t* ini;

  t_reset();
  t_player(20, 20, 0);
  t_place(DESK);  // (20, 21)
  t_place(BED);   // next free spot
  t_player(40, 40, 0);
  t_place(TABLE); // (40, 41)
  *fg(40, 41) = EMPTY_NO; // gone before the save (vanilla pickup...): pruned, its papers too
  pc_outdoor_ftr_prune();
  ini = ini_create(NULL);
  pc_outdoor_ftr_save(ini);
  CHECK(*fg(41, 41) == EMPTY_NO && *fg(40, 42) == EMPTY_NO);
  CHECK(pc_ap_state_write("outdoor_ftr.ini", ini));
  ini_destroy(ini);

  pc_outdoor_ftr_load(NULL);
  CHECK(s_count == 0);
  ini = pc_ap_state_read("outdoor_ftr.ini");
  CHECK(ini != NULL);
  pc_outdoor_ftr_load(ini);
  ini_destroy(ini);
  CHECK(s_count == 2);
  CHECK(pc_outdoor_ftr_at(DESK, 20, 21));

  // A visitor's save doesn't prune (the loaded town may be another one)
  *fg(20, 21) = EMPTY_NO;
  s_foreigner = 1;
  pc_outdoor_ftr_prune();
  CHECK(s_count == 2);
  ini_destroy(ini);

  // Nothing placed: no section written
  t_reset();
  ini = ini_create(NULL);
  pc_outdoor_ftr_save(ini);
  CHECK(pc_ap_ini_get_str(ini, PC_OUTDOOR_FTR_SECTION, PC_OUTDOOR_FTR_KEY) == NULL);
  ini_destroy(ini);
}

static void test_rigs(void) {
  GAME game;

  t_reset();
  memset(&game, 0, sizeof(game));
  memset(s_rigs, 0, sizeof(s_rigs));
  s_rig = 1;
  s_rig_ct = s_rig_play = 0;
  t_player(20, 20, 0);
  t_place(DESK);
  t_place(CHAIR);
  // First update: set up once each; draw doesn't touch them
  game.frame_counter = 1;
  pc_outdoor_ftr_update(&game);
  pc_outdoor_ftr_draw(&game);
  pc_outdoor_ftr_draw(&game);
  CHECK(s_rig_ct == 2 && s_rig_play == 0);
  // Next updates: moved once each, no new setup
  game.frame_counter = 2;
  pc_outdoor_ftr_update(&game);
  game.frame_counter = 3;
  pc_outdoor_ftr_update(&game);
  CHECK(s_rig_ct == 2 && s_rig_play == 4);
  // Far pieces get no slot
  for(int i = 0; i < PC_OUTDOOR_FTR_RIGS; i++) {
    t_player(30 + i * 2, 60, 0);
    t_place(DESK);
  }
  t_player(20, 20, 0);
  game.frame_counter = 4;
  pc_outdoor_ftr_update(&game);
  CHECK(s_rig_ct == 2 && s_rig_play == 6);
  s_rig = 0;
}

static void test_bye(void) {
  t_reset();
  t_player(20, 20, 0);
  t_place(TABLE);
  *fg(20, 21) = EMPTY_NO;
  pc_outdoor_ftr_picked_up(20, 21);
  CHECK(s_byes[0].used && s_byes[0].piece.item == TABLE && s_byes[0].pos.x == 21 * 40.0f);
  // Not intact (a placeholder was overwritten): its leaf was showing, nothing to shrink
  t_reset();
  t_player(20, 20, 0);
  t_place(TABLE);
  *fg(21, 22) = DESK;
  *fg(20, 21) = EMPTY_NO;
  pc_outdoor_ftr_picked_up(20, 21);
  CHECK(!s_byes[0].used);
  // Place starts the pop once the leaf lands
  t_reset();
  t_player(20, 20, 0);
  CHECK(pc_outdoor_ftr_place(&s_play, DESK) && s_pieces[0].anim.state == PC_OUTDOOR_FTR_ANIM_LANDING);
}

static void test_quiet_landing(void) {
  xyz_t target;

  t_reset();
  t_player(20, 20, 0);
  CHECK(pc_outdoor_ftr_place(&s_play, DESK)); // its leaf is falling onto (20, 21)
  mFI_UtNum2CenterWpos(&target, 20, 21);
  CHECK(pc_outdoor_ftr_quiet_landing(DESK, &target));
  CHECK(!pc_outdoor_ftr_quiet_landing(CHAIR, &target)); // another item
  mFI_UtNum2CenterWpos(&target, 21, 21);
  CHECK(!pc_outdoor_ftr_quiet_landing(DESK, &target)); // another unit
  // Once popped (or for a piece loaded from the save) the unit's next drop is a normal one
  mFI_UtNum2CenterWpos(&target, 20, 21);
  s_pieces[0].anim.state = PC_OUTDOOR_FTR_ANIM_BIRTH;
  CHECK(!pc_outdoor_ftr_quiet_landing(DESK, &target));
  s_pieces[0].anim.state = PC_OUTDOOR_FTR_ANIM_LANDING;
  s_island = 1; // not this town's units
  CHECK(!pc_outdoor_ftr_quiet_landing(DESK, &target));
}

static void test_switch(void) {
  GAME game;
  pc_outdoor_ftr_piece q[4];
  char buf[64];

  t_reset();
  memset(&game, 0, sizeof(game));
  memset(s_rigs, 0, sizeof(s_rigs));
  t_player(20, 20, 0);
  t_place(TABLE); // anchor (20, 21)
  CHECK(s_pieces[0].sw == -1);
  // Only allow-listed unique-code pieces have a switch
  CHECK(!pc_outdoor_ftr_switch(21, 22));
  s_allow = 1;
  s_rig = 1;
  game.frame_counter = 1;
  pc_outdoor_ftr_update(&game); // its FTR_ACTOR, default switch
  CHECK(s_ct_switch == -1);
  // A on any of its units: default (on, stub) -> off, the actor told like the room's switch
  CHECK(pc_outdoor_ftr_switch(21, 22));
  CHECK(s_pieces[0].sw == 0 && pc_outdoor_ftr_rig_find(&s_pieces[0])->actor.switch_bit == 0 &&
        pc_outdoor_ftr_rig_find(&s_pieces[0])->actor.switch_changed_flag);
  CHECK(pc_outdoor_ftr_switch(20, 21) && s_pieces[0].sw == 1 &&
        pc_outdoor_ftr_rig_find(&s_pieces[0])->actor.switch_bit == 1);
  CHECK(!pc_outdoor_ftr_switch(25, 25)); // nothing there
  // Saved as a 5th field once switched; a new actor starts from it
  CHECK(pc_outdoor_ftr_format(s_pieces, 1, buf, sizeof(buf)));
  {
    char want[32];
    snprintf(want, sizeof(want), "20:21:2:%04x:1", TABLE);
    CHECK_STR(buf, want);
  }
  memset(s_rigs, 0, sizeof(s_rigs));
  game.frame_counter = 2;
  pc_outdoor_ftr_update(&game);
  CHECK(s_ct_switch == 1);
  // Parse: 4 fields = never switched (-1), a bad 5th = default, 0 / 1 kept
  CHECK(pc_outdoor_ftr_parse("1:2:3:10fc,1:2:3:10fc:0,1:2:3:10fc:7,1:2:3:10fc:1", q, 4) == 4);
  CHECK(q[0].sw == -1 && q[1].sw == 0 && q[2].sw == -1 && q[3].sw == 1);
  // Not intact: no switch
  *fg(21, 22) = DESK;
  CHECK(!pc_outdoor_ftr_switch(20, 21));
  s_allow = 0;
  s_rig = 0;
}

// The stick (x right, y up = north; 0, 0 = neutral), full when not neutral
static void t_stick(f32 x, f32 y) {
  memset(&s_play.game.mcon, 0, sizeof(s_play.game.mcon));
  s_play.game.mcon.move_pX = x;
  s_play.game.mcon.move_pY = y;
  s_play.game.mcon.move_pR = x != 0.0f || y != 0.0f ? 1.0f : 0.0f;
}

// Grab facing south from where t_player put the player
static int t_hold(int ux, int uz) {
  xyz_t nice;
  return pc_outdoor_ftr_hold_begin(ux, uz, &s_player.actor_class.world.position, aMR_DIRECT_DOWN, &nice);
}

static void test_hold(void) {
  GAME game;

  t_reset();
  memset(&game, 0, sizeof(game));
  memset(s_rigs, 0, sizeof(s_rigs));
  s_allow = 1;
  s_rig = 1;
  t_player(20, 20, 0);
  t_place(TABLE); // anchor (20, 21)
  game.frame_counter = 1;
  pc_outdoor_ftr_update(&game);
  CHECK(!t_hold(25, 25)); // nothing there
  CHECK(pc_outdoor_ftr_hold_judge(&game, TRUE) == 0); // not holding: let go
  // A tap (released before 14 frames): the switch flips once, back to waiting
  CHECK(t_hold(21, 22));
  for(int f = 0; f < 10; f++) {
    CHECK(pc_outdoor_ftr_hold_judge(&game, TRUE) == 1);
  }
  CHECK(s_pieces[0].sw == -1);
  CHECK(pc_outdoor_ftr_hold_judge(&game, FALSE) == 0);
  CHECK(s_pieces[0].sw == 0);
  CHECK(pc_outdoor_ftr_hold_judge(&game, TRUE) == 0); // over
  // Held longer: no switch (push / pull would go here)
  CHECK(t_hold(20, 21));
  for(int f = 0; f < 20; f++) {
    pc_outdoor_ftr_hold_judge(&game, TRUE);
  }
  CHECK(pc_outdoor_ftr_hold_judge(&game, FALSE) == 0 && s_pieces[0].sw == 0);
  // The piece goes while held (picked up, a placeholder overwritten): let go
  CHECK(t_hold(20, 21));
  *fg(21, 21) = DESK;
  CHECK(pc_outdoor_ftr_hold_judge(&game, TRUE) == 0);
  s_allow = 0;
  s_rig = 0;
}

static void test_birth(void) {
  pc_outdoor_ftr_anim a = { PC_OUTDOOR_FTR_ANIM_BIRTH, 0.0f, 6000.0f, 0.5f, 0.0f, { 1.0f, 1.0f, 1.0f } };
  xyz_t scale;
  int frames = 0, puff1 = 0, puff2 = 0, squashed = 0, stretched = 0;

  // The room's wobble: stretches up first, squashes, settles to 1 within a second or so; dust at frames 2 and 6
  while(a.state == PC_OUTDOOR_FTR_ANIM_BIRTH && frames < 600) {
    int puffs = pc_outdoor_ftr_birth_step(&a, 1.0f);
    scale = a.scale;
    frames++;
    if(puffs == 1) {
      puff1 = frames;
    } else if(puffs == 2) {
      puff2 = frames;
    }
    stretched |= scale.y > 1.3f && scale.x < 0.7f;
    squashed |= scale.y < 0.9f;
    if(frames == 1) {
      CHECK(scale.y > 1.0f && scale.x < 1.0f && scale.x == scale.z);
    }
  }
  CHECK(puff1 == 2 && puff2 == 6);
  CHECK(stretched && squashed);
  CHECK(frames > 20 && frames < 120);
  CHECK(a.scale.x == 1.0f && a.scale.y == 1.0f && a.scale.z == 1.0f);
  // Same timing at 30 fps (dt 2): about half the frames
  {
    pc_outdoor_ftr_anim b = { PC_OUTDOOR_FTR_ANIM_BIRTH, 0.0f, 6000.0f, 0.5f, 0.0f, { 1.0f, 1.0f, 1.0f } };
    int frames2 = 0;
    while(b.state == PC_OUTDOOR_FTR_ANIM_BIRTH && frames2 < 600) {
      pc_outdoor_ftr_birth_step(&b, 2.0f);
      frames2++;
    }
    CHECK(frames2 >= frames / 2 - 3 && frames2 <= frames / 2 + 3);
  }
}

// Quarter turns: the units (1x2 = a lever around the pivot end), the room's ease-out, and the judge
static void test_turn(void) {
  GAME* game = &s_play.game;
  int nux, nuz, nrot, need_x[2], need_z[2], frames;
  f32 t, prev;
  xyz_t nice;

  // 1x2 rot 2 = anchor (20, 21) + (19, 21). Left around the anchor: the other end swings to (20, 22)
  CHECK(pc_outdoor_ftr_turn_units(aFTR_SHAPE_TYPEB_0, 2, 20, 21, 20, 21, 1, &nux, &nuz, &nrot, need_x, need_z) == 2);
  CHECK(nux == 20 && nuz == 21 && nrot == 3);
  CHECK(need_x[0] == 19 && need_z[0] == 22 && need_x[1] == 20 && need_z[1] == 22);
  // ... around the other end: the anchor swings to (19, 20), which becomes the anchor
  pc_outdoor_ftr_turn_units(aFTR_SHAPE_TYPEB_0, 2, 20, 21, 19, 21, 1, &nux, &nuz, &nrot, need_x, need_z);
  CHECK(nux == 19 && nuz == 20 && nrot == 3 && need_x[0] == 20 && need_z[0] == 20);
  // Right around the anchor: to (20, 20), rot 1
  pc_outdoor_ftr_turn_units(aFTR_SHAPE_TYPEB_0, 2, 20, 21, 20, 21, -1, &nux, &nuz, &nrot, need_x, need_z);
  CHECK(nrot == 1 && need_x[1] == 20 && need_z[1] == 20);
  // 1x1 / 2x2: in place
  CHECK(pc_outdoor_ftr_turn_units(aFTR_SHAPE_TYPEC, 0, 20, 21, 20, 21, -1, &nux, &nuz, &nrot, need_x, need_z) == 0);
  CHECK(nux == 20 && nuz == 21 && nrot == 3);

  // The turn: 5.6 deg at first, slowing, about 22 frames
  t = pc_outdoor_ftr_turn_step(0.0f, 1.0f);
  CHECK(t > 5.5f && t < 5.7f);
  for(frames = 1, prev = t; t < 90.0f && frames < 100; frames++) {
    t = pc_outdoor_ftr_turn_step(t, 1.0f);
    CHECK(t > prev);
    prev = t;
  }
  CHECK(frames >= 18 && frames <= 26);

  // Judge: a desk in front, stick neutral then full left (holding from the north side... the player is north of
  // it facing south: side UP, left = the stick's left)
  t_reset();
  memset(s_rigs, 0, sizeof(s_rigs));
  t_player(20, 20, 0);
  CHECK(t_place(DESK) == 0 && s_pieces[0].rot == mRmTp_DIRECT_NORTH);
  CHECK(pc_outdoor_ftr_hold_begin(20, 21, &s_player.actor_class.world.position, aMR_DIRECT_DOWN, &nice));
  CHECK(nice.x == 20 * 40.0f + 20.0f && nice.z == s_player.actor_class.world.position.z);
  CHECK(pc_outdoor_ftr_hold_judge(game, TRUE) == 1); // neutral: armed
  s_rig = 1; // with an FTR_ACTOR: set up again at once, never a frame without it
  pc_outdoor_ftr_update(game);
  s_rig_ct = 0;
  t_stick(-1.0f, 0.0f);
  CHECK(pc_outdoor_ftr_hold_judge(game, TRUE) == 5 && s_pieces[0].rot == mRmTp_DIRECT_WEST);
  CHECK(s_rig_ct == 1 && pc_outdoor_ftr_actor_of(&s_pieces[0]) != NULL);
  s_rig = 0;
  for(frames = 0; frames < 60 && pc_outdoor_ftr_hold_judge(game, TRUE) == 5; frames++) {
    pc_outdoor_ftr_update(game);
  }
  CHECK(frames > 18 && frames < 35 && s_pieces[0].anim.state == PC_OUTDOOR_FTR_ANIM_NONE);
  CHECK(pc_outdoor_ftr_hold_judge(game, TRUE) == 1); // stick still held: once per flick
  CHECK(s_pieces[0].rot == mRmTp_DIRECT_WEST);
  t_stick(0.0f, 0.0f);
  pc_outdoor_ftr_hold_judge(game, FALSE);

  // 1x2 (bed: anchor (20, 21) + (19, 21)), turned around the end nearest the player (the anchor); the corner it
  // sweeps over is taken: refused, nothing changes
  t_reset();
  t_player(20, 20, 0);
  CHECK(t_place(BED) == 0);
  *fg(19, 22) = DESK;
  t_hold(20, 21);
  pc_outdoor_ftr_hold_judge(game, TRUE);
  t_stick(-1.0f, 0.0f);
  CHECK(pc_outdoor_ftr_hold_judge(game, TRUE) == 1 && s_pieces[0].rot == 2 && *fg(19, 21) == PAPER);
  // Free: (19, 21) emptied, the paper on (20, 22)
  *fg(19, 22) = EMPTY_NO;
  t_stick(0.0f, 0.0f);
  pc_outdoor_ftr_hold_judge(game, TRUE);
  t_stick(-1.0f, 0.0f);
  CHECK(pc_outdoor_ftr_hold_judge(game, TRUE) == 5);
  CHECK(s_pieces[0].rot == 3 && *fg(19, 21) == EMPTY_NO && *fg(20, 22) == PAPER && *fg(20, 21) == BED);
  t_stick(0.0f, 0.0f);
}

// Push: 17 frames of straining (9), then 2 once; units at once, the model slides; blocked = no retry until the stick
// leaves the direction
static void test_push(void) {
  GAME* game = &s_play.game;
  int n9 = 0, r;
  xyz_t nice;

  // The room's curve: 0 -> 1, eased, about half way at frame 14
  CHECK(pc_outdoor_ftr_slide_curve(1.0f, FALSE) == 0.0f && pc_outdoor_ftr_slide_curve(25.0f, FALSE) == 1.0f);
  CHECK(pc_outdoor_ftr_slide_curve(14.0f, FALSE) > 0.45f && pc_outdoor_ftr_slide_curve(14.0f, FALSE) < 0.55f);
  CHECK(pc_outdoor_ftr_slide_curve(3.0f, FALSE) < 0.01f && pc_outdoor_ftr_slide_curve(24.0f, FALSE) > 0.99f
        && pc_outdoor_ftr_slide_curve(25.0f, TRUE) == 1.0f && pc_outdoor_ftr_slide_curve(13.0f, TRUE) > 0.45f);

  t_reset();
  memset(s_rigs, 0, sizeof(s_rigs));
  t_stick(0.0f, 0.0f);
  t_player(20, 20, 0); // north of the desk, facing south: pushing = +z
  CHECK(t_place(DESK) == 0);
  CHECK(pc_outdoor_ftr_hold_begin(20, 21, &s_player.actor_class.world.position, aMR_DIRECT_DOWN, &nice));
  pc_outdoor_ftr_hold_judge(game, TRUE);
  t_stick(0.0f, -1.0f); // south
  s_floor_se = 0;
  while((r = pc_outdoor_ftr_hold_judge(game, TRUE)) == 9 && n9 < 100) {
    n9++;
  }
  CHECK(r == 2 && n9 == 16 && s_floor_se == 1);
  CHECK(s_pieces[0].uz == 22 && *fg(20, 21) == EMPTY_NO && *fg(20, 22) == DESK);
  CHECK(s_pieces[0].anim.state == PC_OUTDOOR_FTR_ANIM_SLIDE);
  CHECK(pc_outdoor_ftr_hold_judge(game, TRUE) == 1); // once per move
  for(int f = 0; f < 45; f++) { // 3 frames of delay, then 24 keyframes at half speed
    pc_outdoor_ftr_update(game);
  }
  CHECK(s_pieces[0].anim.state == PC_OUTDOOR_FTR_ANIM_SLIDE);
  for(int f = 0; f < 10; f++) {
    pc_outdoor_ftr_update(game);
  }
  CHECK(s_pieces[0].anim.state == PC_OUTDOOR_FTR_ANIM_NONE);
  // The player is now one unit behind where they hold it: nothing until they get there
  CHECK(pc_outdoor_ftr_hold_judge(game, TRUE) == 1);
  t_player(20, 21, 0);
  // Something in the way: 17 frames of straining, then the puff, and no new try while the stick stays
  *fg(20, 23) = CHAIR;
  n9 = 0;
  while((r = pc_outdoor_ftr_hold_judge(game, TRUE)) == 9 && n9 < 100) {
    n9++;
  }
  CHECK(r == 1 && n9 == 16 && s_pieces[0].uz == 22);
  for(int f = 0; f < 30; f++) {
    CHECK(pc_outdoor_ftr_hold_judge(game, TRUE) == 1);
  }
  t_stick(0.0f, 0.0f);
  pc_outdoor_ftr_hold_judge(game, FALSE);
}

// Pull: straining (10), then 3 once; the piece moves into the player's unit (no column there while it slides), the
// player steps back one unit; needs a walkable unit behind
static void test_pull(void) {
  GAME* game = &s_play.game;
  int n10 = 0, r;
  xyz_t nice, target;

  t_reset();
  memset(s_rigs, 0, sizeof(s_rigs));
  t_stick(0.0f, 0.0f);
  t_player(20, 20, 0); // north of the desk, facing south: pulling = -z
  CHECK(t_place(DESK) == 0);
  CHECK(pc_outdoor_ftr_hold_begin(20, 21, &s_player.actor_class.world.position, aMR_DIRECT_DOWN, &nice));
  pc_outdoor_ftr_hold_judge(game, TRUE);
  // A tree behind the player: strain, then the puff
  s_col_ux = 20;
  s_col_uz = 19;
  t_stick(0.0f, 1.0f); // north, toward the player
  while((r = pc_outdoor_ftr_hold_judge(game, TRUE)) == 10 && n10 < 100) {
    n10++;
  }
  CHECK(r == 1 && n10 == 16 && s_pieces[0].uz == 21);
  // Room behind: the pull
  s_col_ux = s_col_uz = -1;
  t_stick(0.0f, 0.0f);
  pc_outdoor_ftr_hold_judge(game, TRUE);
  t_stick(0.0f, 1.0f);
  n10 = 0;
  while((r = pc_outdoor_ftr_hold_judge(game, TRUE)) == 10 && n10 < 100) {
    n10++;
  }
  CHECK(r == 3 && n10 == 16);
  CHECK(s_pieces[0].uz == 20 && *fg(20, 21) == EMPTY_NO && *fg(20, 20) == DESK);
  pc_outdoor_ftr_pull_target(&target);
  CHECK(target.x == nice.x && target.z == nice.z - 40.0f);
  CHECK(!pc_outdoor_ftr_blocks(DESK, 20, 20)); // under the player while it slides
  for(int f = 0; f < 60; f++) {
    pc_outdoor_ftr_update(game);
  }
  CHECK(s_pieces[0].anim.state == PC_OUTDOOR_FTR_ANIM_NONE && pc_outdoor_ftr_blocks(DESK, 20, 20));
  t_stick(0.0f, 0.0f);
  pc_outdoor_ftr_hold_judge(game, FALSE);
}

// No push or pull that takes the player into another acre (acres are 16 units here); the piece alone may cross
static void test_acre_border(void) {
  GAME* game = &s_play.game;
  int n = 0, r;
  xyz_t nice;

  // Player at the top row of acre 1 (uz 16), desk south of them: pulling would step them into acre 0
  t_reset();
  memset(s_rigs, 0, sizeof(s_rigs));
  t_stick(0.0f, 0.0f);
  t_player(20, 16, 0);
  CHECK(t_place(DESK) == 0);
  CHECK(pc_outdoor_ftr_hold_begin(20, 17, &s_player.actor_class.world.position, aMR_DIRECT_DOWN, &nice));
  pc_outdoor_ftr_hold_judge(game, TRUE);
  t_stick(0.0f, 1.0f); // north, toward the player
  while((r = pc_outdoor_ftr_hold_judge(game, TRUE)) == 10 && n < 100) {
    n++;
  }
  CHECK(r == 1 && s_pieces[0].uz == 17);
  t_stick(0.0f, 0.0f);
  pc_outdoor_ftr_hold_judge(game, FALSE);

  // Player at uz 30, desk at 31 (bottom row of acre 1): the push moves the desk into acre 2, the player stays in 1
  t_reset();
  memset(s_rigs, 0, sizeof(s_rigs));
  t_stick(0.0f, 0.0f);
  t_player(20, 30, 0);
  CHECK(t_place(DESK) == 0);
  CHECK(pc_outdoor_ftr_hold_begin(20, 31, &s_player.actor_class.world.position, aMR_DIRECT_DOWN, &nice));
  pc_outdoor_ftr_hold_judge(game, TRUE);
  t_stick(0.0f, -1.0f); // south
  n = 0;
  while((r = pc_outdoor_ftr_hold_judge(game, TRUE)) == 9 && n < 100) {
    n++;
  }
  CHECK(r == 2 && s_pieces[0].uz == 32);
  for(int f = 0; f < 60; f++) {
    pc_outdoor_ftr_update(game);
  }
  // Again from uz 31: now the player would cross
  t_player(20, 31, 0);
  t_stick(0.0f, 0.0f);
  pc_outdoor_ftr_hold_judge(game, TRUE);
  t_stick(0.0f, -1.0f);
  n = 0;
  while((r = pc_outdoor_ftr_hold_judge(game, TRUE)) == 9 && n < 100) {
    n++;
  }
  CHECK(r == 1 && s_pieces[0].uz == 32);
  t_stick(0.0f, 0.0f);
  pc_outdoor_ftr_hold_judge(game, FALSE);
}

// Sitting: which sides, and walking into the seat's front edge for 15 frames
static void test_sit(void) {
  GAME* game = &s_play.game;
  int f;

  // Chairs and sofas only from the side they face (rot 2 = north), stools from any side
  CHECK(pc_outdoor_ftr_can_sit(aFTR_CONTACT_ACTION_CHAIR_UNIDIRECTIONAL, 2, aMR_DIRECT_UP));
  CHECK(!pc_outdoor_ftr_can_sit(aFTR_CONTACT_ACTION_CHAIR_UNIDIRECTIONAL, 2, aMR_DIRECT_DOWN));
  CHECK(pc_outdoor_ftr_can_sit(aFTR_CONTACT_ACTION_CHAIR_SOFA, 0, aMR_DIRECT_DOWN));
  CHECK(!pc_outdoor_ftr_can_sit(aFTR_CONTACT_ACTION_CHAIR_SOFA, 1, aMR_DIRECT_DOWN));
  CHECK(pc_outdoor_ftr_can_sit(aFTR_CONTACT_ACTION_CHAIR_MULTIDIRECTIONAL, 3, aMR_DIRECT_UP));
  CHECK(!pc_outdoor_ftr_can_sit(aFTR_CONTACT_ACTION_NONE, 2, aMR_DIRECT_UP));
  CHECK(!pc_outdoor_ftr_can_sit(aFTR_CONTACT_ACTION_BED_SINGLE, 2, aMR_DIRECT_UP));

  // A chair placed facing the player (north); the player walks into its north edge, facing south
  t_reset();
  memset(s_rigs, 0, sizeof(s_rigs));
  t_player(20, 20, 0);
  CHECK(t_place(CHAIR) == 0 && s_pieces[0].rot == mRmTp_DIRECT_NORTH);
  *fg(20, 21) = CHAIR;
  s_pieces[0].anim.state = PC_OUTDOOR_FTR_ANIM_NONE;
  s_has_profile = 1;
  s_profile.contact_action = aFTR_CONTACT_ACTION_CHAIR_UNIDIRECTIONAL;
  s_player.actor_class.world.position.z = 21 * 40.0f - 14.0f; // against the column
  s_player.actor_class.world.position.x += 3.0f;            // a bit off the middle
  s_player.now_main_index = mPlayer_INDEX_WALK;
  t_stick(0.0f, -1.0f);
  game->mcon.move_angle = DEG2SHORT_ANGLE2(90.0f); // + 270 deg = 0: south on the camera's screen
  s_sat = 0;
  for(f = 0; f < 14; f++) {
    pc_outdoor_ftr_update(game);
  }
  CHECK(s_sat == 0); // not yet
  pc_outdoor_ftr_update(game);
  CHECK(s_sat == 1 && s_sat_dir == aMR_DIRECT_DOWN && s_sat_ftr == mRmTp_FtrItemNo2FtrIdx(CHAIR));
  CHECK(s_sat_pos.x == 20 * 40.0f + 20.0f && s_sat_pos.z == s_player.actor_class.world.position.z); // edge middle
  // Facing 20 deg off: no
  s_player.actor_class.shape_info.rotation.y = DEG2SHORT_ANGLE(20.0f);
  s_sat = 0;
  for(f = 0; f < 30; f++) {
    pc_outdoor_ftr_update(game);
  }
  CHECK(s_sat == 0);
  // From behind (the chair turned to face south): no
  s_player.actor_class.shape_info.rotation.y = 0;
  s_pieces[0].rot = mRmTp_DIRECT_SOUTH;
  for(f = 0; f < 30; f++) {
    pc_outdoor_ftr_update(game);
  }
  CHECK(s_sat == 0);
  // A stool: any side
  s_profile.contact_action = aFTR_CONTACT_ACTION_CHAIR_MULTIDIRECTIONAL;
  for(f = 0; f < 15; f++) {
    pc_outdoor_ftr_update(game);
  }
  CHECK(s_sat == 1);
  // Too far from the edge: no
  s_sat = 0;
  s_player.actor_class.world.position.z = 21 * 40.0f - 25.0f;
  for(f = 0; f < 30; f++) {
    pc_outdoor_ftr_update(game);
  }
  CHECK(s_sat == 0);
  s_has_profile = 0;
  s_player.now_main_index = 0;
  t_stick(0.0f, 0.0f);
  game->mcon.move_angle = 0;
}

int main(void) {
  test_rot();
  test_units();
  test_format();
  test_place_1x1();
  test_place_npc();
  test_blocks();
  test_ground_cleared();
  test_place_big();
  test_intact();
  test_pickup_drop();
  test_can_place();
  test_sidecar();
  test_rigs();
  test_birth();
  test_bye();
  test_quiet_landing();
  test_switch();
  test_hold();
  test_turn();
  test_push();
  test_pull();
  test_acre_border();
  test_sit();
  TEST_DONE();
}
