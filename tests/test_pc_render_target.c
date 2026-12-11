// pc/src/pc_render_target.c: render size per window size and render_scale setting.
#include "test.h"
#include "../../pc/src/pc_render_target.c"
#include "../../pc/lib/glad/src/gl.c" // GL entry points the file references (never called here)

PCSettings g_pc_settings;
int g_pc_window_w, g_pc_window_h, g_pc_verbose;
void pc_screenshot_frame(unsigned int fbo, int w, int h) { (void)fbo; (void)w; (void)h; }

static int rw, rh;
static void size(int win_w, int win_h, int scale, int max_dim) {
  pc_render_target_size(win_w, win_h, scale, max_dim, &rw, &rh);
}

static void test_auto(void) {
  // round up to a whole multiple of 480 lines, width follows the window
  size(640, 480, PC_RENDER_SCALE_AUTO, 16384);
  CHECK(rw == 640 && rh == 480);
  size(1920, 1080, PC_RENDER_SCALE_AUTO, 16384);
  CHECK(rw == 2560 && rh == 1440);
  size(1440, 1080, PC_RENDER_SCALE_AUTO, 16384);
  CHECK(rw == 1920 && rh == 1440);
  size(1280, 960, PC_RENDER_SCALE_AUTO, 16384); // exact 2x stays 2x
  CHECK(rw == 1280 && rh == 960);
  size(1280, 961, PC_RENDER_SCALE_AUTO, 16384);
  CHECK(rh == 1440);
  size(3840, 2160, PC_RENDER_SCALE_AUTO, 16384); // 4K: 5x
  CHECK(rw == 4267 && rh == 2400);
  size(5120, 2880, PC_RENDER_SCALE_AUTO, 16384); // 6x cap
  CHECK(rw == 5120 && rh == 2880);
  size(7680, 4320, PC_RENDER_SCALE_AUTO, 16384); // past the cap: 6x, scaled up into the window
  CHECK(rw == 5120 && rh == 2880);
  size(400, 300, PC_RENDER_SCALE_AUTO, 16384); // small window: 1x
  CHECK(rw == 640 && rh == 480);
}

static void test_fixed_and_window(void) {
  size(1920, 1080, 2, 16384);
  CHECK(rw == 1707 && rh == 960);
  size(1920, 1080, 1, 16384);
  CHECK(rw == 853 && rh == 480);
  size(1920, 1080, 6, 16384);
  CHECK(rw == 5120 && rh == 2880);
  size(1920, 1080, 9, 16384); // bad value: clamped
  CHECK(rh == 2880);
  size(1920, 1080, PC_RENDER_SCALE_WINDOW, 16384);
  CHECK(rw == 1920 && rh == 1080);
}

static void test_integer(void) {
  // largest whole multiple of 640x480 that fits (the game's 4:3, presented 1:1 with bars)
  size(1920, 1080, PC_RENDER_SCALE_INTEGER, 16384);
  CHECK(rw == 1280 && rh == 960);
  size(1280, 960, PC_RENDER_SCALE_INTEGER, 16384); // exact 2x
  CHECK(rw == 1280 && rh == 960);
  size(1280, 959, PC_RENDER_SCALE_INTEGER, 16384);
  CHECK(rw == 640 && rh == 480);
  size(1279, 1080, PC_RENDER_SCALE_INTEGER, 16384); // tall window: width decides
  CHECK(rw == 640 && rh == 480);
  size(3840, 2160, PC_RENDER_SCALE_INTEGER, 16384); // 4K: 4x
  CHECK(rw == 2560 && rh == 1920);
  size(7680, 4320, PC_RENDER_SCALE_INTEGER, 16384); // past the cap: 6x
  CHECK(rw == 3840 && rh == 2880);
  size(400, 300, PC_RENDER_SCALE_INTEGER, 16384); // under 640x480: like Auto (1x, scaled down)
  CHECK(rw == 640 && rh == 480);
  size(600, 1080, PC_RENDER_SCALE_INTEGER, 16384); // narrower than 640: like Auto, window's aspect
  CHECK(rw == 800 && rh == 1440);
}

static void test_gpu_limit(void) {
  // 5120x2880 on a 4096 GPU: shrink both sides, keep the aspect
  size(1920, 1080, 6, 4096);
  CHECK(rw == 4096 && rh == 2304);
  size(1080, 1920, 6, 2048); // portrait 1620x2880: height is the long side
  CHECK(rw == 1152 && rh == 2048);
  size(0, 0, PC_RENDER_SCALE_AUTO, 16384); // no window size yet
  CHECK(rw == 640 && rh == 480);
}

int main(void) {
  test_auto();
  test_integer();
  test_fixed_and_window();
  test_gpu_limit();
  TEST_DONE();
}
