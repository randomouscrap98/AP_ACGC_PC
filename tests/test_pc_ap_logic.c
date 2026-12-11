// pc/src/pc_ap_logic*.c (facade): init, houses received, house stage, loans paid, letter
// sending (loan, goal), favor hook, sidecar, tick, time hooks (clock, date request, gate, reload). Uses the real
// modules and sidecar file code (their own logic is in test_pc_ap_<module>).
#include "test.h"
#define INI_IMPLEMENTATION
#include <ini.h>
#include <dirent.h>
#include <stdlib.h>
#include "../../pc/src/pc_ap_state.c"
#include "../../pc/src/pc_ap_state_file.c"
#include "../../pc/src/pc_ap_loansanity.c"
#include "../../pc/src/pc_ap_credit.c"
#include "../../pc/src/pc_ap_favorsanity.c"
#include "../../pc/src/pc_ap_timesanity.c"
#include "../../pc/src/pc_ap_museumsanity.c"
#include "../../pc/src/pc_ap_critter_data.c"
#include "../../pc/src/pc_ap_tools.c"
#include "../../pc/src/pc_ap_money.c"
#include "../../pc/src/pc_ap_fruit.c"
#include "../../pc/src/pc_ap_furniture.c"
#include "../../pc/src/pc_ap_store.c"
#include "../../pc/src/pc_ap_catalogsanity.c"
#include "../../pc/src/pc_ap_shellsanity.c"
#include "../../pc/src/pc_ap_treesanity.c"
#include "../../pc/src/pc_ap_radiosanity.c"
#include "../../pc/src/pc_ap_storage.c"
#include "../../pc/src/pc_outdoor_ftr.c"
#include "../../pc/src/pc_ap_settings.c"
#include "../../pc/src/pc_ap_shells.c"
#include "../../pc/src/pc_ap_weather.c"
mActor_name_t mFI_GetFieldId() { return 0; }
// Traps (pc_ap_traps.c, stage 2 in progress, not reviewed yet): stubs until it gets its own test wiring here
#include "pc_ap_traps.h"
void pc_ap_traps_init(pc_ap_traps* t, const ap_slotdata* sd) { (void)sd; memset(t, 0, sizeof(*t)); }
void pc_ap_traps_load(pc_ap_traps* t, struct ini_t* ini) { (void)t; (void)ini; }
void pc_ap_traps_save(const pc_ap_traps* t, struct ini_t* ini) { (void)t; (void)ini; }
int pc_ap_traps_apply_one(pc_ap_traps* t, int kind, struct game_play_s* play) { (void)t; (void)kind; (void)play; return 0; }
void pc_ap_traps_tick(pc_ap_traps* t, struct game_play_s* play) { (void)t; (void)play; }
void pc_ap_traps_view_tick(pc_ap_traps* t, struct game_play_s* play) { (void)t; (void)play; }
int pc_ap_traps_resetti_pending(const pc_ap_traps* t) { (void)t; return 0; }
int pc_ap_traps_resetti_count(pc_ap_traps* t) { (void)t; return 0; }
// DeathLink send (pc_ap_on_bee_sting): the trap module's bee flag, the save name -> ASCII, the DLL call
int pc_ap_traps_death_bee_stung(pc_ap_traps* t) { (void)t; return 0; }
void pc_ap_traps_death_tick(pc_ap_traps* t) { (void)t; }
void pc_ap_name_from_game(char* dst, size_t len, const u8* src, int src_len) {
  (void)src; (void)src_len;
  if (len) { dst[0] = 0; }
}
void ap_send_death(const char* cause) { (void)cause; }
#include "../../pc/src/pc_ap_logic.c"
#include "../../pc/src/pc_ap_logic_loans.c"
#include "../../pc/src/pc_ap_logic_favors.c"
#include "../../pc/src/pc_ap_logic_goals.c"
#include "../../pc/src/pc_ap_logic_museum.c"
#include "../../pc/src/pc_ap_logic_tools.c"
#include "../../pc/src/pc_ap_logic_store.c"
#include "../../pc/src/pc_ap_logic_catalog.c"
#include "../../pc/src/pc_ap_logic_furniture.c"
#include "../../pc/src/pc_ap_logic_shells.c"
#include "../../pc/src/pc_ap_logic_hint.c"
#include "../../pc/src/pc_ap_logic_trees.c"
#include "../../pc/src/pc_ap_logic_radio.c"
#include "../../pc/src/pc_ap_logic_time.c"
#include "../../pc/src/pc_ap_logic_storage.c"
#include "../../pc/src/pc_ap_logic_traps.c"
#include "../../pc/src/pc_ap_logic_weather.c"
#include "../../pc/src/pc_ap_logic_money.c"
#include "../../pc/src/pc_ap_logic_fruit.c"
#include "../../pc/src/pc_ap_logic_bridge.c"
#include "../../pc/src/pc_ap_platform_pc.c"
// Real date math (Sub_DD, Week, IsOverTime, IsEqualDate...); only the clock itself is stubbed below.
#define lbRTC_GetTime lbRTC_GetTime_real
#define lbRTC_SetTime lbRTC_SetTime_real
#include "../../src/lb_rtc.c"
#include "tables_0_5_0.h"
#undef lbRTC_GetTime
#undef lbRTC_SetTime
const lbRTC_time_c mTM_rtcTime_clear_code = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFFFF };
OSTime OSGetTime(void) { return 0; }
OSTime OSCalendarTimeToTicks(OSCalendarTime* td) { return 0; }
void OSTicksToCalendarTime(OSTime ticks, OSCalendarTime* td) { memset(td, 0, sizeof(*td)); }
void mTM_ymd_2_time(lbRTC_time_c* time, lbRTC_ymd_c* ymd) {
  memset(time, 0, sizeof(*time));
  time->year = ymd->year; time->month = ymd->month; time->day = ymd->day;
}
static lbRTC_time_c t_clock;
static int t_set_times;
static Uint32 t_ticks; // fake pc_ticks_ms
u32 pc_ticks_ms(void) { return t_ticks; }
void lbRTC_GetTime(lbRTC_time_c* time) { *time = t_clock; }
void lbRTC_SetTime(lbRTC_time_c* time) { t_clock = *time; t_set_times++; }
void mAGrw_ClearAllCarp(mFM_fg_c* fg_block) {} // pc_ap_timesanity_normalize (windsocks)

// stubs for what pc_ap_logic.c links against (game + ap_client.dll)
// Save folder = the test's cwd (out/)
void pc_save_root_file_out(char* out, size_t size, const char* fname) { snprintf(out, size, "%s", fname); }
static int t_root_set;
void pc_card_dir_set_root_ap(const char* seed, int team, int player) { t_root_set++; }
void mEnv_RandomWeather(s16* next_weather, s16* next_intensity) { *next_weather = 0; *next_intensity = 0; }
static ap_slotdata t_sd;
static ap_connectstate t_cs;
// Like a real seed, slot_data always carries the pass tables (0.5.0's), whatever a test memsets
const ap_slotdata* ap_getslotdata(void) { t_tables_fill(&t_sd); return &t_sd; }
const ap_connectstate* ap_getconnectstate(void) { return &t_cs; }
static int t_room_valid;
int ap_roomplayer_valid(const ap_roomplayer* rp) { return t_room_valid; }
common_data_t common_data;
int g_pc_paused; // pc_pause_menu.c (pc_ap_play_hold)
static int t_title_demo;
int mEv_CheckTitleDemo(void) { return t_title_demo; }
static int t_first_job;
int mEv_CheckFirstJob(void) { return t_first_job; }
static int t_demo, t_goal_sent;
int mDemo_CheckDemo(void) { return t_demo; }
void ap_send_goal(void) { t_goal_sent++; }
int mPr_CheckCmpPersonalID(PersonalID_c* a, PersonalID_c* b) { return memcmp(a, b, sizeof(*a)) == 0; }
static int t_letters, t_mailbox_full;
void pc_ap_mail_init(pc_ap_mail* m, const ap_slotdata* sd) {}
int pc_ap_mail_send(const pc_ap_mail* m, struct home_s* home, Private_c* priv, const char* body, mActor_name_t present) {
  if (t_mailbox_full) return 0;
  t_letters++;
  return 1;
}
int mHS_get_arrange_idx(int player_no) { return player_no; }
// commas are tested in test_pc_ap_strings; plain number here
void pc_comma_number(char* out, size_t maxsize, int number) { snprintf(out, maxsize, "%d", number); }
static int t_toasts;
static char t_last_toast[128];
void pc_ap_overlay_toast(const char* text) { t_toasts++; snprintf(t_last_toast, sizeof(t_last_toast), "%s", text); }
// Date & Time gate: each stub flag blocks it
static int t_island, t_foreigner, t_first_intro, t_no_submenu;
int mFI_CheckInIsland(void) { return t_island; }
// Town beach acres (bx 1-5, bz 6) for the Shellsanity count; other blocks have nothing
static mActor_name_t t_beach[5][UT_TOTAL_NUM];
mActor_name_t* mFI_BkNumtoUtFGTop(int bx, int bz) {
  return (bz == 6 && bx >= 1 && bx <= 5) ? t_beach[bx - 1] : NULL;
}
int mLd_PlayerManKindCheck(void) { return t_foreigner; }
// pc_outdoor_ftr.c (tested in test_pc_outdoor_ftr)
int mRmTp_FtrItemNo2FtrIdx(mActor_name_t item) { return 0; }
int aMR_pc_CanDrawPlain(u16 ftr_no) { return 0; }
int aMR_pc_GetShape(u16 ftr_no) { return 0; }
void aMR_pc_DrawPlain(GAME* game, u16 ftr_no, const xyz_t* pos, s16 angle, const xyz_t* scale, FTR_ACTOR* rig) {}
void sAdo_OngenTrgStart(u16 id, const xyz_t* pos) {}
f32 sinf_table(f32 x) { return sinf(x); }
int aMR_pc_NeedsActor(u16 ftr_no) { return 0; }
const struct ftr_profile_s* aMR_pc_GetProfile(u16 ftr_no) { return NULL; }
int pc_outdoor_ftr_allowed(u16 ftr_no) { return 0; }
void aMR_pc_ActorDt(FTR_ACTOR* ftr_actor) {}
void aMR_pc_ActorCt(FTR_ACTOR* ftr_actor, u16 ftr_no, const xyz_t* pos, int rot, int switch_bit) {}
int aMR_pc_DefaultSwitch(u16 ftr_no) { return 1; }
void aMR_pc_ActorMove(FTR_ACTOR* ftr_actor, GAME* game) {}
f32 mCoBG_GetBgY_OnlyCenter_FromWpos2(xyz_t pos, f32 ground_dist) { return 0.0f; }
PLAYER_ACTOR* get_player_actor_withoutCheck(GAME_PLAY* play) { return NULL; }
int mFI_SetFG_common(mActor_name_t item, xyz_t wpos, int update) { return 0; }
void aMR_GetPlayerLookAtUnit(int* ut_x, int* ut_z, s16 angleY, int high_ofs) {}
s16 aMR_GetDustAngle(xyz_t* vec) { return 0; }
int mFI_UtNum2CenterWpos(xyz_t* wpos, int ut_x, int ut_z) { return 0; }
int mFI_Wpos2UtNum(int* ut_x, int* ut_z, xyz_t wpos) { return 0; }
int mEv_CheckFirstIntro(void) { return t_first_intro; }
int mPlib_able_submenu_type1(GAME* game) { return !t_no_submenu; }

// Date & Time reload: game calls, in order (t_calls) where it matters
static char t_calls[64];
static void t_call(char c) { size_t n = strlen(t_calls); if (n + 1 < sizeof(t_calls)) { t_calls[n] = c; t_calls[n + 1] = 0; } }
static int t_cover;
void pc_ap_overlay_screen_cover(int on) { t_cover = on; }
static int t_nwrite_day; // clock day when the fish/notice records were written
void mNtc_set_auto_nwrite_data(void) { t_call('n'); t_nwrite_day = t_clock.day; }
static int t_save_result;
int mCD_SaveHome_bg(int param_1, int* chan) { t_call(param_1 == 0 ? 's' : 'S'); return t_save_result; }
void OSReport(const char* fmt, ...) {}
void pc_menu_fixtext(char* text) {}
int mPlib_request_main_invade_type1(GAME* game) { t_call('i'); return 1; }
void Actor_info_save_actor(GAME_PLAY* play) { t_call('a'); }
void mEv_SetTitleDemo(int demo_number) { t_title_demo = demo_number; }
void title_action_data_init_start_select(GAME_PLAY* play) { t_call(play == NULL ? 'l' : 'L'); }
void aAL_title_decide_p_sel_npc(void) { t_call('v'); }
void play_init(GAME* game) {}
void pc_crash_note_frame(GAME_PLAY* play) {}
// Automated runs (pc_automated.c): never one here
int pc_automated_take_player(void) { return -1; }
void pc_automated_saved(int ok) {}
void pc_automated_play(GAME_PLAY* play) {}
static int t_fatal = 0; // the game exits here; the test counts and carries on
void pc_fatal_error(const char* title, const char* msg) { t_fatal++; }
// hour change music: fade-out silence, field music delete + make requests
void mBGMPsComp_make_ps_co_quiet(u16 stop_type, s16 counter) { t_call('q'); }
void mBGMFieldNorm_delete_req(void) { t_call('d'); }
void mBGMFieldNorm_make_req(void) { t_call('m'); }
// only referenced by the reload's draw (not run here)
unsigned int pc_gbi_pack_runtime_ptr(uintptr_t addr, int is_ptr, const char* expr, const char* file, int line) { return 0; }
void DisplayList_initialize(GRAPH* graph, u8 clear_r, u8 clear_g, u8 clear_b, GAME* game) {}
void game_draw_last(GRAPH* graph) {}
void JW_SetLogoMode(int enabled) {}
u8 SoftResetEnable;
static int64_t t_items[32];
static int t_senders[32];
static int t_item_count;
int ap_item_count(int64_t id) {
  int n = 0;
  for (int i = 0; i < t_item_count; i++) if (t_items[i] == id) n++;
  return n;
}
size_t ap_getitemcount(void) { return t_item_count; }
int64_t ap_getitem(size_t idx) { return idx < (size_t)t_item_count ? t_items[idx] : -1; }
int ap_getitem_sender(size_t idx) { return idx < (size_t)t_item_count ? t_senders[idx] : -1; }
// slot n is "Player<n>" except slot 9, whose name is too long for a plaque
int ap_player_name(int slot, char* buf, size_t len) {
  snprintf(buf, len, slot == 9 ? "VeryLongName%d" : "Player%d", slot);
  return 1;
}
// museum: vanilla display info (for categories AP doesn't run), plaque text
int mMmd_FossilInfo(int no) { return no == 2 ? mMmd_DONATOR_PLAYER3 : mMmd_DONATOR_NONE; }
int mMmd_ArtInfo(int no) { return mMmd_DONATOR_NONE; }
int mMmd_InsectInfo(int no) { return mMmd_DONATOR_NONE; }
int mMmd_FishInfo(int no) { return no == 5 ? mMmd_DONATOR_PLAYER3 : mMmd_DONATOR_NONE; }
static u8 t_journal_fish[40], t_journal_insect[40];
int mSM_COLLECT_FISH_GET(int idx) { return t_journal_fish[idx]; }
int mSM_COLLECT_INSECT_GET(int idx) { return t_journal_insect[idx]; }
static f32 t_rand; // fqrand result
f32 fqrand(void) { return t_rand; }
// fossils: 4 direction items per furniture, south first
mActor_name_t mRmTp_FtrIdx2FtrItemNo(int ftr_idx, int direct) {
  return FTR_START(FTR_DIN_TRIKERA_HEAD) + (ftr_idx - FTR_DIN_TRIKERA_HEAD) * 4 + direct;
}
// mMsm_GetFossil as in m_museum.c: the AP hook first, else the game's pick (here: Amber, museum index 20)
#define T_GAME_FOSSIL (FTR_START(FTR_DIN_TRIKERA_HEAD) + 20 * 4)
void mMsm_GetFossil(mActor_name_t* fossil) {
  if(pc_ap_pick_fossil(fossil)) {
    return;
  }
  *fossil = T_GAME_FOSSIL;
}
mMsg_Window_c* mMsg_Get_base_window_p() { return NULL; }
static u8 t_free_str[16]; static int t_free_str_len;
void mMsg_Set_free_str(mMsg_Window_c* msg_p, int free_str_no, u8* str, int str_len) {
  memcpy(t_free_str, str, str_len);
  t_free_str_len = str_len;
}
// plain copy, space padded (charset conversion is tested in test_pc_ap_strings)
void pc_ap_name_to_game(u8* dst, int dst_len, const char* src) {
  memset(dst, ' ', dst_len);
  for (int i = 0; i < dst_len && src[i]; i++) dst[i] = src[i];
}
// Fake DLL location state: sent this session + the server's checked list
static int64_t t_sent[256]; static int t_sent_n;
int ap_location_checked(int64_t id) {
  for (int i = 0; i < t_sent_n; i++) if (t_sent[i] == id) return 1;
  return 0;
}
// ap_locations_checked: the batch form of the stub above
void ap_locations_checked(const int64_t* ids, size_t n, uint8_t* out) {
  for (size_t i = 0; i < n; i++) out[i] = (uint8_t)ap_location_checked(ids[i]);
}
// ap_unchecked_count / ap_first_unchecked: the range forms of the stub above
int ap_unchecked_count(int64_t first, int64_t last) {
  int n = 0;
  for (int64_t id = first; id <= last; id++) n += !ap_location_checked(id);
  return n;
}
int64_t ap_first_unchecked(int64_t first, int64_t last) {
  for (int64_t id = first; id <= last; id++) if (!ap_location_checked(id)) return id;
  return -1;
}
void ap_log_write(const char* level, const char* fmt, ...) { (void)level; (void)fmt; }
void ap_send_location(int64_t id) {
  for (int i = 0; i < t_sent_n; i++) if (t_sent[i] == id) return;
  t_sent[t_sent_n++] = id;
}

