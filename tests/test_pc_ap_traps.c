// pc/src/pc_ap_traps.c: which trap an item id is, the cursor over received traps (list order, held), the long-trap
// timers, the colour hue (dark entries kept, alpha kept), the pitfall/weed pick, the sidecar and the Resetti rules,
// and the DeathLink receive side (weighted trap pick, the 3-deep queue, the DeathLink bee's sting flag).
#include "test.h"
#define INI_IMPLEMENTATION
#include <ini.h>
#include "../../pc/src/pc_ap_state.c"
#include "../../pc/src/pc_ap_state_file.c"
#include "../../pc/src/pc_ap_traps.c"

common_data_t common_data;

// fake DLL: the received item list
static int64_t t_items[16];
static int t_sender[16];
static size_t t_nitems;
size_t ap_getitemcount(void) { return t_nitems; }
int64_t ap_getitem(size_t idx) { return idx < t_nitems ? t_items[idx] : -1; }
int ap_getitem_sender(size_t idx) { return idx < t_nitems ? t_sender[idx] : -1; }
int ap_player_name(int slot, char* buf, size_t len) { (void)slot; (void)buf; (void)len; return 0; }
// fake DLL DeathLink: the deaths ap_pop_death hands out (one at a time, oldest first as in the DLL)
static char t_death_source[32];
static char t_death_cause[64];
static int t_death_pending;
int ap_pop_death(char* source, size_t slen, char* cause, size_t clen) {
  if (!t_death_pending) { return 0; }
  t_death_pending = 0;
  snprintf(source, slen, "%s", t_death_source);
  snprintf(cause, clen, "%s", t_death_cause);
  return 1;
}
void ap_send_death(const char* cause) { (void)cause; }

// the last toast text (pc_ap_traps_death_tick)
static char t_toast[256];

// stubs for the game side (not called by these tests)
void pc_ap_overlay_toast(const char* text) { snprintf(t_toast, sizeof(t_toast), "%s", text); }
static int t_in_game = 0;
int pc_ap_in_game(struct game_play_s* play) { (void)play; return t_in_game; }
static int t_se_count = 0;
static int t_se_id = 0;
void sAdo_SysTrgStart(u16 id) { t_se_count++; t_se_id = id; }
int pc_ap_time_change_allowed(struct game_play_s* play) { (void)play; return 0; }
static int t_outdoors = 0;
int pc_ap_own_town_outdoors(struct game_play_s* play) { (void)play; return t_outdoors; }
int pc_ap_reload_step(void) { return 0; } // no pause menu reload running
struct home_s* pc_ap_my_home(void) { return NULL; }
int mFI_UtNum2CenterWpos(xyz_t* pos, int ut_x, int ut_z) { (void)pos; (void)ut_x; (void)ut_z; return 0; }
int mFI_Wpos2UtNum(int* ut_x, int* ut_z, xyz_t pos) { (void)ut_x; (void)ut_z; (void)pos; return 0; }
mActor_name_t* mFI_GetUnitFG(xyz_t pos) { (void)pos; return NULL; }
int mFI_Wpos2DepositGet(xyz_t pos) { (void)pos; return 0; }
int mCoBG_GetHoleNumber(xyz_t pos) { (void)pos; return -1; }
int mCoBG_CheckHole_OrgAttr(u32 attr) { (void)attr; return 0; }
u32 mCoBG_Wpos2Attribute(xyz_t pos, s8* cant_dig) { (void)pos; (void)cant_dig; return 0; }
int mCoBG_Attribute2CheckPlant(u32 attr, const xyz_t* pos) { (void)attr; (void)pos; return -1; }
int mFI_UtNumtoFGSet_common(mActor_name_t item, int ut_x, int ut_z, int update) {
  (void)item; (void)ut_x; (void)ut_z; (void)update;
  return 0;
}
void mFI_SetFGUpData(void) {}
static int t_field_data = 0;
int mFI_CheckFieldData(void) { return t_field_data; }
mFM_field_pal_c* mFI_GetFieldPal(void) { return NULL; }
ACTOR* Actor_info_make_actor(Actor_info* info, GAME* game, s16 profile, f32 x, f32 y, f32 z, s16 rx, s16 ry, s16 rz,
                             s8 bx, s8 bz, s16 idx, mActor_name_t name, s16 arg, s8 npc, int bank) {
  (void)info; (void)game; (void)profile; (void)x; (void)y; (void)z; (void)rx; (void)ry; (void)rz; (void)bx;
  (void)bz; (void)idx; (void)name; (void)arg; (void)npc; (void)bank;
  return NULL;
}
void mPlib_change_player_face(GAME* game) { (void)game; }
void DCStoreRange(void* addr, u32 len) { (void)addr; (void)len; }
PLAYER_ACTOR* get_player_actor_withoutCheck(GAME_PLAY* play) { (void)play; return NULL; }
f32 fqrand(void) { return 0.25f; }
f32 sin_s(s16 angle) { return (f32)angle / 32768.0f; }
f32 cos_s(s16 angle) { (void)angle; return 1.0f; }
// the palettes the colour trap snapshots
unsigned char earth_pal_dummy[16 * sizeof(unsigned short)];
unsigned char cliff_pal_dummy[16 * sizeof(unsigned short)];
unsigned char bush_pal_dummy[16 * sizeof(unsigned short)];

