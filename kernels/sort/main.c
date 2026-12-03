#include "runtime.h"

#ifndef ITERATIONS
#define ITERATIONS 10
#endif

#define EXPECTED 0x91683F26u
#define COUNT    256

static int32_t values[COUNT];

static void insertion(int32_t *a, int n)
{
  for (int i = 1; i < n; i++) {
    int32_t v = a[i];
    int j = i - 1;
    while (j >= 0 && a[j] > v) {
      a[j + 1] = a[j];
      j--;
    }
    a[j + 1] = v;
  }
}

static void quicksort(int32_t *a, int n)
{
  while (n > 12) {
    int32_t x = a[0], y = a[n / 2], z = a[n - 1];
    int32_t pivot = x < y ? (y < z ? y : (x < z ? z : x)) : (x < z ? x : (y < z ? z : y));
    int i = 0, j = n - 1;
    for (;;) {
      while (a[i] < pivot)
        i++;
      while (a[j] > pivot)
        j--;
      if (i >= j)
        break;
      int32_t t = a[i];
      a[i] = a[j];
      a[j] = t;
      i++;
      j--;
    }
    if (j + 1 < n - j - 1) {
      quicksort(a, j + 1);
      a += j + 1;
      n -= j + 1;
    } else {
      quicksort(a + j + 1, n - j - 1);
      n = j + 1;
    }
  }
  insertion(a, n);
}

__attribute__((noipa)) static uint32_t run(void)
{
  uint32_t seed = 0xDEADBEEFu;
  for (int i = 0; i < COUNT; i++)
    values[i] = (int32_t)lcg_next(&seed);

  quicksort(values, COUNT);

  uint32_t sum = 0;
  for (int i = 0; i < COUNT; i++) {
    if (i && values[i - 1] > values[i])
      return 0;
    sum = sum * 31u + (uint32_t)values[i];
  }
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

  return report("sort", ITERATIONS, &p, result, EXPECTED, errors);
}
