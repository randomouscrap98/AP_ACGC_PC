// pc/src/pc_ap_timesanity.c: config, frozen start date, owned months/slots, date change
// request, one-day rule on the save, turnip stash, stepping.
#include "test.h"
#include "../../pc/src/pc_ap_timesanity.c"
// Real date math (Sub_DD, Week, IsOverTime, IsEqualDate...). The module never touches the clock.
#include "../../src/lb_rtc.c"
common_data_t common_data;
const lbRTC_time_c mTM_rtcTime_clear_code = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFFFF };
OSTime OSGetTime(void) { return 0; }
OSTime OSCalendarTimeToTicks(OSCalendarTime* td) { return 0; }
void OSTicksToCalendarTime(OSTime ticks, OSCalendarTime* td) { memset(td, 0, sizeof(*td)); }
void mTM_ymd_2_time(lbRTC_time_c* time, lbRTC_ymd_c* ymd) {
  memset(time, 0, sizeof(*time));
  time->year = ymd->year; time->month = ymd->month; time->day = ymd->day;
}
int pc_ap_time_start(lbRTC_time_c* start) { return 0; } // lb_rtc.c's hook (facade)
static int t_carp_cleared;
void mAGrw_ClearAllCarp(mFM_fg_c* fg_block) { t_carp_cleared++; }

// stub: the DLL item list
static int64_t t_items[32];
static int t_item_count;
int ap_item_count(int64_t id) {
  int n = 0;
  for (int i = 0; i < t_item_count; i++) if (t_items[i] == id) n++;
  return n;
}

static lbRTC_time_c t_date(int year, int month, int day, int hour) {
  lbRTC_time_c t;
  memset(&t, 0, sizeof(t));
  t.year = year; t.month = month; t.day = day; t.hour = hour;
  return t;
}

static int t_same(const lbRTC_time_c* a, const lbRTC_time_c* b) {
  return a->year == b->year && a->month == b->month && a->day == b->day && a->hour == b->hour &&
         a->min == b->min && a->sec == b->sec;
}

static void make(pc_ap_timesanity* t, int frozen, int normalized) {
  static ap_slotdata sd;
  memset(&sd, 0, sizeof(sd));
  sd.valid = 1;
  sd.timesanity = frozen;
  sd.normalized_time_travel = normalized;
  pc_ap_timesanity_init(t, &sd);
}

static void test_init(void) {
  static ap_slotdata sd;
  pc_ap_timesanity t;
  memset(&t, 0x55, sizeof(t)); // init must not leave garbage
  memset(&sd, 0, sizeof(sd));
  sd.timesanity = 1;
  pc_ap_timesanity_init(&t, &sd);
  CHECK(!t.frozen); // no slot_data yet
  CHECK(!t.spoil_pending);
  sd.valid = 1;
  sd.normalized_time_travel = 1;
  pc_ap_timesanity_init(&t, &sd);
  CHECK(t.frozen && t.normalized);
  sd.timesanity = 0;
  pc_ap_timesanity_init(&t, &sd);
  CHECK(!t.frozen);
}

static void test_start(void) {
  static ap_slotdata sd;
  pc_ap_timesanity t;
  lbRTC_time_c out;
  memset(&out, 0xAA, sizeof(out));
  memset(&sd, 0, sizeof(sd));
  sd.valid = 1;
  sd.starting_month = 8; // September
  sd.starting_time = 3;  // Night
  sd.start_year = 2026;
  pc_ap_timesanity_init(&t, &sd);
  CHECK(pc_ap_timesanity_start(&t, &out) == 0); // timesanity off
  CHECK(out.year == 0xAAAA);
  sd.timesanity = 1;
  pc_ap_timesanity_init(&t, &sd);
  CHECK(pc_ap_timesanity_start(&t, &out) == 1);
  CHECK(out.year == 2026 && out.month == 9 && out.day == 1 && out.hour == 21 && out.min == 0 && out.sec == PC_AP_TIME_SEC);
  sd.starting_month = 0;
  sd.starting_time = 0;
  pc_ap_timesanity_init(&t, &sd);
  pc_ap_timesanity_start(&t, &out);
  CHECK(out.month == 1 && out.hour == 4);
}