static void items_reset(void) {
  memset(t_items, 0, sizeof(t_items));
  memset(t_sender, 0, sizeof(t_sender));
  t_nitems = 0;
}

static void test_kinds(void) {
  static const char* names[PC_AP_TRAP_KINDS] = { "Bee Trap", "Gyroid Face Trap", "Resetti Trap", "Pitfall Trap",
                                                 "Weed Trap", "Cockroach Trap", "Color Trap" };
  CHECK(pc_ap_trap_kind(PC_AP_TRAP_ID_BASE + 0) == PC_AP_TRAP_BEE);
  CHECK(pc_ap_trap_kind(PC_AP_TRAP_ID_BASE + PC_AP_TRAP_KINDS - 1) == PC_AP_TRAP_COLOR);
  CHECK(pc_ap_trap_kind(PC_AP_TRAP_ID_BASE + PC_AP_TRAP_KINDS) == -1); // 0x10387 is not one (32 ids reserved)
  CHECK(pc_ap_trap_kind(PC_AP_TRAP_ID_BASE - 1) == -1);
  CHECK(pc_ap_trap_kind(0) == -1);
  CHECK(pc_ap_trap_kind(-5) == -1);
  for (int k = 0; k < PC_AP_TRAP_KINDS; k++) {
    CHECK_STR(pc_ap_trap_name(k), names[k]);
  }
  CHECK_STR(pc_ap_trap_name(-1), "");
  CHECK_STR(pc_ap_trap_name(PC_AP_TRAP_KINDS), "");
}

