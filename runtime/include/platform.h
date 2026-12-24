#ifndef PLATFORM_H
#define PLATFORM_H

/*
 * SoC memory map shared by the rv-* cores. Every value can be overridden
 * from the command line (e.g. EXTRA_CFLAGS=-DUART_DATA_ADDR=0x...).
 */

#ifndef UART_DATA_ADDR
#define UART_DATA_ADDR  0x03001000UL
#endif

#define UART_STATUS_ADDR (UART_DATA_ADDR + 4)

#ifndef CLIC_BASE
#define CLIC_BASE       0x02010000UL
#endif

#define CLIC_CLAIM_ADDR (CLIC_BASE + 0x0CUL)

#ifndef CLINT_BASE
#define CLINT_BASE      0x02000000UL
#endif

#define MTIMECMP_ADDR   (CLINT_BASE + 0x4000UL)
#define MTIME_ADDR      (CLINT_BASE + 0xBFF8UL)

#ifndef RTC_FREQ_HZ
#define RTC_FREQ_HZ     1000000UL
#endif

#ifndef CPU_FREQ_HZ
#define CPU_FREQ_HZ     25000000UL
#endif

#endif