static void test_slots(void) {
  CHECK(pc_ap_timesanity_slot_first_hour(0) == 4 && pc_ap_timesanity_slot_first_hour(1) == 9);
  CHECK(pc_ap_timesanity_slot_first_hour(2) == 16 && pc_ap_timesanity_slot_first_hour(3) == 21);
  CHECK(pc_ap_timesanity_slot_first_hour(-1) == 4 && pc_ap_timesanity_slot_first_hour(4) == 4);
  // every hour against the slot table: Morning 4-8, Day 9-15, Evening 16-20, Night 21-3
  static const int want[24] = { 3, 3, 3, 3, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3 };
  for (int h = 0; h < 24; h++) CHECK(pc_ap_timesanity_slot_of_hour(h) == want[h]);
}

static void test_owned(void) {
  pc_ap_timesanity t;
  make(&t, 1, 0);
  t_item_count = 0;
  CHECK(pc_ap_timesanity_owned_months(&t) == 0);
  CHECK(pc_ap_timesanity_owned_slots(&t) == 0);
  int64_t items[] = {
    0x10000, // a house, ignored
    PC_AP_ITEM_MONTH_BASE + 0, PC_AP_ITEM_MONTH_BASE + 11, PC_AP_ITEM_MONTH_BASE + 11,
    PC_AP_ITEM_SLOT_BASE + 3,
  };
  memcpy(t_items, items, sizeof(items));
  t_item_count = sizeof(items) / sizeof(items[0]);
  CHECK(pc_ap_timesanity_owned_months(&t) == ((1 << 0) | (1 << 11)));
  CHECK(pc_ap_timesanity_owned_slots(&t) == (1 << 3));
}

static void test_day_before(void) {
  lbRTC_time_c t = t_date(2024, 3, 1, 15), out;
  t.min = 30; t.sec = 12;
  pc_ap_timesanity_day_before(&out, &t);
  CHECK(out.year == 2024 && out.month == 2 && out.day == 29 && out.weekday == 4); // leap day, Thu
  CHECK(out.hour == 0 && out.min == 0 && out.sec == 0);
  t = t_date(2026, 1, 1, 9);
  pc_ap_timesanity_day_before(&out, &t);
  CHECK(out.year == 2025 && out.month == 12 && out.day == 31 && out.weekday == 3); // Wed
}

static void test_turnips(void) {
  lbRTC_time_c sun = t_date(2026, 10, 4, 10), mon = t_date(2026, 10, 5, 10);
  lbRTC_time_c sat = t_date(2026, 10, 10, 10), next_mon = t_date(2026, 10, 12, 10);
  // the Monday case the clamp alone gets wrong: bought Sunday, same week's Monday keeps them
  CHECK(!pc_ap_timesanity_turnips_spoil(&sun, &mon));
  CHECK(!pc_ap_timesanity_turnips_spoil(&mon, &sat));
  CHECK(pc_ap_timesanity_turnips_spoil(&sat, &next_mon));                   // crossed Sunday 6am
  CHECK(pc_ap_timesanity_turnips_spoil(&mon, &sun));                        // any earlier date
  lbRTC_time_c sun_early = t_date(2026, 10, 4, 4), sun_late = t_date(2026, 10, 4, 7);
  CHECK(pc_ap_timesanity_turnips_spoil(&sun_early, &sun_late));             // Sunday 6am inside
  sun_late.hour = 5;
  CHECK(!pc_ap_timesanity_turnips_spoil(&sun_early, &sun_late));
  lbRTC_time_c wed = t_date(2026, 10, 7, 10), fri2 = t_date(2026, 10, 23, 10);
  CHECK(pc_ap_timesanity_turnips_spoil(&wed, &fri2));                       // weeks later, mid-week
  // across a month end, and a day order that lbRTC_IsEqualDate's packing gets wrong
  lbRTC_time_c fri = t_date(2026, 10, 30, 10), mon_nov = t_date(2026, 11, 2, 10);
  CHECK(pc_ap_timesanity_turnips_spoil(&fri, &mon_nov));
  lbRTC_time_c feb27 = t_date(2026, 2, 27, 10), feb28 = t_date(2026, 2, 28, 22);
  CHECK(!pc_ap_timesanity_turnips_spoil(&feb27, &feb28));
  lbRTC_time_c mar2 = t_date(2026, 3, 2, 10), mar7 = t_date(2026, 3, 7, 10), feb20 = t_date(2026, 2, 20, 10);
  CHECK(!pc_ap_timesanity_turnips_spoil(&mar2, &mar7));
  CHECK(pc_ap_timesanity_turnips_spoil(&mar2, &feb20));                     // backward, smaller month
}