static void test_cursor(void) {
  pc_ap_traps t;
  int kind;

  pc_ap_traps_init(&t, NULL);
  items_reset();
  CHECK(pc_ap_traps_next(&t, &kind) == -1);
  // received: something, bee, something, resetti, pitfall
  t_nitems = 5;
  t_items[0] = 0x1000;
  t_items[1] = PC_AP_TRAP_ID_BASE + PC_AP_TRAP_BEE;
  t_items[2] = 0x1001;
  t_items[3] = PC_AP_TRAP_ID_BASE + PC_AP_TRAP_RESETTI;
  t_items[4] = PC_AP_TRAP_ID_BASE + PC_AP_TRAP_PITFALL;
  CHECK(pc_ap_traps_received() == 3);
  CHECK(pc_ap_traps_next(&t, &kind) == 1);
  CHECK(kind == PC_AP_TRAP_BEE);
  // not applied: the same one again (held, e.g. waiting for the safe point)
  CHECK(pc_ap_traps_next(&t, &kind) == 1);
  pc_ap_traps_applied(&t);
  CHECK(t.applied == 1);
  CHECK(pc_ap_traps_next(&t, &kind) == 3);
  CHECK(kind == PC_AP_TRAP_RESETTI);
  pc_ap_traps_applied(&t);
  CHECK(pc_ap_traps_next(&t, &kind) == 4);
  CHECK(kind == PC_AP_TRAP_PITFALL);
  pc_ap_traps_applied(&t);
  CHECK(pc_ap_traps_next(&t, &kind) == -1);
  // the DLL re-sends the whole list on a reconnect: nothing fires twice
  CHECK(pc_ap_traps_next(&t, &kind) == -1);

  // several due at once, as the tick's loop takes them: each one in list order, none skipped
  pc_ap_traps_init(&t, NULL);
  items_reset();
  t_nitems = 6;
  t_items[0] = PC_AP_TRAP_ID_BASE + PC_AP_TRAP_WEED;
  t_items[1] = PC_AP_TRAP_ID_BASE + PC_AP_TRAP_BEE;
  t_items[2] = 0x1000;
  t_items[3] = PC_AP_TRAP_ID_BASE + PC_AP_TRAP_FACE;
  t_items[4] = PC_AP_TRAP_ID_BASE + PC_AP_TRAP_COLOR;
  t_items[5] = PC_AP_TRAP_ID_BASE + PC_AP_TRAP_BEE;
  static const int want_idx[] = { 0, 1, 3, 4, 5 };
  static const int want_kind[] = { PC_AP_TRAP_WEED, PC_AP_TRAP_BEE, PC_AP_TRAP_FACE, PC_AP_TRAP_COLOR, PC_AP_TRAP_BEE };
  int got = 0;
  int idx;
  while ((idx = pc_ap_traps_next(&t, &kind)) >= 0 && got < 5) {
    CHECK(idx == want_idx[got]);
    CHECK(kind == want_kind[got]);
    pc_ap_traps_applied(&t);
    got++;
  }
  CHECK(got == 5);
  CHECK(t.applied == 5);
}

static void test_frames(void) {
  pc_ap_traps t;

  pc_ap_traps_init(&t, NULL);
  CHECK(pc_ap_traps_frame(&t) == 0);
  // gyroid face: runs down, ends without a signal (it just stops being re-applied)
  t.face_frames = 2;
  CHECK(pc_ap_traps_frame(&t) == 0);
  CHECK(t.face_frames == 1);
  CHECK(pc_ap_traps_frame(&t) == 0);
  CHECK(t.face_frames == 0);
  CHECK(pc_ap_traps_frame(&t) == 0);
  CHECK(t.face_frames == 0);
  // colour: the frame it runs out says "restore now", exactly once
  t.color_frames = 2;
  CHECK(pc_ap_traps_frame(&t) == 0);
  CHECK(pc_ap_traps_frame(&t) == 1);
  CHECK(t.color_frames == 0);
  CHECK(pc_ap_traps_frame(&t) == 0);
  // 10 minutes of play frames
  CHECK(PC_AP_TRAP_FRAMES == 36000);
}

static void test_hue(void) {
  pc_ap_traps_hue h;
  unsigned short dark5 = 0x8000 | (1 << 10) | (0 << 5) | 1;  // r+g+b = 2: an outline
  unsigned short dark4 = (2 << 12) | (1 << 8) | (1 << 4) | 0; // r+g+b = 2: transparent outline
  unsigned short red = 0x8000 | (0x1F << 10);
  unsigned short semi = (5 << 12) | (0xF << 8) | (0x0 << 4) | 0x0; // RGBA4, red
  int r, g, b;

  // angle 0: the identity (integer rounding only)
  pc_ap_traps_hue_init(&h, 0);
  for (int i = 0; i < 32; i++) {
    unsigned short v = (unsigned short)(0x8000 | (i << 10) | ((31 - i) << 5) | (i & 0x1F));
    unsigned short out = pc_ap_traps_hue_apply(&h, v);
    int dr = ((out >> 10) & 0x1F) - ((v >> 10) & 0x1F);
    int dg = ((out >> 5) & 0x1F) - ((v >> 5) & 0x1F);
    int db = (out & 0x1F) - (v & 0x1F);
    CHECK(dr >= -1 && dr <= 1 && dg >= -1 && dg <= 1 && db >= -1 && db <= 1);
    CHECK((out & 0x8000) != 0);
  }
  // very dark entries are left alone
  CHECK(pc_ap_traps_hue_apply(&h, dark5) == dark5);
  CHECK(pc_ap_traps_hue_apply(&h, dark4) == dark4);
  // a rotation keeps the alpha bits of an RGBA4 entry and never blacks a visible one out
  pc_ap_traps_hue_init(&h, 0x4000); // a quarter turn
  unsigned short out = pc_ap_traps_hue_apply(&h, semi);
  CHECK((out & 0x8000) == 0);
  CHECK(((out >> 12) & 0x7) == 5);
  r = (out >> 8) & 0xF;
  g = (out >> 4) & 0xF;
  b = out & 0xF;
  CHECK(r + g + b > 0);
  out = pc_ap_traps_hue_apply(&h, red);
  CHECK((out & 0x8000) != 0);
  r = (out >> 10) & 0x1F;
  g = (out >> 5) & 0x1F;
  b = out & 0x1F;
  CHECK(r + g + b > 0);
  // different, i.e. the trap shows
  CHECK(out != red);
}

