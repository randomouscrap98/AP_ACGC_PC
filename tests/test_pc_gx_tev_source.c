// pc/src/pc_gx_tev_source.c: the const block of every shader seed key, written to tev_consts_c.txt. run.sh then
// compares it with pc/tools/gen_tev_variants.py --print-consts (the build-time Vulkan variants must get exactly
// the text GL's runtime variants get).
#include "test.h"
#include "../../pc/src/pc_gx_tev_source.c"
#include "pc_shader_seed.h"

int main(void) {
  FILE* f = fopen("tev_consts_c.txt", "wb");
  char buf[4096];

  CHECK(f != NULL);
  CHECK(PC_SHADER_SEED_KEY_SIZE == (int)sizeof(PCGXShaderKey));
  for (int i = 0; f && i < PC_SHADER_SEED_COUNT; i++) {
    PCGXShaderKey key;
    int n;
    memcpy(&key, pc_shader_seed_keys[i], sizeof(key));
    n = pc_gx_tev_const_block(buf, sizeof(buf), &key);
    CHECK(n > 0);
    if (n > 0) fprintf(f, "%s----\n", buf);
  }
  if (f) fclose(f);
  TEST_DONE();
}
