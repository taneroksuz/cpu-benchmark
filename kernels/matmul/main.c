#include "runtime.h"

#ifndef ITERATIONS
#define ITERATIONS 10
#endif

#define EXPECTED 0x0FA7BC8Bu
#define N        16

static int32_t a[N][N], b[N][N], c[N][N];

__attribute__((noipa)) static uint32_t run(void)
{
  uint32_t seed = 0x00ABCDEFu;
  for (int i = 0; i < N; i++)
    for (int j = 0; j < N; j++) {
      a[i][j] = (int32_t)(lcg_next(&seed) >> 20) - 2048;
      b[i][j] = (int32_t)(lcg_next(&seed) >> 20) - 2048;
    }

  for (int i = 0; i < N; i++)
    for (int j = 0; j < N; j++) {
      int32_t acc = 0;
      for (int k = 0; k < N; k++)
        acc += a[i][k] * b[k][j];
      c[i][j] = acc;
    }

  uint32_t sum = 0;
  for (int i = 0; i < N; i++)
    for (int j = 0; j < N; j++)
      sum = (sum ^ (uint32_t)c[i][j]) * 0x01000193u;
  return sum;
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

  return report("matmul", ITERATIONS, &p, result, EXPECTED, errors);
}
