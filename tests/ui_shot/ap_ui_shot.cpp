// Headless look at the AP text client (apclient/src/ap_ui.cpp) with a stub connection: real ImGui, drawn by the
// game's GL renderer (pc/src/pc_ap_ui_gl.c) in an SDL3 GL 3.3 window under Xvfb + Wine, scripted mouse/keys,
// screenshots as PPM. Run: tests/ui_shot/run.sh. Checks print "FAIL ..."; the screenshots are for looking at.
// AP_UI_OLD_API: built against the old ap_ui.h (DLL drew with ImGui's GL backend) for a reference (run.sh --ref).
#include "ap_archipelago.h"
#include "ap_info.h"
#include "ap_messages_internal.h"
#include "ap_ui.h"

#include <SDL3/SDL.h>
#ifndef AP_UI_OLD_API
#include "pc_ap_ui_render.h"
#include <glad/gl.h>
#endif
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

// Stubs for what ap_ui.cpp reads from ap_archipelago.cpp
static ap_connectstate g_cs;
static ap_config g_cfg;
static std::vector<std::string> g_said;
const ap_connectstate * ap_getconnectstate(void) { return &g_cs; }
const ap_config * ap_getconfig(void) { return &g_cfg; }
int ap_say(const char * text) {
  g_said.push_back(text);
  ap_msg_add({ { std::string("You: ") + text, AP_MSG_DEFAULT_COLOR } }, AP_MSG_CHAT);
  return 1;
}

// Stubs for ap_info.h (ap_archipelago.cpp): a made-up session, slot 1 = us
static const char * PLAYERS[] = { "Server", "TestSlot", "Alice", "Böb" };
int ap_player_name(int slot, char * buf, size_t len) { snprintf(buf, len, "%s", slot >= 0 && slot < 4 ? PLAYERS[slot] : "?"); return 1; }
int ap_my_slot(void) { return 1; }
int ap_slot_is_me(int slot) { return slot == 1; }
int ap_item_name(int64_t item, int slot, char * buf, size_t len) {
  static const char * mine[] = { "Bug Net", "Shovel", "Progressive House", "Tree Bugs", "10,000 Bells", "Ice Trap" };
  static const char * theirs[] = { "Master Sword", "Hookshot", "Bombs (10)", "Rupee (20)" };
  snprintf(buf, len, "%s", slot == 1 ? mine[item % 6] : theirs[item % 4]); return 1;
}
int ap_location_name(int64_t loc, int slot, char * buf, size_t len) {
  if (slot != 1) { static const char * l[] = { "Hyrule Castle - Big Chest", "Kakariko Well - Top", "Desert Palace - Torch" };
    snprintf(buf, len, "%s", l[loc % 3]); return 1; }
  if (loc < 100) snprintf(buf, len, "Starting Loan %d", (int)loc);
  else if (loc < 200) snprintf(buf, len, "Favor %d", (int)loc - 100);
  else if (loc < 220) snprintf(buf, len, "Donate %s", loc % 2 ? "tricera skull" : "dynastid beetle");
  else if (loc < 240) snprintf(buf, len, "Catch %s", loc % 2 ? "bagworm" : "giant snakehead");
  else if (loc < 300) snprintf(buf, len, "Catalog: item %d", (int)loc - 240);
  else snprintf(buf, len, "Beach: %s %d", loc % 2 ? "March" : "July", (int)loc % 5 + 1);
  return 1;
}
static std::vector<ap_hint> g_hints;
static uint64_t g_hint_ver = 1;
static int g_status_set = -1;
int ap_hint_get(size_t i, ap_hint * out) { if (i >= g_hints.size()) return 0; *out = g_hints[i]; return 1; }
uint64_t ap_hint_version(void) { return g_hint_ver; }
int ap_hint_set_status(int, int64_t, int status) { g_status_set = status; return 1; }
static std::vector<int64_t> g_items;
size_t ap_getitemcount(void) { return g_items.size(); }
int64_t ap_getitem(size_t i) { return i < g_items.size() ? g_items[i] : -1; }
int ap_getitem_sender(size_t i) { return i == 0 ? 0 : (int)(i % 3) + 1; }
int64_t ap_getitem_location(size_t i) { return i == 0 ? -2 : (int64_t)i; }
unsigned ap_getitem_flags(size_t i) { return i % 6 == 0 ? 0 : i % 6 == 2 ? AP_ITEM_PROGRESSION : i % 6 == 5 ? AP_ITEM_TRAP : i % 6 == 4 ? AP_ITEM_USEFUL : 0; }
size_t ap_location_ids(int checked, int64_t * out, size_t max) {
  std::vector<int64_t> ids;
  for (int64_t l : { 1, 2, 3, 4, 101, 102, 103, 201, 202, 221, 222, 241, 242, 243, 244, 301, 302, 303 }) {
    bool done = l == 1 || l == 101 || l == 241;
    if (done == (checked != 0)) ids.push_back(l);
  }
  for (size_t i = 0; i < ids.size() && i < max && out; i++) out[i] = ids[i];
  return ids.size();
}

