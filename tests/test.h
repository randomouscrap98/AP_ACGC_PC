// Tiny test helpers. Each test_*.c is its own exe; exit code = number of failures.
#ifndef TEST_H
#define TEST_H

#include <stdio.h>
#include <string.h>

static int t_fail = 0;
static int t_count = 0;

#define CHECK(cond) do { \
    t_count++; \
    if (!(cond)) { t_fail++; printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } \
  } while (0)

#define CHECK_STR(got, want) do { \
    t_count++; \
    if (strcmp((got), (want)) != 0) { \
      t_fail++; printf("  FAIL %s:%d: got \"%s\", want \"%s\"\n", __FILE__, __LINE__, (got), (want)); \
    } \
  } while (0)

#define TEST_DONE() do { \
    printf("  %d/%d passed\n", t_count - t_fail, t_count); \
    return t_fail; \
  } while (0)

#endif
