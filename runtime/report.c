#include "runtime.h"

void perf_start(perf_t *p)
{
  p->mtime = read_mtime();
  p->instret = read_instret();
  p->cycles = read_cycles();
}

void perf_stop(perf_t *p)
{
  uint64_t cycles = read_cycles();
  uint64_t instret = read_instret();
  uint64_t mtime = read_mtime();

  p->cycles = cycles - p->cycles;
  p->instret = instret - p->instret;
  p->mtime = mtime - p->mtime;
}

static void print_ratio(const char *label, uint64_t num, uint64_t den)
{
  uint32_t scaled = den ? (uint32_t)((num * 1000) / den) : 0;
  printf("%-12s: %u.%03u\n", label, (unsigned)(scaled / 1000), (unsigned)(scaled % 1000));
}

int report(const char *name, uint32_t iterations, const perf_t *p,
           uint32_t checksum, uint32_t expected, uint32_t errors)
{
  int pass = errors == 0 && checksum == expected;

  printf("\n");
  printf("%-12s: %s\n", "kernel", name);
  printf("%-12s: %u\n", "iterations", (unsigned)iterations);
  printf("%-12s: %llu\n", "cycles", (unsigned long long)p->cycles);
  printf("%-12s: %llu\n", "instret", (unsigned long long)p->instret);
  print_ratio("CPI", p->cycles, p->instret);
  print_ratio("IPC", p->instret, p->cycles);
  printf("%-12s: %llu\n", "cycles/iter", (unsigned long long)(p->cycles / (iterations ? iterations : 1)));
  printf("%-12s: %llu\n", "mtime ticks", (unsigned long long)p->mtime);
  printf("%-12s: 0x%08x\n", "checksum", (unsigned)checksum);
  printf("%-12s: 0x%08x\n", "expected", (unsigned)expected);
  printf("%-12s: %s\n", "result", pass ? "PASS" : "FAIL");

  return pass ? 0 : 1;
}
