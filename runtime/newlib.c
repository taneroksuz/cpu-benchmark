#include <stddef.h>
#include <stdint.h>
#include <sys/stat.h>
#include "platform.h"

/*
 * System call stubs for newlib. They are only linked when a program uses a
 * newlib function that needs them (malloc, stdio, ...).
 */

extern char _end[];

static char *heap_top;

void *_sbrk(ptrdiff_t incr)
{
  char *sp;
  __asm__ __volatile__ ("mv %0, sp" : "=r"(sp));

  if (!heap_top)
    heap_top = _end;
  if (heap_top + incr > sp - 1024)
    return (void *)-1;

  char *prev = heap_top;
  heap_top += incr;
  return prev;
}

int _write(int fd, const void *buf, size_t len)
{
  const char *p = buf;
  (void)fd;
  for (size_t i = 0; i < len; i++)
    *(volatile uint8_t *)UART_DATA_ADDR = (uint8_t)p[i];
  return (int)len;
}

int _read(int fd, void *buf, size_t len)
{
  char *p = buf;
  (void)fd;
  for (size_t i = 0; i < len; i++) {
    p[i] = (char)*(volatile uint8_t *)UART_DATA_ADDR;
    if (p[i] == '\n')
      return (int)i + 1;
  }
  return (int)len;
}

int _close(int fd)
{
  (void)fd;
  return -1;
}

int _fstat(int fd, struct stat *st)
{
  (void)fd;
  st->st_mode = S_IFCHR;
  return 0;
}

int _isatty(int fd)
{
  return fd >= 0 && fd <= 2;
}

int _lseek(int fd, int offset, int whence)
{
  (void)fd;
  (void)offset;
  (void)whence;
  return 0;
}

int _kill(int pid, int sig)
{
  (void)pid;
  (void)sig;
  return -1;
}

int _getpid(void)
{
  return 1;
}