static void t_own(int months, int slots) {
  t_item_count = 0;
  for (int m = 0; m < PC_AP_MONTH_NUM; m++) if (months & (1 << m)) t_items[t_item_count++] = PC_AP_ITEM_MONTH_BASE + m;
  for (int s = 0; s < PC_AP_SLOT_NUM; s++) if (slots & (1 << s)) t_items[t_item_count++] = PC_AP_ITEM_SLOT_BASE + s;
}

// The one-day rule on a save (Save_Get = common_data's save, passed in as save)
static void test_normalize(void) {
  pc_ap_timesanity t;
  Save_t* save = Common_GetPointer(save.save);
  lbRTC_time_c sunday = t_date(2026, 10, 4, 10);
  lbRTC_time_c want = t_date(2026, 10, 5, 10); // Monday: same week, turnips keep
  lbRTC_time_c before = t_date(2026, 10, 4, 0);
  lbRTC_time_c old_date = t_date(2026, 9, 20, 15), future = t_date(2026, 12, 1, 9);
  int spoil;

  memset(&common_data, 0, sizeof(common_data));

  // off: save untouched, nothing stashed
  make(&t, 0, 0);
  Save_Set(all_grow_renew_time, old_date);
  CHECK(pc_ap_timesanity_normalize(&t, save, &sunday, &want) == 0);
  CHECK(t_same(Save_GetPointer(all_grow_renew_time), &old_date));
  CHECK(!pc_ap_timesanity_take_turnip_spoil(&t, &spoil));

  // on
  make(&t, 0, 1); // works with timesanity off
  Save_Set(last_grow_time, mTM_rtcTime_clear_code);         // never set: stays cleared
  for (int i = 0; i < PLAYER_NUM; i++) Save_Get(homes[i]).goki.time = old_date;
  Save_Get(island).cottage.goki.time.year = 0;               // no cottage: stays 0
  Save_Get(good_field).renew_time = old_date;
  Save_Get(post_office).delivery_time = future;              // backward-style future time: pulled in
  Save_Get(fishRecord[0]).time = future;
  Save_Get(fishRecord[1]).time = old_date;                   // past: kept
  Save_Get(fishRecord[2]).time = mTM_rtcTime_clear_code;     // empty: kept
  Save_Get(private_data[0]).radiocard.last_date.year = 2026;
  Save_Get(private_data[0]).radiocard.last_date.month = 11;
  Save_Get(private_data[0]).radiocard.last_date.day = 2;     // future (a day order IsEqualDate gets wrong)
  Save_Get(private_data[1]).radiocard.last_date.year = 2026;
  Save_Get(private_data[1]).radiocard.last_date.month = 9;
  Save_Get(private_data[1]).radiocard.last_date.day = 30;    // past: kept
  Save_Get(bridge).pending = 1;
  Save_Get(bridge).exists = 0;
  Save_Get(event_save_common).last_date = (26 << 24) | (12 << 16) | (24 << 8) | 9; // future
  CHECK(pc_ap_timesanity_normalize(&t, save, &sunday, &want) == 1);

  lbRTC_time_c grow_before = t_date(2026, 10, 4, 9); // a day and a second before (growth counts 6 AMs)
  grow_before.min = 59;
  grow_before.sec = 59;
  CHECK(t_same(Save_GetPointer(all_grow_renew_time), &grow_before));
  CHECK(Save_Get(all_grow_renew_time).weekday == 0); // Sunday, recomputed
  CHECK(pc_ap_timesanity_cleared(Save_GetPointer(last_grow_time)));
  for (int i = 0; i < PLAYER_NUM; i++) CHECK(t_same(&Save_Get(homes[i]).goki.time, &before));
  CHECK(Save_Get(island).cottage.goki.time.year == 0);
  CHECK(t_same(&Save_Get(good_field).renew_time, &before));
  CHECK(t_same(&Save_Get(post_office).delivery_time, &before));
  CHECK(t_same(&Save_Get(fishRecord[0]).time, &before));
  CHECK(t_same(&Save_Get(fishRecord[1]).time, &old_date));
  CHECK(pc_ap_timesanity_cleared(&Save_Get(fishRecord[2]).time));
  CHECK(Save_Get(private_data[0]).radiocard.last_date.month == 10 && Save_Get(private_data[0]).radiocard.last_date.day == 4);
  CHECK(Save_Get(private_data[1]).radiocard.last_date.month == 9 && Save_Get(private_data[1]).radiocard.last_date.day == 30);
  CHECK(Save_Get(bridge).build_date.month == 10 && Save_Get(bridge).build_date.day == 4);
  CHECK(Save_Get(event_save_common).last_date == ((26 << 24) | (10 << 16) | (4 << 8)));
  CHECK(pc_ap_timesanity_take_turnip_spoil(&t, &spoil) && spoil == 0);
  CHECK(!pc_ap_timesanity_take_turnip_spoil(&t, &spoil)); // once

  // forward jump: past event mail date kept (so passed birthdays still mail), bridge not
  // pending left alone, turnips spoil
  lbRTC_time_c sat = t_date(2026, 10, 10, 10), later = t_date(2026, 11, 20, 9);
  Save_Get(event_save_common).last_date = (26 << 24) | (10 << 16) | (1 << 8);
  Save_Get(bridge).pending = 0;
  Save_Get(bridge).build_date.day = 1;
  pc_ap_timesanity_normalize(&t, save, &sat, &later);
  CHECK(Save_Get(event_save_common).last_date == ((26 << 24) | (10 << 16) | (1 << 8)));
  CHECK(Save_Get(bridge).build_date.day == 1);
  CHECK(Save_Get(all_grow_renew_time).month == 11 && Save_Get(all_grow_renew_time).day == 19);
  CHECK(pc_ap_timesanity_take_turnip_spoil(&t, &spoil) && spoil == 1);
  CHECK(t_carp_cleared == 0);
}

