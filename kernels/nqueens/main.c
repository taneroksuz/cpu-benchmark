#include "runtime.h"

#ifndef ITERATIONS
#define ITERATIONS 10
#endif

#define EXPECTED 0x005C0809u
#define QUEENS   8

static uint32_t visited;

static uint32_t place(uint32_t cols, uint32_t left, uint32_t right)
{
  const uint32_t all = (1u << QUEENS) - 1;
  visited++;
  if (cols == all)
    return 1;

  uint32_t free = all & ~(cols | left | right);
  uint32_t found = 0;
  while (free) {
    uint32_t bit = free & (0u - free);
    free ^= bit;
    found += place(cols | bit, (left | bit) << 1, (right | bit) >> 1);
  }
  return found;
}

__attribute__((noipa)) static uint32_t run(void)
{
  visited = 0;
  uint32_t solutions = place(0, 0, 0);
  return solutions == 92 ? (solutions << 16) ^ visited : 0;
}

int main(void)
{
  perf_t p;
  uint32_t errors = 0, result = 0;

  perf_start(&p);
  for (int i = 0; i < ITERATIONS; i++) {
    result = run();
    errors += result != EXPECTED;
  }
  perf_stop(&p);

  return report("nqueens", ITERATIONS, &p, result, EXPECTED, errors);
}