// Shop lists per category for the mSP_SelectRandomItem_New stub (NULL = nothing to give)
static mActor_name_t** t_shop_lists[mSP_KIND_EXTENDED_MAX];
// As in m_shop.c: the Catalogsanity hook first, else nothing (the test lists are all hooked)
void mSP_SelectRandomItem_New(GAME* game, mActor_name_t* out, int n, mActor_name_t* exist, int exist_n, int category,
                              int list_type, int uncollected_only) {
  for (int i = 0; i < n; i++) out[i] = EMPTY_NO;
  if (t_shop_lists[category] != NULL) {
    pc_ap_catalog_pick(out, n, exist, exist_n, category, list_type, uncollected_only, t_shop_lists[category]);
  }
}
// m_shop.c's mapping, cut down to what the tests use
int mSP_ItemNo2GoodsListCategory(mActor_name_t item) {
  if (ITEM_IS_FTR(item)) return mSP_KIND_FURNITURE;
  if (ITEM_IS_PAPER(item)) return mSP_KIND_PAPER;
  if (item >= ITM_CLOTH_START && item < ITM_CLOTH_END) return mSP_KIND_CLOTH;
  return -1;
}
// Clothes season blocks (cloth_list.c), small here: 2 any, then 1 per season
u8 cloth_season_cnt[] = { 2, 1, 1, 1, 1 };
static int t_cloth_season = mSP_CLOTH_SEASON_SPRING;
int mSP_get_cloth_season(void) { return t_cloth_season; }
// Catalog of the current player: these items are registered
static mActor_name_t t_catalog[8]; static int t_catalog_n;
int mSP_CollectCheck(mActor_name_t item) {
  for (int i = 0; i < t_catalog_n; i++) if (t_catalog[i] == item) return 1;
  return 0;
}
static int t_collect_bit_n; // mPr_SetItemCollectBit calls
void mPr_SetItemCollectBit(mActor_name_t item) {
  t_collect_bit_n++;
  if (!mSP_CollectCheck(item)) t_catalog[t_catalog_n++] = item;
}
static unsigned t_checked_generation;
unsigned ap_checked_generation(void) { return t_checked_generation; }

static void test_houses_received(void) {
  t_item_count = 0;
  CHECK(pc_ap_houses_received() == 0);
  int64_t items[] = { PC_AP_ITEM_BELL_CREDIT, PC_AP_ITEM_PROGRESSIVE_HOUSE, PC_AP_ITEM_BELL_CREDIT + 2,
                      PC_AP_ITEM_PROGRESSIVE_HOUSE };
  memcpy(t_items, items, sizeof(items));
  t_item_count = 4;
  CHECK(pc_ap_houses_received() == 2);
}

static void test_house_stage(void) {
  CHECK(pc_ap_stage_from(mHm_HOMESIZE_SMALL, 0) == 0);
  CHECK(pc_ap_stage_from(mHm_HOMESIZE_MEDIUM, 0) == 1);
  CHECK(pc_ap_stage_from(mHm_HOMESIZE_MEDIUM, 1) == 2);
  CHECK(pc_ap_stage_from(mHm_HOMESIZE_LARGE, 1) == 3);
  CHECK(pc_ap_stage_from(mHm_HOMESIZE_LARGE, 0) == 3); // vanilla-style save
  CHECK(pc_ap_stage_from(mHm_HOMESIZE_UPPER, 1) == 4);
  CHECK(pc_ap_stage_from(mHm_HOMESIZE_STATUE, 1) == 4);
}

static void test_loans_paid(void) {
  CHECK(pc_ap_loans_paid_from(0, 17400, 0) == 0); // starting loan owed
  CHECK(pc_ap_loans_paid_from(0, 0, 0) == 1);     // starting loan paid
  CHECK(pc_ap_loans_paid_from(1, 0, 1) == 1);     // medium built, Nook hasn't named the loan
  CHECK(pc_ap_loans_paid_from(1, 148000, 0) == 1);
  CHECK(pc_ap_loans_paid_from(1, 0, 0) == 2);
  CHECK(pc_ap_loans_paid_from(4, 100, 0) == 4);   // last 100 still owed
  CHECK(pc_ap_loans_paid_from(4, 0, 0) == 5);     // all paid
  // permit: Nook would offer (loan paid, nothing ordered, not upper) but no house item yet
  CHECK(pc_ap_house_permit_pending_from(0, 0, 1, 1, 0, 0));
  CHECK(!pc_ap_house_permit_pending_from(0, 0, 1, 1, 0, 1));     // item here: the offer instead
  CHECK(!pc_ap_house_permit_pending_from(100, 0, 1, 1, 0, 0));   // loan owed
  CHECK(!pc_ap_house_permit_pending_from(0, 1, 1, 1, 0, 0));     // just built
  CHECK(!pc_ap_house_permit_pending_from(0, 0, 1, 2, 0, 0));     // upgrade ordered
  CHECK(!pc_ap_house_permit_pending_from(0, 0, 1, 1, 1, 0));     // basement ordered
  CHECK(!pc_ap_house_permit_pending_from(0, 0, 3, 3, 0, 0));     // upper: no more offers
}

// Wrappers read the current player's house from the save
static void test_save_wrappers(void) {
  Private_c priv;
  memset(&common_data, 0, sizeof(common_data));
  memset(&priv, 0, sizeof(priv));
  CHECK(pc_ap_house_stage() == 0); // no player loaded
  CHECK(pc_ap_loans_paid() == 0);

  common_data.now_private = &priv;
  common_data.player_no = 1;
  mHm_hs_c* home = &common_data.save.save.homes[1];
  home->size_info.size = mHm_HOMESIZE_MEDIUM;
  home->flags.has_basement = 1;
  priv.inventory.loan = 0;
  CHECK(pc_ap_house_stage() == 2);
  CHECK(pc_ap_loans_paid() == 3);
  home->size_info.renew = 1;
  CHECK(pc_ap_loans_paid() == 2);

  // offer: 2 houses received (from test_houses_received), stage 2 -> no
  t_sd.loansanity = 1;
  pc_ap_init(); // config from slot_data
  CHECK(pc_ap_loans_enabled());
  CHECK(!pc_ap_house_offer_allowed());
  home->size_info.renew = 0;
  home->size_info.next_size = mHm_HOMESIZE_MEDIUM;
  CHECK(pc_ap_house_permit_pending());
  common_data.player_no = mPr_FOREIGNER; // visitor: no home
  CHECK(!pc_ap_house_permit_pending());
  common_data.player_no = 1;
  t_sd.loansanity = 0; // vanilla upgrades
  pc_ap_init();
  CHECK(pc_ap_house_offer_allowed());
  CHECK(!pc_ap_house_permit_pending());
  t_sd.loansanity = 1;
  pc_ap_init();
  t_items[4] = PC_AP_ITEM_PROGRESSIVE_HOUSE;
  t_item_count = 5;
  CHECK(pc_ap_house_offer_allowed());

  // accepting: only once the player owns their house, never on the title screen
  memset(priv.player_ID.player_name, 'A', sizeof(priv.player_ID.player_name));
  CHECK(!pc_ap_accepting()); // house not given yet (ownerID empty)
  home->ownerID = priv.player_ID;
  CHECK(pc_ap_accepting());
  t_title_demo = 1;
  CHECK(!pc_ap_accepting());
  t_title_demo = 0;

  common_data.player_no = mPr_FOREIGNER; // visiting another town
  CHECK(pc_ap_house_stage() == 0);
  common_data.now_private = NULL;
}

// Sending the letter: waits for Nook's job, retried while the mailbox is full
static void test_loan_letter(void) {
  Private_c priv;
  memset(&common_data, 0, sizeof(common_data));
  memset(&priv, 0, sizeof(priv));
  common_data.now_private = &priv;
  pc_ap_init();
  t_letters = 0;
  t_mailbox_full = 0;

  pc_ap_loan_letter(1);
  CHECK(t_letters == 0); // not due: player paid down to 100 themselves

  pc_ap_loansanity_letter_due(&g_ap.loans, 1);
  t_first_job = 1; // Nook's job: Pelly won't take payments yet
  pc_ap_loan_letter(1);
  CHECK(t_letters == 0 && g_ap.loans.letter_pending == 2);
  t_first_job = 0;
  t_mailbox_full = 1;
  pc_ap_loan_letter(1);
  CHECK(t_letters == 0 && g_ap.loans.letter_pending == 2); // retry later
  t_mailbox_full = 0;
  pc_ap_loan_letter(1);
  CHECK(t_letters == 1 && g_ap.loans.letter_pending == 0);
  pc_ap_loan_letter(1);
  CHECK(t_letters == 1); // only once
  common_data.now_private = NULL;
}

// Favor hook: gated on owning the house, sends the lowest open id, banks past favorsanity
// (ids vs favors, banking, old sidecars are in test_pc_ap_favorsanity)
static void test_favors(void) {
  Private_c priv;
  memset(&common_data, 0, sizeof(common_data));
  memset(&priv, 0, sizeof(priv));
  t_sent_n = 0; t_title_demo = 0;
  t_sd.favorsanity = 2;
  t_cs.state = AP_CSTATE_CONNECTED;
  pc_ap_init();
  CHECK(pc_ap_favors_total() == 2);
  common_data.now_private = &priv;
  memset(priv.player_ID.player_name, 'A', sizeof(priv.player_ID.player_name));

  pc_ap_favor_done(); // no house yet: ignored
  CHECK(pc_ap_favors_checked() == 0 && t_sent_n == 0);
  common_data.save.save.homes[0].ownerID = priv.player_ID;

  pc_ap_favor_done();
  pc_ap_favor_done();
  CHECK(pc_ap_favors_checked() == 2);
  CHECK(t_sent_n == 2 && t_sent[1] == PC_AP_LOC_FAVOR_BASE + 2);

  // past favorsanity: banked, nothing sent
  pc_ap_favor_done();
  CHECK(pc_ap_favors_checked() == 2 && t_sent_n == 2 && g_ap.favors.banked == 1);
  common_data.now_private = NULL;
  t_cs.state = 0;
}

static int was_sent(int64_t id) {
  for (int i = 0; i < t_sent_n; i++) if (t_sent[i] == id) return 1;
  return 0;
}

// Whole tick on a fake save: gates, checks, goal, Bells, letter
static void test_tick(void) {
  static GAME_PLAY play;
  Private_c priv;
  memset(&play, 0, sizeof(play));
  memset(&common_data, 0, sizeof(common_data));
  memset(&priv, 0, sizeof(priv));
  memset(&t_sd, 0, sizeof(t_sd));
  t_sent_n = 0; t_letters = 0; t_mailbox_full = 0; t_first_job = 0;
  t_demo = 0; t_goal_sent = 0; t_title_demo = 0; t_toasts = 0;
  t_sd.goal = AP_GOAL_STATUE;
  t_sd.loan_checks[0] = 1; t_sd.loan_checks[1] = 2;
  t_sd.bell_credits[0] = 1000; t_sd.bell_credits[1] = 3000; t_sd.bell_credits[2] = 10000;
  int64_t items[] = { PC_AP_ITEM_PROGRESSIVE_HOUSE, PC_AP_ITEM_BELL_CREDIT, PC_AP_ITEM_BELL_CREDIT + 2 };
  memcpy(t_items, items, sizeof(items));
  t_item_count = 3;
  pc_ap_init();
  CHECK(pc_ap_credit_received(&g_ap.credit) == 11000);

  common_data.now_private = &priv;
  memset(priv.player_ID.player_name, 'A', sizeof(priv.player_ID.player_name));
  mHm_hs_c* home = &common_data.save.save.homes[0];
  home->size_info.size = mHm_HOMESIZE_MEDIUM; // stage 1: starting loan paid
  priv.inventory.loan = 5100;

  pc_ap_tick(&play); // no house yet: nothing
  CHECK(t_sent_n == 0 && priv.inventory.loan == 5100);
  home->ownerID = priv.player_ID;
  t_demo = 1; // talking: nothing
  pc_ap_tick(&play);
  CHECK(t_sent_n == 0 && priv.inventory.loan == 5100);
  t_demo = 0;
  play.submenu.process_status = mSM_PROCESS_PLAY; // menu open: nothing
  pc_ap_tick(&play);
  CHECK(t_sent_n == 0);
  play.submenu.process_status = mSM_PROCESS_WAIT;

  pc_ap_tick(&play);
  CHECK(t_sent_n == 1 && t_sent[0] == PC_AP_LOC_LOAN_BASE + 1); // Starting Loan 1 only
  CHECK(priv.inventory.loan == 100);       // 11000 balance, 5000 used
  CHECK(g_ap.credit.applied == 5000);
  CHECK(t_letters == 1);                   // reached 100 through credits
  CHECK(t_toasts == 1 && strcmp(t_last_toast, AP_CTRL_YELLOW "5000" AP_CTRL_WHITE " Bells paid toward your loan") == 0);
  CHECK(t_goal_sent == 0);
  pc_ap_kk_song_started(); // goals not done: K.K. doesn't send it
  CHECK(t_goal_sent == 0);
  pc_ap_tick(&play);
  CHECK(g_ap.credit.applied == 5000 && t_letters == 1); // nothing more until the player pays
  CHECK(t_toasts == 1);

  priv.inventory.loan = 0; // player pays the last 100
  pc_ap_tick(&play);
  CHECK(t_sent_n == 3 && t_sent[2] == PC_AP_LOC_LOAN_BASE + 0x1000 + 2); // Medium Loan 1, 2
  CHECK(g_ap.credit.applied == 5000); // paid, next upgrade not built: Bells wait

  // basement built, Nook hasn't named the loan yet (renew, loan 0): wait
  home->flags.has_basement = 1;
  home->size_info.renew = 1;
  pc_ap_tick(&play);
  CHECK(g_ap.credit.applied == 5000 && priv.inventory.loan == 0);
  CHECK(t_sent_n == 3); // basement loan not paid either
  home->size_info.renew = 0;

  // last loan (Upper), last 100 owed: nothing goes to savings
  home->size_info.size = mHm_HOMESIZE_UPPER;
  priv.inventory.loan = 100;
  pc_ap_tick(&play);
  CHECK(priv.bank_account == 0 && g_ap.credit.applied == 5000);

  // all paid, statue ordered: savings; the goal waits for K.K.
  priv.inventory.loan = 0;
  home->size_info.statue_ordered = 1;
  pc_ap_tick(&play);
  CHECK(priv.bank_account == 6000 && g_ap.credit.applied == 11000);
  CHECK(t_goal_sent == 0);
  pc_ap_kk_song_started();
  CHECK(t_goal_sent == 1);
  CHECK(t_toasts == 2 && strcmp(t_last_toast, AP_CTRL_YELLOW "6000" AP_CTRL_WHITE " Bells deposited to savings") == 0);

  // savings cap
  t_items[3] = PC_AP_ITEM_BELL_CREDIT + 2; // +10000
  t_item_count = 4;
  priv.bank_account = mPr_DEPOSIT_MAX - 7;
  pc_ap_tick(&play);
  CHECK(priv.bank_account == mPr_DEPOSIT_MAX && g_ap.credit.applied == 11007);
  CHECK(t_toasts == 3 && strcmp(t_last_toast, AP_CTRL_YELLOW "7" AP_CTRL_WHITE " Bells deposited to savings") == 0);
  pc_ap_tick(&play); // savings full: no empty toast every tick
  CHECK(t_toasts == 3);

  // favors saved while offline: the tick resends them
  g_ap.favors.count = 3;
  g_ap.favors.sent[1] = g_ap.favors.sent[2] = 1;
  t_sent_n = 0;
  pc_ap_tick(&play);
  CHECK(was_sent(PC_AP_LOC_FAVOR_BASE + 1) && was_sent(PC_AP_LOC_FAVOR_BASE + 2));
  CHECK(!was_sent(PC_AP_LOC_FAVOR_BASE + 3));
  common_data.now_private = NULL;
}