static void test_pick(void) {
  float rnd[8] = { 0.9f, 0.5f, 0.1f, 0.99f, 0.0f, 0.33f, 0.66f, 0.5f };
  int out[8];

  CHECK(pc_ap_traps_pick(0, 3, rnd, out) == 0);
  CHECK(pc_ap_traps_pick(10, 0, rnd, out) == 0);
  CHECK(pc_ap_traps_pick(10, -1, rnd, out) == 0);
  // fewer candidates than wanted: all of them
  CHECK(pc_ap_traps_pick(3, 5, rnd, out) == 3);
  CHECK(out[0] == 0 && out[1] == 1 && out[2] == 2);
  // n picks, distinct, in range, ascending (the caller walks its candidates once)
  CHECK(pc_ap_traps_pick(25, 5, rnd, out) == 5);
  for (int i = 0; i < 5; i++) {
    CHECK(out[i] >= 0 && out[i] < 25);
    if (i > 0) {
      CHECK(out[i] > out[i - 1]);
    }
  }
  // all of them, in order
  CHECK(pc_ap_traps_pick(4, 4, rnd, out) == 4);
  CHECK(out[0] == 0 && out[1] == 1 && out[2] == 2 && out[3] == 3);
  // a draw of 0 always takes the lowest index, so the rest falls back to the top ones (Floyd's: 0 plus the last
  // wanted - 1 indices)
  for (int i = 0; i < 8; i++) {
    rnd[i] = 0.0f;
  }
  CHECK(pc_ap_traps_pick(25, 5, rnd, out) == 5);
  CHECK(out[0] == 0);
  for (int i = 1; i < 5; i++) {
    CHECK(out[i] == 25 - 5 + i);
  }
}

static void test_sidecar(void) {
  pc_ap_traps t;

  pc_ap_traps_init(&t, NULL);
  t.applied = 7;
  t.resetti = 1;
  t.face_frames = 123;
  t.color_frames = 456;
  t.goki = 9;
  ini_t* ini = ini_create(NULL);
  pc_ap_traps_save(&t, ini);
  CHECK(pc_ap_state_write("traps.ini", ini));
  ini_destroy(ini);

  pc_ap_traps_init(&t, NULL);
  ini = pc_ap_state_read("traps.ini");
  CHECK(ini != NULL);
  pc_ap_traps_load(&t, ini);
  ini_destroy(ini);
  CHECK(t.applied == 7);
  CHECK(t.resetti == 1);
  CHECK(t.face_frames == 123);
  CHECK(t.color_frames == 456);
  CHECK(t.goki == 9);

  // a new town (no sidecar): the traps already received are not fired again
  items_reset();
  t_nitems = 4;
  t_items[0] = PC_AP_TRAP_ID_BASE + PC_AP_TRAP_BEE;
  t_items[1] = 0x1000;
  t_items[2] = PC_AP_TRAP_ID_BASE + PC_AP_TRAP_WEED;
  t_items[3] = PC_AP_TRAP_ID_BASE + PC_AP_TRAP_COLOR;
  pc_ap_traps_load(&t, NULL);
  CHECK(t.applied == 3);
  CHECK(t.resetti == 0);
  CHECK(t.face_frames == 0);
  CHECK(t.color_frames == 0);
  CHECK(t.goki == 0);
  int kind;
  CHECK(pc_ap_traps_next(&t, &kind) == -1);
}

