// Headless NES harness: the port's own fixNES glue (pc/src/pc_nes_fixnes.c, included below) without a window.
// Loads an iNES file, feeds player 1 input from an FCEUX .fm2 movie (optional), and prints watched RAM bytes
// whenever one of them changes. For probing RAM maps and, later, testing NES checks.
//
// usage: nes_harness.exe rom.nes [movie.fm2] [--frames N] [--watch 0770,075f,075c] [--every N]
//   --frames N  stop after N frames (default: end of the movie, or 600 without one)
//   --watch     hex RAM addresses ($0000-$07ff) to print on change
//   --every N   also print the watched bytes every N frames
// Build + run: tests/nes/run.sh (see there).
#include "../../pc/src/pc_nes_fixnes.c"

// What pc_nes_fixnes.c links against in the game: rendering and audio are never used here
int g_pc_window_w = 640;
int g_pc_window_h = 480;
int g_pc_profile_enabled = 0;
int pc_settings_get_nes_aspect(void) { return 0; }
void pc_profiler_add_count_texture_bind_slow(void) {}
void pc_gx_restore_after_nes(void) {}
void pc_gx_draw_pending(void) {}
void AIInitDMA(uint32_t addr, uint32_t size) { (void)addr; (void)size; }
int g_pc_render_w = 640;
int g_pc_render_h = 480;
PCGpuTexture pc_gpu_texture_create(int w, int h, PCGpuFormat f, const void *d, int n) { (void)w; (void)h; (void)f; (void)d; (void)n; return 1; }
void pc_gpu_texture_upload(PCGpuTexture t, int w, int h, PCGpuFormat f, const void *d, int n) { (void)t; (void)w; (void)h; (void)f; (void)d; (void)n; }
void pc_gpu_texture_set_sampler(PCGpuTexture t, PCGpuFilter f, PCGpuWrap s, PCGpuWrap w) { (void)t; (void)f; (void)s; (void)w; }
void pc_gpu_draw_texture(PCGpuTexture t, int x, int y, int w, int h, int tw, int th) { (void)t; (void)x; (void)y; (void)w; (void)h; (void)tw; (void)th; }

#define MAX_WATCH 16

static uint8_t *read_file(const char *path, int *size) {
  FILE *f = fopen(path, "rb");
  if (!f) return NULL;
  fseek(f, 0, SEEK_END);
  *size = (int)ftell(f);
  fseek(f, 0, SEEK_SET);
  uint8_t *data = malloc(*size + 1);
  if (fread(data, 1, *size, f) != (size_t)*size) { fclose(f); free(data); return NULL; }
  fclose(f);
  data[*size] = 0;
  return data;
}

// One fm2 input line: "|commands|RLDUTSBA|...". Returns 0 when it isn't an input line.
// Our buttons (pc_fixnes_set_input): bit0 A, 1 B, 2 Select, 3 Start, 4 Up, 5 Down, 6 Left, 7 Right.
static int parse_fm2_line(const char *line, int *commands, uint8_t *buttons) {
  if (line[0] != '|') return 0;
  *commands = atoi(line + 1);
  const char *pad = strchr(line + 1, '|');
  if (!pad) return 0;
  pad++;
  static const int bit_of_column[8] = {7, 6, 5, 4, 3, 2, 1, 0}; // R L D U T(start) S(select) B A
  *buttons = 0;
  for (int i = 0; i < 8 && pad[i] && pad[i] != '|'; i++) {
    if (pad[i] != '.' && pad[i] != ' ') *buttons |= 1 << bit_of_column[i];
  }
  return 1;
}

int main(int argc, char **argv) {
  const char *rom_path = NULL, *movie_path = NULL;
  int frames = -1, every = 0, nwatch = 0;
  unsigned watch[MAX_WATCH];
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    else if (!strcmp(argv[i], "--every") && i + 1 < argc) every = atoi(argv[++i]);
    else if (!strcmp(argv[i], "--watch") && i + 1 < argc) {
      for (char *tok = strtok(argv[++i], ","); tok && nwatch < MAX_WATCH; tok = strtok(NULL, ","))
        watch[nwatch++] = (unsigned)strtoul(tok, NULL, 16) & 0x7FF;
    }
    else if (!rom_path) rom_path = argv[i];
    else movie_path = argv[i];
  }
  if (!rom_path) { fprintf(stderr, "usage: nes_harness rom.nes [movie.fm2] [--frames N] [--watch a,b] [--every N]\n"); return 2; }

  int rom_size;
  uint8_t *rom = read_file(rom_path, &rom_size);
  if (!rom) { fprintf(stderr, "can't read %s\n", rom_path); return 2; }
  int movie_size = 0;
  char *movie = movie_path ? (char *)read_file(movie_path, &movie_size) : NULL;
  if (movie_path && !movie) { fprintf(stderr, "can't read %s\n", movie_path); return 2; }

  pc_fixnes_init(rom, rom_size);
  if (!fixnes_initialized) { fprintf(stderr, "fixNES init failed (mapper?)\n"); return 1; }
  if (frames < 0 && !movie) frames = 600;

  uint8_t last[MAX_WATCH];
  memset(last, 0xFF, sizeof(last));
  char *line = movie;
  int frame = 0;
  for (;;) {
    if (frames >= 0 && frame >= frames) break;
    uint8_t buttons = 0;
    if (movie) {
      // next input line (skips the header and blank lines); end of movie = stop
      int commands = 0, got = 0;
      while (line && *line && !got) {
        char *end = strchr(line, '\n');
        if (end) *end = 0;
        got = parse_fm2_line(line, &commands, &buttons);
        line = end ? end + 1 : NULL;
      }
      if (!got) break;
      if (commands & 1) pc_fixnes_reset();
      if (commands & 2) pc_fixnes_init(rom, rom_size);
    }
    pc_fixnes_set_input(buttons);
    pc_fixnes_frame();
    frame++;

    uint8_t *ram = memGetMainMem();
    int changed = 0;
    for (int i = 0; i < nwatch; i++) changed |= ram[watch[i]] != last[i];
    if (nwatch && (changed || (every && frame % every == 0))) {
      printf("frame %6d:", frame);
      for (int i = 0; i < nwatch; i++) {
        printf(" %04x=%02x", watch[i], ram[watch[i]]);
        last[i] = ram[watch[i]];
      }
      printf("\n");
    }
  }
  printf("done after %d frames\n", frame);
  return 0;
}
