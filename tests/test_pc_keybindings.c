// pc/src/pc_keybindings.c: Nintendo face positions by default, one-time move of old (version 1) defaults.
#include "test.h"
#include "../../pc/src/pc_keybindings.c"

// SDL stubs: only the face buttons and start matter here
static const char* s_btn[] = { "a", "b", "x", "y" }; // SOUTH, EAST, WEST, NORTH
SDL_GamepadButton SDL_GetGamepadButtonFromString(const char* s) {
  for (int i = 0; i < 4; i++) if (strcmp(s, s_btn[i]) == 0) return (SDL_GamepadButton)i;
  if (strcmp(s, "start") == 0) return SDL_GAMEPAD_BUTTON_START;
  return SDL_GAMEPAD_BUTTON_INVALID;
}
const char* SDL_GetGamepadStringForButton(SDL_GamepadButton b) {
  if (b >= 0 && b < 4) return s_btn[b];
  return b == SDL_GAMEPAD_BUTTON_START ? "start" : "other";
}
SDL_GamepadAxis SDL_GetGamepadAxisFromString(const char* s) { (void)s; return SDL_GAMEPAD_AXIS_INVALID; }
const char* SDL_GetGamepadStringForAxis(SDL_GamepadAxis a) { (void)a; return "axis"; }
SDL_Scancode SDL_GetScancodeFromName(const char* s) { (void)s; return SDL_SCANCODE_A; }
const char* SDL_GetScancodeName(SDL_Scancode sc) { (void)sc; return "A"; }
int SDL_strcasecmp(const char* a, const char* b) { return _stricmp(a, b); }

static void write_file(const char* text) {
  FILE* f = fopen(KEYBINDINGS_FILE, "w");
  fputs(text, f);
  fclose(f);
}

static int file_has(const char* text) {
  static char buf[8192];
  FILE* f = fopen(KEYBINDINGS_FILE, "r");
  size_t n = fread(buf, 1, sizeof(buf) - 1, f);
  fclose(f);
  buf[n] = 0;
  return strstr(buf, text) != NULL;
}

static void test_new_file(void) {
  remove(KEYBINDINGS_FILE);
  pc_keybindings_load();
  CHECK(g_pc_padbindings.a == SDL_GAMEPAD_BUTTON_EAST);
  CHECK(g_pc_padbindings.b == SDL_GAMEPAD_BUTTON_SOUTH);
  CHECK(g_pc_padbindings.x == SDL_GAMEPAD_BUTTON_NORTH);
  CHECK(g_pc_padbindings.y == SDL_GAMEPAD_BUTTON_WEST);
  CHECK(file_has("Version = 2"));
}

static void test_old_defaults_move(void) {
  write_file("[Gamepad]\nPad_A = a\nPad_B = b\nPad_X = x\nPad_Y = y\nPad_Start = start\n");
  pc_keybindings_load();
  CHECK(g_pc_padbindings.a == SDL_GAMEPAD_BUTTON_EAST);
  CHECK(g_pc_padbindings.b == SDL_GAMEPAD_BUTTON_SOUTH);
  CHECK(g_pc_padbindings.x == SDL_GAMEPAD_BUTTON_NORTH);
  CHECK(g_pc_padbindings.y == SDL_GAMEPAD_BUTTON_WEST);
  CHECK(file_has("Version = 2"));
  CHECK(file_has("Pad_A = b"));
}

static void test_old_custom_kept(void) {
  write_file("[Gamepad]\nPad_A = b\nPad_B = a\nPad_X = x\nPad_Y = y\n"); // already swapped by hand
  pc_keybindings_load();
  CHECK(g_pc_padbindings.a == SDL_GAMEPAD_BUTTON_EAST);
  CHECK(g_pc_padbindings.b == SDL_GAMEPAD_BUTTON_SOUTH);
  CHECK(g_pc_padbindings.x == SDL_GAMEPAD_BUTTON_WEST);
  CHECK(g_pc_padbindings.y == SDL_GAMEPAD_BUTTON_NORTH);
  CHECK(file_has("Version = 2"));
}

static void test_v2_not_moved_again(void) {
  // a version 2 file that chose the bottom-A layout keeps it
  write_file("Version = 2\n[Gamepad]\nPad_A = a\nPad_B = b\nPad_X = x\nPad_Y = y\n");
  pc_keybindings_load();
  CHECK(g_pc_padbindings.a == SDL_GAMEPAD_BUTTON_SOUTH);
  CHECK(g_pc_padbindings.b == SDL_GAMEPAD_BUTTON_EAST);
  CHECK(g_pc_padbindings.x == SDL_GAMEPAD_BUTTON_WEST);
  CHECK(g_pc_padbindings.y == SDL_GAMEPAD_BUTTON_NORTH);
}

int main(void) {
  test_new_file();
  test_old_defaults_move();
  test_old_custom_kept();
  test_v2_not_moved_again();
  remove(KEYBINDINGS_FILE);
  TEST_DONE();
}
