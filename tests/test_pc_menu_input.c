// pc/src/pc_menu_input.c: menu actions from keys / pad buttons. Default bindings act like the old fixed
// Nintendo layout; swapped bindings (Xbox-style A bottom, B right) move confirm / cancel with them; bound
// D-pad / stick keys move; fixed fallbacks (arrows, Enter, Esc, D-pad, Back / Start) still work.
#include "test.h"
#include "../../pc/src/pc_menu_input.c"

PCKeybindings g_pc_keybindings;
PCPadBindings g_pc_padbindings;

static void defaults(void) {
  memset(&g_pc_keybindings, 0, sizeof(g_pc_keybindings));
  g_pc_keybindings.a = SDL_SCANCODE_SPACE;
  g_pc_keybindings.b = SDL_SCANCODE_LSHIFT;
  g_pc_keybindings.start = SDL_SCANCODE_RETURN;
  g_pc_keybindings.stick_up = SDL_SCANCODE_W;
  g_pc_keybindings.stick_down = SDL_SCANCODE_S;
  g_pc_keybindings.stick_left = SDL_SCANCODE_A;
  g_pc_keybindings.stick_right = SDL_SCANCODE_D;
  g_pc_keybindings.dpad_up = SDL_SCANCODE_I;
  g_pc_keybindings.dpad_down = SDL_SCANCODE_K;
  g_pc_keybindings.dpad_left = SDL_SCANCODE_J;
  g_pc_keybindings.dpad_right = SDL_SCANCODE_L;
  g_pc_padbindings.a = SDL_GAMEPAD_BUTTON_EAST;
  g_pc_padbindings.b = SDL_GAMEPAD_BUTTON_SOUTH;
  g_pc_padbindings.x = SDL_GAMEPAD_BUTTON_NORTH;
  g_pc_padbindings.y = SDL_GAMEPAD_BUTTON_WEST;
  g_pc_padbindings.start = SDL_GAMEPAD_BUTTON_START;
  g_pc_padbindings.dpad_up = SDL_GAMEPAD_BUTTON_DPAD_UP;
  g_pc_padbindings.dpad_down = SDL_GAMEPAD_BUTTON_DPAD_DOWN;
  g_pc_padbindings.dpad_left = SDL_GAMEPAD_BUTTON_DPAD_LEFT;
  g_pc_padbindings.dpad_right = SDL_GAMEPAD_BUTTON_DPAD_RIGHT;
  g_pc_padbindings.l = PC_PAD_AXIS_BIT | SDL_GAMEPAD_AXIS_LEFT_TRIGGER;
  g_pc_padbindings.r = PC_PAD_AXIS_BIT | SDL_GAMEPAD_AXIS_RIGHT_TRIGGER;
  g_pc_padbindings.z = SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER;
}

static pc_menu_action key(SDL_Keycode k, SDL_Scancode sc) { return pc_menu_input_key(k, sc); }

static void test_pad(void) {
  defaults();
  CHECK(pc_menu_input_pad_button(SDL_GAMEPAD_BUTTON_EAST) == PC_MENU_CONFIRM);
  CHECK(pc_menu_input_pad_button(SDL_GAMEPAD_BUTTON_SOUTH) == PC_MENU_CANCEL);
  CHECK(pc_menu_input_pad_button(SDL_GAMEPAD_BUTTON_BACK) == PC_MENU_CANCEL);
  CHECK(pc_menu_input_pad_button(SDL_GAMEPAD_BUTTON_START) == PC_MENU_CANCEL);
  CHECK(pc_menu_input_pad_button(SDL_GAMEPAD_BUTTON_DPAD_UP) == PC_MENU_UP);
  CHECK(pc_menu_input_pad_button(SDL_GAMEPAD_BUTTON_NORTH) == PC_MENU_NONE); // X does nothing
  // the report: A on the bottom, B on the right
  g_pc_padbindings.a = SDL_GAMEPAD_BUTTON_SOUTH;
  g_pc_padbindings.b = SDL_GAMEPAD_BUTTON_EAST;
  CHECK(pc_menu_input_pad_button(SDL_GAMEPAD_BUTTON_SOUTH) == PC_MENU_CONFIRM);
  CHECK(pc_menu_input_pad_button(SDL_GAMEPAD_BUTTON_EAST) == PC_MENU_CANCEL);
  // A on Start: confirms (binding before the fixed Start cancel)
  g_pc_padbindings.a = SDL_GAMEPAD_BUTTON_START;
  CHECK(pc_menu_input_pad_button(SDL_GAMEPAD_BUTTON_START) == PC_MENU_CONFIRM);
  CHECK(pc_menu_input_pad_button(SDL_GAMEPAD_BUTTON_SOUTH) == PC_MENU_NONE);
  // D-pad up bound to a face button moves; the physical D-pad still moves too; unbound B
  g_pc_padbindings.dpad_up = SDL_GAMEPAD_BUTTON_NORTH;
  g_pc_padbindings.b = PC_PAD_NONE;
  CHECK(pc_menu_input_pad_button(SDL_GAMEPAD_BUTTON_NORTH) == PC_MENU_UP);
  CHECK(pc_menu_input_pad_button(SDL_GAMEPAD_BUTTON_DPAD_UP) == PC_MENU_UP);
  CHECK(pc_menu_input_pad_button(SDL_GAMEPAD_BUTTON_EAST) == PC_MENU_NONE);
}