// Museumsanity hooks: donation view (pocket filter, mail, Blathers), donating, plaques, tick
// sync, Museum goal
static void test_museum(void) {
  static GAME_PLAY play;
  Private_c priv;
  memset(&play, 0, sizeof(play));
  memset(&common_data, 0, sizeof(common_data));
  memset(&priv, 0, sizeof(priv));
  memset(&t_sd, 0, sizeof(t_sd));
  t_sent_n = 0; t_demo = 0; t_title_demo = 0; t_goal_sent = 0;
  t_sd.museumsanity = 1;
  t_sd.fish_checks = AP_MUSEUM_FIND | AP_MUSEUM_DONATE;
  t_sd.bug_checks = AP_MUSEUM_FIND;
  t_sd.goal = AP_GOAL_MUSEUM;
  t_sd.museum_goal_count = 2;
  t_item_count = 0;
  t_items[0] = PC_AP_ITEM_MUSEUM_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_FISH, 5); t_senders[0] = 7;
  t_items[1] = PC_AP_ITEM_MUSEUM_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_FISH, 6); t_senders[1] = 9;
  t_item_count = 2;
  pc_ap_init();
  common_data.player_no = 1;

  mActor_name_t fish5 = ITM_FISH_START + 5, bug0 = ITM_INSECT00;
  mActor_name_t fossil2 = FTR_START(FTR_DIN_TRIKERA_HEAD) + 2 * 4;
  int64_t fish5_donate = PC_AP_LOC_DONATE_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_FISH, 5);
  int info = -1, taken = -1;
  // pocket filter / mail: donate check unsent = can donate; journal-only bugs never
  CHECK(pc_ap_museum_display_info(fish5, &info) && info == mMmd_DISPLAY_CAN_DONATE);
  CHECK(pc_ap_museum_display_info(bug0, &info) && info == mMmd_DISPLAY_ALREADY_DONATED);
  CHECK(!pc_ap_museum_display_info(fossil2, &info));   // fossils off: vanilla
  CHECK(!pc_ap_museum_display_info(ITM_FOSSIL, &info)); // unknown fossil: vanilla
  // Blathers: none = he takes it, current player = "you already gave me this"
  CHECK(pc_ap_museum_donator(fish5) == mMmd_DONATOR_NONE);
  CHECK(pc_ap_museum_donator(bug0) == 2);
  CHECK(pc_ap_museum_donator(fossil2) == mMmd_DONATOR_PLAYER3); // vanilla value

  // donating before the player owns a house: refused, nothing sent
  CHECK(pc_ap_museum_request_display(fish5, &taken) && taken == 0 && t_sent_n == 0);
  common_data.now_private = &priv;
  memset(priv.player_ID.player_name, 'A', sizeof(priv.player_ID.player_name));
  common_data.save.save.homes[1].ownerID = priv.player_ID; // player 1's house
  CHECK(pc_ap_museum_request_display(fish5, &taken) && taken == 1);
  CHECK(t_sent_n == 1 && t_sent[0] == fish5_donate);
  CHECK(pc_ap_museum_request_display(fish5, &taken) && taken == 0 && t_sent_n == 1); // once
  CHECK(pc_ap_museum_display_info(fish5, &info) && info == mMmd_DISPLAY_ALREADY_DONATED);
  CHECK(pc_ap_museum_donator(fish5) == 2);
  CHECK(pc_ap_museum_request_display(bug0, &taken) && taken == 0 && t_sent_n == 1);
  CHECK(!pc_ap_museum_request_display(fossil2, &taken));

  // plaques: the sender's name, cut to 8; nothing for things not received or vanilla
  t_free_str_len = 0;
  pc_ap_museum_plaque_name(fish5);
  CHECK(t_free_str_len == 8 && memcmp(t_free_str, "Player7 ", 8) == 0);
  pc_ap_museum_plaque_name(ITM_FISH_START + 6);
  CHECK(t_free_str_len == 8 && memcmp(t_free_str, "VeryLong", 8) == 0);
  t_free_str_len = 0;
  pc_ap_museum_plaque_name(ITM_FISH_START + 7);
  pc_ap_museum_plaque_name(fossil2);
  CHECK(t_free_str_len == 0);

  // tick: display bits follow the received items (only in game)
  mMmd_info_c* bits = &common_data.save.save.museum_display;
  mMmd_FISH_SET(*bits, 0, mMmd_DONATOR_PLAYER2); // stale: cleared
  mMmd_FOSSIL_SET(*bits, 1, mMmd_DONATOR_PLAYER2); // vanilla category: kept
  t_demo = 1;
  pc_ap_tick(&play);
  CHECK(mMmd_FISH_BIT(*bits, 5) == mMmd_DONATOR_NONE);
  t_demo = 0;
  pc_ap_tick(&play);
  CHECK(mMmd_FISH_BIT(*bits, 5) == mMmd_DONATOR_PLAYER1 && mMmd_FISH_BIT(*bits, 6) == mMmd_DONATOR_PLAYER1);
  CHECK(mMmd_FISH_BIT(*bits, 0) == mMmd_DONATOR_NONE);
  CHECK(mMmd_FOSSIL_BIT(*bits, 1) == mMmd_DONATOR_PLAYER2);

  // Museum goal: museum_goal_count donation items received (duplicates count once)
  t_sd.museum_goal_count = 3;
  pc_ap_init();
  t_items[2] = t_items[0]; t_senders[2] = 1;
  t_item_count = 3;
  CHECK(!pc_ap_goals_done());
  pc_ap_kk_song_started();
  CHECK(t_goal_sent == 0);
  t_items[3] = PC_AP_ITEM_MUSEUM_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_INSECT, 0);
  t_item_count = 4;
  CHECK(pc_ap_goals_done());
  pc_ap_kk_song_started();
  CHECK(t_goal_sent == 1);

  t_item_count = 0;
  t_sent_n = 0;
  common_data.now_private = NULL;
  memset(&t_sd, 0, sizeof(t_sd));
  pc_ap_init();
}

// Museumsanity without the Museum goal: vanilla hooks and display, the tick sends the donate
// checks of what's on display
static void test_museum_no_goal(void) {
  static GAME_PLAY play;
  Private_c priv;
  memset(&play, 0, sizeof(play));
  memset(&common_data, 0, sizeof(common_data));
  memset(&priv, 0, sizeof(priv));
  memset(&t_sd, 0, sizeof(t_sd));
  t_sent_n = 0; t_demo = 0; t_title_demo = 0; t_goal_sent = 0;
  t_sd.museumsanity = 1;
  t_sd.fish_checks = AP_MUSEUM_FIND | AP_MUSEUM_DONATE;
  t_sd.bug_checks = AP_MUSEUM_FIND;
  t_sd.goal = AP_GOAL_STATUE;
  t_sd.museum_goal_count = 2;
  t_item_count = 0;
  pc_ap_init();
  common_data.player_no = 1;
  common_data.now_private = &priv;
  memset(priv.player_ID.player_name, 'A', sizeof(priv.player_ID.player_name));
  common_data.save.save.homes[1].ownerID = priv.player_ID; // player 1's house

  mActor_name_t fish5 = ITM_FISH_START + 5;
  int info = -1, taken = -1;
  CHECK(!pc_ap_museum_display_info(fish5, &info));
  CHECK(!pc_ap_museum_request_display(fish5, &taken) && t_sent_n == 0);
  mMmd_info_c* bits = &common_data.save.save.museum_display;
  mMmd_FISH_SET(*bits, 5, mMmd_DONATOR_PLAYER2);
  mMmd_INSECT_SET(*bits, 0, mMmd_DONATOR_PLAYER2); // bugs: find checks only
  CHECK(pc_ap_museum_donator(fish5) == mMmd_DONATOR_PLAYER3); // vanilla value (stub)
  pc_ap_tick(&play);
  CHECK(mMmd_FISH_BIT(*bits, 5) == mMmd_DONATOR_PLAYER2 && mMmd_INSECT_BIT(*bits, 0) == mMmd_DONATOR_PLAYER2);
  int fish5_sent = 0, other_museum = 0;
  for(int i = 0; i < t_sent_n; i++) {
    if(t_sent[i] == PC_AP_LOC_DONATE_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_FISH, 5)) {
      fish5_sent++;
    } else if(t_sent[i] >= PC_AP_LOC_DONATE_BASE && t_sent[i] < PC_AP_LOC_FIND_BASE + PC_AP_MUSEUM_SLOT_NUM) {
      other_museum++;
    }
  }
  CHECK(fish5_sent == 1 && other_museum == 0);
  CHECK(pc_ap_museum_goal() == 0);

  t_sent_n = 0;
  common_data.now_private = NULL;
  memset(&t_sd, 0, sizeof(t_sd));
  pc_ap_init();
}

// Catalogsanity: open-pool items in the catalog are sent every tick (in game, own house);
// a pool opening sends the ones already registered
// Collected checks (another player's release, or sent by another town member) into the current player's
// catalog, any pool; only when the checked list or the player changed, or after a save load
static void test_catalog_sync(void) {
  static GAME_PLAY play;
  Private_c priv;
  Private_c priv2;
  memset(&play, 0, sizeof(play));
  memset(&common_data, 0, sizeof(common_data));
  memset(&priv, 0, sizeof(priv));
  memset(&priv2, 0, sizeof(priv2));
  memset(&t_sd, 0, sizeof(t_sd));
  t_sent_n = 0; t_demo = 0; t_title_demo = 0; t_item_count = 0; t_catalog_n = 0; t_collect_bit_n = 0;
  t_checked_generation = 0;
  mActor_name_t a = 0x1000, b = 0x2400, c = 0x2700;
  t_sd.catalogsanity = 1;
  t_sd.catalog_count = 3;
  t_sd.catalog_items[0] = a; t_sd.catalog_items[1] = b; t_sd.catalog_items[2] = c;
  t_sd.catalog_pool[0] = 0; t_sd.catalog_pool[1] = 0; t_sd.catalog_pool[2] = 1;
  pc_ap_init();
  common_data.now_private = &priv;
  common_data.save.save.homes[0].ownerID = priv.player_ID;

  t_sent[t_sent_n++] = PC_AP_LOC_CATALOG_BASE + b; // collected, open pool once one opens
  t_sent[t_sent_n++] = PC_AP_LOC_CATALOG_BASE + c; // collected, locked pool
  pc_ap_tick(&play); // first run: no pool open, still synced
  CHECK(mSP_CollectCheck(b) && mSP_CollectCheck(c) && !mSP_CollectCheck(a) && t_collect_bit_n == 2);
  t_catalog_n = 0; // (pretend the bits got lost) nothing changed: no new run
  pc_ap_tick(&play);
  CHECK(t_collect_bit_n == 2 && t_catalog_n == 0);
  t_checked_generation++; // the server's list changed
  pc_ap_tick(&play);
  CHECK(t_collect_bit_n == 4 && mSP_CollectCheck(b) && mSP_CollectCheck(c));
  pc_ap_tick(&play);
  CHECK(t_collect_bit_n == 4); // already in the catalog
  common_data.now_private = &priv2; // another player: runs (stub catalog is shared, so nothing to set)
  t_catalog_n = 0;
  pc_ap_tick(&play);
  CHECK(t_collect_bit_n == 6);
  t_catalog_n = 0;
  pc_ap_load(NULL); // save loaded: runs again
  pc_ap_tick(&play);
  CHECK(t_collect_bit_n == 8);
  common_data.now_private = NULL; // no player: nothing
  t_checked_generation++;
  t_catalog_n = 0;
  pc_ap_tick(&play);
  CHECK(t_collect_bit_n == 8);
  t_sent_n = 0; t_catalog_n = 0;
  pc_ap_init();
}

static void test_catalog(void) {
  static GAME_PLAY play;
  Private_c priv;
  memset(&play, 0, sizeof(play));
  memset(&common_data, 0, sizeof(common_data));
  memset(&priv, 0, sizeof(priv));
  memset(&t_sd, 0, sizeof(t_sd));
  t_sent_n = 0; t_demo = 0; t_title_demo = 0; t_item_count = 0; t_catalog_n = 0;
  // pools: {A, B}, {C}, {D}
  mActor_name_t a = 0x1000, b = 0x2400, c = 0x2700, d = 0x2100;
  t_sd.catalogsanity = 1;
  t_sd.catalog_count = 4;
  t_sd.catalog_items[0] = a; t_sd.catalog_items[1] = b; t_sd.catalog_items[2] = c; t_sd.catalog_items[3] = d;
  t_sd.catalog_pool[0] = 0; t_sd.catalog_pool[1] = 0; t_sd.catalog_pool[2] = 1; t_sd.catalog_pool[3] = 2;
  pc_ap_init();
  CHECK(pc_ap_catalogsanity_open_pools(&g_ap.catalog) == 0); // none open at start

  common_data.now_private = &priv;
  memset(priv.player_ID.player_name, 'A', sizeof(priv.player_ID.player_name));
  t_catalog[0] = b; t_catalog[1] = c; t_catalog[2] = 0x1004; // 0x1004: in no pool
  t_catalog_n = 3;
  pc_ap_tick(&play); // no house yet: nothing
  CHECK(t_sent_n == 0);
  common_data.save.save.homes[0].ownerID = priv.player_ID;
  pc_ap_tick(&play);
  CHECK(t_sent_n == 0); // no pool open yet
  t_items[0] = PC_AP_ITEM_PROGRESSIVE_CATALOG_POOL; // pool 1 opens: B was already registered
  t_item_count = 1;
  pc_ap_tick(&play);
  CHECK(t_sent_n == 1 && was_sent(PC_AP_LOC_CATALOG_BASE + b)); // C is in a locked pool
  t_catalog[3] = a; // registered
  t_catalog_n = 4;
  pc_ap_tick(&play);
  CHECK(t_sent_n == 2 && was_sent(PC_AP_LOC_CATALOG_BASE + a));
  t_items[1] = PC_AP_ITEM_PROGRESSIVE_CATALOG_POOL; // pool 2 opens: C was already registered
  t_item_count = 2;
  pc_ap_tick(&play);
  CHECK(t_sent_n == 3 && was_sent(PC_AP_LOC_CATALOG_BASE + c));
  CHECK(!was_sent(PC_AP_LOC_CATALOG_BASE + d) && !was_sent(PC_AP_LOC_CATALOG_BASE + 0x1004));
  // catalog page: open pools give their items, the locked one nothing
  mActor_name_t items[8];
  CHECK(pc_ap_catalog_pool_items(0, items, 8) == 2 && items[0] == a && items[1] == b);
  CHECK(pc_ap_catalog_pool_items(1, items, 8) == 1 && items[0] == c);
  CHECK(pc_ap_catalog_pool_items(2, items, 8) == 0 && pc_ap_catalog_pool_items(-1, items, 8) == 0);
  CHECK(pc_ap_catalog_first_unfinished_pool() == 0); // all open ones done: pool 1
  t_catalog[0] = a; t_catalog[1] = b; t_catalog_n = 2;
  CHECK(pc_ap_catalog_first_unfinished_pool() == 1); // C not in the catalog
  // shop sparkle: only open-pool items not in the catalog
  CHECK(pc_ap_catalog_is_check(c));
  CHECK(!pc_ap_catalog_is_check(a) && !pc_ap_catalog_is_check(d) && !pc_ap_catalog_is_check(0x1004));
  t_catalog_n = 0;
  CHECK(pc_ap_catalog_first_unfinished_pool() == 0);
  t_catalog[0] = b; t_catalog[1] = c; t_catalog[2] = 0x1004; t_catalog[3] = a; t_catalog_n = 4;
  // sorted by id, whatever the slot_data order; max respected
  {
    pc_ap_catalogsanity m;
    memset(&m, 0, sizeof(m));
    m.count = 4;
    m.items[0] = 0x2700; m.items[1] = 0x1000; m.items[2] = 0x2400; m.items[3] = 0x1004;
    m.pool[3] = 1;
    CHECK(pc_ap_catalogsanity_pool_items(&m, 0, items, 8) == 3 && items[0] == 0x1000 && items[1] == 0x2400 &&
          items[2] == 0x2700);
    CHECK(pc_ap_catalogsanity_pool_items(&m, 0, items, 2) == 2);
  }
  // tracker: pools 1-2 of 3 open; extra Progressive Catalog Pools don't count past the total
  CHECK(pc_ap_catalog_pools_open() == 2 && pc_ap_catalog_pools_total() == 3);
  t_items[2] = t_items[3] = PC_AP_ITEM_PROGRESSIVE_CATALOG_POOL;
  t_item_count = 4;
  CHECK(pc_ap_catalog_pools_open() == 3);
  t_item_count = 2;

  // off (or offline): nothing
  t_sd.catalogsanity = 0;
  pc_ap_init();
  t_sent_n = 0;
  pc_ap_tick(&play);
  CHECK(t_sent_n == 0 && pc_ap_catalogsanity_open_pools(&g_ap.catalog) == 0);
  CHECK(pc_ap_catalog_pools_open() == 0 && pc_ap_catalog_pools_total() == 0); // no tracker line
  CHECK(!pc_ap_catalog_is_check(c));

  t_item_count = 0;
  t_catalog_n = 0;
  common_data.now_private = NULL;
  memset(&t_sd, 0, sizeof(t_sd));
  pc_ap_init();
}

