#include "runtime.h"

#ifndef ITERATIONS
#define ITERATIONS 10
#endif

#define EXPECTED 0x0338D73Bu
#define LIMIT    32768

static uint32_t composite[LIMIT / 32];

__attribute__((noipa)) static uint32_t run(void)
{
  for (int i = 0; i < LIMIT / 32; i++)
    composite[i] = 0;
  composite[0] = 3;

  for (uint32_t i = 2; i * i < LIMIT; i++)
    if (!(composite[i >> 5] & (1u << (i & 31))))
      for (uint32_t j = i * i; j < LIMIT; j += i)
        composite[j >> 5] |= 1u << (j & 31);

  uint32_t count = 0, sum = 0;
  for (uint32_t i = 0; i < LIMIT; i++)
    if (!(composite[i >> 5] & (1u << (i & 31)))) {
      count++;
      sum += i;
    }
  return count == 3512 ? sum : 0;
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

  return report("sieve", ITERATIONS, &p, result, EXPECTED, errors);
}
