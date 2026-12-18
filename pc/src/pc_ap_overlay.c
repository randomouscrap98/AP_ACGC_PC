#include "pc_ap_overlay.h"
#include "pc_ap_treesanity.h"
#include "ap_archipelago.h"
#include "ap_slotdata.h"

#include "pc_ap_logic.h"
#include "pc_menu_util.h"
#include "pc_spantext.h"
#include "pc_text_draw.h"
#include "pc_settings.h"
#include "pc_settings_menu.h"
#include "pc_pause_menu.h" // to get some of those juicy externs
#include "pc_ap_platform.h"
#ifndef PC_AP_VERSION
#include "pc_ap_version.h" // GC: configure.py writes it from the apworld manifest (PC: CMake defines)
#endif
#ifdef TARGET_PC
#include "pc_debug.h"
#include "pc_render_target.h"
#endif
#include "m_font.h"
#include "m_museum_display.h"
#include "m_common_data.h" // clip.animal_logo_clip
#include "game.h"
#include "graph.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Default to yes visible
int g_pc_ap_overlay_visible = 1;

static int s_screen_cover = 0;

void pc_ap_overlay_screen_cover(int on) {
  s_screen_cover = on;
}

int pc_ap_overlay_toggle(void) {
  g_pc_ap_overlay_visible = !g_pc_ap_overlay_visible;
  return g_pc_ap_overlay_visible;
}

#define _APO_MAXSTRING  128
#define _APO_SCALE      0.5f
#ifdef TARGET_PC
#define _APO_SCREENPAD_X 2.0f // screen edge to box edge, without the screen margin setting
#define _APO_SCREENPAD_Y 2.0f
#else
// GC: the game shows only part of the 640x480 frame in play (JW_UpdateVideoMode: video_pan 20, 6, 598 x 464),
// so the edges are 10 / 11 (left / right) and 3 / 5 (top / bottom) of these 320x240 units in; 2 more past that
#define _APO_SCREENPAD_X 13.0f
#define _APO_SCREENPAD_Y 7.0f
#endif
#define _APO_WIDTH      320.0f
#define _APO_HEIGHT     240.0f
#define _APO_STATUS_VERSION_GAP 4.0f // outer box to outer box

// Extra 320x240 units on each side of the centered 4:3 image. The font projection is aspect-corrected with the
// same ratio in pc_gx.c, so these coordinates reach the real window edges instead of the pause menu's edges.
static f32 apo_wide_offset(void) {
#if defined(TARGET_PC) && defined(PC_ENHANCEMENTS)
  const f32 gc_aspect = (f32)PC_GC_WIDTH / (f32)PC_GC_HEIGHT;
  const f32 render_aspect = (f32)g_pc_render_w / (f32)g_pc_render_h;
  if(render_aspect > gc_aspect + 0.01f) {
    return _APO_WIDTH * 0.5f * (render_aspect / gc_aspect - 1.0f);
  }
#endif
  return 0.0f;
}

// Screen margin (Settings > Overlay, percent of the screen size) on top of the fixed pad
f32 pc_ap_overlay_edge_x(int margin) {
  return _APO_SCREENPAD_X + _APO_WIDTH * (f32)margin * 0.01f;
}

f32 pc_ap_overlay_edge_y(int margin) {
  return _APO_SCREENPAD_Y + _APO_HEIGHT * (f32)margin * 0.01f;
}

// Text position for a box against each edge (the box adds PC_SPAN_PAD_X / PC_SPAN_PAD around it)
#define _APO_EDGE_X        pc_ap_overlay_edge_x(g_pc_settings.screen_margin)
#define _APO_EDGE_Y        pc_ap_overlay_edge_y(g_pc_settings.screen_margin)
#define _APO_LEFT          (-apo_wide_offset() + _APO_EDGE_X + PC_SPAN_PAD_X)
#define _APO_TOP           (_APO_EDGE_Y + PC_SPAN_PAD)
#define _APO_RIGHT(text)   (_APO_WIDTH + apo_wide_offset() - _APO_EDGE_X - PC_SPAN_PAD_X - pc_span_width(text, _APO_SCALE))
// grows upward with more lines
#define _APO_BOTTOM(text)  (_APO_HEIGHT - _APO_EDGE_Y - PC_SPAN_PAD - pc_span_height(text, _APO_SCALE))

