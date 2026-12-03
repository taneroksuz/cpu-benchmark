#include "runtime.h"

#ifndef ITERATIONS
#define ITERATIONS 10
#endif

#define EXPECTED 0xF9AC705Bu
#define WORDS    512

static uint32_t words[WORDS];

static inline uint32_t rol(uint32_t x, uint32_t n)
{
  return (x << (n & 31)) | (x >> ((32 - n) & 31));
}

__attribute__((noipa)) static uint32_t run(void)
{
  uint32_t seed = 0x2468ACE0u;
  for (int i = 0; i < WORDS; i++)
    words[i] = lcg_next(&seed);

  uint32_t acc = 0, lo = 0xFFFFFFFFu, hi = 0;
  for (int i = 0; i < WORDS; i++) {
    uint32_t x = words[i];
    acc += (uint32_t)__builtin_popcount(x);
    acc += (uint32_t)__builtin_clz(x | 1);
    acc += (uint32_t)__builtin_ctz(x | 0x80000000u);
    acc ^= rol(x, acc) + __builtin_bswap32(x);
    acc += (x & ~acc) ^ (x | ~words[(i + 1) & (WORDS - 1)]);
    lo = x < lo ? x : lo;
    hi = (int32_t)x > (int32_t)hi ? x : hi;
    acc ^= (uint32_t)(x >> 7) + ((x << 3) | (acc & 7)) + (uint32_t)((int32_t)x >> 13);
  }
  return acc ^ lo ^ hi;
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

  return report("bitops", ITERATIONS, &p, result, EXPECTED, errors);
}