static std::string g_clip;
static const char * clip_get(void) { return g_clip.c_str(); }
static void clip_set(const char * t) { g_clip = t; }

static int fails = 0;
#define CHECK(c) do { if (!(c)) { fails++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

static const int W = 1280, H = 720;
static SDL_Window * g_win;

// The API in use
static int ui_init(void) {
#ifdef AP_UI_OLD_API
  return ap_ui_init((void * (*)(const char *))SDL_GL_GetProcAddress);
#else
  return ap_ui_init();
#endif
}

static void ui_frame(int w, int h, float dt) {
#ifdef AP_UI_OLD_API
  ap_ui_frame(w, h, dt);
#else
  const ap_ui_draw_data * dd = ap_ui_frame(w, h, dt);
  if (dd) { pc_ap_ui_gl_render(dd); }
#endif
}

static void ui_shutdown(void) {
  ap_ui_shutdown();
#ifndef AP_UI_OLD_API
  pc_ap_ui_gl_shutdown();
#endif
}

static void frame(const char * shot = NULL) {
  ui_frame(W, H, 1.0f / 60.0f);
  if (shot) {
    typedef void (__stdcall *read_fn)(int, int, int, int, unsigned, unsigned, void *);
    read_fn read = (read_fn)SDL_GL_GetProcAddress("glReadPixels");
    std::vector<unsigned char> px(W * H * 3);
    read(0, 0, W, H, 0x1907 /* GL_RGB */, 0x1401 /* GL_UNSIGNED_BYTE */, px.data());
    FILE * f = fopen(shot, "wb");
    fprintf(f, "P6\n%d %d\n255\n", W, H);
    for (int y = H - 1; y >= 0; y--) { fwrite(&px[y * W * 3], 1, W * 3, f); }
    fclose(f);
  }
  SDL_GL_SwapWindow(g_win);
}

static void clear(void) {
  typedef void (__stdcall *cc_fn)(float, float, float, float);
  typedef void (__stdcall *c_fn)(unsigned);
  ((cc_fn)SDL_GL_GetProcAddress("glClearColor"))(0.25f, 0.45f, 0.3f, 1.0f); // grass-ish game background
  ((c_fn)SDL_GL_GetProcAddress("glClear"))(0x4000);
}

static void click(float x, float y) {
  ap_ui_mouse_pos(x, y);
  clear(); frame();
  ap_ui_mouse_button(AP_UI_MOUSE_LEFT, 1);
  clear(); frame();
  ap_ui_mouse_button(AP_UI_MOUSE_LEFT, 0);
  clear(); frame();
}