// Windsocks (May 1-5): taken down when a jump leaves those days, from either side
static void test_windsocks(void) {
  pc_ap_timesanity t;
  Save_t* save = Common_GetPointer(save.save);
  lbRTC_time_c may3 = t_date(2026, 5, 3, 10), may5 = t_date(2026, 5, 5, 23);
  lbRTC_time_c may6 = t_date(2026, 5, 6, 10), jul = t_date(2026, 7, 10, 10), apr = t_date(2026, 4, 20, 10);

  CHECK(pc_ap_timesanity_windsocks_end(&may3, &jul));
  CHECK(pc_ap_timesanity_windsocks_end(&may3, &apr));
  CHECK(pc_ap_timesanity_windsocks_end(&may5, &may6));
  CHECK(!pc_ap_timesanity_windsocks_end(&may3, &may5)); // still up
  CHECK(!pc_ap_timesanity_windsocks_end(&apr, &may3));  // the game puts them up
  CHECK(!pc_ap_timesanity_windsocks_end(&may6, &jul));

  memset(&common_data, 0, sizeof(common_data));
  t_carp_cleared = 0;
  make(&t, 0, 0); // off: the game's own rule sees the real dates
  pc_ap_timesanity_normalize(&t, save, &may3, &jul);
  CHECK(t_carp_cleared == 0);
  make(&t, 0, 1);
  pc_ap_timesanity_normalize(&t, save, &may3, &jul);
  CHECK(t_carp_cleared == 1);
  pc_ap_timesanity_normalize(&t, save, &may3, &may5);
  CHECK(t_carp_cleared == 1);
}

// Growth stages the game runs (mAGrw_RenewalFgItem_ovl + mAGrw_get_pastDays): one per 6 AM from the
// first 6 AM after last up to now
static int t_grow_stages(const lbRTC_time_c* last, const lbRTC_time_c* now) {
  lbRTC_time_c grow = *last;
  int n = 0;

  grow.min = grow.sec = 0;
  if (grow.hour >= 6) lbRTC_Add_DD(&grow, 1);
  grow.hour = 6;
  while (lbRTC_IsOverTime(now, &grow) != lbRTC_OVER) { // grow < now
    n++;
    lbRTC_Add_DD(&grow, 1);
  }
  return n;
}