#define _APO_TOAST_SLOTS 16
#define _APO_TOAST_GAP   1.0f // between stacked toast boxes
#define _APO_TOAST_FADE_IN_MS  100
#define _APO_TOAST_FADE_OUT_MS 500
#define _APO_TOAST_SLIDE_MS    60.0f // time constant of the slide up when a toast above goes (~3x to settle)

// Connection status line, bottom left. Returns the y of its text, for stacking above it
static f32 pc_ap_draw_status(struct game_s* game, f32 marquee_width) {
  const ap_config* config = ap_getconfig();
  const ap_connectstate* cstate = ap_getconnectstate();
  char output[_APO_MAXSTRING];

  switch(cstate->state) {
    case AP_CSTATE_CONNECTING:
      snprintf(output, sizeof(output), AP_CTRL_BLUE "WAITING: %s@%s", config->slotname, config->host);
      break;
    case AP_CSTATE_JOINING:
      snprintf(output, sizeof(output), AP_CTRL_BLUE "JOINING: %s@%s", config->slotname, config->host);
      break;
    case AP_CSTATE_RECONNECTING:
      snprintf(output, sizeof(output), AP_CTRL_YELLOW "RETRYING: %s@%s (%s)", config->slotname, config->host,
          cstate->last_connect_error);
      break;
    case AP_CSTATE_CONNECTED:
      snprintf(output, sizeof(output), AP_CTRL_GREEN "CONNECTED: %s@%s", config->slotname, config->host);
      break;
    case AP_CSTATE_OFFLINE:
      snprintf(output, sizeof(output), "OFFLINE");
      break;
    case AP_CSTATE_BADCONFIG:
      snprintf(output, sizeof(output), AP_CTRL_YELLOW "EDIT " AP_CONFIGNAME ": %s", cstate->last_refuse_reason);
      break;
    case AP_CSTATE_SLOTREFUSED:
      snprintf(output, sizeof(output), AP_CTRL_RED "ERROR: %s@%s (%s)", config->slotname, config->host,
          cstate->last_refuse_reason);
      break;
    default:
      snprintf(output, sizeof(output), AP_CTRL_GRAY "UNKNOWN AP STATE");
      break;
  }
  f32 y = _APO_BOTTOM(output);
  pc_span_boxtext_marquee(game, output, _APO_LEFT, y, _APO_SCALE, marquee_width, pc_ap_plat_ms());
  return y;
}

// Seed, in its own box just above the status line (status_y = its text's y)
static void pc_ap_draw_seed(struct game_s* game, f32 status_y) {
  const ap_roomplayer* rp = &ap_getconnectstate()->roomplayer;
  char output[_APO_MAXSTRING];
  if(!ap_roomplayer_valid(rp)) {
    return;
  }
  // Same as the save folder name (pc_card_dir_set_root_ap)
  snprintf(output, sizeof(output), "SessionID: %.32s_%d_%d", rp->seed, rp->team, rp->player);
  pc_span_boxtext(game, output, _APO_LEFT, status_y - PC_SPAN_LINE(_APO_SCALE) - PC_SPAN_PAD, _APO_SCALE);
}

typedef struct {
  char text[_APO_MAXSTRING];
  u32 born;    // pc_ap_plat_ms() time
  u32 expires; // pc_ap_plat_ms() time
  f32 y;          // where it's drawn now (slides toward its slot); < 0 = not drawn yet
} apo_toast;

// Toasts on screen, oldest first
static apo_toast s_toasts[_APO_TOAST_SLOTS];
static int s_toast_count = 0;