static int in_list(const mActor_name_t* list, int n, mActor_name_t item) {
  for (int i = 0; i < n; i++) if (list[i] == item) return 1;
  return 0;
}

// Catalogsanity picker (mSP_SelectRandomItem_New hook): sources get new open-pool items,
// everyone else only non-pool items and pool items already in the catalog
static void test_catalog_pick(void) {
  Private_c priv;
  memset(&common_data, 0, sizeof(common_data));
  memset(&priv, 0, sizeof(priv));
  memset(&t_sd, 0, sizeof(t_sd));
  t_item_count = 0; t_catalog_n = 0; t_rand = 0.0f;
  // F = non-pool, P = pool item: P1, P3 in pool 1 (open), P2 in pool 2 (locked)
  enum { F1 = 0x1000, F2 = 0x1004, F3 = 0x1008, P1 = 0x1010, P2 = 0x1014, P3 = 0x1018 };
  static mActor_name_t la[] = { F1, F2, P1, EMPTY_NO }, lb[] = { P2, P3, EMPTY_NO }, lc[] = { F3, EMPTY_NO };
  static mActor_name_t* lists[] = { la, lb, lc };
  t_sd.catalogsanity = 1;
  t_sd.catalog_count = 3;
  t_sd.catalog_items[0] = P1; t_sd.catalog_items[1] = P2; t_sd.catalog_items[2] = P3;
  t_sd.catalog_pool[0] = 0; t_sd.catalog_pool[1] = 1; t_sd.catalog_pool[2] = 0;
  t_sd.new_item_chance = 50;
  mActor_name_t out[8];

  pc_ap_init();
  CHECK(!pc_ap_catalog_pick(out, 1, NULL, 0, mSP_KIND_FURNITURE, mSP_LISTTYPE_ABC, 0, lists)); // no player
  common_data.now_private = &priv;
  CHECK(!pc_ap_catalog_pick(out, 1, NULL, 0, mSP_KIND_DIARY, mSP_LISTTYPE_ABC, 0, lists));      // diaries
  CHECK(!pc_ap_catalog_pick(out, 1, NULL, 0, mSP_KIND_FURNITURE, mSP_LISTTYPE_EVENT, 0, lists)); // themed list

  // No pool open yet (no Progressive Catalog Pool): even Nook gets no pool item
  pc_ap_catalog_source(PC_AP_CATALOG_SOURCE_NOOK);
  pc_ap_catalog_pick(out, 3, NULL, 0, mSP_KIND_FURNITURE, mSP_LISTTYPE_ABC, 0, lists);
  CHECK(in_list(out, 3, F1) && in_list(out, 3, F2) && in_list(out, 3, F3));
  pc_ap_catalog_source(PC_AP_CATALOG_SOURCE_NONE);
  t_items[0] = PC_AP_ITEM_PROGRESSIVE_CATALOG_POOL; t_item_count = 1; // pool 1 open from here on

  // Not a source: never a pool item that isn't in the catalog, never repeats while there's a choice
  CHECK(pc_ap_catalog_pick(out, 3, NULL, 0, mSP_KIND_FURNITURE, mSP_LISTTYPE_ABC, 0, lists));
  CHECK(in_list(out, 3, F1) && in_list(out, 3, F2) && in_list(out, 3, F3));
  // 5 slots, 3 to choose from: repeats, still no pool items
  pc_ap_catalog_pick(out, 5, NULL, 0, mSP_KIND_FURNITURE, mSP_LISTTYPE_RARE, 0, lists);
  CHECK(!in_list(out, 5, P1) && !in_list(out, 5, P2) && !in_list(out, 5, P3) && !in_list(out, 5, EMPTY_NO));
  // P1 registered: it's "everything else" now. Exist table and today's rare item are skipped
  t_catalog[0] = P1; t_catalog_n = 1;
  mActor_name_t exist[] = { F1 };
  common_data.save.save.shop.rare_item = F2;
  pc_ap_catalog_pick(out, 2, exist, 1, mSP_KIND_FURNITURE, mSP_LISTTYPE_ABC, 0, lists);
  CHECK(in_list(out, 2, P1) && in_list(out, 2, F3));
  common_data.save.save.shop.rare_item = EMPTY_NO;
  // "Not in the catalog" request: non-pool items you don't own; none left = empty, no repeats
  t_catalog[1] = F1; t_catalog[2] = F2; t_catalog_n = 3;
  pc_ap_catalog_pick(out, 2, NULL, 0, mSP_KIND_FURNITURE, mSP_LISTTYPE_RARE, 1, lists);
  CHECK(out[0] == F3 && out[1] == EMPTY_NO);
  t_catalog_n = 0;

  // Nook: the roll hits (fqrand 0 < 50%): the new open-pool items first, never the locked P2
  pc_ap_catalog_source(PC_AP_CATALOG_SOURCE_NOOK);
  pc_ap_catalog_pick(out, 3, NULL, 0, mSP_KIND_FURNITURE, mSP_LISTTYPE_ABC, 0, lists);
  CHECK(in_list(out, 2, P1) && in_list(out, 2, P3) && !in_list(out, 3, P2));
  // the roll misses (0.6 -> 60 >= 50): everything else
  t_rand = 0.6f;
  pc_ap_catalog_pick(out, 1, NULL, 0, mSP_KIND_FURNITURE, mSP_LISTTYPE_ABC, 0, lists);
  CHECK(out[0] == F2); // 3 non-pool items, index (int)(0.6 * 3) = 1
  // rare slot: always new while there is one
  pc_ap_catalog_pick(out, 1, NULL, 0, mSP_KIND_FURNITURE, mSP_LISTTYPE_RARE, 0, lists);
  CHECK(out[0] == P3); // P1, P3 new: index (int)(0.6 * 2) = 1
  // second Progressive Catalog Pool: P2 can come too
  t_items[1] = PC_AP_ITEM_PROGRESSIVE_CATALOG_POOL; t_item_count = 2;
  t_rand = 0.0f;
  pc_ap_catalog_pick(out, 3, NULL, 0, mSP_KIND_FURNITURE, mSP_LISTTYPE_ABC, 0, lists);
  CHECK(in_list(out, 3, P1) && in_list(out, 3, P2) && in_list(out, 3, P3));
  // back to not a source: nothing new again
  pc_ap_catalog_source(PC_AP_CATALOG_SOURCE_NONE);
  pc_ap_catalog_pick(out, 3, NULL, 0, mSP_KIND_FURNITURE, mSP_LISTTYPE_ABC, 0, lists);
  CHECK(!in_list(out, 3, P1) && !in_list(out, 3, P2) && !in_list(out, 3, P3));
  t_item_count = 1;

  // Nothing allowed to pick (only locked pool items): empty slots
  static mActor_name_t only_locked[] = { P2, EMPTY_NO }, none[] = { EMPTY_NO };
  static mActor_name_t* locked_lists[] = { only_locked, none, none };
  pc_ap_catalog_pick(out, 2, NULL, 0, mSP_KIND_FURNITURE, mSP_LISTTYPE_ABC, 0, locked_lists);
  CHECK(out[0] == EMPTY_NO && out[1] == EMPTY_NO);
  // Only a new open-pool item left: still empty when not a source
  static mActor_name_t only_new[] = { P1, EMPTY_NO };
  static mActor_name_t* new_lists[] = { only_new, none, none };
  pc_ap_catalog_pick(out, 1, NULL, 0, mSP_KIND_FURNITURE, mSP_LISTTYPE_ABC, 0, new_lists);
  CHECK(out[0] == EMPTY_NO);

  // Clothes: non-pool ones only in season, pool clothes in any season (C3 = winter block, pool 1)
  enum { C0 = 0x2410, C1 = 0x2411, CS = 0x2412, CU = 0x2413, CA = 0x2414, C3 = 0x2415 };
  static mActor_name_t cloth[] = { C0, C1, CS, CU, CA, C3, EMPTY_NO };
  static mActor_name_t* cloth_lists[] = { cloth, none, none };
  t_sd.catalog_items[2] = C3;
  pc_ap_init();
  t_cloth_season = mSP_CLOTH_SEASON_SUMMER;
  pc_ap_catalog_pick(out, 3, NULL, 0, mSP_KIND_CLOTH, mSP_LISTTYPE_ABC, 0, cloth_lists);
  CHECK(in_list(out, 3, C0) && in_list(out, 3, C1) && in_list(out, 3, CU));
  pc_ap_catalog_source(PC_AP_CATALOG_SOURCE_NOOK);
  pc_ap_catalog_pick(out, 1, NULL, 0, mSP_KIND_CLOTH, mSP_LISTTYPE_ABC, 0, cloth_lists);
  CHECK(out[0] == C3); // winter pool shirt in summer
  pc_ap_catalog_source(PC_AP_CATALOG_SOURCE_NONE);

  t_rand = 0.0f; t_item_count = 0;
  common_data.now_private = NULL;
  memset(&t_sd, 0, sizeof(t_sd));
  pc_ap_init();
}

// Catalog Sources: an optional source (trees) gives new items only while its bit is on; Wisp
static void test_catalog_sources(void) {
  Private_c priv;
  memset(&common_data, 0, sizeof(common_data));
  memset(&priv, 0, sizeof(priv));
  memset(&t_sd, 0, sizeof(t_sd));
  t_item_count = 0; t_catalog_n = 0; t_rand = 0.0f;
  enum { F1 = 0x1000, P1 = 0x1010, P2 = 0x1014, G1 = 0x1020 }; // P1 open, P2 locked, G1 event list
  static mActor_name_t la[] = { F1, P1, P2, EMPTY_NO }, none[] = { EMPTY_NO }, ev[] = { G1, EMPTY_NO };
  static mActor_name_t* lists[] = { la, none, none };
  t_sd.catalogsanity = 1;
  t_sd.catalog_count = 2;
  t_sd.catalog_items[0] = P1; t_sd.catalog_items[1] = P2;
  t_sd.catalog_pool[0] = 0; t_sd.catalog_pool[1] = 1;
  t_sd.new_item_chance = 100;
  t_sd.catalog_sources = AP_CATALOG_SOURCE_DUMP;
  pc_ap_init();
  common_data.now_private = &priv;
  mActor_name_t out[1];
  t_items[0] = PC_AP_ITEM_PROGRESSIVE_CATALOG_POOL; t_item_count = 1; // pool 1 open

  pc_ap_catalog_source(AP_CATALOG_SOURCE_TREES); // off
  pc_ap_catalog_pick(out, 1, NULL, 0, mSP_KIND_FURNITURE, mSP_LISTTYPE_ABC, 0, lists);
  CHECK(out[0] == F1);
  pc_ap_catalog_source(AP_CATALOG_SOURCE_DUMP); // on
  pc_ap_catalog_pick(out, 1, NULL, 0, mSP_KIND_FURNITURE, mSP_LISTTYPE_ABC, 0, lists);
  CHECK(out[0] == P1);
  pc_ap_catalog_source(PC_AP_CATALOG_SOURCE_NONE);

  // Wisp off: his rule (not in the catalog first) without unregistered pool items
  static mActor_name_t* wisp_lists[] = { la, ev };
  mActor_name_t item = 0;
  CHECK(pc_ap_wisp_item(wisp_lists, 2, &item) && item == F1); // F1, G1 unowned: index 0
  t_rand = 0.9f;
  CHECK(pc_ap_wisp_item(wisp_lists, 2, &item) && item == G1);
  t_catalog[0] = F1; t_catalog[1] = G1; t_catalog_n = 2; // all allowed ones owned: anything allowed
  CHECK(pc_ap_wisp_item(wisp_lists, 2, &item) && item == G1); // F1, G1: index 1
  t_catalog[2] = P1; t_catalog_n = 3; // a registered pool item is allowed again
  CHECK(pc_ap_wisp_item(wisp_lists, 2, &item) && item == G1); // F1, P1, G1: index 2
  t_catalog_n = 0;
  // Wisp on: a new open-pool item (never the locked P2)
  t_sd.catalog_sources = AP_CATALOG_SOURCE_WISP;
  pc_ap_init();
  CHECK(pc_ap_wisp_item(wisp_lists, 2, &item) && item == P1);
  // none left: his rule again
  t_catalog[0] = P1; t_catalog_n = 1;
  CHECK(pc_ap_wisp_item(wisp_lists, 2, &item) && item == G1); // F1, G1 unowned: index 1
  // empty lists: EMPTY_NO (the hook gives a peach); off: vanilla
  static mActor_name_t* empty_lists[] = { none };
  CHECK(pc_ap_wisp_item(empty_lists, 1, &item) && item == EMPTY_NO);
  t_sd.catalogsanity = 0;
  pc_ap_init();
  CHECK(!pc_ap_wisp_item(wisp_lists, 2, &item));

  t_rand = 0.0f; t_catalog_n = 0; t_item_count = 0;
  common_data.now_private = NULL;
  memset(&t_sd, 0, sizeof(t_sd));
  pc_ap_init();
}

// Catalogsanity leaks: passwords (allowed check), villager hand-overs (safe item)
// furniture bit by index, as mSM_COLLECT_INSECT_SET does
static void set_ftr_bit(Private_c* p, int idx) {
  p->furniture_collected_bitfield[idx >> 5] |= 1u << (idx & 31);
}

static void test_catalog_entry_count(void) {
  static Private_c priv;
  memset(&priv, 0, sizeof(priv));
  CHECK(pc_ap_catalogsanity_entry_count(NULL) == 0);
  CHECK(pc_ap_catalogsanity_entry_count(&priv) == 0);
  priv.furniture_collected_bitfield[0] = 0x3;  // 2 furniture
  priv.wall_collected_bitfield[2] = 0x1;       // 1 wallpaper
  priv.carpet_collected_bitfield[0] = 0x80000000;
  priv.paper_collected_bitfield[1] = 0xF;      // 4 papers
  priv.music_collected_bitfield[0] = 0x1;
  CHECK(pc_ap_catalogsanity_entry_count(&priv) == 9);
  // journal: every bug and fish bit set, not counted
  for (int i = 0; i < INSECT_ONLY_NUM; i++) set_ftr_bit(&priv, 0x2F2 + i);
  for (int i = 0; i < FISH_NUM; i++) set_ftr_bit(&priv, 0x31A + i);
  CHECK(pc_ap_catalogsanity_entry_count(&priv) == 9);
  // neighbours of the journal ranges count
  set_ftr_bit(&priv, 0x2F1);
  set_ftr_bit(&priv, 0x31A + FISH_NUM);
  CHECK(pc_ap_catalogsanity_entry_count(&priv) == 11);
}

static void test_catalog_allowed(void) {
  Private_c priv;
  memset(&common_data, 0, sizeof(common_data));
  memset(&priv, 0, sizeof(priv));
  memset(&t_sd, 0, sizeof(t_sd));
  t_item_count = 0; t_catalog_n = 0; t_rand = 0.0f;
  // P = pool furniture (open), PP = pool stationery (stack of 4), PC = pool shirt (locked), C0 = non-pool shirt
  enum { F1 = 0x1000, P = 0x1010, PP = 0x2085, PC = 0x2420, C0 = 0x2401 };
  t_sd.catalogsanity = 1;
  t_sd.catalog_count = 3;
  t_sd.catalog_items[0] = P; t_sd.catalog_items[1] = PP; t_sd.catalog_items[2] = PC;
  t_sd.catalog_pool[0] = 0; t_sd.catalog_pool[1] = 0; t_sd.catalog_pool[2] = 1;
  t_sd.new_item_chance = 100;
  t_sd.catalog_sources = AP_CATALOG_SOURCE_TRADES;
  pc_ap_init();
  common_data.now_private = &priv;
  t_items[0] = PC_AP_ITEM_PROGRESSIVE_CATALOG_POOL; t_item_count = 1; // pool 1 open

  CHECK(pc_ap_catalog_item_allowed(F1) && pc_ap_catalog_item_allowed(ITM_MONEY_1000));
  CHECK(!pc_ap_catalog_item_allowed(P) && !pc_ap_catalog_item_allowed(PC));
  CHECK(!pc_ap_catalog_item_allowed(P + 2));           // same furniture, other facing
  CHECK(!pc_ap_catalog_item_allowed(PP + 64));         // same stationery, other stack size
  t_catalog[0] = P; t_catalog_n = 1;
  CHECK(pc_ap_catalog_item_allowed(P));                // registered
  t_catalog_n = 0;
  // other facing in a list is still the pool item: Wisp (not a source) skips it
  static mActor_name_t facing[] = { P + 1, F1, EMPTY_NO };
  static mActor_name_t* facing_lists[] = { facing };
  mActor_name_t item = EMPTY_NO;
  CHECK(pc_ap_wisp_item(facing_lists, 1, &item) && item == F1);

  // hand-overs: allowed items stay; a pool shirt becomes a shirt from the picker
  static mActor_name_t cloth[] = { C0, PC, EMPTY_NO }, none[] = { EMPTY_NO }, ftr[] = { P, EMPTY_NO };
  static mActor_name_t* cloth_lists[] = { cloth, none, none };
  static mActor_name_t* ftr_lists[] = { ftr, none, none };
  t_shop_lists[mSP_KIND_CLOTH] = cloth_lists;
  t_shop_lists[mSP_KIND_FURNITURE] = ftr_lists;
  t_cloth_season = mSP_CLOTH_SEASON_SPRING;
  CHECK(pc_ap_catalog_safe_item(F1, AP_CATALOG_SOURCE_FAVORS) == F1);
  CHECK(pc_ap_catalog_safe_item(PC, AP_CATALOG_SOURCE_FAVORS) == C0); // Favors off: not new
  // Trades on: the replacement may be a new open-pool item (P), never the locked one
  CHECK(pc_ap_catalog_safe_item(P + 1, AP_CATALOG_SOURCE_TRADES) == P);
  CHECK(pc_ap_catalog_safe_item(P + 1, AP_CATALOG_SOURCE_FAVORS) == ITM_CLOTH001); // nothing else: starter shirt
  // the source in effect before is back afterwards
  pc_ap_catalog_source(PC_AP_CATALOG_SOURCE_NOOK);
  pc_ap_catalog_safe_item(PC, AP_CATALOG_SOURCE_FAVORS);
  CHECK(g_ap.catalog_source == PC_AP_CATALOG_SOURCE_NOOK);
  pc_ap_catalog_source(PC_AP_CATALOG_SOURCE_NONE);

  // off: everything allowed, nothing swapped
  t_sd.catalogsanity = 0;
  pc_ap_init();
  CHECK(pc_ap_catalog_item_allowed(PC) && pc_ap_catalog_safe_item(PC, AP_CATALOG_SOURCE_FAVORS) == PC);

  t_shop_lists[mSP_KIND_CLOTH] = NULL;
  t_shop_lists[mSP_KIND_FURNITURE] = NULL;
  t_item_count = 0;
  common_data.now_private = NULL;
  memset(&t_sd, 0, sizeof(t_sd));
  pc_ap_init();
}

