#include <stdint.h>

/*
 * The simulation testbenches stop when a word is written to the address of
 * the symbol "tohost". The value follows the riscv-tests convention:
 * (code << 1) | 1, so 1 means success. The startup file of the core usually
 * provides "tohost"; this weak definition only covers startups without it.
 */
__attribute__((weak, section(".tohost"), aligned(64)))
volatile uint32_t tohost[2];

void _exit(int code)
{
  tohost[0] = ((uint32_t)code << 1) | 1;
  for (;;)
    ;
}

void exit(int code)
{
  _exit(code);
}