// Drop expired toasts and pull new ones from the DLL while there's room.
// Runs every frame, even when the overlay is hidden, so timers keep going.
static void pc_ap_update_toasts(void) {
  u32 now = pc_ap_plat_ms();
  int keep = 0;
  for(int i = 0; i < s_toast_count; i++) {
    if((s32)(s_toasts[i].expires - now) > 0) {
      s_toasts[keep++] = s_toasts[i];
    }
  }
  s_toast_count = keep;

  // Toasts off: keep emptying the DLL queue so nothing old shows up when turned back on
  if(g_pc_settings.ap_toast_seconds <= 0) {
    char discard[_APO_MAXSTRING];
    while(ap_pop_toast(discard, sizeof(discard))) {}
    s_toast_count = 0;
    return;
  }

  int max = g_pc_settings.ap_toast_max;
  if(max > _APO_TOAST_SLOTS) max = _APO_TOAST_SLOTS;
  while(s_toast_count < max && ap_pop_toast(s_toasts[s_toast_count].text, _APO_MAXSTRING)) {
    s_toasts[s_toast_count].born = now;
    s_toasts[s_toast_count].expires = now + (u32)g_pc_settings.ap_toast_seconds * 1000;
    s_toasts[s_toast_count].y = -1.0f;
    s_toast_count++;
  }
}

void pc_ap_overlay_toast(const char* text) {
  if(g_pc_settings.ap_toast_seconds <= 0) {
    return;
  }
  if(s_toast_count == _APO_TOAST_SLOTS) {
    // Full: drop the oldest
    memmove(&s_toasts[0], &s_toasts[1], sizeof(s_toasts[0]) * (s_toast_count - 1));
    s_toast_count--;
  }
  snprintf(s_toasts[s_toast_count].text, _APO_MAXSTRING, "%s", text);
  s_toasts[s_toast_count].born = pc_ap_plat_ms();
  s_toasts[s_toast_count].expires = s_toasts[s_toast_count].born + (u32)g_pc_settings.ap_toast_seconds * 1000;
  s_toasts[s_toast_count].y = -1.0f;
  s_toast_count++;
}

// 0-1: fades in over the first _APO_TOAST_FADE_IN_MS, out over the last _APO_TOAST_FADE_OUT_MS
static f32 apo_toast_alpha(const apo_toast* t, u32 now) {
  f32 in = (f32)(s32)(now - t->born) / _APO_TOAST_FADE_IN_MS;
  f32 out = (f32)(s32)(t->expires - now) / _APO_TOAST_FADE_OUT_MS;
  f32 a = in < out ? in : out;
  if(a < 0.0f) return 0.0f;
  return a > 1.0f ? 1.0f : a;
}

// Toasts, top left, one line each, oldest on top. When one goes, the ones below slide up.
static void pc_ap_draw_toasts(struct game_s* game) {
  static u32 last;
  u32 now = pc_ap_plat_ms();
  f32 dt = (f32)(now - last);
  // share of the way to the target this frame (exponential ease; a long gap snaps)
#ifdef TARGET_PC
  f32 step = 1.0f - expf(-dt / _APO_TOAST_SLIDE_MS);
#else
  f32 step = dt / (dt + _APO_TOAST_SLIDE_MS); // GC's MSL has no expf; about the same for frame-sized dt
#endif
  f32 x = _APO_LEFT;
  f32 slot = _APO_TOP;
  last = now;
  for(int i = 0; i < s_toast_count; i++) {
    apo_toast* t = &s_toasts[i];
    if(t->y < 0.0f || t->y < slot) {
      t->y = slot; // new ones appear in place; never slide down
    } else {
      t->y += (slot - t->y) * step;
    }
    pc_span_boxtext_alpha(game, t->text, x, t->y, _APO_SCALE, apo_toast_alpha(t, now));
    slot += pc_span_height(t->text, _APO_SCALE) + PC_SPAN_PAD * 2 + _APO_TOAST_GAP;
  }
}

// Oldest apworld release whose seeds this client still plays (0.5.0 was the last breaking one)
#define APO_OLDEST_COMPATIBLE 5 // 0.5.x

// Seeds from before 0.5.0 (or without a version) don't load correctly
static int apo_version_compatible(const char* v) {
  // "<major>.<minor>": strtol, not sscanf (GC's MSL has none)
  char* end;
  long major = strtol(v, &end, 10);
  if(end == v || *end != '.') {
    return 0;
  }
  const char* m = end + 1;
  long minor = strtol(m, &end, 10);
  if(end == m) {
    return 0;
  }
  return major > 0 || minor >= APO_OLDEST_COMPATIBLE;
}