// Froggy Chair goal: its catalog bit (current player), any way it got there
static void test_goal_froggy(void) {
  Private_c priv;
  memset(&common_data, 0, sizeof(common_data));
  memset(&priv, 0, sizeof(priv));
  memset(&t_sd, 0, sizeof(t_sd));
  t_item_count = 0; t_catalog_n = 0; t_goal_sent = 0; t_title_demo = 0;
  t_sd.goal = AP_GOAL_FROGGY;
  pc_ap_init();
  common_data.now_private = &priv;
  memset(priv.player_ID.player_name, 'A', sizeof(priv.player_ID.player_name));
  common_data.save.save.homes[0].ownerID = priv.player_ID;
  CHECK(!pc_ap_goals_done());
  t_letters = 0; t_mailbox_full = 0;
  pc_ap_goal_letter();
  CHECK(t_letters == 0 && !g_ap.goal_letter_sent); // goal not done: no letter
  t_catalog[0] = FTR_START(FTR_ARI_ISU01); t_catalog_n = 1;
  CHECK(pc_ap_goals_done());
  t_mailbox_full = 1;
  pc_ap_goal_letter();
  CHECK(t_letters == 0 && !g_ap.goal_letter_sent); // retry later
  t_mailbox_full = 0;
  pc_ap_goal_letter();
  CHECK(t_letters == 1 && g_ap.goal_letter_sent);
  pc_ap_goal_letter();
  CHECK(t_letters == 1); // only once
  pc_ap_kk_song_started();
  CHECK(t_goal_sent == 1);
  t_catalog_n = 0;
  common_data.now_private = NULL;
  memset(&t_sd, 0, sizeof(t_sd));
  pc_ap_init();
}

// Furniture Set / Chess Set: blocked pieces (passwords, hand-overs, Wisp, Catalogsanity picker, the game's
// list count), mailing, and the goal from the house
static void test_set_goals(void) {
  Private_c priv;
  memset(&common_data, 0, sizeof(common_data));
  memset(&priv, 0, sizeof(priv));
  memset(&t_sd, 0, sizeof(t_sd));
  t_item_count = 0; t_catalog_n = 0; t_goal_sent = 0; t_title_demo = 0; t_rand = 0.0f;
  enum { BED = 0x1214, WARDROBE = 0x1004, OTHER = 0x1000, PAWN = 0x1eb4 };
  t_sd.furniture_set_count = 2;
  t_sd.furniture_set_items[0] = BED; t_sd.furniture_set_items[1] = WARDROBE;
  pc_ap_init(); // goals off: the set list is ignored
  CHECK(!pc_ap_ftr_blocking() && !pc_ap_ftr_blocked(BED));
  t_sd.goal = AP_GOAL_FURNITURE_SET | AP_GOAL_CHESS_SET;
  pc_ap_init();
  common_data.now_private = &priv;
  memset(priv.player_ID.player_name, 'A', sizeof(priv.player_ID.player_name));
  mHm_hs_c* home = &common_data.save.save.homes[0];
  home->ownerID = priv.player_ID;
  CHECK(pc_ap_ftr_blocking());
  CHECK(pc_ap_ftr_blocked(BED) && pc_ap_ftr_blocked(PAWN + 1) && !pc_ap_ftr_blocked(OTHER));
  // passwords / hand-overs refuse a blocked piece (Catalogsanity off)
  CHECK(!pc_ap_catalog_item_allowed(BED) && pc_ap_catalog_item_allowed(OTHER));
  // Wisp never picks one, even with nothing else unowned
  static mActor_name_t wisp[] = { BED, OTHER, EMPTY_NO };
  static mActor_name_t* wisp_lists[] = { wisp };
  mActor_name_t item = EMPTY_NO;
  t_catalog[0] = OTHER; t_catalog_n = 1;
  CHECK(pc_ap_wisp_item(wisp_lists, 1, &item) && item == OTHER);
  t_catalog_n = 0;
  // the game's list count: blocked pieces left out, the index lands on an allowed one
  static mActor_name_t list[] = { BED, OTHER, PAWN, OTHER + 8, EMPTY_NO }; // OTHER + 8: blue wardrobe
  int idx = -1;
  CHECK(pc_ap_ftr_count_select(list, &idx, 0) == 2 && idx == 1);
  t_rand = 0.99f;
  CHECK(pc_ap_ftr_count_select(list, &idx, 0) == 2 && idx == 3);
  t_catalog[0] = OTHER + 8; t_catalog_n = 1;
  CHECK(pc_ap_ftr_count_select(list, &idx, 1) == 1 && idx == 1); // unowned only
  t_catalog[1] = OTHER; t_catalog_n = 2;
  CHECK(pc_ap_ftr_count_select(list, &idx, 1) == 0);             // only blocked ones left: none
  t_catalog_n = 0; t_rand = 0.0f;

  // received: unblocked and mailed once each
  t_items[0] = BED; t_senders[0] = 2;
  t_items[1] = ITM_NET; t_senders[1] = 2;
  t_items[2] = PAWN; t_senders[2] = 0;
  t_item_count = 3;
  CHECK(!pc_ap_ftr_blocked(BED) && pc_ap_catalog_item_allowed(BED) && pc_ap_ftr_blocked(WARDROBE));
  t_letters = 0; t_mailbox_full = 0;
  pc_ap_furniture_mail();
  CHECK(t_letters == 2 && g_ap.furniture.mailed == 2);
  pc_ap_furniture_mail();
  CHECK(t_letters == 2);

  // goal: both sets in the house, basement built
  CHECK(!pc_ap_goals_done());
  home->floors[mHm_ROOM_MAIN].layer_main.items[0][0] = BED;
  home->floors[mHm_ROOM_BASEMENT].layer_main.items[0][0] = WARDROBE + 1;
  int n = 0;
  for (int k = 0; k < PC_AP_CHESS_KINDS; k++)
    for (int c = 0; c < pc_ap_chess_needed[k]; c++, n++)
      home->floors[mHm_ROOM_UPPER].layer_main.items[n / 16][n % 16] = pc_ap_chess_pieces[k];
  CHECK(!pc_ap_goals_done()); // no basement
  home->flags.has_basement = 1;
  CHECK(pc_ap_goals_done());
  home->floors[mHm_ROOM_UPPER].layer_main.items[0][0] = EMPTY_NO; // a rook gone
  CHECK(!pc_ap_goals_done());

  // Catalogsanity's picker skips them too (blocked WARDROBE in list A, OTHER the only other choice)
  t_sd.catalogsanity = 1;
  t_sd.catalog_count = 1;
  t_sd.catalog_items[0] = OTHER + 8; t_sd.catalog_pool[0] = 1; // locked pool item
  pc_ap_init();
  static mActor_name_t shop_a[] = { WARDROBE, OTHER, EMPTY_NO };
  static mActor_name_t* shop_lists[] = { shop_a, NULL, NULL };
  mActor_name_t out[2];
  CHECK(pc_ap_catalog_pick(out, 2, NULL, 0, mSP_KIND_FURNITURE, mSP_LISTTYPE_ABC, 0, shop_lists));
  CHECK(out[0] == OTHER && out[1] == OTHER); // repeats rather than the blocked piece

  t_item_count = 0;
  common_data.now_private = NULL;
  memset(&t_sd, 0, sizeof(t_sd));
  pc_ap_init();
}

// Catalog goal: catalog_goal_count open-pool items in the current player's catalog
static void test_goal_catalog(void) {
  Private_c priv;
  memset(&common_data, 0, sizeof(common_data));
  memset(&priv, 0, sizeof(priv));
  memset(&t_sd, 0, sizeof(t_sd));
  t_item_count = 0; t_catalog_n = 0; t_goal_sent = 0; t_title_demo = 0;
  // pools: {A, B}, {C}
  mActor_name_t a = 0x1000, b = 0x2400, c = 0x2700;
  t_sd.goal = AP_GOAL_CATALOG;
  t_sd.catalogsanity = 1;
  t_sd.catalog_count = 3;
  t_sd.catalog_items[0] = a; t_sd.catalog_items[1] = b; t_sd.catalog_items[2] = c;
  t_sd.catalog_pool[0] = 0; t_sd.catalog_pool[1] = 0; t_sd.catalog_pool[2] = 1;
  t_sd.catalog_goal_count = 2;
  pc_ap_init();
  CHECK(pc_ap_catalog_goal() == 2);
  common_data.now_private = &priv;
  memset(priv.player_ID.player_name, 'A', sizeof(priv.player_ID.player_name));
  common_data.save.save.homes[0].ownerID = priv.player_ID;
  t_catalog[0] = a; t_catalog[1] = c; t_catalog[2] = 0x1004; t_catalog_n = 3; // C locked, 0x1004 in no pool
  CHECK(pc_ap_catalog_registered() == 0); // no pool open yet
  t_items[0] = PC_AP_ITEM_PROGRESSIVE_CATALOG_POOL; t_item_count = 1; // pool 1 opens
  CHECK(pc_ap_catalog_registered() == 1);
  CHECK(!pc_ap_goals_done());
  t_items[1] = PC_AP_ITEM_PROGRESSIVE_CATALOG_POOL; t_item_count = 2; // pool 2 opens
  CHECK(pc_ap_catalog_registered() == 2);
  CHECK(pc_ap_goals_done());
  pc_ap_kk_song_started();
  CHECK(t_goal_sent == 1);
  // Not a goal: no count for the tracker
  t_sd.goal = AP_GOAL_FROGGY;
  CHECK(pc_ap_catalog_goal() == 0);
  t_catalog_n = 0; t_item_count = 0;
  common_data.now_private = NULL;
  memset(&t_sd, 0, sizeof(t_sd));
  pc_ap_init();
}

// Init: once, as soon as start is allowed (slot_data in); later slot_data changes
// (reconnect) don't re-init
static void test_init(void) {
  memset(&g_ap, 0, sizeof(g_ap));
  memset(&t_sd, 0, sizeof(t_sd));
  t_sd.valid = 1;
  t_sd.timesanity = 1;
  t_room_valid = 0;
  t_root_set = 0;
  pc_ap_update();
  CHECK(!pc_ap_time_frozen()); // not connected yet: everything off
  CHECK(!pc_ap_settings_available() && t_root_set == 0);
  t_room_valid = 1;
  pc_ap_update();
  CHECK(pc_ap_time_frozen());
  // the save folder and its AP settings right away (Settings > AP on the title screen)
  CHECK(pc_ap_settings_available() && t_root_set == 1);
  t_sd.timesanity = 0;
  pc_ap_update();
  CHECK(pc_ap_time_frozen() && t_root_set == 1);
  t_room_valid = 0;
  remove(PC_AP_SETTINGS_FILENAME);
}

// Sidecar: every module's persisted state survives save/load; load never
// touches config (pc_ap_init's) or transient state
static void test_sidecar(void) {
  memset(&t_sd, 0, sizeof(t_sd));
  t_sd.loans[0] = 17400;
  pc_ap_init();
  g_ap.credit.applied = 4321;
  g_ap.favors.banked = 7;
  g_ap.favors.sent[4] = 1;
  g_ap.loans.letter_pending = 3;
  g_ap.goal_letter_sent = 1;
  CHECK(pc_ap_save("ap_state.ini"));

  pc_ap_init();
  g_ap.time.spoil_pending = 1; // stashed right before a save + reload
  pc_ap_load("ap_state.ini");
  CHECK(g_ap.credit.applied == 4321 && g_ap.favors.banked == 7 && g_ap.favors.sent[4] && g_ap.loans.letter_pending == 3);
  CHECK(pc_ap_loan_amount(0) == 17400 && g_ap.time.spoil_pending == 1);
  CHECK(g_ap.goal_letter_sent == 1); // global section

  pc_ap_load("missing.ini"); // new town: zeroed
  CHECK(g_ap.credit.applied == 0 && g_ap.favors.banked == 0 && !g_ap.favors.sent[4] && g_ap.loans.letter_pending == 0);
  CHECK(pc_ap_loan_amount(0) == 17400 && g_ap.goal_letter_sent == 0);
}

// Sidecar version: written on save, a newer one stops the game before it's read
static void test_sidecar_version(void) {
  ini_t* ini;
  pc_ap_init();
  CHECK(pc_ap_save("ap_state.ini"));
  ini = pc_ap_state_read("ap_state.ini");
  CHECK(pc_ap_ini_get_int(ini, NULL, PC_AP_STATE_KEY_VERSION, 0) == PC_AP_STATE_VERSION);
  ini_destroy(ini);

  {
    FILE* f = fopen("newer.ini", "wb"); // by hand: pc_ap_state_write stamps the current version
    fprintf(f, "version=%d\n", PC_AP_STATE_VERSION + 1);
    fclose(f);
  }
  t_fatal = 0;
  pc_ap_load("newer.ini");
  CHECK(t_fatal == 1);
  t_fatal = 0;
  pc_ap_load("missing.ini"); // no file = version 1, fine
  CHECK(t_fatal == 0);
}

// Backwards compat (tests/compat/<release>/): each frozen release's sidecars must load and save back with
// every old key=value intact (version aside), and a release with the current version can't lack a key we write. A deliberate change of an old key goes in t_compat_changed.
// COMPAT_DUMP=<release>: write that release's sidecars with non-default values instead (compat/freeze.sh).
#define T_COMPAT_DIR "../../../../tests/compat"
// "section.key" entries changed on purpose ("" = global section)
static const char* t_compat_changed[] = {
  // ap_settings.ini: moved to Settings > Gameplay in 0.5.3, no longer written (old files: ignored)
  ".no_cockroaches", ".no_fishing_trash", ".easier_critter_catch", ".hidden_bug_hints", ".hidden_item_hints",
  ".short_shop_talk",
  // ap_state.ini v4: favors done -> banked + sent ids, worked out once connected (kept until then)
  "favors.done",
  NULL
};

static int t_compat_skip(const char* section, const char* key) {
  char name[128];
  int i;
  if(strcmp(key, PC_AP_STATE_KEY_VERSION) == 0) {
    return 1;
  }
  snprintf(name, sizeof(name), "%s.%s", section, key);
  for(i = 0; t_compat_changed[i] != NULL; i++) {
    if(strcmp(t_compat_changed[i], name) == 0) {
      return 1;
    }
  }
  return 0;
}

