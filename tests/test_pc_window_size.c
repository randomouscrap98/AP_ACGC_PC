// pc/src/pc_window_size.c: stepping through the size list, wrapping, skipping too-big sizes, custom sizes.
#define SDL_MAIN_HANDLED
#include "test.h"
#include "../../pc/src/pc_window_size.c"

// SDL calls the file makes (only the pure step / list functions are tested)
SDL_Window* g_pc_window;
SDL_DisplayID SDL_GetDisplayForWindow(SDL_Window* win) { (void)win; return 0; }
SDL_DisplayID SDL_GetPrimaryDisplay(void) { return 0; }
bool SDL_GetDisplayUsableBounds(SDL_DisplayID i, SDL_Rect* r) { (void)i; (void)r; return false; }
bool SDL_GetWindowBordersSize(SDL_Window* win, int* t, int* l, int* b, int* r) {
  (void)win; (void)t; (void)l; (void)b; (void)r; return false;
}
SDL_WindowFlags SDL_GetWindowFlags(SDL_Window* win) { (void)win; return 0; }
bool SDL_RestoreWindow(SDL_Window* win) { (void)win; return true; }
bool SDL_SetWindowSize(SDL_Window* win, int w, int h) { (void)win; (void)w; (void)h; return true; }
bool SDL_SetWindowPosition(SDL_Window* win, int x, int y) { (void)win; (void)x; (void)y; return true; }

static int w, h;
static void step(int dir, int max_w, int max_h) { pc_window_size_step(&w, &h, dir, max_w, max_h); }
#define BIG 100000

static void test_listed(void) {
  w = 640; h = 480;
  step(+1, BIG, BIG); CHECK(w == 800 && h == 600);
  step(-1, BIG, BIG); CHECK(w == 640 && h == 480);
  step(-1, BIG, BIG); CHECK(w == 3840 && h == 2160); // wraps
  step(+1, BIG, BIG); CHECK(w == 640 && h == 480);
}

static void test_desktop_limit(void) {
  // 1920x1080 desktop minus a title bar: 1920x1080 itself no longer fits
  w = 1600; h = 900;
  step(+1, 1920, 1050); CHECK(w == 640 && h == 480); // wraps past every too-big size
  step(-1, 1920, 1050); CHECK(w == 1600 && h == 900);
  w = 1366; h = 768;
  step(+1, 1920, 1050); CHECK(w == 1600 && h == 900); // skips 1440x1080 (too tall)
}

static void test_custom(void) {
  w = 1000; h = 700; // area between 960x720 and 1024x768
  step(+1, BIG, BIG); CHECK(w == 1024 && h == 768);
  w = 1000; h = 700;
  step(-1, BIG, BIG); CHECK(w == 960 && h == 720);
  w = 5000; h = 3000; // bigger than all: right wraps to the smallest, left gives the biggest
  step(+1, BIG, BIG); CHECK(w == 640 && h == 480);
  w = 5000; h = 3000;
  step(-1, BIG, BIG); CHECK(w == 3840 && h == 2160);
}

static void test_nothing_fits(void) {
  w = 700; h = 500;
  step(+1, 600, 400); CHECK(w == 700 && h == 500);
}

int main(void) {
  test_listed();
  test_desktop_limit();
  test_custom();
  test_nothing_fits();
  TEST_DONE();
}
