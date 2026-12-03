#ifndef COUNTERS_H
#define COUNTERS_H

#include <stdint.h>
#include "platform.h"

#if __riscv_xlen == 32

#define COUNTER64(lo, hi) ({ uint32_t __h, __l, __h2; \
  do { \
    __asm__ __volatile__ ("csrr %0, " #hi : "=r"(__h)); \
    __asm__ __volatile__ ("csrr %0, " #lo : "=r"(__l)); \
    __asm__ __volatile__ ("csrr %0, " #hi : "=r"(__h2)); \
  } while (__h != __h2); \
  ((uint64_t)__h << 32) | __l; })

static inline uint64_t read_cycles(void)  { return COUNTER64(mcycle, mcycleh); }
static inline uint64_t read_instret(void) { return COUNTER64(minstret, minstreth); }

static inline uint64_t read_mtime(void)
{
  volatile uint32_t *mtime = (volatile uint32_t *)MTIME_ADDR;
  uint32_t hi, lo;
  do {
    hi = mtime[1];
    lo = mtime[0];
  } while (hi != mtime[1]);
  return ((uint64_t)hi << 32) | lo;
}

#else

static inline uint64_t read_cycles(void)
{
  uint64_t v;
  __asm__ __volatile__ ("csrr %0, mcycle" : "=r"(v));
  return v;
}

static inline uint64_t read_instret(void)
{
  uint64_t v;
  __asm__ __volatile__ ("csrr %0, minstret" : "=r"(v));
  return v;
}

static inline uint64_t read_mtime(void)
{
  return *(volatile uint64_t *)MTIME_ADDR;
}

#endif

#endif