// Colour trap on the bg dummy palettes (no field palettes in the stub): a second trap while one runs must still end
// on the exact vanilla colours, not the first trap's tint
static void test_color_twice(void) {
  pc_ap_traps t;
  unsigned short vanilla[16];
  unsigned short* earth = (unsigned short*)earth_pal_dummy;

  for(int k = 0; k < 16; k++) {
    vanilla[k] = (unsigned short)(0x8000 | (0x1F << 10) | ((k + 8) << 5) | 4); // opaque RGB5 reds/oranges (not gray)
  }
  memcpy(earth, vanilla, sizeof(vanilla));
  pc_ap_traps_init(&t, NULL);
  items_reset();
  t_field_data = 1;
  CHECK(pc_ap_traps_apply_one(&t, PC_AP_TRAP_COLOR, NULL) == 1);
  CHECK(t.color_frames == PC_AP_TRAP_FRAMES);
  CHECK(memcmp(earth, vanilla, sizeof(vanilla)) != 0); // tinted
  t.color_frames = 5;
  CHECK(pc_ap_traps_apply_one(&t, PC_AP_TRAP_COLOR, NULL) == 1);
  CHECK(t.color_frames == PC_AP_TRAP_FRAMES); // reset, not added
  CHECK(memcmp(earth, vanilla, sizeof(vanilla)) != 0);
  // a scene load refills the palette: the view tick (before pc_ap_tick's in-game gate) repaints it outdoors, also
  // in fades / door cutscenes; not elsewhere, and the in-game tick doesn't repaint
  memcpy(earth, vanilla, sizeof(vanilla));
  pc_ap_traps_view_tick(&t, NULL);
  CHECK(memcmp(earth, vanilla, sizeof(vanilla)) == 0);
  t_outdoors = 1;
  t_in_game = 1;
  pc_ap_traps_tick(&t, NULL);
  CHECK(memcmp(earth, vanilla, sizeof(vanilla)) == 0);
  t_in_game = 0;
  pc_ap_traps_view_tick(&t, NULL);
  CHECK(memcmp(earth, vanilla, sizeof(vanilla)) != 0);
  t_outdoors = 0;
  // runs out: the tick restores
  t.color_frames = 1;
  pc_ap_traps_tick(&t, NULL);
  CHECK(t.color_frames == 0);
  CHECK(memcmp(earth, vanilla, sizeof(vanilla)) == 0);
  t_field_data = 0;
}

// The hit sound: once per tick however many traps land, not for a trap still waiting on its safe point
static void test_sound(void) {
  pc_ap_traps t;

  pc_ap_traps_init(&t, NULL);
  items_reset();
  t_in_game = 1;
  t_se_count = 0;
  t_nitems = 2;
  t_items[0] = PC_AP_TRAP_ID_BASE + PC_AP_TRAP_RESETTI;
  t_items[1] = PC_AP_TRAP_ID_BASE + PC_AP_TRAP_RESETTI;
  pc_ap_traps_tick(&t, NULL);
  CHECK(t.applied == 2);
  CHECK(t_se_count == 1);
  CHECK(t_se_id == 0x136);
  // nothing new: silent
  pc_ap_traps_tick(&t, NULL);
  CHECK(t_se_count == 1);
  // a bee waits outdoors-only (stub: never town_out): no sound
  t_items[2] = PC_AP_TRAP_ID_BASE + PC_AP_TRAP_BEE;
  t_nitems = 3;
  pc_ap_traps_tick(&t, NULL);
  CHECK(t.applied == 2);
  CHECK(t_se_count == 1);
  t_in_game = 0;
  items_reset();
  t.resetti = 0;
}

