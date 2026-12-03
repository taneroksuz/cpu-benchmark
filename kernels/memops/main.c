#include "runtime.h"

#ifndef ITERATIONS
#define ITERATIONS 10
#endif

#define EXPECTED 0x843C0468u
#define BYTES    2048

static uint32_t src[BYTES / 4], dst[BYTES / 4];

static void copy_words(uint32_t *d, const uint32_t *s, int n)
{
  for (int i = 0; i < n; i += 4) {
    uint32_t a = s[i], b = s[i + 1], c = s[i + 2], e = s[i + 3];
    d[i] = a;
    d[i + 1] = b;
    d[i + 2] = c;
    d[i + 3] = e;
  }
}

static void copy_bytes(uint8_t *d, const uint8_t *s, int n)
{
  for (int i = 0; i < n; i++)
    d[i] = s[i];
}

static void copy_halves(uint16_t *d, const uint16_t *s, int n)
{
  for (int i = 0; i < n; i++)
    d[i] = s[i];
}

static void fill(uint32_t *d, uint32_t v, int n)
{
  for (int i = 0; i < n; i++)
    d[i] = v;
}

static uint32_t fold(const uint8_t *p, int n)
{
  uint32_t h = 2166136261u;
  for (int i = 0; i < n; i++)
    h = (h ^ p[i]) * 16777619u;
  return h;
}

__attribute__((noipa)) static uint32_t run(void)
{
  uint32_t seed = 0x600DCAFEu;
  uint32_t acc = 0;
  for (int i = 0; i < BYTES / 4; i++)
    src[i] = lcg_next(&seed);

  fill(dst, 0xA5A5A5A5u, BYTES / 4);
  copy_words(dst, src, BYTES / 4);
  acc ^= fold((const uint8_t *)dst, BYTES);

  copy_bytes((uint8_t *)dst + 3, (const uint8_t *)src + 1, BYTES - 4);
  acc ^= fold((const uint8_t *)dst, BYTES);

  copy_halves((uint16_t *)dst + 1, (const uint16_t *)src, BYTES / 2 - 1);
  acc ^= fold((const uint8_t *)dst, BYTES);

  for (int i = 0; i < BYTES / 4; i++)
    acc += dst[i] ^ src[BYTES / 4 - 1 - i];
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

  return report("memops", ITERATIONS, &p, result, EXPECTED, errors);
}