// Apworld version, bottom right: green if the seed's apworld version matches this build; white with the seed's
// version in gray if it's another compatible one ("v0.5.1 (0.5.0)"); red if the seed is from before 0.5.0;
// white until slot_data arrives.
static f32 pc_ap_draw_version(struct game_s* game, f32* box_left) {
  const ap_slotdata* sd = ap_getslotdata();
  char output[_APO_MAXSTRING];
  const char* seed = sd->world_version[0] ? sd->world_version : "?";

  // Offline: no apworld to compare with
  if(ap_getconnectstate()->state == AP_CSTATE_OFFLINE || !sd->valid) {
    snprintf(output, sizeof(output), "v%s", PC_AP_VERSION_FULL);
  } else if(strcmp(sd->world_version, PC_AP_VERSION) == 0) {
    snprintf(output, sizeof(output), AP_CTRL_GREEN "v%s", PC_AP_VERSION_FULL);
  } else if(apo_version_compatible(sd->world_version)) {
    snprintf(output, sizeof(output), "v%s" AP_CTRL_GRAY " (%s)", PC_AP_VERSION_FULL, seed);
  } else {
    snprintf(output, sizeof(output), AP_CTRL_RED "v%s (%s)", PC_AP_VERSION_FULL, seed);
  }
#ifdef TARGET_PC
  if(g_pc_debug.enabled) {
    size_t len = strlen(output);
    snprintf(output + len, sizeof(output) - len, AP_CTRL_YELLOW " DEBUG");
  }
#endif
  f32 y = _APO_BOTTOM(output);
  f32 x = _APO_RIGHT(output);
  *box_left = x - PC_SPAN_PAD_X;
  pc_span_boxtext(game, output, x, y, _APO_SCALE);
  return y;
}

// Runtime this session (pause menu only), in its own box just above the version (version_y = its text's y)
static void pc_ap_draw_session(struct game_s* game, f32 version_y) {
  int secs = pc_ap_session_seconds();
  char output[_APO_MAXSTRING];
  if(secs < 0) {
    return;
  }
  snprintf(output, sizeof(output), "Runtime %d:%02d:%02d", secs / 3600, secs / 60 % 60, secs % 60);
  pc_span_boxtext(game, output, _APO_RIGHT(output), version_y - PC_SPAN_LINE(_APO_SCALE) - PC_SPAN_PAD, _APO_SCALE);
}

// Append to the tracker text; stops quietly when full
static void apo_append(char* out, size_t size, const char* fmt, ...) {
  size_t len = strlen(out);
  if(len + 1 >= size) {
    return;
  }
  va_list args;
  va_start(args, fmt);
  vsnprintf(out + len, size - len, fmt, args);
  va_end(args);
}

// Append one tracker line (newline first unless it's the first line), gold when done
static void apo_vline(char* out, size_t size, int done, const char* fmt, va_list args) {
  char line[96];
  vsnprintf(line, sizeof(line), fmt, args);
  apo_append(out, size, "%s%s%s%s", out[0] ? "\n" : "", done ? AP_CTRL_GOLD : "", line, done ? AP_CTRL_WHITE : "");
}

// A checks line: always white (gold is for goals)
static void apo_line(char* out, size_t size, const char* fmt, ...) {
  va_list args;
  va_start(args, fmt);
  apo_vline(out, size, 0, fmt, args);
  va_end(args);
}

// A goal line: gold once that goal is done
static void apo_goal_line(char* out, size_t size, int done, const char* fmt, ...) {
  va_list args;
  va_start(args, fmt);
  apo_vline(out, size, done, fmt, args);
  va_end(args);
}

