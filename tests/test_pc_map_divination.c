// pc/src/pc_map_divination.c: wrapping the "Walking:" names, and no extra bubble with the setting off.
#include "test.h"
#include "../../pc/src/pc_map_divination.c"

// stubs: the game side
common_data_t common_data;
PCSettings g_pc_settings;
GAME* gamePT;
u8 kan_win_waku5_tex[0x1000];
int mFont_GetStringWidth(u8* str, int len, int cut) { return len * 10; }
f32 mFont_SetLineStrings(GAME* game, u8* str, int len, f32 x, f32 y, int r, int g, int b, int a, int flag_revert,
                         int flag_cut, f32 scale_x, f32 scale_y, int mode) { return 0.0f; }
int mNpc_CheckFreeAnimalInfo(Animal_c* animal) { return TRUE; }
mNPS_schedule_c* mNPS_get_schedule_area(AnmPersonalID_c* anm_id) { return NULL; }
mActor_name_t mFI_GetFieldId(void) { return 0; }
ACTOR* Actor_info_fgName_search(Actor_info* actor_info, mActor_name_t fgName, int part) { return NULL; }
unsigned int pc_gbi_pack_runtime_ptr(uintptr_t addr, int is_ptr, const char* expr, const char* file, int line) { return 0; }

static void test_wrap(void) {
  PcMapDivRow rows[4];
  int w3[3] = { 20, 20, 20 };
  int wide[2] = { 120, 20 };
  int n;

  // header 30, comma 5, row 100: "H a, b," = 30 + 25 + 25 = 80, "c" would make 100: fits exactly
  n = pc_map_div_wrap(30, w3, 3, 5, 100, 10, rows, 4);
  CHECK(n == 1 && rows[0].first == 0 && rows[0].count == 3);
  // row 90: c (20, last: no comma) doesn't fit after 80 -> row 1 (after the indent)
  n = pc_map_div_wrap(30, w3, 3, 5, 90, 10, rows, 4);
  CHECK(n == 2 && rows[0].count == 2 && rows[1].first == 2 && rows[1].count == 1);
  // header 20, row 50: one name per row (20 + 25 fits; later rows start at the indent: 10 + 25 = 35, + 25 > 50)
  n = pc_map_div_wrap(20, w3, 3, 5, 50, 10, rows, 4);
  CHECK(n == 3 && rows[0].count == 1 && rows[1].count == 1 && rows[2].count == 1);
  // header 50, row 60: the first name doesn't fit after it, so the header is alone on row 0; row 1 = 10 + 25 + 25
  n = pc_map_div_wrap(50, w3, 3, 5, 60, 10, rows, 4);
  CHECK(n == 3 && rows[0].count == 0 && rows[1].first == 0 && rows[1].count == 2 && rows[2].count == 1);
  // a name wider than a row: a row of its own, the next one after it
  n = pc_map_div_wrap(30, wide, 2, 5, 100, 10, rows, 4);
  CHECK(n == 3 && rows[0].count == 0 && rows[1].count == 1 && rows[2].first == 1 && rows[2].count == 1);
  // row limit: names past it are dropped
  n = pc_map_div_wrap(20, w3, 3, 5, 50, 10, rows, 2);
  CHECK(n == 2 && rows[0].count == 1 && rows[1].count == 1);
  // nobody
  n = pc_map_div_wrap(30, w3, 0, 5, 100, 10, rows, 4);
  CHECK(n == 1 && rows[0].count == 0);
}

static void test_off(void) {
  mMP_Ovl_c ovl;
  mMP_LabelInfo_c label_info;

  memset(&ovl, 0, sizeof(ovl));
  memset(&label_info, 0, sizeof(label_info));
  // a fossil lying on the ground isn't a dig spot: vanilla bubble
  Save_Get(fg[0][0]).items[3][4] = ITM_FOSSIL;
  g_pc_settings.map_divination = 1;
  CHECK(pc_map_div_bubble(&ovl, &label_info, NULL) == NULL);
  // buried (deposit bit) in acre A-1: a bubble with the setting on, the vanilla one with it off
  Save_Get(deposit[0][3]) |= 1 << 4;
  CHECK(pc_map_div_bubble(&ovl, &label_info, NULL) != NULL);
  g_pc_settings.map_divination = 0;
  CHECK(pc_map_div_bubble(&ovl, &label_info, NULL) == NULL);
  // a buried gyroid counts too
  Save_Get(fg[0][0]).items[3][4] = HANIWA_START;
  g_pc_settings.map_divination = 1;
  CHECK(pc_map_div_bubble(&ovl, &label_info, NULL) != NULL);
  // nothing to show: vanilla
  Save_Get(fg[0][0]).items[3][4] = EMPTY_NO;
  g_pc_settings.map_divination = 1;
  CHECK(pc_map_div_bubble(&ovl, &label_info, NULL) == NULL);
}

int main(void) {
  test_wrap();
  test_off();
  TEST_DONE();
}
