#include "runtime.h"

#ifndef ITERATIONS
#define ITERATIONS 10
#endif

#define EXPECTED 0x66862B7Fu
#define LENGTH   1024

static uint8_t data[LENGTH];
static uint32_t table[256];

static void build_table(void)
{
  for (uint32_t i = 0; i < 256; i++) {
    uint32_t c = i;
    for (int k = 0; k < 8; k++)
      c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
    table[i] = c;
  }
}

static uint32_t crc32(const uint8_t *p, uint32_t n)
{
  uint32_t c = 0xFFFFFFFFu;
  while (n--)
    c = table[(c ^ *p++) & 0xFF] ^ (c >> 8);
  return ~c;
}

__attribute__((noipa)) static uint32_t run(void)
{
  uint32_t seed = 0x12345678u;
  for (uint32_t i = 0; i < LENGTH; i++)
    data[i] = (uint8_t)(lcg_next(&seed) >> 24);
  build_table();
  return crc32(data, LENGTH);
}

int main(void)
{
  perf_t p;
  uint32_t errors = 0, result = 0;

  build_table();
  if (crc32((const uint8_t *)"123456789", 9) != 0xCBF43926u)
    errors++;

  perf_start(&p);
  for (int i = 0; i < ITERATIONS; i++) {
    result = run();
    errors += result != EXPECTED;
  }
  perf_stop(&p);

  return report("crc32", ITERATIONS, &p, result, EXPECTED, errors);
}
