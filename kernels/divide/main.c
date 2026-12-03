#include "runtime.h"

#ifndef ITERATIONS
#define ITERATIONS 10
#endif

#define EXPECTED 0x92D1ACD1u
#define PAIRS    256

static uint32_t gcd(uint32_t x, uint32_t y)
{
  while (y) {
    uint32_t t = x % y;
    x = y;
    y = t;
  }
  return x;
}

static uint32_t powmod(uint32_t base, uint32_t exp, uint32_t mod)
{
  uint32_t r = 1 % mod;
  base %= mod;
  while (exp) {
    if (exp & 1)
      r = r * base % mod;
    base = base * base % mod;
    exp >>= 1;
  }
  return r;
}

__attribute__((noipa)) static uint32_t run(void)
{
  uint32_t seed = 0x31415926u;
  uint32_t acc = 0;
  for (int i = 0; i < PAIRS; i++) {
    uint32_t x = lcg_next(&seed);
    uint32_t y = (lcg_next(&seed) >> (x & 15)) | 1;
    int32_t sx = (int32_t)x;
    int32_t sy = (x & 1) ? -(int32_t)((y >> 1) | 2) : (int32_t)((y >> 1) | 2);
    acc += x / y + x % y;
    acc ^= (uint32_t)(sx / sy) + (uint32_t)(sx % sy);
    acc += gcd(x >> 16, y & 0xFFFF);
    acc ^= powmod(x & 0xFFFF, y & 0xFF, (y & 0x7FFF) | 3);
  }
  return acc;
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

  return report("divide", ITERATIONS, &p, result, EXPECTED, errors);
}