// Every old key=value is in the new file
static void t_compat_same(const char* old_path, const char* new_path) {
  ini_t* old_ini = pc_ap_state_read(old_path);
  ini_t* new_ini = pc_ap_state_read(new_path);
  int s, p;
  CHECK(old_ini != NULL && new_ini != NULL);
  if(old_ini == NULL || new_ini == NULL) {
    return;
  }
  for(s = 0; s < ini_section_count(old_ini); s++) {
    const char* section = ini_section_name(old_ini, s);
    int ns = s == INI_GLOBAL_SECTION ? INI_GLOBAL_SECTION : ini_find_section(new_ini, section, 0);
    for(p = 0; p < ini_property_count(old_ini, s); p++) {
      const char* key = ini_property_name(old_ini, s, p);
      const char* want = ini_property_value(old_ini, s, p);
      int np = ns == INI_NOT_FOUND ? INI_NOT_FOUND : ini_find_property(new_ini, ns, key, 0);
      const char* got = np == INI_NOT_FOUND ? "(missing)" : ini_property_value(new_ini, ns, np);
      if(t_compat_skip(section, key)) {
        continue;
      }
      t_count++;
      if(strcmp(got, want) != 0) {
        t_fail++;
        printf("  FAIL %s: [%s] %s = %s, want %s\n", old_path, section, key, got, want);
      }
    }
  }
  ini_destroy(old_ini);
  ini_destroy(new_ini);
}

// Bump reminder: a frozen sidecar with the current version must have every key the client writes now. A new key
// means the format changed since that release: bump PC_AP_STATE_VERSION (once per release).
static void t_compat_new_keys(const char* old_path, const char* new_path) {
  ini_t* old_ini = pc_ap_state_read(old_path);
  ini_t* new_ini = pc_ap_state_read(new_path);
  int s, p;
  if(old_ini == NULL || new_ini == NULL ||
     pc_ap_ini_get_int(old_ini, NULL, PC_AP_STATE_KEY_VERSION, 1) != PC_AP_STATE_VERSION) {
    goto done;
  }
  for(s = 0; s < ini_section_count(new_ini); s++) {
    const char* section = ini_section_name(new_ini, s);
    int os = s == INI_GLOBAL_SECTION ? INI_GLOBAL_SECTION : ini_find_section(old_ini, section, 0);
    for(p = 0; p < ini_property_count(new_ini, s); p++) {
      const char* key = ini_property_name(new_ini, s, p);
      t_count++;
      if(os == INI_NOT_FOUND || ini_find_property(old_ini, os, key, 0) == INI_NOT_FOUND) {
        t_fail++;
        printf("  FAIL %s: new key [%s] %s since this release: bump PC_AP_STATE_VERSION\n", old_path, section, key);
      }
    }
  }
done:
  if(old_ini != NULL) {
    ini_destroy(old_ini);
  }
  if(new_ini != NULL) {
    ini_destroy(new_ini);
  }
}

static void t_copy_file(const char* from, const char* to) {
  char buf[8192];
  size_t n;
  FILE* in = fopen(from, "rb");
  FILE* out = fopen(to, "wb");
  if(in != NULL && out != NULL) {
    n = fread(buf, 1, sizeof(buf), in);
    fwrite(buf, 1, n, out);
  }
  if(in != NULL) {
    fclose(in);
  }
  if(out != NULL) {
    fclose(out);
  }
}

static void t_compat_write(const char* release) {
  char path[256];
  int i;
  memset(&t_sd, 0, sizeof(t_sd));
  pc_ap_init();
  g_ap.loans.letter_pending = 3;
  g_ap.credit.applied = 12345;
  g_ap.favors.banked = 2;
  g_ap.favors.sent[1] = g_ap.favors.sent[3] = 1;
  g_ap.tools.mailed = 5;
  g_ap.money.mailed = 4;
  g_ap.fruit.mailed = 2;
  g_ap.furniture.mailed = 7;
  g_ap.goal_letter_sent = 1;
  snprintf(path, sizeof(path), T_COMPAT_DIR "/%s/" PC_AP_STATE_FILENAME, release);
  CHECK(pc_ap_save(path));
  // Settings: each one stepped off its slot_data value (all zero here)
  pc_ap_settings_init(&g_ap.settings, &t_sd);
  for(i = 0; i < PC_AP_SET_NUM; i++) {
    g_ap.settings.value[i] = pc_ap_settings_step(i, g_ap.settings.value[i], 1);
  }
  {
    ini_t* ini = ini_create(NULL);
    pc_ap_settings_save(&g_ap.settings, ini);
    snprintf(path, sizeof(path), T_COMPAT_DIR "/%s/" PC_AP_SETTINGS_FILENAME, release);
    CHECK(pc_ap_state_write(path, ini));
    ini_destroy(ini);
  }
}

static void test_compat_sidecars(void) {
  const char* dump_release = getenv("COMPAT_DUMP");
  char path[512];
  DIR* dir;
  struct dirent* e;
  int releases = 0;
  if(dump_release != NULL && dump_release[0]) {
    t_compat_write(dump_release);
    return;
  }
  dir = opendir(T_COMPAT_DIR);
  CHECK(dir != NULL);
  while(dir != NULL && (e = readdir(dir)) != NULL) {
    FILE* f;
    if(e->d_name[0] == '.') {
      continue;
    }
    snprintf(path, sizeof(path), T_COMPAT_DIR "/%s/" PC_AP_STATE_FILENAME, e->d_name);
    if((f = fopen(path, "rb")) == NULL) {
      continue;
    }
    fclose(f);
    releases++;
    // ap_state.ini: the real load and save
    memset(&t_sd, 0, sizeof(t_sd));
    pc_ap_init();
    t_fatal = 0;
    pc_ap_load(path);
    CHECK(t_fatal == 0);
    CHECK(pc_ap_save("compat_state.ini"));
    t_compat_same(path, "compat_state.ini");
    t_compat_new_keys(path, "compat_state.ini");
    // ap_settings.ini: the real open (reads + rewrites the save folder's file; the stub save folder is cwd)
    snprintf(path, sizeof(path), T_COMPAT_DIR "/%s/" PC_AP_SETTINGS_FILENAME, e->d_name);
    t_copy_file(path, PC_AP_SETTINGS_FILENAME);
    pc_ap_settings_open();
    CHECK(t_fatal == 0);
    t_compat_same(path, PC_AP_SETTINGS_FILENAME);
    t_compat_new_keys(path, PC_AP_SETTINGS_FILENAME);
  }
  if(dir != NULL) {
    closedir(dir);
  }
  CHECK(releases > 0);
  printf("  compat sidecars: %d release(s)\n", releases);
}

static lbRTC_time_c t_date(int year, int month, int day, int hour) {
  lbRTC_time_c t;
  memset(&t, 0, sizeof(t));
  t.year = year; t.month = month; t.day = day; t.hour = hour;
  return t;
}

// Date & Time request, applied by the tick: gate, toast, live hour change
static void test_time_request(void) {
  static GAME_PLAY play;
  Private_c priv;
  lbRTC_time_c b = t_date(2026, 3, 10, 21);
  memset(&play, 0, sizeof(play));
  memset(&common_data, 0, sizeof(common_data));
  memset(&priv, 0, sizeof(priv));
  memset(&t_sd, 0, sizeof(t_sd));
  pc_ap_init();
  t_demo = 0; t_title_demo = 0;

  // nothing pending: tick does nothing
  t_clock = t_date(2026, 3, 10, 4);
  t_toasts = 0; t_set_times = 0;
  pc_ap_tick(&play);
  CHECK(t_set_times == 0 && t_toasts == 0);

  // gate fails (no house yet): dropped with a toast, clock untouched, not retried later
  pc_ap_time_request(&b);
  pc_ap_tick(&play);
  CHECK(t_toasts == 1 && t_set_times == 0 && t_clock.hour == 4);
  common_data.now_private = &priv;
  memset(priv.player_ID.player_name, 'A', sizeof(priv.player_ID.player_name));
  common_data.save.save.homes[0].ownerID = priv.player_ID;
  Save_Set(scene_no, SCENE_FG);
  pc_ap_tick(&play);
  CHECK(t_set_times == 0);

  // same date: hour set live, Common rtc_time too, old song fades, field music asked to switch
  t_calls[0] = 0;
  pc_ap_time_request(&b);
  pc_ap_tick(&play);
  CHECK(t_set_times == 1 && t_clock.hour == 21 && t_clock.day == 10);
  CHECK(Common_Get(time.rtc_time).hour == 21);
  CHECK_STR(t_calls, "qdm");

  // new date: no live set, starts the reload (test_time_reload), request consumed
  lbRTC_time_c c = t_date(2026, 4, 1, 9);
  pc_ap_time_request(&c);
  pc_ap_tick(&play);
  CHECK(t_set_times == 1 && t_clock.month == 3 && t_toasts == 1);
  CHECK(!g_ap.request.pending && g_ap.reload.step == PC_AP_RELOAD_FADE);
  common_data.now_private = NULL;
}

// Gate: pc_ap_in_game + outdoors in the own town; cached per play frame for the pause menu
static void test_time_gate(void) {
  static GAME_PLAY play;
  Private_c priv;
  memset(&play, 0, sizeof(play));
  memset(&common_data, 0, sizeof(common_data));
  memset(&priv, 0, sizeof(priv));
  memset(&t_sd, 0, sizeof(t_sd));
  pc_ap_init();
  t_demo = 0; t_title_demo = 0; t_first_job = 0;
  common_data.now_private = &priv;
  memset(priv.player_ID.player_name, 'A', sizeof(priv.player_ID.player_name));
  common_data.save.save.homes[0].ownerID = priv.player_ID;
  Save_Set(scene_no, SCENE_FG);

  CHECK(pc_ap_time_change_allowed(&play));
  CHECK(!pc_ap_time_change_allowed_now()); // no play frame yet

  // The pause menu can sit over the open Start menu: strict gate off, "once it closes" gate on
  static Submenu_Overlay_c ovl;
  memset(&ovl, 0, sizeof(ovl));
  play.submenu.process_status = mSM_PROCESS_PLAY;
  play.submenu.current_menu_type = mSM_OVL_INVENTORY;
  play.submenu.overlay = &ovl;
  ovl.menu_info[mSM_OVL_INVENTORY].data0 = mSM_IV_OPEN_NORMAL;
  CHECK(!pc_ap_time_change_allowed(&play));
  CHECK(pc_ap_time_change_allowed_over_start_menu(&play));
  pc_ap_tick(&play);
  CHECK(pc_ap_time_change_allowed_over_start_menu_now());
  // Other inventory modes (full-pockets exchange, mailbox, ...) don't close back to plain play: no
  ovl.menu_info[mSM_OVL_INVENTORY].data0 = mSM_IV_OPEN_EXCHANGE;
  CHECK(!pc_ap_time_change_allowed_over_start_menu(&play));
  ovl.menu_info[mSM_OVL_INVENTORY].data0 = mSM_IV_OPEN_NORMAL;
  play.submenu.process_status = mSM_PROCESS_WAIT;
  play.submenu.current_menu_type = mSM_OVL_NONE;
  play.submenu.overlay = NULL;
  CHECK(!pc_ap_time_change_allowed_over_start_menu(&play));

  pc_ap_tick(&play);
  CHECK(pc_ap_time_change_allowed_now());

  Save_Set(scene_no, SCENE_MY_ROOM_S); CHECK(!pc_ap_time_change_allowed(&play)); Save_Set(scene_no, SCENE_FG);
  // Global Storage: the same gate, indoors only (default) or anywhere; never when off
  g_ap.storage.mode = PC_AP_STORAGE_INDOORS;
  Save_Set(scene_no, SCENE_MY_ROOM_S); CHECK(pc_ap_storage_open_allowed(&play)); Save_Set(scene_no, SCENE_FG);
  CHECK(!pc_ap_storage_open_allowed(&play)); // outdoors
  g_ap.storage.mode = PC_AP_STORAGE_ANYWHERE;
  CHECK(pc_ap_storage_open_allowed(&play));
  Save_Set(scene_no, SCENE_MY_ROOM_S); CHECK(pc_ap_storage_open_allowed(&play)); Save_Set(scene_no, SCENE_FG);
  g_ap.storage.mode = PC_AP_STORAGE_OFF;
  CHECK(!pc_ap_storage_open_allowed(&play));
  Save_Set(scene_no, SCENE_MY_ROOM_S); CHECK(!pc_ap_storage_open_allowed(&play)); Save_Set(scene_no, SCENE_FG);
  g_ap.storage.mode = PC_AP_STORAGE_ANYWHERE; // the gate's other rules below
  t_island = 1;      CHECK(!pc_ap_storage_open_allowed(&play)); t_island = 0;
  t_foreigner = 1;   CHECK(!pc_ap_storage_open_allowed(&play)); t_foreigner = 0;
  t_no_submenu = 1;  CHECK(!pc_ap_storage_open_allowed(&play)); t_no_submenu = 0;
  t_island = 1;      CHECK(!pc_ap_time_change_allowed(&play)); t_island = 0;
  t_foreigner = 1;   CHECK(!pc_ap_time_change_allowed(&play)); t_foreigner = 0;
  t_first_intro = 1; CHECK(!pc_ap_time_change_allowed(&play)); t_first_intro = 0;
  t_first_job = 1;   CHECK(!pc_ap_time_change_allowed(&play)); t_first_job = 0;
  t_no_submenu = 1;  CHECK(!pc_ap_time_change_allowed(&play)); t_no_submenu = 0;
  Common_Set(reset_flag, TRUE); CHECK(!pc_ap_time_change_allowed(&play)); Common_Set(reset_flag, FALSE);
  t_demo = 1;        CHECK(!pc_ap_time_change_allowed(&play)); t_demo = 0; // pc_ap_in_game part
  t_title_demo = mEv_TITLEDEMO_STAFFROLL; // K.K.'s performance is a negative title demo
  CHECK(!pc_ap_time_change_allowed(&play));
  t_title_demo = mEv_TITLEDEMO_NONE;
  CHECK(pc_ap_time_change_allowed(&play));

  // cached value follows the frame, and is off while a reload runs
  t_first_job = 1;
  pc_ap_tick(&play);
  CHECK(!pc_ap_time_change_allowed_now());
  t_first_job = 0;
  g_ap.reload.step = PC_AP_RELOAD_FADE;
  pc_ap_tick(&play);
  CHECK(!pc_ap_time_change_allowed_now());
  g_ap.reload.step = PC_AP_RELOAD_NONE;
  pc_ap_tick(&play);
  CHECK(pc_ap_time_change_allowed_now());
  common_data.now_private = NULL;
}

static void t_exec(GAME* game) {}

// Date & Time reload: tick fades out, trademark saves + hands over, player select takes the
// player once, the cover comes off when player select is left
static void test_time_reload(void) {
  static GAME_PLAY play;
  static GAME game;
  Private_c priv;
  lbRTC_time_c want = t_date(2026, 4, 1, 9);
  memset(&play, 0, sizeof(play));
  memset(&game, 0, sizeof(game));
  memset(&common_data, 0, sizeof(common_data));
  memset(&priv, 0, sizeof(priv));
  memset(&t_sd, 0, sizeof(t_sd));
  pc_ap_init();
  t_demo = 0; t_title_demo = 0; t_toasts = 0; t_set_times = 0; t_cover = 0; t_calls[0] = 0;
  t_save_result = mCD_TRANS_ERR_NONE;

  // no reload: every hook does nothing
  game.exec = &t_exec;
  pc_ap_time_reload_save();
  pc_ap_time_reload_takeover(&game);
  CHECK(t_calls[0] == 0 && game.exec == &t_exec && pc_ap_time_reload_take_player() == -1);

  // player 1 in their own town
  common_data.now_private = &priv;
  common_data.player_no = 1;
  memset(priv.player_ID.player_name, 'A', sizeof(priv.player_ID.player_name));
  common_data.save.save.homes[1].ownerID = priv.player_ID;
  Save_Set(scene_no, SCENE_FG);
  t_clock = t_date(2026, 3, 10, 4);

  // tick: the save villager's quit, player stashed, clock untouched
  pc_ap_time_request(&want);
  pc_ap_tick(&play);
  CHECK(g_ap.reload.step == PC_AP_RELOAD_FADE && g_ap.reload.player == 1);
  CHECK(pc_ap_time_reloading());
  CHECK(play.fb_wipe_type == WIPE_TYPE_FADE_BLACK && play.fb_fade_type == FADE_TYPE_OUT_RETURN_TITLE);
  CHECK_STR(t_calls, "ia");
  CHECK(t_set_times == 0 && t_clock.month == 3 && !t_cover);

  // a second request while fading is dropped
  lbRTC_time_c other = t_date(2026, 5, 1, 9);
  pc_ap_time_request(&other);
  pc_ap_tick(&play);
  CHECK(g_ap.reload.date.month == 4 && !g_ap.request.pending);

  // trademark_init top: date set before the notice records, then the quit save
  t_calls[0] = 0;
  Save_Set(cheated_flag, TRUE);
  Save_Set(npc_force_go_home, TRUE);
  pc_ap_time_reload_save();
  CHECK_STR(t_calls, "ns");
  CHECK(t_clock.month == 4 && t_clock.day == 1 && t_nwrite_day == 1);
  CHECK(Common_Get(time.rtc_time).month == 4);
  CHECK(Save_Get(cheated_flag) == FALSE && Save_Get(npc_force_go_home) == FALSE);
  CHECK(t_cover && g_ap.reload.step == PC_AP_RELOAD_TITLE);
  pc_ap_time_reload_save(); // only once
  CHECK_STR(t_calls, "ns");

  // trademark_init end: logo replaced
  pc_ap_time_reload_takeover(&game);
  CHECK(game.exec == &pc_ap_time_reload_main && game.cleanup == &pc_ap_time_reload_cleanup);

  // the takeover frame: load, then the villager from the loaded town, then player select
  t_calls[0] = 0;
  t_title_demo = 3;
  game.doing = TRUE;
  pc_ap_time_reload_title(&game);
  CHECK_STR(t_calls, "lv");
  CHECK(t_title_demo == mEv_TITLEDEMO_NONE);
  CHECK(Save_Get(scene_no) == SCENE_PLAYERSELECT_2 && Common_Get(transition.wipe_type) == WIPE_TYPE_FADE_BLACK);
  CHECK(game.doing == FALSE && g_ap.reload.step == PC_AP_RELOAD_PLAYER_SELECT);

  // player select: the player once
  CHECK(pc_ap_time_reload_take_player() == 1);
  CHECK(pc_ap_time_reload_take_player() == -1);

  // covered until player select is left
  pc_ap_update();
  CHECK(t_cover && g_ap.reload.step == PC_AP_RELOAD_LEAVING);
  Save_Set(scene_no, SCENE_FG);
  pc_ap_update();
  CHECK(!t_cover && g_ap.reload.step == PC_AP_RELOAD_NONE && !pc_ap_time_reloading());

  // player select couldn't load: reload stopped, cover off
  g_ap.reload.step = PC_AP_RELOAD_PLAYER_SELECT;
  t_cover = 1;
  CHECK(pc_ap_time_reload_take_player() == 1);
  pc_ap_time_reload_failed();
  CHECK(!t_cover && g_ap.reload.step == PC_AP_RELOAD_NONE);
  common_data.now_private = NULL;
}