// A date jump grows trees one stage at any new hour (midnight the day before gave 2 after 6 AM)
static void test_normalize_one_growth(void) {
  pc_ap_timesanity t;
  Save_t* save = Common_GetPointer(save.save);
  lbRTC_time_c old_time = t_date(2026, 10, 4, 15);
  lbRTC_time_c lands[] = { t_date(2026, 10, 9, 10), t_date(2026, 10, 9, 3), t_date(2026, 10, 9, 6),
                           t_date(2026, 11, 1, 23), t_date(2026, 3, 1, 5), t_date(2026, 3, 1, 0),
                           t_date(2026, 1, 1, 0) };

  // the old value, midnight the day before: 2 stages landing after 6 AM, 1 before
  lbRTC_time_c midnight = t_date(2026, 10, 8, 0);
  CHECK(t_grow_stages(&midnight, &lands[0]) == 2);
  CHECK(t_grow_stages(&midnight, &lands[1]) == 1);

  memset(&common_data, 0, sizeof(common_data));
  make(&t, 0, 1);
  for (int i = 0; i < (int)(sizeof(lands) / sizeof(lands[0])); i++) {
    Save_Set(all_grow_renew_time, old_time);
    pc_ap_timesanity_normalize(&t, save, &old_time, &lands[i]);
    CHECK(t_grow_stages(Save_GetPointer(all_grow_renew_time), &lands[i]) == 1);
  }
}

static void t_set_ymd(lbRTC_ymd_c* ymd, int year, int month, int day) {
  ymd->year = year; ymd->month = month; ymd->day = day;
}

// Villager move-out countdown: days counted so far + 1 per date change, in both directions
static void test_normalize_force_remove(void) {
  pc_ap_timesanity t;
  Save_t* save = Common_GetPointer(save.save);
  lbRTC_ymd_c* ymd = Save_GetPointer(force_remove_date);
  lbRTC_time_c oct4 = t_date(2026, 10, 4, 10), oct5 = t_date(2026, 10, 5, 22);
  lbRTC_time_c oct10 = t_date(2026, 10, 10, 10), nov20 = t_date(2026, 11, 20, 9);
  lbRTC_time_c mar1 = t_date(2027, 3, 1, 4), feb20 = t_date(2027, 2, 20, 4);

  memset(&common_data, 0, sizeof(common_data));
  make(&t, 1, 1);

  // 6 days counted on Oct 4 -> 7 on Oct 5
  t_set_ymd(ymd, 2026, 9, 28);
  pc_ap_timesanity_normalize(&t, save, &oct4, &oct5);
  CHECK(ymd->year == 2026 && ymd->month == 9 && ymd->day == 28);

  // 12 days counted on Oct 10, jump to Nov 20 -> 13 (Nov 7), not 53
  pc_ap_timesanity_normalize(&t, save, &oct10, &nov20);
  CHECK(ymd->year == 2026 && ymd->month == 11 && ymd->day == 7);

  // backward jump (across a month end): 2 counted on Mar 1 -> 3 before Feb 20 = Feb 17
  t_set_ymd(ymd, 2027, 2, 27);
  pc_ap_timesanity_normalize(&t, save, &mar1, &feb20);
  CHECK(ymd->year == 2027 && ymd->month == 2 && ymd->day == 17);

  // 60 counted on Oct 10 (Aug 11) -> 61 before Nov 5 = Sep 5 (one Sub_DD would give day 246)
  t_set_ymd(ymd, 2026, 8, 11);
  {
    lbRTC_time_c nov5 = t_date(2026, 11, 5, 9);
    pc_ap_timesanity_normalize(&t, save, &oct10, &nov5);
  }
  CHECK(ymd->year == 2026 && ymd->month == 9 && ymd->day == 5);

  // no countdown yet (new town): left alone
  t_set_ymd(ymd, 0xFFFF, 0xFF, 0xFF);
  pc_ap_timesanity_normalize(&t, save, &oct10, &nov20);
  CHECK(ymd->year == 0xFFFF && ymd->month == 0xFF && ymd->day == 0xFF);

  // option off: untouched
  make(&t, 1, 0);
  t_set_ymd(ymd, 2026, 9, 28);
  pc_ap_timesanity_normalize(&t, save, &oct10, &nov20);
  CHECK(ymd->year == 2026 && ymd->month == 9 && ymd->day == 28);
}