static void test_resetti(void) {
  pc_ap_traps t;
  ap_slotdata sd;

  memset(&sd, 0, sizeof(sd));
  sd.valid = 1;
  sd.accumulate_resetti = 0;
  pc_ap_traps_init(&t, &sd);
  CHECK(!pc_ap_traps_resetti_pending(&t));
  CHECK(pc_ap_traps_resetti_count(&t) == 1); // nothing pending: an ordinary reset counts
  t.resetti = 1;
  CHECK(pc_ap_traps_resetti_pending(&t));
  CHECK(pc_ap_traps_resetti_count(&t) == 0); // the trap's, Accumulate off: no count
  CHECK(!pc_ap_traps_resetti_pending(&t));   // used up
  CHECK(pc_ap_traps_resetti_count(&t) == 1);

  sd.accumulate_resetti = 1;
  pc_ap_traps_init(&t, &sd);
  t.resetti = 1;
  CHECK(pc_ap_traps_resetti_count(&t) == 1); // the trap's too, Accumulate on
  CHECK(!pc_ap_traps_resetti_pending(&t));

  // resetti_on (Instant text gate): Resetti Trap items in the pool, or a DeathLink Resetti weight with DeathLink on
  CHECK(!t.resetti_on);
  sd.trap_counts[PC_AP_TRAP_RESETTI] = 2;
  pc_ap_traps_init(&t, &sd);
  CHECK(t.resetti_on);
  sd.trap_counts[PC_AP_TRAP_RESETTI] = 0;
  sd.trap_counts[PC_AP_TRAP_BEE] = 5;
  sd.death_link_trap_weights[PC_AP_TRAP_RESETTI] = 1;
  pc_ap_traps_init(&t, &sd);
  CHECK(!t.resetti_on); // the weight without DeathLink
  sd.death_link = 1;
  pc_ap_traps_init(&t, &sd);
  CHECK(t.resetti_on);
  pc_ap_traps_init(&t, NULL);
  CHECK(!t.resetti_on);
}

// DeathLink receive: one trap kind by weight (all 0 = the toast only), the queue (3 deep, oldest first) and the
// DeathLink bee's sting flag
static void test_death_weights(void) {
  int zero[PC_AP_TRAP_KINDS] = { 0, 0, 0, 0, 0, 0, 0 };
  int one[PC_AP_TRAP_KINDS] = { 0, 0, 0, 0, 0, 0, 0 };
  // the apworld's own test weights: only Resetti 5, Pitfall 1, Weed 1
  int w[PC_AP_TRAP_KINDS] = { 0, 0, 5, 1, 1, 0, 0 };
  int count[PC_AP_TRAP_KINDS] = { 0, 0, 0, 0, 0, 0, 0 };

  // every trap off: no trap at all
  CHECK(pc_ap_traps_pick_weight(zero, PC_AP_TRAP_KINDS, 0.0f) == -1);
  CHECK(pc_ap_traps_pick_weight(zero, PC_AP_TRAP_KINDS, 0.999f) == -1);
  CHECK(pc_ap_traps_pick_weight(NULL, PC_AP_TRAP_KINDS, 0.5f) == -1);
  CHECK(pc_ap_traps_pick_weight(zero, 0, 0.5f) == -1);
  // negative weights are not weights (the parser clamps them, this doesn't rely on that)
  one[PC_AP_TRAP_BEE] = -5;
  CHECK(pc_ap_traps_pick_weight(one, PC_AP_TRAP_KINDS, 0.5f) == -1);

  // a single non-zero weight wins every roll, and roll = 1.0 clamps instead of running past the end
  one[PC_AP_TRAP_BEE] = 0;
  one[PC_AP_TRAP_RESETTI] = 7;
  for (int i = 0; i < 9; i++) {
    CHECK(pc_ap_traps_pick_weight(one, PC_AP_TRAP_KINDS, (float)i / 8.0f) == PC_AP_TRAP_RESETTI);
  }
  CHECK(pc_ap_traps_pick_weight(one, PC_AP_TRAP_KINDS, 1.0f) == PC_AP_TRAP_RESETTI);

  // weight ranges: [0, 5/7) Resetti, [5/7, 6/7) Pitfall, [6/7, 1) Weed; zero-weight kinds never turn up
  CHECK(pc_ap_traps_pick_weight(w, PC_AP_TRAP_KINDS, 0.0f) == PC_AP_TRAP_RESETTI);
  CHECK(pc_ap_traps_pick_weight(w, PC_AP_TRAP_KINDS, 0.714f) == PC_AP_TRAP_RESETTI); // 4.998 of 7
  CHECK(pc_ap_traps_pick_weight(w, PC_AP_TRAP_KINDS, 0.715f) == PC_AP_TRAP_PITFALL);  // 5.005
  CHECK(pc_ap_traps_pick_weight(w, PC_AP_TRAP_KINDS, 0.856f) == PC_AP_TRAP_PITFALL);  // 5.992
  CHECK(pc_ap_traps_pick_weight(w, PC_AP_TRAP_KINDS, 0.858f) == PC_AP_TRAP_WEED);     // 6.006
  CHECK(pc_ap_traps_pick_weight(w, PC_AP_TRAP_KINDS, 0.999f) == PC_AP_TRAP_WEED);
  // distribution sanity: 1000 evenly spread rolls give exactly the 5:1:1 split (no rounding drift)
  for (int i = 0; i < 1000; i++) {
    int k = pc_ap_traps_pick_weight(w, PC_AP_TRAP_KINDS, ((float)i + 0.5f) / 1000.0f);
    CHECK(k >= 0 && k < PC_AP_TRAP_KINDS);
    count[k]++;
  }
  CHECK(count[PC_AP_TRAP_RESETTI] == 714);
  CHECK(count[PC_AP_TRAP_PITFALL] == 143);
  CHECK(count[PC_AP_TRAP_WEED] == 143);
  CHECK(count[PC_AP_TRAP_BEE] == 0 && count[PC_AP_TRAP_FACE] == 0 && count[PC_AP_TRAP_COCKROACH] == 0 &&
        count[PC_AP_TRAP_COLOR] == 0);
}