// Museumsanity: checks sent per AP category (the Museum goal is in the goal section)
static void apo_append_museum(char* out, size_t size) {
  static const struct { int cat; const char* name; } cats[] = {
    { mMmd_CATEGORY_FOSSIL, "Fossils" },
    { mMmd_CATEGORY_INSECT, "Bugs" },
    { mMmd_CATEGORY_FISH, "Fish" },
    { mMmd_CATEGORY_ART, "Paintings" },
  };
  int total = 0;
  for(int c = 0; c < mMmd_CATEGORY_NUM; c++) {
    total += pc_ap_museum_category_size(c);
  }
  if(total == 0) {
    return; // museumsanity off
  }
  for(int i = 0; i < (int)(sizeof(cats) / sizeof(cats[0])); i++) {
    int checks;
    int checked = pc_ap_museum_checked(cats[i].cat, &checks);
    // Progressive fossils / bugs / fish: sent / checks of the open ones / all checks
    int available = -1;
    if(cats[i].cat == mMmd_CATEGORY_FOSSIL) {
      available = pc_ap_museum_fossils_available();
    } else if(cats[i].cat == mMmd_CATEGORY_INSECT || cats[i].cat == mMmd_CATEGORY_FISH) {
      available = pc_ap_museum_critters_available(cats[i].cat);
    }
    if(checks > 0 && available >= 0) {
      apo_line(out, size, "%s: %d / %d / %d", cats[i].name, checked, available, checks);
    } else if(checks > 0) {
      apo_line(out, size, "%s: %d / %d", cats[i].name, checked, checks);
    }
  }
}

// One line of letters, white if its bit in owned is set, gray if not
static void apo_append_owned(char* out, size_t size, const char* label, const char* const* names, int n, int owned) {
  apo_append(out, size, "\n%s:", label);
  for(int i = 0; i < n; i++) {
    apo_append(out, size, "%s%s", (owned & (1 << i)) ? AP_CTRL_WHITE : AP_CTRL_GRAY, names[i]);
  }
  apo_append(out, size, AP_CTRL_WHITE);
}

// Timesanity months and time slots, Tools in Pool tools
static void apo_append_unlocks(char* out, size_t size) {
  static const char* months[] = { " J", "F", "M", "A", "M", "J", "J", "A", "S", "O", "N", "D" };
  static const char* slots[] = { " Mn", " Dy", " Ev", " Ni" };
  static const char* tools[] = { " Nt", " Rd", " Sv" }; // pc_ap_tools order: net, rod, shovel
  if(pc_ap_time_frozen()) {
    apo_append_owned(out, size, "Months", months, 12, pc_ap_time_owned_months());
    apo_append_owned(out, size, "Hours", slots, 4, pc_ap_time_owned_slots());
  }
  if(pc_ap_tools_in_pool()) {
    apo_append_owned(out, size, "Tools", tools, 3, pc_ap_tools_received());
  }
}

// Goal section: one line per goal the seed has, gold once that goal is done (pc_ap_goal_done)
static void apo_append_goals(char* out, size_t size, int goals) {
  if(goals & AP_GOAL_STATUE) {
    apo_goal_line(out, size, pc_ap_goal_done(AP_GOAL_STATUE), "Loan Goal: %d / %d", pc_ap_loans_paid(),
                  AP_LOAN_NUM);
  }
  if(goals & AP_GOAL_MUSEUM) {
    int counts[mMmd_CATEGORY_NUM];
    apo_goal_line(out, size, pc_ap_goal_done(AP_GOAL_MUSEUM), "Museum Goal: %d / %d",
                  pc_ap_museum_received(counts), pc_ap_museum_goal());
  }
  if(goals & AP_GOAL_CATALOG) {
    apo_goal_line(out, size, pc_ap_goal_done(AP_GOAL_CATALOG), "Catalog Goal: %d / %d",
                  pc_ap_catalog_registered(), pc_ap_catalog_goal());
  }
  if(goals & AP_GOAL_RADIO) {
    apo_goal_line(out, size, pc_ap_goal_done(AP_GOAL_RADIO), "Music Goal: %d / %d",
                  pc_ap_radio_listened_count(), pc_ap_radio_goal());
  }
  if(goals & AP_GOAL_FROGGY) {
    int done = pc_ap_goal_done(AP_GOAL_FROGGY);
    apo_goal_line(out, size, done, "Froggy Chair: %d / 1", done);
  }
  // Pieces placed / needed; a red X when they're all placed but the basement (also needed) isn't built
  static const struct { int goal; int chess; const char* name; } sets[] = {
    { AP_GOAL_FURNITURE_SET, 0, "Furniture Set" },
    { AP_GOAL_CHESS_SET, 1, "Chess Set" },
  };
  for(int i = 0; i < 2; i++) {
    if(goals & sets[i].goal) {
      int placed, needed;
      int basement = pc_ap_ftr_goal_progress(sets[i].chess, &placed, &needed);
      apo_goal_line(out, size, pc_ap_goal_done(sets[i].goal), "%s: %d / %d%s", sets[i].name, placed, needed,
                    basement || placed < needed ? "" : AP_CTRL_RED " X" AP_CTRL_WHITE);
    }
  }
}