// Save: the Date & Time reload without the date step (no clock change, no one-day rule even with
// normalized on), then "Game saved" / "Save failed" once the screen uncovers
static void test_save_reload(void) {
  static GAME_PLAY play;
  Private_c priv;
  lbRTC_time_c old_date = t_date(2026, 3, 1, 0);
  memset(&play, 0, sizeof(play));
  memset(&common_data, 0, sizeof(common_data));
  memset(&priv, 0, sizeof(priv));
  memset(&t_sd, 0, sizeof(t_sd));
  t_sd.valid = 1;
  t_sd.normalized_time_travel = 1;
  pc_ap_init();
  t_demo = 0; t_title_demo = 0; t_toasts = 0; t_set_times = 0; t_cover = 0; t_calls[0] = 0;
  t_save_result = mCD_TRANS_ERR_NONE;
  t_clock = t_date(2026, 3, 10, 4);
  Save_Set(all_grow_renew_time, old_date);

  // gate fails: dropped with its own toast
  pc_ap_save_request();
  pc_ap_tick(&play);
  CHECK(t_toasts == 1 && strcmp(t_last_toast, "Can't save right now") == 0);
  CHECK(!g_ap.request.pending && g_ap.reload.step == PC_AP_RELOAD_NONE);

  common_data.now_private = &priv;
  memset(priv.player_ID.player_name, 'A', sizeof(priv.player_ID.player_name));
  common_data.save.save.homes[0].ownerID = priv.player_ID;
  Save_Set(scene_no, SCENE_FG);

  // tick: same start as a date reload
  t_toasts = 0;
  pc_ap_save_request();
  pc_ap_tick(&play);
  CHECK(g_ap.reload.step == PC_AP_RELOAD_FADE && g_ap.reload.keep_date);
  CHECK_STR(t_calls, "ia");

  // save: no set_date (clock and grow time untouched), the quit save as usual
  t_calls[0] = 0;
  pc_ap_time_reload_save();
  CHECK_STR(t_calls, "ns");
  CHECK(t_set_times == 0 && t_clock.day == 10 && Save_Get(all_grow_renew_time).day == 1);

  // toast when the screen uncovers
  g_ap.reload.step = PC_AP_RELOAD_LEAVING;
  Save_Set(scene_no, SCENE_PLAYERSELECT_2);
  pc_ap_update();
  CHECK(t_toasts == 0 && t_cover); // still in player select
  Save_Set(scene_no, SCENE_FG);
  pc_ap_update();
  CHECK(!t_cover && t_toasts == 1 && strcmp(t_last_toast, "Game saved") == 0);

  // failed save
  t_save_result = mCD_TRANS_ERR_IOERROR;
  pc_ap_save_request();
  pc_ap_tick(&play);
  pc_ap_time_reload_save();
  g_ap.reload.step = PC_AP_RELOAD_LEAVING;
  pc_ap_update();
  CHECK(t_toasts == 2 && strcmp(t_last_toast, "Save failed") == 0);

  // a date reload afterwards: no toast
  lbRTC_time_c want = t_date(2026, 4, 1, 9);
  pc_ap_time_request(&want);
  pc_ap_tick(&play);
  CHECK(!g_ap.reload.keep_date);
  pc_ap_time_reload_save();
  g_ap.reload.step = PC_AP_RELOAD_LEAVING;
  pc_ap_update();
  CHECK(t_toasts == 2);
  common_data.now_private = NULL;
}

// set_date: clock + Common rtc_time (the save stamps it), then the one-day rule
// on the real save; normalize_start reads Common rtc_time
static void test_time_set_date(void) {
  lbRTC_time_c want = t_date(2026, 10, 5, 10); // Monday
  lbRTC_time_c old_date = t_date(2026, 9, 20, 15);
  int spoil;

  memset(&t_sd, 0, sizeof(t_sd));
  memset(&common_data, 0, sizeof(common_data));
  pc_ap_init();
  t_clock = t_date(2026, 10, 4, 10); // Sunday

  // normalized off: clock only, save untouched
  Save_Set(all_grow_renew_time, old_date);
  t_set_times = 0;
  pc_ap_time_set_date(&want);
  CHECK(t_set_times == 1 && t_clock.day == 5 && t_clock.weekday == 1);
  CHECK(Common_Get(time.rtc_time).day == 5 && Common_Get(time.rtc_time).weekday == 1);
  CHECK(Save_Get(all_grow_renew_time).day == 20);
  CHECK(!pc_ap_time_take_turnip_spoil(&spoil));

  // on: old clock (Sunday) -> Monday, same week
  t_sd.normalized_time_travel = 1;
  pc_ap_init();
  t_clock = t_date(2026, 10, 4, 10);
  pc_ap_time_set_date(&want);
  CHECK(Save_Get(all_grow_renew_time).month == 10 && Save_Get(all_grow_renew_time).day == 4);
  CHECK(pc_ap_time_take_turnip_spoil(&spoil) && spoil == 0);

  // normalize_start: last save -> Common rtc_time
  lbRTC_time_c saved = t_date(2026, 3, 1, 4), now = t_date(2026, 10, 5, 10);
  Save_Set(save_check.time, saved);
  Common_Set(time.rtc_time, now);
  Save_Set(all_grow_renew_time, old_date);
  Save_Set(cheated_flag, TRUE);
  pc_ap_time_normalize_start();
  CHECK(Save_Get(all_grow_renew_time).month == 10 && Save_Get(all_grow_renew_time).day == 4);
  CHECK(Save_Get(cheated_flag) == FALSE);
}

// Fossil spawns: mail appraisal pick, dig up (instant fossils send "Dig Up X")
static void test_fossil_dig(void) {
  Private_c priv;
  static const int seasons[25] = { 2,2,2,2,2,2, 1,1,1,1,1,1, 0,0,0, 3,3,3,3,3,3,3, 0,0,0 };
  memset(&common_data, 0, sizeof(common_data));
  memset(&priv, 0, sizeof(priv));
  memset(&t_sd, 0, sizeof(t_sd));
  t_sent_n = 0; t_title_demo = 0; t_item_count = 0; t_rand = 0.0f;
  memcpy(t_sd.fossil_seasons, seasons, sizeof(seasons));
  t_sd.fossil_availability = AP_FOSSIL_AVAIL_ALL;
  t_sd.fossil_odds = AP_FOSSIL_ODDS_VANILLA;
  pc_ap_init();
  mActor_name_t fossil = EMPTY_NO;
  CHECK(pc_ap_pick_fossil(&fossil) && fossil == FTR_START(FTR_DIN_TRIKERA_HEAD)); // vanilla odds: our pick too
  CHECK(pc_ap_dug_item(ITM_FOSSIL) == ITM_FOSSIL);           // no fossil checks: stays unappraised

  // Season locked, museumsanity off (offline too): April = spring, first spring fossil is 12
  t_sd.fossil_availability = AP_FOSSIL_AVAIL_SEASON_LOCKED;
  pc_ap_init();
  common_data.time.rtc_time.month = 4;
  mActor_name_t ptera = FTR_START(FTR_DIN_TRIKERA_HEAD) + 12 * 4;
  CHECK(pc_ap_pick_fossil(&fossil) && fossil == ptera);
  common_data.time.rtc_time.month = 12; // December = winter, first winter fossil is 15
  CHECK(pc_ap_pick_fossil(&fossil) && fossil == FTR_START(FTR_DIN_TRIKERA_HEAD) + 15 * 4);
  CHECK(pc_ap_dug_item(ITM_FOSSIL) == ITM_FOSSIL);

  // Instant fossils: dug up appraised once the player has a house; the check waits for the "You got" message
  t_sd.museumsanity = 1;
  t_sd.fossil_checks = AP_MUSEUM_FIND;
  pc_ap_init();
  common_data.time.rtc_time.month = 4;
  CHECK(pc_ap_dug_item(ITM_FOSSIL) == ITM_FOSSIL && t_sent_n == 0); // no house yet: vanilla
  common_data.now_private = &priv;
  memset(priv.player_ID.player_name, 'A', sizeof(priv.player_ID.player_name));
  common_data.save.save.homes[1].ownerID = priv.player_ID;
  common_data.player_no = 1;
  CHECK(pc_ap_dug_item(ITM_FOSSIL) == ptera);
  CHECK(t_sent_n == 0); // shovel still going down
  pc_ap_dug_item_shown();
  CHECK(t_sent_n == 1 && t_sent[0] == PC_AP_LOC_FIND_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_FOSSIL, 12));
  pc_ap_dug_item_shown(); // once
  CHECK(pc_ap_dug_item(ITM_FISH00) == ITM_FISH00 && pc_ap_dug_item(ptera) == ptera); // others untouched
  pc_ap_dug_item_shown(); // ... and send nothing
  CHECK(t_sent_n == 1);

  // A dig whose message never showed: its check goes out with the next dig instead of being lost
  t_sent_n = 0;
  CHECK(pc_ap_dug_item(ITM_FOSSIL) == ptera && t_sent_n == 0);
  CHECK(pc_ap_dug_item(ITM_FISH00) == ITM_FISH00);
  CHECK(t_sent_n == 1 && t_sent[0] == PC_AP_LOC_FIND_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_FOSSIL, 12));

  // Instant fossils with all fossils, vanilla odds: r near 1 = the last single (Trilobite), its check sent
  t_sd.fossil_availability = AP_FOSSIL_AVAIL_ALL;
  pc_ap_init();
  t_sent_n = 0;
  t_rand = 0.999f;
  CHECK(pc_ap_dug_item(ITM_FOSSIL) == FTR_START(FTR_DIN_TRIKERA_HEAD) + 24 * 4);
  pc_ap_dug_item_shown();
  CHECK(t_sent_n == 1 && t_sent[0] == PC_AP_LOC_FIND_BASE + PC_AP_MUSEUM_SLOT(mMmd_CATEGORY_FOSSIL, 24));
  t_rand = 0.0f;
  t_sent_n = 0;
}

// Critter spawns: facade reads the journal + museum (offline: no checks) and changes weights in place
static void test_critter_odds(void) {
  Private_c priv;
  memset(&common_data, 0, sizeof(common_data));
  memset(&t_sd, 0, sizeof(t_sd));
  memset(t_journal_fish, 1, sizeof(t_journal_fish));
  memset(t_journal_insect, 1, sizeof(t_journal_insect));
  // every fish/bug donated (player 1), except fish 3 missing from the journal
  memset(common_data.save.save.museum_display.fish_bit, 0x11, sizeof(common_data.save.save.museum_display.fish_bit));
  memset(common_data.save.save.museum_display.insect_bit, 0x11, sizeof(common_data.save.save.museum_display.insect_bit));
  t_journal_fish[3] = 0;
  aSOG_gyoei_spawn_info_weight_f_c fish[2] = { { 3, 0, 1.0f }, { 4, 0, 1.0f } };
  aSOI_insect_spawn_info_f_c bugs[2] = { { 1, 0, 30.0f }, { 2, 0, 10.0f } };

  t_sd.critter_odds = AP_CRITTER_ODDS_DYNAMIC;
  pc_ap_init();
  pc_ap_fish_spawns(fish, 2, 0); // no player yet: vanilla
  CHECK(fish[0].spawn_weight == 1.0f && fish[1].spawn_weight == 1.0f);
  common_data.now_private = &priv;
  pc_ap_fish_spawns(fish, 2, 0); // fish 3 wanted: x6, total 2 kept (1.714 / 0.286), then x100 whole numbers
  CHECK(fish[0].spawn_weight == 171.0f);
  CHECK(fish[1].spawn_weight == 29.0f);
  pc_ap_insect_spawns(bugs, 2); // nothing wanted: normalized, total 40 raised to 50
  CHECK(bugs[0].weight > 24.99f && bugs[0].weight < 25.01f && bugs[1].weight > 24.99f && bugs[1].weight < 25.01f);

  t_sd.critter_odds = AP_CRITTER_ODDS_NORMALIZED;
  pc_ap_init();
  bugs[0].weight = 30.0f;
  bugs[1].weight = 10.0f;
  pc_ap_insect_spawns(bugs, 2); // total 40 raised to 50
  CHECK(bugs[0].weight > 24.99f && bugs[0].weight < 25.01f && bugs[1].weight > 24.99f && bugs[1].weight < 25.01f);

  t_sd.critter_odds = AP_CRITTER_ODDS_VANILLA;
  pc_ap_init();
  bugs[0].weight = 30.0f;
  pc_ap_insect_spawns(bugs, 2);
  CHECK(bugs[0].weight == 30.0f);
}

// Fish passes through the facade: vanilla odds still lock; the island is left alone
static void test_fish_passes(void) {
  Private_c priv;
  memset(&common_data, 0, sizeof(common_data));
  memset(&t_sd, 0, sizeof(t_sd));
  t_item_count = 0;
  t_island = 0;
  common_data.now_private = &priv;
  t_sd.museumsanity = 1;
  t_sd.fish_checks = AP_MUSEUM_FIND;
  t_sd.fish_availability = AP_FISH_AVAIL_PROGRESSIVE;
  t_sd.critter_odds = AP_CRITTER_ODDS_VANILLA;
  pc_ap_init();
  CHECK(pc_ap_fish_passes_on() && !pc_ap_fish_pass_open(PC_AP_FISH_PASS_SEA));
  aSOG_gyoei_spawn_info_weight_f_c sea = { aGYO_TYPE_SEA_BASS, aSOG_SPAWN_AREA_SEA, 1.0f };
  pc_ap_fish_spawns(&sea, 1, 0);
  CHECK(sea.spawn_area == aSOG_SPAWN_AREA_NUM && sea.spawn_weight == 1.0f);
  sea.spawn_area = aSOG_SPAWN_AREA_SEA;
  t_island = 1;
  pc_ap_fish_spawns(&sea, 1, 0);
  CHECK(sea.spawn_area == aSOG_SPAWN_AREA_SEA);
  t_island = 0;
  t_items[t_item_count++] = PC_AP_ITEM_FISH_PASS_BASE + PC_AP_FISH_PASS_SEA;
  CHECK(pc_ap_fish_pass_open(PC_AP_FISH_PASS_SEA));
  pc_ap_fish_spawns(&sea, 1, 0);
  CHECK(sea.spawn_area == aSOG_SPAWN_AREA_SEA);

  // Dynamic odds: both unsent, but only the open sea bass gets the boost (x6 vs x1, total 2 kept, then x100
  // whole numbers: pc_ap_museumsanity_fish_round)
  t_sd.critter_odds = AP_CRITTER_ODDS_DYNAMIC;
  pc_ap_init();
  aSOG_gyoei_spawn_info_weight_f_c two[2] = {
    { aGYO_TYPE_SEA_BASS, aSOG_SPAWN_AREA_SEA, 1.0f }, { aGYO_TYPE_CARP, aSOG_SPAWN_AREA_POND, 1.0f } };
  pc_ap_fish_spawns(two, 2, 0);
  CHECK(two[0].spawn_weight == 171.0f);
  CHECK(two[1].spawn_weight == 29.0f && two[1].spawn_area == aSOG_SPAWN_AREA_NUM);
  // Island: no passes, both boosted alike
  aSOG_gyoei_spawn_info_weight_f_c isl[2] = {
    { aGYO_TYPE_SEA_BASS, aSOG_SPAWN_AREA_SEA, 1.0f }, { aGYO_TYPE_CARP, aSOG_SPAWN_AREA_POND, 1.0f } };
  t_island = 1;
  pc_ap_fish_spawns(isl, 2, 0);
  CHECK(isl[0].spawn_weight == 100.0f && isl[1].spawn_weight == 100.0f);
  t_island = 0;
  t_item_count = 0;
}