// Nook's renovation: days left go down by one per date change, from the new date
static void test_normalize_renewal(void) {
  pc_ap_timesanity t;
  Save_t* save = Common_GetPointer(save.save);
  lbRTC_time_c* renewal = &Save_Get(shop).renewal_time;
  lbRTC_time_c dec7 = t_date(2026, 12, 7, 14), dec8 = t_date(2026, 12, 8, 14), dec9 = t_date(2026, 12, 9, 9);
  lbRTC_time_c nov8 = t_date(2026, 11, 8, 15), dec20 = t_date(2026, 12, 20, 10);

  memset(&common_data, 0, sizeof(common_data));
  make(&t, 0, 1);
  Save_Get(event_save_data).flags = 1 << mEv_GET_SUBTYPE(mEv_SAVED_RENEWSHOP);

  // The player's case: closed day (Dec 8, due Dec 9 at 9) -> back to Nov 8: due Nov 8 at 9
  *renewal = dec9;
  pc_ap_timesanity_normalize(&t, save, &dec8, &nov8);
  CHECK(renewal->year == 2026 && renewal->month == 11 && renewal->day == 8 && renewal->hour == 9);
  CHECK(renewal->min == 0 && renewal->weekday == lbRTC_Week(2026, 11, 8));

  // Day it was set (2 left) -> forward to Dec 20: 1 left, due Dec 21 (Dec 20 closed)
  *renewal = dec9;
  pc_ap_timesanity_normalize(&t, save, &dec7, &dec20);
  CHECK(renewal->month == 12 && renewal->day == 21 && renewal->hour == 9);

  // Already due (renewal day, not walked to the shop yet): due on the new date
  *renewal = dec9;
  pc_ap_timesanity_normalize(&t, save, &dec9, &nov8);
  CHECK(renewal->month == 11 && renewal->day == 8 && renewal->hour == 9);

  // None pending: left alone (renewal_time stays set after a renovation)
  Save_Get(event_save_data).flags = 0;
  *renewal = dec9;
  pc_ap_timesanity_normalize(&t, save, &dec8, &nov8);
  CHECK(t_same(renewal, &dec9));

  // Option off: untouched
  make(&t, 0, 0);
  Save_Get(event_save_data).flags = 1 << mEv_GET_SUBTYPE(mEv_SAVED_RENEWSHOP);
  pc_ap_timesanity_normalize(&t, save, &dec8, &nov8);
  CHECK(t_same(renewal, &dec9));
}

// Villager memories: days since that talk + 1 per date change, both directions, hour kept
static void test_normalize_memories(void) {
  pc_ap_timesanity t;
  Save_t* save = Common_GetPointer(save.save);
  lbRTC_time_c* a = &Save_Get(animals[0]).memories[0].last_speak_time;
  lbRTC_time_c* b = &Save_Get(animals[3]).memories[2].last_speak_time;
  lbRTC_time_c* isl = &Save_Get(island).animal.memories[0].last_speak_time;
  lbRTC_time_c* empty = &Save_Get(animals[1]).memories[0].last_speak_time;
  lbRTC_time_c oct4 = t_date(2026, 10, 4, 10), dec20 = t_date(2026, 12, 20, 9);
  lbRTC_time_c mar1 = t_date(2027, 3, 1, 4), jan5 = t_date(2026, 1, 5, 4);

  memset(&common_data, 0, sizeof(common_data));
  make(&t, 0, 1);
  *empty = mTM_rtcTime_clear_code;

  // Talked today (Oct 4, 8:00) -> Dec 20: yesterday, same hour
  *a = t_date(2026, 10, 4, 8);
  // 20 days before (Sep 14) -> 21 before Dec 20 = Nov 29 (still "long time no see")
  *b = t_date(2026, 9, 14, 17);
  *isl = t_date(2026, 10, 4, 8);
  pc_ap_timesanity_normalize(&t, save, &oct4, &dec20);
  CHECK(a->year == 2026 && a->month == 12 && a->day == 19 && a->hour == 8);
  CHECK(a->weekday == lbRTC_Week(2026, 12, 19));
  CHECK(b->year == 2026 && b->month == 11 && b->day == 29 && b->hour == 17);
  CHECK(isl->month == 12 && isl->day == 19);
  CHECK(t_same(empty, &mTM_rtcTime_clear_code));

  // Backward across months and a year: 70 days before Mar 1 2027 (Dec 21) -> 71 before Jan 5 = Oct 26 2025
  *a = t_date(2026, 12, 21, 12);
  pc_ap_timesanity_normalize(&t, save, &mar1, &jan5);
  CHECK(a->year == 2025 && a->month == 10 && a->day == 26 && a->hour == 12);

  // Option off: untouched
  make(&t, 0, 0);
  *a = t_date(2026, 10, 4, 8);
  pc_ap_timesanity_normalize(&t, save, &oct4, &dec20);
  CHECK(a->month == 10 && a->day == 4);
}

