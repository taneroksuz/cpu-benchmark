#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include "platform.h"

typedef struct {
  char *buf;
  size_t size;
  size_t len;
} sink_t;

static void uart_put(char c)
{
  *(volatile uint8_t *)UART_DATA_ADDR = (uint8_t)c;
}

static void emit(sink_t *s, char c)
{
  if (s->buf) {
    if (s->len + 1 < s->size)
      s->buf[s->len] = c;
  } else {
    uart_put(c);
  }
  s->len++;
}

static void emit_pad(sink_t *s, char c, int n)
{
  while (n-- > 0)
    emit(s, c);
}

enum {
  F_LEFT  = 1,
  F_ZERO  = 2,
  F_PLUS  = 4,
  F_SPACE = 8,
  F_ALT   = 16,
};

static void emit_number(sink_t *s, unsigned long long v, int neg, unsigned base,
                        int upper, int flags, int width, int prec)
{
  const char *digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";
  char tmp[24];
  int n = 0;

  if (base == 10 && v <= 0xffffffffull) {
    uint32_t w = (uint32_t)v;
    do {
      tmp[n++] = digits[w % 10];
      w /= 10;
    } while (w);
  } else {
    unsigned shift = base == 16 ? 4 : base == 8 ? 3 : 0;
    if (shift) {
      do {
        tmp[n++] = digits[v & (base - 1)];
        v >>= shift;
      } while (v);
    } else {
      do {
        tmp[n++] = digits[v % base];
        v /= base;
      } while (v);
    }
  }

  if (prec == 0 && n == 1 && tmp[0] == '0')
    n = 0;

  char sign = neg ? '-' : (flags & F_PLUS) ? '+' : (flags & F_SPACE) ? ' ' : 0;
  const char *prefix = (flags & F_ALT) && base == 16 ? (upper ? "0X" : "0x") : "";
  int prefix_len = (flags & F_ALT) && base == 16 ? 2 : 0;

  int zeros = prec > n ? prec - n : 0;
  int body = n + zeros + (sign ? 1 : 0) + prefix_len;
  int pad = width > body ? width - body : 0;

  if ((flags & F_ZERO) && !(flags & F_LEFT) && prec < 0) {
    zeros += pad;
    pad = 0;
  }

  if (!(flags & F_LEFT))
    emit_pad(s, ' ', pad);
  if (sign)
    emit(s, sign);
  while (*prefix)
    emit(s, *prefix++);
  emit_pad(s, '0', zeros);
  while (n)
    emit(s, tmp[--n]);
  if (flags & F_LEFT)
    emit_pad(s, ' ', pad);
}

static int format(sink_t *s, const char *fmt, va_list ap)
{
  while (*fmt) {
    if (*fmt != '%') {
      emit(s, *fmt++);
      continue;
    }
    fmt++;

    int flags = 0;
    for (;; fmt++) {
      if (*fmt == '-') flags |= F_LEFT;
      else if (*fmt == '0') flags |= F_ZERO;
      else if (*fmt == '+') flags |= F_PLUS;
      else if (*fmt == ' ') flags |= F_SPACE;
      else if (*fmt == '#') flags |= F_ALT;
      else break;
    }

    int width = 0;
    if (*fmt == '*') {
      width = va_arg(ap, int);
      if (width < 0) {
        flags |= F_LEFT;
        width = -width;
      }
      fmt++;
    } else {
      while (*fmt >= '0' && *fmt <= '9')
        width = width * 10 + (*fmt++ - '0');
    }

    int prec = -1;
    if (*fmt == '.') {
      fmt++;
      prec = 0;
      if (*fmt == '*') {
        prec = va_arg(ap, int);
        fmt++;
      } else {
        while (*fmt >= '0' && *fmt <= '9')
          prec = prec * 10 + (*fmt++ - '0');
      }
    }

    int size = 0;
    if (*fmt == 'l') {
      size = 1;
      if (*++fmt == 'l') {
        size = 2;
        fmt++;
      }
    } else if (*fmt == 'z' || *fmt == 't') {
      size = sizeof(size_t) == 8 ? 2 : 1;
      fmt++;
    } else if (*fmt == 'h') {
      fmt++;
      if (*fmt == 'h')
        fmt++;
    }

    char c = *fmt++;
    switch (c) {
    case 'd':
    case 'i': {
      long long v = size == 2 ? va_arg(ap, long long)
                  : size == 1 ? va_arg(ap, long) : va_arg(ap, int);
      unsigned long long m = v < 0 ? 0ull - (unsigned long long)v : (unsigned long long)v;
      emit_number(s, m, v < 0, 10, 0, flags, width, prec);
      break;
    }
    case 'u':
    case 'x':
    case 'X':
    case 'o': {
      unsigned long long v = size == 2 ? va_arg(ap, unsigned long long)
                           : size == 1 ? va_arg(ap, unsigned long) : va_arg(ap, unsigned);
      unsigned base = c == 'u' ? 10 : c == 'o' ? 8 : 16;
      emit_number(s, v, 0, base, c == 'X', flags & ~(F_PLUS | F_SPACE), width, prec);
      break;
    }
    case 'p':
      emit_number(s, (uintptr_t)va_arg(ap, void *), 0, 16, 0, F_ALT, width, prec);
      break;
    case 'c': {
      int pad = width > 1 ? width - 1 : 0;
      if (!(flags & F_LEFT))
        emit_pad(s, ' ', pad);
      emit(s, (char)va_arg(ap, int));
      if (flags & F_LEFT)
        emit_pad(s, ' ', pad);
      break;
    }
    case 's': {
      const char *str = va_arg(ap, const char *);
      if (!str)
        str = "(null)";
      int len = 0;
      while (str[len] && (prec < 0 || len < prec))
        len++;
      int pad = width > len ? width - len : 0;
      if (!(flags & F_LEFT))
        emit_pad(s, ' ', pad);
      for (int i = 0; i < len; i++)
        emit(s, str[i]);
      if (flags & F_LEFT)
        emit_pad(s, ' ', pad);
      break;
    }
    case '%':
      emit(s, '%');
      break;
    case 0:
      fmt--;
      break;
    default:
      emit(s, '%');
      emit(s, c);
      break;
    }
  }

  if (s->buf && s->size)
    s->buf[s->len < s->size ? s->len : s->size - 1] = 0;

  return (int)s->len;
}

int putchar(int c)
{
  uart_put((char)c);
  return (unsigned char)c;
}

int puts(const char *str)
{
  while (*str)
    uart_put(*str++);
  uart_put('\n');
  return 1;
}

int vprintf(const char *fmt, va_list ap)
{
  sink_t s = { 0, 0, 0 };
  return format(&s, fmt, ap);
}

int printf(const char *fmt, ...)
{
  va_list ap;
  va_start(ap, fmt);
  int n = vprintf(fmt, ap);
  va_end(ap);
  return n;
}

int vsnprintf(char *buf, size_t size, const char *fmt, va_list ap)
{
  sink_t s = { buf, size, 0 };
  return format(&s, fmt, ap);
}

int snprintf(char *buf, size_t size, const char *fmt, ...)
{
  va_list ap;
  va_start(ap, fmt);
  int n = vsnprintf(buf, size, fmt, ap);
  va_end(ap);
  return n;
}

int sprintf(char *buf, const char *fmt, ...)
{
  va_list ap;
  va_start(ap, fmt);
  int n = vsnprintf(buf, (size_t)-1 >> 1, fmt, ap);
  va_end(ap);
  return n;
}
