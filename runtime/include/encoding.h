#ifndef ENCODING_H
#define ENCODING_H

/* Machine status register (mstatus) fields. */
#define MSTATUS_SIE   0x00000002
#define MSTATUS_MIE   0x00000008
#define MSTATUS_SPIE  0x00000020
#define MSTATUS_MPIE  0x00000080
#define MSTATUS_SPP   0x00000100
#define MSTATUS_VS    0x00000600
#define MSTATUS_MPP   0x00001800
#define MSTATUS_FS    0x00006000
#define MSTATUS_XS    0x00018000
#define MSTATUS_MPRV  0x00020000

/* Interrupt pending / enable bits (mip, mie). */
#define MIP_MSIP      0x00000008
#define MIP_MTIP      0x00000080
#define MIP_MEIP      0x00000800

/* mcause values for interrupts (without the interrupt flag). */
#define IRQ_M_SOFT    3
#define IRQ_M_TIMER   7
#define IRQ_M_EXT     11

/* mcause values for synchronous exceptions. */
#define CAUSE_MISALIGNED_FETCH    0
#define CAUSE_FETCH_ACCESS        1
#define CAUSE_ILLEGAL_INSTRUCTION 2
#define CAUSE_BREAKPOINT          3
#define CAUSE_MISALIGNED_LOAD     4
#define CAUSE_LOAD_ACCESS         5
#define CAUSE_MISALIGNED_STORE    6
#define CAUSE_STORE_ACCESS        7
#define CAUSE_MACHINE_ECALL       11

#ifdef __riscv64
#define LREG ld
#define SREG sd
#define REGBYTES 8
#else
#define LREG lw
#define SREG sw
#define REGBYTES 4
#endif

#ifndef __ASSEMBLER__

#define read_csr(reg) ({ unsigned long __v; \
  __asm__ __volatile__ ("csrr %0, " #reg : "=r"(__v)); __v; })

#define write_csr(reg, val) ({ \
  __asm__ __volatile__ ("csrw " #reg ", %0" :: "rK"(val)); })

#define set_csr(reg, bit) ({ unsigned long __v; \
  __asm__ __volatile__ ("csrrs %0, " #reg ", %1" : "=r"(__v) : "rK"(bit)); __v; })

#define clear_csr(reg, bit) ({ unsigned long __v; \
  __asm__ __volatile__ ("csrrc %0, " #reg ", %1" : "=r"(__v) : "rK"(bit)); __v; })

#endif

#endif
