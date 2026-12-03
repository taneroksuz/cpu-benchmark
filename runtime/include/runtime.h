#ifndef RUNTIME_H
#define RUNTIME_H

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include "counters.h"

int putchar(int c);
int puts(const char *s);
int printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
int vprintf(const char *fmt, va_list ap);
int snprintf(char *buf, size_t size, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

void exit(int code) __attribute__((noreturn));

typedef struct {
  uint64_t cycles;
  uint64_t instret;
  uint64_t mtime;
} perf_t;

void perf_start(perf_t *p);
void perf_stop(perf_t *p);

/*
 * Prints the standard report of a kernel and returns the value main()
 * should return: 0 when every iteration produced the expected checksum.
 */
int report(const char *name, uint32_t iterations, const perf_t *p,
           uint32_t checksum, uint32_t expected, uint32_t errors);

static inline uint32_t lcg_next(uint32_t *state)
{
  *state = *state * 1664525u + 1013904223u;
  return *state;
}

#endif
