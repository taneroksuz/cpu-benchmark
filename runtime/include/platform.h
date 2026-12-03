#ifndef PLATFORM_H
#define PLATFORM_H

/*
 * SoC memory map shared by the rv-* cores. Every value can be overridden
 * from the command line (e.g. EXTRA_CFLAGS=-DUART_TX_ADDR=0x...).
 */

#ifndef UART_TX_ADDR
#define UART_TX_ADDR    0x01000000UL
#endif

#ifndef UART_RX_ADDR
#define UART_RX_ADDR    0x01000010UL
#endif

#define UART_TX_IRQ_ADDR (UART_TX_ADDR + 8)
#define UART_RX_IRQ_ADDR (UART_RX_ADDR + 8)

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