int main(int argc, char ** argv) {
  (void)argc; (void)argv;
  remove("ap_ui.ini");
  SDL_Init(SDL_INIT_VIDEO);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  g_win = SDL_CreateWindow("ap_ui_shot", W, H, SDL_WINDOW_OPENGL);
  SDL_GLContext ctx = SDL_GL_CreateContext(g_win);
  CHECK(g_win && ctx);
#ifndef AP_UI_OLD_API
  CHECK(gladLoadGL((GLADloadfunc)SDL_GL_GetProcAddress) != 0);
#endif

  g_cs.state = AP_CSTATE_CONNECTED;
  snprintf(g_cfg.slotname, sizeof(g_cfg.slotname), "TestSlot");
  snprintf(g_cfg.host, sizeof(g_cfg.host), "localhost:38281");

  // Log: cap, colours, wrapping, line breaks, non-ASCII
  for (int i = 0; i < 3100; i++) { ap_msg_add({ { "filler line " + std::to_string(i), AP_MSG_DEFAULT_COLOR } }, AP_MSG_SYSTEM); }
  CHECK(ap_msg_count() == AP_MSG_MAX && ap_msg_total() == 3100);
  ap_msg_add({ { "Alice", ap_msg_color("magenta") }, { " sent ", -1 }, { "Progressive Fossil Pool", ap_msg_color("plum") },
               { " to ", -1 }, { "Böb", ap_msg_color("yellow") }, { " (", -1 }, { "Shell Beach: July 3", ap_msg_color("green") },
               { ")", -1 } }, AP_MSG_OTHERS);
  ap_msg_add({ { "Hint: ", -1 }, { "Иван", ap_msg_color("yellow") }, { "'s ", -1 }, { "Bug Net", ap_msg_color("slateblue") },
               { " is at ", -1 }, { "a very long location name that has to wrap around the end of the window because it is long", ap_msg_color("green") },
               { " (", -1 }, { "priority", ap_msg_color("plum") }, { ")", -1 } }, AP_MSG_SELF);
  ap_msg_add({ { "line one of a message\nline two of it", ap_msg_color("cyan") } }, AP_MSG_CHAT);
  ap_msg_add({ { "Trap: ", -1 }, { "Ice Trap", ap_msg_color("salmon") }, { "  Ελληνικά, café, naïve", -1 } }, AP_MSG_SELF);
  ap_msg_add({ { "Symbols: Nidoran♀ Nidoran♂ ♪♫ ★☆ ♥♦♣♠ ✓✔✗ ☀☂⚡ ▲▼●■ ←→↑↓ ∞ ≠ ≤ ≥ Tiếng Việt ə ʃ ₽ ₹", -1 } }, AP_MSG_SYSTEM);
  CHECK(ap_msg_total() == 3106);

  ap_game_names_set(AP_NAMES_ITEMS, { "Bug Net", "Fishing Rod", "Shovel", "Progressive House", "Progressive Fossil Pool",
                                      "Small River Fish", "Tree Bugs" });
  ap_game_names_set(AP_NAMES_LOCATIONS, { "Favor 1", "Beach: March 1", "Catalog: exotic bureau" });
  CHECK(ui_init());
  ap_ui_set_clipboard(clip_get, clip_set);
  ap_ui_mouse_pos(-1000, -1000);
  clear(); frame();
  clear(); frame("box.ppm");
  CHECK(!ap_ui_wants_text());

  // The box sits top left: click it
  click(40, 24);
  CHECK(!ap_ui_wants_text());
  clear(); frame();
  clear(); frame("expanded.ppm");

  // Default window: 45% x 55% at the top left; the text line is its last row
  float wx = 12, wy = 12, wh = (int)(H * 0.55f);
  click(wx + 120, wy + wh - 18);
  CHECK(ap_ui_wants_text());
  ap_ui_text("!hint Bug Net é");
  clear(); frame();
  clear(); frame("typing.ppm");
  ap_ui_key(AP_UI_KEY_ENTER, 1);
  clear(); frame();
  ap_ui_key(AP_UI_KEY_ENTER, 0);
  for (int i = 0; i < 3; i++) { clear(); frame(); } // focus comes back a frame or two later
  CHECK(g_said.size() == 1 && g_said[0] == "!hint Bug Net é");
  CHECK(ap_ui_wants_text()); // focus kept after sending

  // History: Up brings the sent line back
  ap_ui_key(AP_UI_KEY_UP, 1); clear(); frame(); ap_ui_key(AP_UI_KEY_UP, 0); clear(); frame();
  ap_ui_key(AP_UI_KEY_ENTER, 1); clear(); frame(); ap_ui_key(AP_UI_KEY_ENTER, 0);
  for (int i = 0; i < 3; i++) { clear(); frame(); }
  CHECK(g_said.size() == 2 && g_said[1] == "!hint Bug Net é");

  // Completion: "!hint " + part of a name with a space, Tab takes the first match
  ap_ui_text("!hint progressive f");
  clear(); frame();
  clear(); frame("matches.ppm");
  ap_ui_key(AP_UI_KEY_TAB, 1); clear(); frame(); ap_ui_key(AP_UI_KEY_TAB, 0); clear(); frame();
  ap_ui_key(AP_UI_KEY_ENTER, 1); clear(); frame(); ap_ui_key(AP_UI_KEY_ENTER, 0);
  for (int i = 0; i < 3; i++) { clear(); frame(); }
  CHECK(g_said.size() == 3 && g_said[2] == "!hint Progressive Fossil Pool");
  // Down picks the next match ("prog" matches both Progressive names, sorted)
  ap_ui_text("!hint prog");
  clear(); frame();
  ap_ui_key(AP_UI_KEY_DOWN, 1); clear(); frame(); ap_ui_key(AP_UI_KEY_DOWN, 0); clear(); frame();
  ap_ui_key(AP_UI_KEY_TAB, 1); clear(); frame(); ap_ui_key(AP_UI_KEY_TAB, 0); clear(); frame();
  ap_ui_key(AP_UI_KEY_ENTER, 1); clear(); frame(); ap_ui_key(AP_UI_KEY_ENTER, 0);
  for (int i = 0; i < 3; i++) { clear(); frame(); }
  CHECK(g_said.size() == 4 && g_said[3] == "!hint Progressive House");
  // Locations
  ap_ui_text("!hint_location beach");
  clear(); frame();
  ap_ui_key(AP_UI_KEY_TAB, 1); clear(); frame(); ap_ui_key(AP_UI_KEY_TAB, 0); clear(); frame();
  ap_ui_key(AP_UI_KEY_ENTER, 1); clear(); frame(); ap_ui_key(AP_UI_KEY_ENTER, 0);
  for (int i = 0; i < 3; i++) { clear(); frame(); }
  CHECK(g_said.size() == 5 && g_said[4] == "!hint_location Beach: March 1");
  // Click a match (positions from matches.ppm: the list sits above the text line); the line keeps the keyboard,
  // cursor at the end
  ap_ui_text("!hint tree");
  clear(); frame();
  clear(); frame("matches_click.ppm");
  click(80, 342);
  for (int i = 0; i < 2; i++) { clear(); frame(); }
  CHECK(ap_ui_wants_text());
  ap_ui_text("Z");
  clear(); frame();
  ap_ui_key(AP_UI_KEY_ENTER, 1); clear(); frame(); ap_ui_key(AP_UI_KEY_ENTER, 0);
  for (int i = 0; i < 3; i++) { clear(); frame(); }
  CHECK(g_said.size() == 6 && g_said.back() == "!hint Tree BugsZ");

  // Right-click the last log row -> "Copy line"
  ap_ui_mouse_pos(100, 360); clear(); frame();
  ap_ui_mouse_button(AP_UI_MOUSE_RIGHT, 1); clear(); frame();
  ap_ui_mouse_button(AP_UI_MOUSE_RIGHT, 0); clear(); frame();
  clear(); frame("copy_menu.ppm");
  click(130, 372);
  printf("clipboard: %s\n", g_clip.c_str());
  CHECK(g_clip == "You: !hint Tree BugsZ");

  // The Everyone box off: only my lines (and chat / system)
  click(27, 107);
  clear(); frame();
  clear(); frame("everyone_off.ppm");
  // A tab by mouse (remembered in ap_ui.ini)
  click(72, 84);
  clear(); frame();

  // Leaving (pause menu closed) lets go of the text line
  ap_ui_release_all();
  CHECK(!ap_ui_wants_text());
  clear(); frame();
  CHECK(!ap_ui_wants_text());

  // Disconnected: line greyed out
  g_cs.state = AP_CSTATE_RECONNECTING;
  snprintf(g_cs.last_connect_error, sizeof(g_cs.last_connect_error), "connection refused");
  clear(); frame();
  clear(); frame("reconnecting.ppm");

  ui_shutdown();
  FILE * ini = fopen("ap_ui.ini", "rb");
  CHECK(ini != NULL);
  if (ini) {
    char buf[512] = {0};
    fread(buf, 1, sizeof(buf) - 1, ini);
    fclose(ini);
    CHECK(strstr(buf, "expanded=1") != NULL);
    CHECK(strstr(buf, "everyone=0") != NULL && strstr(buf, "chat=1") != NULL && strstr(buf, "tab=1") != NULL);
    printf("ap_ui.ini:\n%s", buf);
  }

  // Second start: state from ap_ui.ini, bigger scale, only my messages (Everyone, Chat and System off)
  FILE * w = fopen("ap_ui.ini", "wb");
  fprintf(w, "expanded=1\nx=100\ny=60\nw=900\nh=600\nscale=2\neveryone=0\nchat=0\nsystem=0\n");
  fclose(w);
  g_cs.state = AP_CSTATE_CONNECTED;
  CHECK(ui_init());
  ap_ui_mouse_pos(-1000, -1000);
  clear(); frame();
  clear(); frame("scale2.ppm");

  ui_shutdown();

  // Tabs, from ap_ui.ini (tab=1..3), with a session: hints in every state, items, grouped checks
  auto hint = [](int recv, int find, int64_t item, int64_t loc, unsigned flags, int found, int status, const char * ent) {
    ap_hint h = {}; h.receiving = recv; h.finding = find; h.item = item; h.location = loc; h.flags = flags;
    h.found = found; h.status = status; snprintf(h.entrance, sizeof(h.entrance), "%s", ent); return h;
  };
  g_hints = { hint(1, 2, 0, 0, AP_ITEM_PROGRESSION, 0, AP_HINT_UNSPECIFIED, ""),
              hint(1, 3, 2, 1, AP_ITEM_PROGRESSION, 0, AP_HINT_PRIORITY, ""),
              hint(1, 1, 3, 102, AP_ITEM_USEFUL, 1, AP_HINT_FOUND, ""),
              hint(2, 1, 0, 241, AP_ITEM_PROGRESSION, 0, AP_HINT_AVOID, "Death Mountain Cave"),
              hint(3, 1, 3, 301, 0, 0, AP_HINT_NO_PRIORITY, "") };
  g_hint_ver++; // as the DLL does on every change
  for (int i = 0; i < 30; i++) g_items.push_back(i);
  const char * tabs[] = { "", "hints", "items", "checks" };
  for (int t = 1; t <= 3; t++) {
    w = fopen("ap_ui.ini", "wb");
    fprintf(w, "expanded=1\nx=60\ny=40\nw=1100\nh=560\nscale=1\ntab=%d\n", t);
    fclose(w);
    CHECK(ui_init());
    ap_ui_mouse_pos(-1000, -1000);
    clear(); frame();
    clear(); frame((std::string("tab_") + tabs[t] + ".ppm").c_str());
    if (t == 1) {
      // Status drop-down of the second hint (Bug Net, mine, Unspecified)
      click(1085, 180);
      clear(); frame();
      clear(); frame("status_open.ppm");
      click(1040, 261); // "Avoid"
      clear(); frame();
      CHECK(g_status_set == AP_HINT_AVOID);
    }
    if (t == 2) {
      click(300, 138);
      ap_ui_text("alice");
      clear(); frame();
      clear(); frame("items_search.ppm");
    }
    if (t < 3) ui_shutdown();
  }
  // Checks: open a group, then search across groups (a search box takes keys like the command line)
  click(120, 184);
  clear(); frame();
  clear(); frame("checks_open.ppm");
  click(300, 138);
  clear(); frame();
  CHECK(ap_ui_wants_text());
  ap_ui_text("3");
  clear(); frame();
  clear(); frame("checks_search.ppm");
  ui_shutdown();

  // Unread count: the open window cleared it; folded, one new shown line = "AP (1)"
  w = fopen("ap_ui.ini", "wb");
  fprintf(w, "expanded=0\n");
  fclose(w);
  CHECK(ui_init());
  ap_ui_mouse_pos(-1000, -1000);
  clear(); frame();
  ap_msg_add({ { "one new line", -1 } }, AP_MSG_SYSTEM);
  clear(); frame();
  clear(); frame("box_unread.ppm");
  ui_shutdown();

  // Game window shrinks to 640x400: the 1100x560 window fits inside it, at the edges
  w = fopen("ap_ui.ini", "wb");
  fprintf(w, "expanded=1\nx=300\ny=200\nw=1100\nh=560\nscale=1\n");
  fclose(w);
  CHECK(ui_init());
  ap_ui_mouse_pos(-1000, -1000);
  clear(); ui_frame(W, H, 1.0f / 60.0f); SDL_GL_SwapWindow(g_win);
  clear(); ui_frame(640, 400, 1.0f / 60.0f); SDL_GL_SwapWindow(g_win);
  clear(); ui_frame(640, 400, 1.0f / 60.0f); SDL_GL_SwapWindow(g_win);
  ui_shutdown();
  {
    FILE * f = fopen("ap_ui.ini", "rb");
    char buf[512] = {0};
    if (f) { fread(buf, 1, sizeof(buf) - 1, f); fclose(f); }
    float x = -1, y = -1, ww = 0, hh = 0;
    const char * p;
    if ((p = strstr(buf, "\nx="))) sscanf(p + 3, "%f", &x);
    if ((p = strstr(buf, "\ny="))) sscanf(p + 3, "%f", &y);
    if ((p = strstr(buf, "\nw="))) sscanf(p + 3, "%f", &ww);
    if ((p = strstr(buf, "\nh="))) sscanf(p + 3, "%f", &hh);
    printf("fitted: x=%g y=%g w=%g h=%g\n", x, y, ww, hh);
    CHECK(x >= 0 && y >= 0 && ww <= 640 && hh <= 400 && x + ww <= 640 && y + hh <= 400);
  }

  // Offline: nothing drawn
  CHECK(ui_init());
  g_cs.state = AP_CSTATE_OFFLINE;
  clear(); frame("offline.ppm");
  ui_shutdown();

  SDL_GL_DestroyContext(ctx);
  SDL_DestroyWindow(g_win);
  SDL_Quit();
  printf("%d failed\n", fails);
  return fails;
}
