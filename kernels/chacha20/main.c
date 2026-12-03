#include "runtime.h"

#ifndef ITERATIONS
#define ITERATIONS 10
#endif

#define EXPECTED 0x0E90F0CDu
#define BLOCKS   4

static uint32_t buffer[16 * BLOCKS];

static inline uint32_t rol(uint32_t x, int n)
{
  return (x << n) | (x >> (32 - n));
}

#define QR(a, b, c, d) \
  a += b; d ^= a; d = rol(d, 16); \
  c += d; b ^= c; b = rol(b, 12); \
  a += b; d ^= a; d = rol(d, 8);  \
  c += d; b ^= c; b = rol(b, 7)

static void block(const uint32_t in[16], uint32_t out[16])
{
  uint32_t x[16];
  for (int i = 0; i < 16; i++)
    x[i] = in[i];
  for (int r = 0; r < 10; r++) {
    QR(x[0], x[4], x[8], x[12]);
    QR(x[1], x[5], x[9], x[13]);
    QR(x[2], x[6], x[10], x[14]);
    QR(x[3], x[7], x[11], x[15]);
    QR(x[0], x[5], x[10], x[15]);
    QR(x[1], x[6], x[11], x[12]);
    QR(x[2], x[7], x[8], x[13]);
    QR(x[3], x[4], x[9], x[14]);
  }
  for (int i = 0; i < 16; i++)
    out[i] = x[i] + in[i];
}

static void setup(uint32_t s[16], const uint32_t key[8], uint32_t counter, const uint32_t nonce[3])
{
  s[0] = 0x61707865; s[1] = 0x3320646e; s[2] = 0x79622d32; s[3] = 0x6b206574;
  for (int i = 0; i < 8; i++)
    s[4 + i] = key[i];
  s[12] = counter;
  s[13] = nonce[0]; s[14] = nonce[1]; s[15] = nonce[2];
}

static int self_test(void)
{
  uint32_t key[8], nonce[3] = { 0x09000000, 0x4a000000, 0x00000000 };
  uint32_t s[16], out[16];
  for (int i = 0; i < 8; i++)
    key[i] = (uint32_t)(4 * i) | (uint32_t)(4 * i + 1) << 8 | (uint32_t)(4 * i + 2) << 16 | (uint32_t)(4 * i + 3) << 24;
  setup(s, key, 1, nonce);
  block(s, out);
  return out[0] == 0xe4e7f110u && out[15] == 0x4e3c50a2u;
}

__attribute__((noipa)) static uint32_t run(void)
{
  uint32_t seed = 0x5EED0042u;
  uint32_t key[8], nonce[3], s[16], ks[16];
  for (int i = 0; i < 8; i++)
    key[i] = lcg_next(&seed);
  for (int i = 0; i < 3; i++)
    nonce[i] = lcg_next(&seed);
  for (int i = 0; i < 16 * BLOCKS; i++)
    buffer[i] = lcg_next(&seed);

  uint32_t sum = 0;
  for (int b = 0; b < BLOCKS; b++) {
    setup(s, key, (uint32_t)b, nonce);
    block(s, ks);
    for (int i = 0; i < 16; i++) {
      buffer[16 * b + i] ^= ks[i];
      sum = rol(sum, 5) ^ buffer[16 * b + i];
    }
  }
  return sum;
}

int main(void)
{
  perf_t p;
  uint32_t errors = 0, result = 0;

  if (!self_test())
    errors++;

  perf_start(&p);
  for (int i = 0; i < ITERATIONS; i++) {
    result = run();
    errors += result != EXPECTED;
  }
  perf_stop(&p);

  return report("chacha20", ITERATIONS, &p, result, EXPECTED, errors);
}