// Player select start: last save -> now, the same rewrite as normalize
static void test_normalize_start(void) {
  pc_ap_timesanity t;
  Save_t* save = Common_GetPointer(save.save);
  lbRTC_time_c saved = t_date(2026, 3, 1, 4), now = t_date(2026, 10, 5, 10);
  lbRTC_time_c old_date = t_date(2026, 2, 20, 15);
  int spoil;

  memset(&common_data, 0, sizeof(common_data));
  Save_Set(save_check.time, saved);
  Save_Set(all_grow_renew_time, old_date);
  Save_Set(cheated_flag, TRUE);

  // off: vanilla
  make(&t, 0, 0);
  pc_ap_timesanity_normalize_start(&t, save, &now);
  CHECK(t_same(Save_GetPointer(all_grow_renew_time), &old_date));
  CHECK(Save_Get(cheated_flag) == TRUE);
  CHECK(!pc_ap_timesanity_take_turnip_spoil(&t, &spoil));

  // off, same date earlier hour: vanilla penalty stays
  Save_Set(npc_force_go_home, TRUE);
  lbRTC_time_c same = t_date(2026, 3, 1, 2);
  pc_ap_timesanity_normalize_start(&t, save, &same);
  CHECK(Save_Get(cheated_flag) == TRUE && Save_Get(npc_force_go_home) == TRUE);

  // on, same date (hour change, Set clock earlier, or saved today): no rewrite, no penalty
  make(&t, 0, 1);
  pc_ap_timesanity_normalize_start(&t, save, &same);
  CHECK(t_same(Save_GetPointer(all_grow_renew_time), &old_date));
  CHECK(Save_Get(cheated_flag) == FALSE && Save_Get(npc_force_go_home) == FALSE);
  CHECK(!pc_ap_timesanity_take_turnip_spoil(&t, &spoil));
  Save_Set(cheated_flag, TRUE);

  // on, months later: one day passes, no penalty, turnips spoil (forward past a Sunday)
  Save_Set(npc_force_go_home, TRUE);
  pc_ap_timesanity_normalize_start(&t, save, &now);
  CHECK(Save_Get(all_grow_renew_time).month == 10 && Save_Get(all_grow_renew_time).day == 4);
  CHECK(Save_Get(cheated_flag) == FALSE && Save_Get(npc_force_go_home) == FALSE);
  CHECK(pc_ap_timesanity_take_turnip_spoil(&t, &spoil) && spoil == 1);

  // on, earlier date (backward Set clock): same rewrite, turnips spoil
  Save_Set(save_check.time, now);
  Save_Set(cheated_flag, TRUE);
  pc_ap_timesanity_normalize_start(&t, save, &saved);
  CHECK(Save_Get(all_grow_renew_time).month == 2 && Save_Get(all_grow_renew_time).day == 28);
  CHECK(Save_Get(cheated_flag) == FALSE);
  CHECK(pc_ap_timesanity_take_turnip_spoil(&t, &spoil) && spoil == 1);

  // never saved (cleared): nothing
  Save_Set(save_check.time, mTM_rtcTime_clear_code);
  Save_Set(all_grow_renew_time, old_date);
  pc_ap_timesanity_normalize_start(&t, save, &now);
  CHECK(t_same(Save_GetPointer(all_grow_renew_time), &old_date));
}