// L / R: default trigger axes, one tab per press; Z (RB by default) does nothing; L / R rebound to shoulders tab
static void test_tabs(void) {
  defaults();
  CHECK(pc_menu_input_pad_button(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) == PC_MENU_NONE);
  CHECK(pc_menu_input_pad_trigger(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 20000) == PC_MENU_TAB_RIGHT);
  CHECK(pc_menu_input_pad_trigger(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 32767) == PC_MENU_NONE); // held
  CHECK(pc_menu_input_pad_trigger(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 0) == PC_MENU_NONE);     // released
  CHECK(pc_menu_input_pad_trigger(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 20000) == PC_MENU_TAB_RIGHT);
  CHECK(pc_menu_input_pad_trigger(SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 5000) == PC_MENU_NONE);   // light press
  CHECK(pc_menu_input_pad_trigger(SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 20000) == PC_MENU_TAB_LEFT);
  g_pc_padbindings.l = SDL_GAMEPAD_BUTTON_LEFT_SHOULDER;
  g_pc_padbindings.r = SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER;
  CHECK(pc_menu_input_pad_button(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) == PC_MENU_TAB_LEFT);
  CHECK(pc_menu_input_pad_button(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) == PC_MENU_TAB_RIGHT);
  g_pc_keybindings.l = SDL_SCANCODE_Q;
  CHECK(key(SDLK_Q, SDL_SCANCODE_Q) == PC_MENU_TAB_LEFT);
  CHECK(key(SDLK_PAGEDOWN, SDL_SCANCODE_PAGEDOWN) == PC_MENU_TAB_RIGHT);
}

static void test_keys(void) {
  defaults();
  CHECK(key(SDLK_SPACE, SDL_SCANCODE_SPACE) == PC_MENU_CONFIRM);
  CHECK(key(SDLK_RETURN, SDL_SCANCODE_RETURN) == PC_MENU_CONFIRM);
  CHECK(key(SDLK_LSHIFT, SDL_SCANCODE_LSHIFT) == PC_MENU_CANCEL); // bound B
  CHECK(key(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE) == PC_MENU_CANCEL);
  CHECK(key(SDLK_UP, SDL_SCANCODE_UP) == PC_MENU_UP);
  CHECK(key(SDLK_W, SDL_SCANCODE_W) == PC_MENU_UP);
  CHECK(key(SDLK_K, SDL_SCANCODE_K) == PC_MENU_DOWN); // bound D-pad
  CHECK(key(SDLK_Q, SDL_SCANCODE_Q) == PC_MENU_NONE);
  // rebound: A = E, B = Q, left = F; the old keys fall back to their fixed meanings
  g_pc_keybindings.a = SDL_SCANCODE_E;
  g_pc_keybindings.b = SDL_SCANCODE_Q;
  g_pc_keybindings.stick_left = SDL_SCANCODE_F;
  CHECK(key(SDLK_E, SDL_SCANCODE_E) == PC_MENU_CONFIRM);
  CHECK(key(SDLK_Q, SDL_SCANCODE_Q) == PC_MENU_CANCEL);
  CHECK(key(SDLK_F, SDL_SCANCODE_F) == PC_MENU_LEFT);
  CHECK(key(SDLK_SPACE, SDL_SCANCODE_SPACE) == PC_MENU_CONFIRM); // fixed fallback
  CHECK(key(SDLK_LSHIFT, SDL_SCANCODE_LSHIFT) == PC_MENU_NONE);
  // A bound to W: confirms instead of moving up
  g_pc_keybindings.a = SDL_SCANCODE_W;
  CHECK(key(SDLK_W, SDL_SCANCODE_W) == PC_MENU_CONFIRM);
  // unknown scancode never matches an unbound (0) binding
  g_pc_keybindings.b = 0;
  CHECK(key(SDLK_UNKNOWN, SDL_SCANCODE_UNKNOWN) == PC_MENU_NONE);
}

int main(void) {
  test_pad();
  test_tabs();
  test_keys();
  TEST_DONE();
}
