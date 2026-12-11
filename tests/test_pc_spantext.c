// pc/src/pc_spantext.c: colored pieces, line breaks (newline = 1 line down, PC_SPAN_GAPLINE = 1.5 lines,
// a new line after half a line of empty space; PC_SPAN_RULELINE the same plus a thin line in the gap),
// height, widest line. Drawing runs against recording stubs;
// every character is 8 units wide.
#include "test.h"
#include "../../pc/src/pc_spantext.c"
#include "game.h"

typedef struct { char s[32]; f32 x, y; int r, g, b; } t_draw;
static t_draw t_drawn[16];
static int t_n;
static f32 t_box_h;
typedef struct { f32 x, y, w, h; uint32_t color; } t_rect;
static t_rect t_rects[4];
static int t_nrect;
void pc_menu_fill_rect(struct graph_s* graph, f32 x, f32 y, f32 w, f32 h, uint32_t color) {
  if (t_nrect < 4) {
    t_rects[t_nrect].x = x;
    t_rects[t_nrect].y = y;
    t_rects[t_nrect].w = w;
    t_rects[t_nrect].h = h;
    t_rects[t_nrect].color = color;
    t_nrect++;
  }
}

int pc_text_width(const char* s) { return 8 * (int)strlen(s); }
void pc_menu_fixtext(char* text) {}
void pc_menu_dim_box(struct graph_s* graph, f32 x, f32 y, f32 w, f32 h, f32 radius, int alpha) { t_box_h = h; }
void pc_text_draw(struct game_s* game, const char* s, f32 x, f32 y, int r, int g, int b, int a, f32 scale) {
  if (t_n < 16) {
    snprintf(t_drawn[t_n].s, sizeof(t_drawn[t_n].s), "%s", s);
    t_drawn[t_n].x = x;
    t_drawn[t_n].y = y;
    t_drawn[t_n].r = r;
    t_drawn[t_n].g = g;
    t_drawn[t_n].b = b;
    t_n++;
  }
}

static GAME t_game;

static void test_lines(void) {
  const f32 line = PC_SPAN_FONTHEIGHT;
  t_n = 0;
  f32 w = pc_span_draw(&t_game, "ab\ncd" AP_CTRL_GOLD "e" PC_SPAN_GAPLINE "f", 10, 20, 1.0f);
  CHECK(t_n == 4);
  CHECK_STR(t_drawn[0].s, "ab");
  CHECK(t_drawn[0].x == 10 && t_drawn[0].y == 20);
  CHECK_STR(t_drawn[1].s, "cd");
  CHECK(t_drawn[1].x == 10 && t_drawn[1].y == 20 + line);
  // a color code splits the line into pieces, same y
  CHECK_STR(t_drawn[2].s, "e");
  CHECK(t_drawn[2].x == 26 && t_drawn[2].y == 20 + line);
  CHECK(t_drawn[2].r == 0xFF && t_drawn[2].g == 0xD7 && t_drawn[2].b == 0x00);
  // the gap line: a full line plus half a line of space, so it never overlaps the line above
  CHECK_STR(t_drawn[3].s, "f");
  CHECK(t_drawn[3].x == 10 && t_drawn[3].y == 20 + line * 2.5f);
  CHECK(t_drawn[3].r == 0xFF && t_drawn[3].b == 0x00); // color carries over the break
  CHECK(w == 24);

  // height: 1 + 1 + 1.5 lines; the box matches it
  CHECK(pc_span_height("ab\ncd" PC_SPAN_GAPLINE "f", 1.0f) == line * 3.5f);
  pc_span_boxtext(&t_game, "a" PC_SPAN_GAPLINE "b", 0, 0, 1.0f);
  CHECK(t_box_h == line * 2.5f + PC_SPAN_PAD * 2);
}

// Rule line: same spacing as the gap line, a 1-unit line in the current color centered in the gap,
// as wide as the text (box padding not included), one font pixel thick
static void test_rule(void) {
  const f32 line = PC_SPAN_FONTHEIGHT;
  t_n = t_nrect = 0;
  pc_span_draw(&t_game, "abcd" AP_CTRL_GRAY PC_SPAN_RULELINE AP_CTRL_WHITE "ef", 10, 20, 1.0f);
  CHECK(t_n == 2 && t_nrect == 1);
  CHECK(t_drawn[1].y == 20 + line * 1.5f); // same as the gap line
  CHECK(t_drawn[1].r == 0xFF);             // white again after the rule
  CHECK(t_rects[0].x == 10 && t_rects[0].w == 32);
  CHECK(t_rects[0].y + t_rects[0].h * 0.5f == 20 + line * 1.25f); // between the two lines
  CHECK(t_rects[0].h == PC_SPAN_RULE_THICK);
  CHECK(t_rects[0].color == 0x777777FF);
  CHECK(pc_span_height("a" PC_SPAN_RULELINE "b", 1.0f) == line * 2.5f);

  t_nrect = 0;
  pc_span_boxtext(&t_game, "abcd" PC_SPAN_RULELINE "ef", 10, 20, 1.0f);
  CHECK(t_nrect == 1);
  CHECK(t_rects[0].x == 10 && t_rects[0].w == 32);
  CHECK(t_rects[0].color == 0xFFFFFFFF); // default white
  // half scale: half as thick, centered in the (half-size) gap
  t_nrect = 0;
  pc_span_boxtext(&t_game, "abcd" PC_SPAN_RULELINE "ef", 10, 20, 0.5f);
  CHECK(t_nrect == 1 && t_rects[0].h == PC_SPAN_RULE_THICK * 0.5f && t_rects[0].w == 16);
  CHECK(t_rects[0].y + t_rects[0].h * 0.5f == 20 + line * 0.5f * 1.25f);
  // measuring draws nothing
  t_nrect = 0;
  pc_span_width("a" PC_SPAN_RULELINE "b", 1.0f);
  CHECK(t_nrect == 0);
}

int main(void) {
  test_lines();
  test_rule();
  TEST_DONE();
}