static void test_step(void) {
  pc_ap_timesanity ts;
  lbRTC_time_c t;
  make(&ts, 1, 0);
  t_own((1 << 2) | (1 << 5), (1 << 0) | (1 << 3)); // March, June; Morning, Night

  // month: skips unowned, wraps without touching the year
  t = t_date(2026, 3, 31, 4);
  pc_ap_timesanity_step_month(&ts, &t, 1);
  CHECK(t.month == 6 && t.day == 30 && t.year == 2026); // June has 30 days
  pc_ap_timesanity_step_month(&ts, &t, 1);
  CHECK(t.month == 3 && t.year == 2026);
  pc_ap_timesanity_step_month(&ts, &t, -1);
  CHECK(t.month == 6 && t.weekday == 2); // 2026-06-30 is a Tuesday

  // day wraps inside the month
  t = t_date(2026, 3, 31, 4);
  pc_ap_timesanity_step_day(&ts, &t, 1);
  CHECK(t.month == 3 && t.day == 1 && t.weekday == 0);
  pc_ap_timesanity_step_day(&ts, &t, -1);
  CHECK(t.day == 31);

  // hour: Morning 4-8 and Night 21-3 only; midnight wraps on the same date
  t = t_date(2026, 3, 10, 8);
  pc_ap_timesanity_step_hour(&ts, &t, 1);
  CHECK(t.hour == 21 && t.day == 10);
  t.hour = 23;
  pc_ap_timesanity_step_hour(&ts, &t, 1);
  CHECK(t.hour == 0 && t.day == 10);
  t.hour = 3;
  pc_ap_timesanity_step_hour(&ts, &t, 1);
  CHECK(t.hour == 4);
  t.hour = 21;
  pc_ap_timesanity_step_hour(&ts, &t, -1);
  CHECK(t.hour == 8);

  // an hour in an unowned slot moves to the first owned slot's first hour; minutes cleared
  t_own(1 << 2, 1 << 1); // March; Day only
  t = t_date(2026, 3, 10, 4);
  t.min = 37;
  pc_ap_timesanity_step_day(&ts, &t, 1);
  CHECK(t.hour == 9 && t.min == 0 && t.day == 11);

  // year: Feb 29 clamps, stops at 2001 and 2099
  t_own(1 << 1, 1 << 1);
  t = t_date(2024, 2, 29, 9);
  pc_ap_timesanity_step_year(&ts, &t, 1);
  CHECK(t.year == 2025 && t.day == 28);
  t.year = 2099;
  pc_ap_timesanity_step_year(&ts, &t, 1);
  CHECK(t.year == 2099);
  t.year = 2001;
  pc_ap_timesanity_step_year(&ts, &t, -1);
  CHECK(t.year == 2001);

  // timesanity off: everything allowed, whatever was received
  make(&ts, 0, 0);
  t_own(0, 0);
  t = t_date(2026, 3, 10, 23);
  pc_ap_timesanity_step_hour(&ts, &t, 1);
  CHECK(t.hour == 0 && t.day == 10);
  pc_ap_timesanity_step_month(&ts, &t, 1);
  CHECK(t.month == 4);
}

// Bug spawn bands (aSOI_TERM*_START_HR / _END_HR, include/ac_set_ovl_insect.h) and aSOI_hour_to_term
static const int t_band_first[6] = { 23, 4, 8, 16, 17, 19 };
static const int t_band_last[6] = { 3, 7, 15, 16, 18, 22 };
static int t_band_of_hour(int hour) {
  if (hour < 4) return 0;
  if (hour < 8) return 1;
  if (hour < 16) return 2;
  if (hour < 17) return 3;
  if (hour < 19) return 4;
  if (hour < 23) return 5;
  return 0;
}

// Under Timesanity, whatever spawns at an hour is in logic for that hour's slot: the band used has >= 2 of its hours
// in the slot (dump_museum.py MIN_HOURS), so its bugs count for the slot
static void test_insect_hour(void) {
  for (int h = 0; h < 24; h++) {
    int band = t_band_of_hour(pc_ap_timesanity_insect_hour(h));
    int slot = pc_ap_timesanity_slot_of_hour(h);
    int in_slot = 0;
    for (int x = t_band_first[band]; ; x = (x + 1) % 24) {
      in_slot += pc_ap_timesanity_slot_of_hour(x) == slot;
      if (x == t_band_last[band]) break;
    }
    if (in_slot < 2) printf("hour %d: band %d has %d hours in slot %d\n", h, band, in_slot, slot);
    CHECK(in_slot >= 2);
  }
  // Only the two edge hours move
  CHECK(pc_ap_timesanity_insect_hour(8) == 7);
  CHECK(pc_ap_timesanity_insect_hour(16) == 17);
  CHECK(pc_ap_timesanity_insect_hour(9) == 9);
  CHECK(pc_ap_timesanity_insect_hour(17) == 17);
}

int main(void) {
  test_init();
  test_insect_hour();
  test_owned();
  test_slots();
  test_start();
  test_day_before();
  test_turnips();
  test_normalize();
  test_windsocks();
  test_normalize_one_growth();
  test_normalize_force_remove();
  test_normalize_renewal();
  test_normalize_memories();
  test_normalize_start();
  test_step();
  TEST_DONE();
}