// Bug passes through the facade: vanilla odds still lock; the island is left alone; bee trees
static void test_bug_passes(void) {
  Private_c priv;
  memset(&common_data, 0, sizeof(common_data));
  memset(&t_sd, 0, sizeof(t_sd));
  t_item_count = 0;
  t_island = 0;
  common_data.now_private = &priv;
  t_sd.museumsanity = 1;
  t_sd.bug_checks = AP_MUSEUM_FIND;
  t_sd.bug_availability = AP_BUG_AVAIL_PROGRESSIVE;
  t_sd.critter_odds = AP_CRITTER_ODDS_VANILLA;
  pc_ap_init();
  CHECK(pc_ap_bug_passes_on() && !pc_ap_bug_pass_open(PC_AP_BUG_PASS_TREE) && !pc_ap_bee_trees_allowed());
  aSOI_insect_spawn_info_f_c bug = { aINS_INSECT_TYPE_ROBUST_CICADA, aSOI_SPAWN_AREA_ON_TREE, 1.0f };
  pc_ap_insect_spawns(&bug, 1);
  CHECK(bug.spawn_area == aSOI_SPAWN_AREA_NOTHING && bug.weight == 1.0f);
  bug.spawn_area = aSOI_SPAWN_AREA_ON_TREE;
  t_island = 1;
  pc_ap_insect_spawns(&bug, 1);
  CHECK(bug.spawn_area == aSOI_SPAWN_AREA_ON_TREE);
  t_island = 0;
  t_items[t_item_count++] = PC_AP_ITEM_BUG_PASS_BASE + PC_AP_BUG_PASS_TREE;
  CHECK(pc_ap_bug_pass_open(PC_AP_BUG_PASS_TREE) && pc_ap_bee_trees_allowed());
  pc_ap_insect_spawns(&bug, 1);
  CHECK(bug.spawn_area == aSOI_SPAWN_AREA_ON_TREE);
  // Bug checks off: everything open
  t_item_count = 0;
  t_sd.bug_checks = 0;
  pc_ap_init();
  CHECK(!pc_ap_bug_passes_on() && pc_ap_bee_trees_allowed());
  t_sd.museumsanity = 0;
}

// Island: closed in AP, open offline. One state per call: GCC 14 -O1 (ipa-modref) reused
// pc_ap_island_closed()'s result across a t_cs.state store inside one function.
static __attribute__((noinline)) int island_closed_in(int state) {
  t_cs.state = state;
  return pc_ap_island_closed();
}

static void test_island(void) {
  CHECK(!island_closed_in(AP_CSTATE_OFFLINE));
  CHECK(island_closed_in(AP_CSTATE_CONNECTED));
  CHECK(island_closed_in(AP_CSTATE_RECONNECTING));
  t_cs.state = 0;
}

// Shellsanity + Coconuts Wash Up through pc_ap_shell_item (mFI_GetShell) and the beach pickup
static void test_shell_item(void) {
  Private_c priv;
  mActor_name_t jan = PC_AP_BEACH_ITEM_START;
  memset(&common_data, 0, sizeof(common_data));
  memset(&priv, 0, sizeof(priv));
  memset(&t_sd, 0, sizeof(t_sd));
  memset(t_beach, 0, sizeof(t_beach));
  t_sent_n = 0; t_title_demo = 0;
  t_sd.valid = 1; t_sd.beach_per_month = 2; t_sd.shellsanity_item_chance = 8; t_sd.coconuts_wash_up = 1;
  pc_ap_init();
  common_data.time.rtc_time.month = 1; // January
  t_rand = 0.0f; // RANDOM(100) = 0: every roll hits

  // not in the game yet (no house): no beach items, coconuts still work (offline-capable QoL)
  CHECK(pc_ap_shell_item(ITM_SHELL0, FALSE) == ITM_FOOD_COCONUT);
  common_data.now_private = &priv;
  memset(priv.player_ID.player_name, 'A', sizeof(priv.player_ID.player_name));
  common_data.save.save.homes[0].ownerID = priv.player_ID;

  // in town: January's beach item first, up to the 2 checks left, counted over all beach acres
  CHECK(pc_ap_shell_item(ITM_SHELL0, FALSE) == jan);
  t_beach[0][10] = jan;
  CHECK(pc_ap_shell_item(ITM_SHELL0, FALSE) == jan);
  t_beach[4][200] = jan;
  CHECK(pc_ap_shell_item(ITM_SHELL0, FALSE) == ITM_FOOD_COCONUT); // cap reached: coconut roll next
  // island: never
  memset(t_beach, 0, sizeof(t_beach));
  CHECK(pc_ap_shell_item(ITM_SHELL0, TRUE) == ITM_SHELL0);
  // miss (RANDOM(100) = 50): the game's shell
  t_rand = 0.5f;
  CHECK(pc_ap_shell_item(ITM_SHELL0, FALSE) == ITM_SHELL0);

  // pickup: sends January 1, then 2, then nothing; always handled (tile cleared by the caller)
  CHECK(pc_ap_ground_pickup(jan) && t_sent_n == 1 && t_sent[0] == 0x50001);
  CHECK(pc_ap_ground_pickup(jan) && t_sent_n == 2 && t_sent[1] == 0x50002);
  CHECK(pc_ap_ground_pickup(jan) && t_sent_n == 2);
  CHECK(!pc_ap_ground_pickup(ITM_SHELL0));
  // month done: nothing washes up for it any more
  t_rand = 0.0f;
  CHECK(pc_ap_shell_item(ITM_SHELL0, FALSE) == ITM_FOOD_COCONUT);
  common_data.now_private = NULL;
}

// Treesanity through the facade: tree drops / drawing capped by the AP items lying in town, the
// pickup, Nook's sapling slots, the foreign fruit gate (bg_item, m_shop, mFI_GetOtherFruit hooks)
static void test_tree_items(void) {
  Private_c priv;
  mActor_name_t ap_apple = PC_AP_TREE_ITEM_START + 0;
  mActor_name_t item = EMPTY_NO;
  memset(&common_data, 0, sizeof(common_data));
  memset(&priv, 0, sizeof(priv));
  memset(&t_sd, 0, sizeof(t_sd));
  t_sent_n = 0; t_title_demo = 0; t_item_count = 0;
  t_sd.valid = 1; t_sd.tree_per_fruit = 3;
  pc_ap_init();
  common_data.save.save.fruit = ITM_FOOD_APPLE; // apple town
  t_rand = 0.0f;

  // not in the game yet: vanilla trees
  CHECK(pc_ap_tree_drop(TREE_APPLE_FRUIT, &item) == 0);
  CHECK(pc_ap_tree_draw_fg(TREE_APPLE_FRUIT) == TREE_APPLE_FRUIT);
  common_data.now_private = &priv;
  memset(priv.player_ID.player_name, 'A', sizeof(priv.player_ID.player_name));
  common_data.save.save.homes[0].ownerID = priv.player_ID;

  // 3 checks left, none on the ground: all three spots are AP items, the tree is drawn bare
  CHECK(pc_ap_tree_drop(TREE_APPLE_FRUIT, &item) == 3 && item == ap_apple);
  CHECK(pc_ap_tree_draw_fg(TREE_APPLE_FRUIT) == TREE_APPLE_NOFRUIT_2);
  CHECK(pc_ap_tree_draw_item(TREE_APPLE_FRUIT, 2) == ap_apple);
  CHECK(pc_ap_tree_drop(TREE_APPLE_NOFRUIT_0, &item) == 0); // not bearing
  CHECK(pc_ap_tree_draw_fg(TREE) == TREE);
  CHECK(pc_ap_tree_draw_item(TREE, 0) == EMPTY_NO);
  // two lying in town (counted once per frame): 1 AP item + 2 apples (mixed)
  common_data.save.save.fg[0][0].items[3][4] = ap_apple;
  common_data.save.save.fg[5][4].items[15][15] = ap_apple;
  CHECK(pc_ap_tree_drop(TREE_APPLE_FRUIT, &item) == 3); // same frame: cached
  g_ap.frame++;
  CHECK(pc_ap_tree_drop(TREE_APPLE_FRUIT, &item) == 1);
  CHECK(pc_ap_tree_draw_item(TREE_APPLE_FRUIT, 0) == ap_apple);
  CHECK(pc_ap_tree_draw_item(TREE_APPLE_FRUIT, 1) == ITM_FOOD_APPLE);
  CHECK(pc_ap_tree_draw_item(TREE_APPLE_FRUIT, 2) == ITM_FOOD_APPLE);
  // other fruit unaffected (a planted pear tree bears AP items too)
  CHECK(pc_ap_tree_drop(TREE_PEAR_FRUIT, &item) == 3 && item == PC_AP_TREE_ITEM_START + 2);
  // a third on the ground: plain apple trees again
  common_data.save.save.fg[2][1].items[0][0] = ap_apple;
  g_ap.frame++;
  CHECK(pc_ap_tree_drop(TREE_APPLE_FRUIT, &item) == 0);
  CHECK(pc_ap_tree_draw_fg(TREE_APPLE_FRUIT) == TREE_APPLE_FRUIT);
  CHECK(pc_ap_tree_draw_item(TREE_APPLE_FRUIT, 0) == EMPTY_NO);

  // pickup: next unsent apple check; ground items share the name / pickup path with beach items
  CHECK(pc_ap_ground_item(ap_apple) && pc_ap_ground_item(PC_AP_BEACH_ITEM_START) && !pc_ap_ground_item(ITM_FOOD_APPLE));
  CHECK(pc_ap_ground_pickup(ap_apple) && t_sent_n == 1 && t_sent[0] == 0x60001);
  CHECK(!pc_ap_ground_pickup(ITM_FOOD_APPLE));

  // Nook: the town's apple still has checks, so the first plain slot sells it, the next stays a sapling
  CHECK(pc_ap_shop_sapling(0) == ITM_FOOD_APPLE);
  CHECK(pc_ap_shop_sapling(1) == ITM_SAPLING);

  // foreign fruit: none received = the town's; a received peach after that; fixed fruit gated the same way
  mActor_name_t fruit = EMPTY_NO;
  CHECK(pc_ap_other_fruit(&fruit) && fruit == ITM_FOOD_APPLE);
  CHECK(!pc_ap_fruit_allowed(ITM_FOOD_PEACH) && pc_ap_fruit_allowed(ITM_FOOD_APPLE));
  CHECK(pc_ap_fruit_allowed(ITM_FOOD_COCONUT) && pc_ap_fruit_allowed(ITM_SHELL0));
  CHECK(pc_ap_gate_fruit(ITM_FOOD_PEACH) == ITM_FOOD_APPLE);
  t_items[t_item_count++] = ITM_FOOD_PEACH;
  CHECK(pc_ap_other_fruit(&fruit) && fruit == ITM_FOOD_PEACH);
  CHECK(pc_ap_fruit_allowed(ITM_FOOD_PEACH));
  CHECK(pc_ap_gate_fruit(ITM_FOOD_PEACH) == ITM_FOOD_PEACH);
  CHECK(pc_ap_gate_fruit(ITM_FOOD_CHERRY) == ITM_FOOD_PEACH);

  // Treesanity off: vanilla trees and sources, but Nook still sells owned fruit 33% per slot
  memset(&t_sd, 0, sizeof(t_sd));
  t_sd.valid = 1;
  pc_ap_init();
  memset(&common_data.save.save.fg, 0, sizeof(common_data.save.save.fg));
  CHECK(pc_ap_tree_drop(TREE_APPLE_FRUIT, &item) == 0);
  CHECK(!pc_ap_other_fruit(&fruit));
  CHECK(pc_ap_fruit_allowed(ITM_FOOD_CHERRY));
  CHECK(pc_ap_gate_fruit(ITM_FOOD_CHERRY) == ITM_FOOD_CHERRY);
  CHECK(pc_ap_shop_sapling(1) == ITM_FOOD_APPLE); // RANDOM(100) = 0 hits, pick 0 = apple
  t_rand = 0.5f;
  CHECK(pc_ap_shop_sapling(0) == ITM_SAPLING);
  t_item_count = 0;
  common_data.now_private = NULL;
}

// pc_ap_clock_*: the real clock, or the frozen hour + time played (wrapping into a new day)
static void test_clock(void) {
  static GAME_PLAY play;
  Private_c priv;
  memset(&play, 0, sizeof(play));
  memset(&common_data, 0, sizeof(common_data));
  memset(&priv, 0, sizeof(priv));
  memset(&t_sd, 0, sizeof(t_sd));
  t_demo = 0; t_title_demo = 0; t_first_job = 0;
  pc_ap_init();
  common_data.now_private = &priv;
  memset(priv.player_ID.player_name, 'A', sizeof(priv.player_ID.player_name));
  common_data.save.save.homes[0].ownerID = priv.player_ID;
  lbRTC_time_c* t = Common_GetPointer(time.rtc_time);
  t->day = 12; t->hour = 21; t->min = 37; t->sec = 5;

  // Not frozen: the real time
  CHECK(pc_ap_clock_day_seconds() == 21 * 3600 + 37 * 60 + 5);
  CHECK(pc_ap_clock_minute() == 37 && pc_ap_clock_day() == 12);
  pc_ap_tick(&play);
  CHECK(pc_ap_clock_minute() == 37); // play time doesn't matter

  // Frozen (21:00:16 in game): 21:00 + time played
  t_sd.valid = 1;
  t_sd.timesanity = 1;
  pc_ap_init();
  t->min = 0; t->sec = 16;
  g_ap.play_frames = 0;
  CHECK(pc_ap_clock_day_seconds() == 21 * 3600 && pc_ap_clock_minute() == 0 && pc_ap_clock_day() == 12);
  for(int i = 0; i < 60 * 60 * 3 + 60; i++) pc_ap_tick(&play); // 3 min 1 s of play
  CHECK(pc_ap_clock_day_seconds() == 21 * 3600 + 181 && pc_ap_clock_minute() == 3);
  g_ap.play_frames = 60u * (3 * 3600 - 1); // 23:59:59
  CHECK(pc_ap_clock_day_seconds() == 24 * 3600 - 1 && pc_ap_clock_day() == 12);
  g_ap.play_frames = 60u * 3 * 3600; // midnight: a new day for the train
  CHECK(pc_ap_clock_day_seconds() == 0 && pc_ap_clock_day() == 13);
  memset(&t_sd, 0, sizeof(t_sd));
  pc_ap_init();

  // Runtime: real ms from the first play frame, not reset by later ones
  g_ap.session_started = 0;
  CHECK(pc_ap_session_seconds() == -1);
  t_ticks = 5000;
  pc_ap_tick(&play);
  t_ticks = 65999;
  pc_ap_tick(&play);
  CHECK(pc_ap_session_seconds() == 60);
}

// River Bridge (pc_ap_bridge_mode, the m_event.c Tortimer roll): 0 vanilla, 1 waiting for the item, 2 daily offer
static void test_bridge_mode(void) {
  memset(&t_sd, 0, sizeof(t_sd));
  t_item_count = 0;
  CHECK(pc_ap_bridge_mode() == 0); // option off / older seed / offline
  t_items[t_item_count++] = PC_AP_ITEM_RIVER_BRIDGE;
  CHECK(pc_ap_bridge_mode() == 0); // the item alone does nothing with the option off
  t_item_count = 0;
  t_sd.river_bridge = 1;
  t_items[t_item_count++] = PC_AP_ITEM_PROGRESSIVE_FAVOR_POOL;
  CHECK(pc_ap_bridge_mode() == 1); // another item doesn't count
  t_items[t_item_count++] = PC_AP_ITEM_RIVER_BRIDGE;
  CHECK(pc_ap_bridge_mode() == 2);
  t_item_count = 0;
  memset(&t_sd, 0, sizeof(t_sd));
}

int main(void) {
  test_clock();
  test_bridge_mode();
  test_houses_received();
  test_house_stage();
  test_loans_paid();
  test_save_wrappers();
  test_loan_letter();
  test_favors();
  test_tick();
  test_museum();
  test_museum_no_goal();
  test_catalog();
  test_catalog_sync();
  test_catalog_pick();
  test_catalog_sources();
  test_catalog_allowed();
  test_catalog_entry_count();
  test_goal_froggy();
  test_goal_catalog();
  test_set_goals();
  test_fossil_dig();
  test_critter_odds();
  test_fish_passes();
  test_bug_passes();
  test_island();
  test_shell_item();
  test_tree_items();
  test_init();
  test_sidecar();
  test_sidecar_version();
  test_compat_sidecars();
  test_time_request();
  test_time_gate();
  test_time_reload();
  test_save_reload();
  test_time_set_date();
  TEST_DONE();
}