static void test_death_queue(void) {
  pc_ap_traps t;
  ini_t* ini;

  pc_ap_traps_init(&t, NULL);
  CHECK(pc_ap_traps_death_peek(&t) == -1);
  CHECK(!pc_ap_traps_death_queue(&t, -1));
  CHECK(!pc_ap_traps_death_queue(&t, PC_AP_TRAP_KINDS));
  CHECK(pc_ap_traps_death_queue(&t, PC_AP_TRAP_BEE));
  CHECK(pc_ap_traps_death_queue(&t, PC_AP_TRAP_RESETTI));
  CHECK(pc_ap_traps_death_queue(&t, PC_AP_TRAP_WEED));
  CHECK(t.death_count == PC_AP_DEATH_QUEUE);
  CHECK(PC_AP_DEATH_QUEUE == 3);
  // a 4th death waits for nothing: dropped, the toast already showed
  CHECK(!pc_ap_traps_death_queue(&t, PC_AP_TRAP_PITFALL));
  CHECK(t.death_count == 3);
  // oldest first
  CHECK(pc_ap_traps_death_peek(&t) == PC_AP_TRAP_BEE);
  pc_ap_traps_death_pop(&t);
  CHECK(pc_ap_traps_death_peek(&t) == PC_AP_TRAP_RESETTI);
  pc_ap_traps_death_pop(&t);
  CHECK(pc_ap_traps_death_peek(&t) == PC_AP_TRAP_WEED);
  pc_ap_traps_death_pop(&t);
  CHECK(pc_ap_traps_death_peek(&t) == -1);
  pc_ap_traps_death_pop(&t); // popping an empty queue is harmless
  CHECK(t.death_count == 0);
  CHECK(pc_ap_traps_death_queue(&t, PC_AP_TRAP_COLOR)); // room again

  // memory only: the sidecar doesn't keep the queue. A load keeps what is queued (it applies in the new session) and
  // drops the bee flag (the bee actor is gone)
  t.death_bee = 5;
  ini = ini_create(NULL);
  pc_ap_traps_save(&t, ini);
  CHECK(t.death_count == 1);
  pc_ap_traps_load(&t, ini);
  ini_destroy(ini);
  CHECK(t.death_count == 1);
  CHECK(pc_ap_traps_death_peek(&t) == PC_AP_TRAP_COLOR);
  CHECK(t.death_bee == 0);
}