// The tracker's text (output: 1024 bytes)
static void apo_tracker_text(char* output, size_t size) {
  const ap_slotdata* sd = ap_getslotdata();
  output[0] = '\0';
  if(sd->valid && pc_ap_accepting()) {
    if(pc_ap_loans_enabled()) {
      int loan_amount = pc_ap_loan_amount(pc_ap_house_stage());
      // With the Statue goal this is the goal section's Loan Goal line
      if(!(sd->goal & AP_GOAL_STATUE)) {
        apo_line(output, size, "Loans Paid: %d / %d", pc_ap_loans_paid(), AP_LOAN_NUM);
      }
      apo_line(output, size, "House Unlocks: %d / %d", pc_ap_houses_received(), AP_LOAN_NUM - 1);
      apo_line(output, size, "Loan: %d / %d", loan_amount - (int)Now_Private->inventory.loan, loan_amount);
      apo_line(output, size, "Pending credit: %d", pc_ap_bells_pending());
    } else {
      apo_line(output, size, "Pending credit: %d", pc_ap_bells_pending());
    }
    // Favor pools: checked / checks in the open pools / all checks. Checked can pass open: other
    // players' collects check any id. Red +N: ids checked past the first gap (desync)
    int favors_open = pc_ap_favors_open();
    char ahead[32] = "";
    if(pc_ap_favors_total() > 0 && pc_ap_favors_ahead() > 0) {
      snprintf(ahead, sizeof(ahead), AP_CTRL_RED " +%d" AP_CTRL_WHITE, pc_ap_favors_ahead());
    }
    if(pc_ap_favors_total() > 0 && favors_open >= 0) {
      apo_line(output, size, "Favors: %d / %d / %d%s", pc_ap_favors_checked(), favors_open,
               pc_ap_favors_total(), ahead);
    } else if(pc_ap_favors_total() > 0) {
      apo_line(output, size, "Favors: %d / %d%s", pc_ap_favors_checked(), pc_ap_favors_total(), ahead);
    }
    apo_append_museum(output, size);
    if(pc_ap_catalog_pools_total() > 0) {
      apo_line(output, size, "Catalog Pools: %d / %d", pc_ap_catalog_pools_open(),
               pc_ap_catalog_pools_total());
      // Catalog: in the catalog / items of the open pools / all items
      apo_line(output, size, "Catalog: %d / %d / %d", pc_ap_catalog_registered(),
               pc_ap_catalog_items_open(), pc_ap_catalog_items_total());
    }
    // Trees: sent / checks of the fruit the player has / all checks
    if(pc_ap_trees_per_fruit() > 0) {
      int per_fruit = pc_ap_trees_per_fruit();
      int sent = 0;
      int available = 0;
      for(int f = 0; f < PC_AP_FRUITS; f++) {
        sent += per_fruit - pc_ap_trees_left(f);
        if(pc_ap_trees_fruit_owned(f)) {
          available += per_fruit;
        }
      }
      apo_line(output, size, "Trees: %d / %d / %d", sent, available, per_fruit * PC_AP_FRUITS);
    }
    // Shells: sent / checks of the owned months (all without Timesanity) / all checks
    if(pc_ap_shells_per_month() > 0) {
      int per_month = pc_ap_shells_per_month();
      int sent = 0;
      int available = 0;
      for(int month = 0; month < 12; month++) {
        sent += per_month - pc_ap_shells_left(month);
        if(!pc_ap_time_frozen() || (pc_ap_time_owned_months() & (1 << month))) {
          available += per_month;
        }
      }
      apo_line(output, size, "Shells: %d / %d / %d", sent, available, per_month * 12);
    }
    // Radio (Radiosanity): songs listened / received / in the seed's subset
    if(pc_ap_radio_total() > 0) {
      apo_line(output, size, "Radio: %d / %d / %d", pc_ap_radio_listened_count(), pc_ap_radio_received_count(),
               pc_ap_radio_total());
    }
    apo_append_unlocks(output, size);
    // Goal section below the checks: half a line apart, a gray rule in the gap
    char goals[256];
    goals[0] = '\0';
    apo_append_goals(goals, sizeof(goals), sd->goal);
    if(goals[0]) {
      apo_append(output, size, AP_CTRL_GRAY PC_SPAN_RULELINE AP_CTRL_WHITE "%s", goals);
    }
  }
  // No save loaded yet (title, player select): empty, no tracker box
}

