// src/game/m_quest.c mQst_CheckLimitOver: a quest isn't expired at the very moment it was
// accepted (timesanity's frozen clock), but still expires past its limit or when the clock
// goes back before its start. Only mQst_CheckLimitOver and the real date math run; everything
// else m_quest.c / lb_rtc.c reference is an asm label below (never called). If m_quest.c gains
// a dependency, add its name to T_STUBS.
#include "test.h"
#include "../../src/game/m_quest.c"
#include "../../src/lb_rtc.c"
common_data_t common_data;
const lbRTC_time_c mTM_rtcTime_clear_code = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFFFF };
int pc_ap_time_start(lbRTC_time_c* start) { return 0; }
void pc_ap_catalog_source(int source) {}

// asm labels: no clash with the C prototypes, and the linker is satisfied
#define T_STUB(name) ".globl _" #name "\n_" #name ": int3\n"
asm(".text\n"
  T_STUB(OSCalendarTimeToTicks)
  T_STUB(OSGetTime)
  T_STUB(OSTicksToCalendarTime)
  T_STUB(__OSBusClock)
  T_STUB(fqrand)
  T_STUB(gfxprint_color)
  T_STUB(gfxprint_locate8x8)
  T_STUB(gfxprint_printf)
  T_STUB(mEv_CheckFirstJob)
  T_STUB(mEv_EventON)
  T_STUB(mFI_GetItemNumOnBlockInField)
  T_STUB(mFI_GetOtherFruit)
  T_STUB(mFI_Wpos2BlockNum)
  T_STUB(mHS_get_arrange_idx)
  T_STUB(mHandbill_Load_HandbillFromRom2)
  T_STUB(mHandbill_Set_free_str)
  T_STUB(mIN_copy_name_str)
  T_STUB(mIN_get_item_article)
  T_STUB(mMl_chk_mail_free_space)
  T_STUB(mMl_clear_mail)
  T_STUB(mMl_copy_mail)
  T_STUB(mMl_set_mail_name_npcinfo)
  T_STUB(mMsg_Get_base_window_p)
  T_STUB(mMsg_Set_free_str_art)
  T_STUB(mMsg_Set_item_str_art)
  T_STUB(mNpc_CheckCmpAnimalPersonalID)
  T_STUB(mNpc_CheckNormalMail_length)
  T_STUB(mNpc_ClearAnimalPersonalID)
  T_STUB(mNpc_CopyAnimalPersonalID)
  T_STUB(mNpc_GetActorWorldName)
  T_STUB(mNpc_GetNpcFurniture)
  T_STUB(mNpc_GetNpcWorldNameAnm)
  T_STUB(mNpc_SearchAnimalPersonalID)
  T_STUB(mNpc_SearchAnimalinfo)
  T_STUB(mPr_CheckCmpPersonalID)
  T_STUB(mPr_ClearPersonalID)
  T_STUB(mPr_CopyPersonalID)
  T_STUB(mPr_GetPrivateIdx)
  T_STUB(mPr_NullCheckPersonalID)
  T_STUB(mSP_SelectRandomItem_New)
  T_STUB(mTM_ymd_2_time)
  T_STUB(mem_copy)
  T_STUB(pc_ap_favor_done)
);

static lbRTC_time_c t_date(int month, int day, int hour, int sec) {
  lbRTC_time_c t;
  memset(&t, 0, sizeof(t));
  t.year = 2026; t.month = month; t.day = day; t.hour = hour; t.sec = sec;
  t.weekday = lbRTC_Week(t.year, t.month, t.day);
  return t;
}

// Accepted at `now` like aQMgr_actor_set_quest_data: limit = now + day_limit
static mQst_base_c t_contest(int kind, int progress, int day_limit) {
  mQst_base_c q;
  memset(&q, 0, sizeof(q));
  q.quest_type = mQst_QUEST_TYPE_CONTEST;
  q.quest_kind = kind;
  q.progress = progress;
  q.time_limit_enabled = TRUE;
  q.time_limit = Common_Get(time.rtc_time);
  lbRTC_Add_DD(&q.time_limit, day_limit);
  return q;
}

int main(void) {
  lbRTC_time_c* now = Common_GetPointer(time.rtc_time);
  mQst_base_c flower, letter;

  *now = t_date(7, 2, 8, 16);
  flower = t_contest(mQst_CONTEST_KIND_FLOWER, 1, 3);
  letter = t_contest(mQst_CONTEST_KIND_LETTER, 2, 2);
  CHECK(mQst_CheckLimitOver(&flower) == FALSE); // frozen clock, same moment: was TRUE
  CHECK(mQst_CheckLimitOver(&letter) == FALSE);

  *now = t_date(7, 3, 8, 16); // a day later
  CHECK(mQst_CheckLimitOver(&flower) == FALSE);
  CHECK(mQst_CheckLimitOver(&letter) == FALSE);

  *now = t_date(7, 4, 8, 16); // letter's limit reached
  CHECK(mQst_CheckLimitOver(&letter) == TRUE);
  CHECK(mQst_CheckLimitOver(&flower) == FALSE);
  *now = t_date(7, 5, 8, 16);
  CHECK(mQst_CheckLimitOver(&flower) == TRUE);

  *now = t_date(7, 1, 8, 16); // clock went back before the start
  CHECK(mQst_CheckLimitOver(&flower) == TRUE);
  *now = t_date(7, 2, 8, 15); // one second before
  CHECK(mQst_CheckLimitOver(&flower) == TRUE);
  TEST_DONE();
}