static void test_death_bee(void) {
  pc_ap_traps t;

  pc_ap_traps_init(&t, NULL);
  // no DeathLink bee: the sting is sent
  CHECK(pc_ap_traps_death_bee_stung(&t) == 0);
  // the received death's bee stung: not sent, and the flag is used up (the next sting is sent again)
  t.death_bee = PC_AP_TRAP_DEATH_BEE_FRAMES;
  CHECK(pc_ap_traps_death_bee_stung(&t) == 1);
  CHECK(t.death_bee == 0);
  CHECK(pc_ap_traps_death_bee_stung(&t) == 0);
  // a bee that is outrun or left behind goes stale after a minute of play frames
  CHECK(PC_AP_TRAP_DEATH_BEE_FRAMES == 3600);
  t.death_bee = PC_AP_TRAP_DEATH_BEE_FRAMES;
  for (int i = 0; i < PC_AP_TRAP_DEATH_BEE_FRAMES - 1; i++) {
    pc_ap_traps_frame(&t);
  }
  CHECK(t.death_bee == 1);
  pc_ap_traps_frame(&t);
  CHECK(t.death_bee == 0);
  CHECK(pc_ap_traps_death_bee_stung(&t) == 0);
  // a load drops it too: the bee actor doesn't exist any more
  t.death_bee = 100;
  pc_ap_traps_load(&t, NULL);
  CHECK(t.death_bee == 0);
}

static void test_death_tick(void) {
  pc_ap_traps t;
  ap_slotdata sd;

  memset(&sd, 0, sizeof(sd));
  sd.valid = 1;
  sd.death_link = 1;
  sd.death_link_trap_weights[PC_AP_TRAP_RESETTI] = 1;
  pc_ap_traps_init(&t, &sd);
  CHECK(t.death_weights[PC_AP_TRAP_RESETTI] == 1);
  CHECK(t.death_weights[PC_AP_TRAP_BEE] == 0);

  // nothing received: nothing happens
  t_toast[0] = 0;
  pc_ap_traps_death_tick(&t);
  CHECK(t_toast[0] == 0);
  CHECK(pc_ap_traps_death_peek(&t) == -1);

  // Alice died: toast with the trap its weight picked, and the trap queued
  t_death_pending = 1;
  snprintf(t_death_source, sizeof(t_death_source), "Alice");
  snprintf(t_death_cause, sizeof(t_death_cause), "was stung by a bee");
  pc_ap_traps_death_tick(&t);
  CHECK_STR(t_toast, "Alice died: was stung by a bee. " AP_CTRL_RED "Resetti Trap" AP_CTRL_WHITE "!");
  CHECK(pc_ap_traps_death_peek(&t) == PC_AP_TRAP_RESETTI);
  pc_ap_traps_death_pop(&t);

  // the queue is 3 deep: the 4th death is only its toast
  for (int i = 0; i < 3; i++) {
    t_death_pending = 1;
    pc_ap_traps_death_tick(&t);
  }
  CHECK(t.death_count == 3);
  t_death_pending = 1;
  snprintf(t_death_cause, sizeof(t_death_cause), "fell in a hole");
  pc_ap_traps_death_tick(&t);
  CHECK_STR(t_toast, "Alice died: fell in a hole. " AP_CTRL_RED "Resetti Trap" AP_CTRL_WHITE "!");
  CHECK(t.death_count == 3);

  // every weight 0: the toast only (fqrand() = 0.25 here, there is nothing to pick)
  sd.death_link_trap_weights[PC_AP_TRAP_RESETTI] = 0;
  pc_ap_traps_init(&t, &sd);
  t_death_pending = 1;
  pc_ap_traps_death_tick(&t);
  CHECK_STR(t_toast, "Alice died: fell in a hole");
  CHECK(pc_ap_traps_death_peek(&t) == -1);

  // no cause: "<source> died."; no source: someone
  t_death_cause[0] = 0;
  t_death_pending = 1;
  pc_ap_traps_death_tick(&t);
  CHECK_STR(t_toast, "Alice died.");
  t_death_source[0] = 0;
  snprintf(t_death_cause, sizeof(t_death_cause), "drowned");
  t_death_pending = 1;
  pc_ap_traps_death_tick(&t);
  CHECK_STR(t_toast, "Someone died: drowned");
}

int main(void) {
  test_kinds();
  test_cursor();
  test_frames();
  test_hue();
  test_pick();
  test_sidecar();
  test_color_twice();
  test_sound();
  test_resetti();
  test_death_weights();
  test_death_queue();
  test_death_bee();
  test_death_tick();
  TEST_DONE();
}