static void pc_ap_draw_tracker(struct game_s* game) {
  char output[1024];
  apo_tracker_text(output, sizeof(output));
  if(output[0] == '\0') {
    return;
  }
  pc_span_boxtext(game, output, _APO_RIGHT(output), _APO_TOP, _APO_SCALE);
}

// Whether the overlay draws the tracker this frame (offline has nothing to track)
static int apo_show_tracker(int menu_screen, int submenu) {
  return (menu_screen || g_pc_settings.ap_tracker_always) && !submenu &&
         ap_getconnectstate()->state != AP_CSTATE_OFFLINE;
}

int pc_ap_overlay_tracker_box(f32* left, f32* bottom) {
  char output[1024];
  if(g_pc_nes_active || !g_pc_ap_overlay_visible || !apo_show_tracker(1, 0)) {
    return 0;
  }
  apo_tracker_text(output, sizeof(output));
  if(output[0] == '\0') {
    return 0;
  }
  *left = _APO_RIGHT(output) - PC_SPAN_PAD_X;
  *bottom = _APO_TOP + pc_span_height(output, _APO_SCALE) + PC_SPAN_PAD;
  return 1;
}


void pc_ap_overlay_draw(struct game_s* game) {
  pc_ap_update_toasts();
  if(game == NULL || game->graph == NULL) {
    return;
  }
  // Drawn even with the overlay hidden; nothing else on top
  if(s_screen_cover) {
    pc_menu_dim_rect(game->graph, 255);
    return;
  }
  if(g_pc_nes_active || !g_pc_ap_overlay_visible) {
    return;
  }
  // Title screen (logo actor alive, from its fade-in on) or the pause menu
  int menu_screen = g_pc_paused || Common_Get(clip.animal_logo_clip) != NULL;
  // Settings and pause submenus are full pages: no status, seed, version or tracker over them
  int submenu = pc_settings_menu_active() || pc_pause_menu_submenu_open();
  int show_status = (menu_screen || g_pc_settings.ap_status_always) && !submenu;
  int show_tracker = apo_show_tracker(menu_screen, submenu);
  int show_toasts = s_toast_count > 0;
  if(!menu_screen && !show_status && !show_tracker && !show_toasts) {
    return;
  }
  pc_menu_set_font_matrix(game->graph);
  pc_menu_set_wide_offset(apo_wide_offset());

  f32 version_box_left = _APO_WIDTH + apo_wide_offset() - _APO_EDGE_X;
  if(menu_screen && !submenu) {
    f32 version_y = pc_ap_draw_version(game, &version_box_left);
    if(g_pc_paused) {
      pc_ap_draw_session(game, version_y);
    }
  }
  if(show_status) {
    // The version can be several times its usual length. Measure its actual box and leave a gap, not a fixed allowance.
    f32 status_box_left = _APO_LEFT - PC_SPAN_PAD_X;
    f32 status_box_right = menu_screen ? version_box_left - _APO_STATUS_VERSION_GAP
                                       : _APO_WIDTH + apo_wide_offset() - _APO_EDGE_X;
    f32 status_y = pc_ap_draw_status(game, status_box_right - status_box_left);
    if(menu_screen) {
      pc_ap_draw_seed(game, status_y);
    }
  }
  if(show_tracker) {
    pc_ap_draw_tracker(game);
  }
  if(show_toasts) {
    pc_ap_draw_toasts(game);
  }
  pc_menu_set_wide_offset(0.0f);
}
