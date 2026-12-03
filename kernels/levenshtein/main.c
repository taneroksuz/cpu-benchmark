#include "runtime.h"

#ifndef ITERATIONS
#define ITERATIONS 10
#endif

#define EXPECTED 0x04BA5F11u
#define LENGTH   64
#define PAIRS    4

static char s[LENGTH], t[LENGTH];
static uint16_t row[LENGTH + 1];

static uint32_t distance(const char *x, int nx, const char *y, int ny)
{
  for (int j = 0; j <= ny; j++)
    row[j] = (uint16_t)j;
  for (int i = 1; i <= nx; i++) {
    uint16_t diag = row[0];
    row[0] = (uint16_t)i;
    for (int j = 1; j <= ny; j++) {
      uint16_t up = row[j];
      uint16_t best = (uint16_t)(diag + (x[i - 1] != y[j - 1]));
      if (up + 1 < best)
        best = (uint16_t)(up + 1);
      if (row[j - 1] + 1 < best)
        best = (uint16_t)(row[j - 1] + 1);
      row[j] = best;
      diag = up;
    }
  }
  return row[ny];
}

__attribute__((noipa)) static uint32_t run(void)
{
  uint32_t seed = 0x13579BDFu;
  uint32_t acc = 0;
  for (int p = 0; p < PAIRS; p++) {
    for (int i = 0; i < LENGTH; i++) {
      s[i] = (char)('a' + (lcg_next(&seed) >> 30));
      t[i] = (char)('a' + (lcg_next(&seed) >> 30));
    }
    acc = acc * 131u + distance(s, LENGTH, t, LENGTH);
  }
  return acc;
}

int main(void)
{
  perf_t p;
  uint32_t errors = 0, result = 0;

  if (distance("kitten", 6, "sitting", 7) != 3)
    errors++;

  perf_start(&p);
  for (int i = 0; i < ITERATIONS; i++) {
    result = run();
    errors += result != EXPECTED;
  }
  perf_stop(&p);

  return report("levenshtein", ITERATIONS, &p, result, EXPECTED, errors);
}
