# cpu-benchmark

Integer test and benchmark programs for the RISC-V cores `rv-siios`, `rv-diios`
and `rv-qiooos`. The cores include this repository as their `benchmark`
submodule and build every program with one `make` call.

Only integer workloads are kept: no floating-point benchmarks, and no F/D ISA
tests, are built.

## Directory hierarchy

```
cpu-benchmark/
├── Makefile                  entry point, defines all programs and targets
├── mk/
│   ├── config.mk             toolchain, ARCH/ABI, output directories, compiler flags
│   ├── program.mk            generic rules: runtime library, compile, link, disassemble
│   └── isa.mk                selects riscv-tests ISA suites from the ARCH string
├── runtime/                  bare-metal runtime linked into every C program
│   ├── include/
│   │   ├── encoding.h        CSR bit fields and csr access macros (also used by the cores' ld/*.S)
│   │   ├── platform.h        SoC memory map: console UART, CLIC, CLINT/mtime, clock frequencies
│   │   ├── counters.h        mcycle, minstret and mtime readers (RV32 and RV64)
│   │   └── runtime.h         printf, exit, perf_t, report(), lcg_next()
│   ├── print.c               printf/puts/putchar/snprintf over the UART
│   ├── exit.c                exit()/_exit(): writes the result to tohost
│   ├── report.c              common result report of the kernels
│   └── newlib.c              newlib system call stubs (_sbrk, _write, ...)
├── kernels/                  original integer kernels, one directory = one program
│   ├── bitops/               popcount, clz/ctz, rotate, byte swap, min/max (uses Zbb when enabled)
│   ├── chacha20/             add-rotate-xor stream cipher rounds
│   ├── crc32/                table-driven CRC-32, byte loads and shifts
│   ├── divide/               signed/unsigned div and rem, gcd, modular power
│   ├── levenshtein/          dynamic programming with data-dependent branches
│   ├── matmul/               16x16 int32 matrix multiplication
│   ├── memops/               word, halfword and unaligned byte copies, fills
│   ├── nqueens/              recursive backtracking (calls, returns, stack)
│   ├── pointer-chase/        dependent loads through a shuffled linked list
│   ├── sha256/               SHA-256 compression function
│   ├── sieve/                sieve of Eratosthenes on a bit array
│   └── sort/                 quicksort with insertion sort, branch heavy
├── ports/                    glue for the third-party programs
│   ├── coremark/             core_portme.h/.c: timing, seeds, CoreMark/MHz report
│   ├── dhrystone/            wrapper with main(), result check and DMIPS/MHz report
│   └── freertos/             FreeRTOSConfig.h and a queue/tick test application
├── third_party/              git submodules, compiled in place and never modified
│   ├── riscv-tests/          ISA tests (isa/, env/) and the Dhrystone sources
│   ├── coremark/             EEMBC CoreMark
│   └── freertos-kernel/      FreeRTOS kernel and its RISC-V port
└── build/                    object files per ARCH (generated, ignored by git)
```

The third-party sources are used directly from the submodules. Nothing from
them is copied into this repository or into a temporary directory during the
build.

## Programs

| Group       | Output names                | Source                                         | Pass criterion                              |
|-------------|-----------------------------|------------------------------------------------|---------------------------------------------|
| `isa`       | `rv32ui-p-add`, ...         | `third_party/riscv-tests/isa`                  | test writes 1 to `tohost`                   |
| `kernels`   | `kernel-<directory>`        | `kernels/`                                     | checksum of every iteration matches         |
| `coremark`  | `coremark`                  | `third_party/coremark` + `ports/coremark`      | list/matrix/state CRCs match                |
| `dhrystone` | `dhrystone`                 | `third_party/riscv-tests/benchmarks/dhrystone` | final global values match                   |
| `freertos`  | `freertos`                  | `third_party/freertos-kernel` + `ports/freertos` | 16 queue messages, at least 4 timer ticks; external interrupts are claimed and completed at the CLIC |
| `rom`       | `rom`, `bin/rom.bin`        | `ld/rom.S` of the core                         | boot loader, no self check                  |

The ISA suites follow the `ARCH` string:

| ARCH contains            | Suites                           |
|--------------------------|----------------------------------|
| always                   | `ui`                             |
| `m`                      | `um`                             |
| `a`                      | `ua`                             |
| `c`                      | `uc`                             |
| `b`                      | `uzba`, `uzbb`, `uzbs`           |
| `_z<ext>` with a suite   | `uz<ext>` (e.g. `zicond`, `zbc`) |
| `_zicsr`                 | `mi`                             |

`make list` prints the selection for the current `ARCH`.

## Requirements

- RISC-V GCC (`riscv-none-elf-` by default; installed by `tools/install-riscv.sh` of the cores)
- GNU make 4.0 or newer
- initialised submodules:

```
git submodule update --init --recursive
```

## Building

```
make                        # everything
make isa                    # ISA tests only
make kernels                # all kernels
make kernel-sha256          # one kernel
make coremark
make dhrystone
make freertos
make rom
make list                   # ISA suites, kernels and output directories
make clean                  # object files of the current ARCH and all outputs
```

The build runs in parallel on all CPUs unless `-j` is given, is incremental
(header dependencies are tracked) and rebuilds automatically when the
toolchain, flags or `ARCH` change. Object files go to `build/<ARCH>/`.

| Variable        | Default                                  | Meaning                                           |
|-----------------|------------------------------------------|---------------------------------------------------|
| `RISCV`         | `riscv-none-elf-`                        | toolchain prefix                                  |
| `ARCH`          | `rv32imc_zicsr_zifencei`                 | `-march`, also selects the ISA suites             |
| `ABI`           | `ilp32`, `ilp32e` or `lp64` from `ARCH`  | `-mabi`                                           |
| `BASEDIR`       | `out/`                                   | root of the core using this repository            |
| `LD_DIR`        | `$(BASEDIR)/ld`                          | `startup.S`, `crt.S`, `linker.ld`, `rom.S`, `rom.ld` |
| `OUT_DIR`       | `$(BASEDIR)`                             | receives `riscv/`, `dump/` and `bin/`             |
| `ITERATIONS`    | `10`                                     | iterations of the kernels and CoreMark            |
| `OPT_FLAGS`     | `-O2 ...` (see `mk/config.mk`)           | optimisation flags of the measured code           |
| `EXTRA_CFLAGS`  |                                          | extra compiler flags, e.g. `-DCPU_FREQ_HZ=50000000` |
| `EXTRA_LDFLAGS` |                                          | extra linker flags                                |

The ISA tests use the riscv-tests environment and do not need `LD_DIR`. All
other programs are linked with the startup file and linker script of the core.

## Use from a CPU repository

The rv-* cores keep their start-up files in `sw/` and all generated files in
`build/`. Their Makefile exports `RISCV`, `ARCH` and `ABI` and calls:

```
programs:
	$(MAKE) -C benchmark LD_DIR=$(BASEDIR)/sw OUT_DIR=$(BASEDIR)/build
```

Files the core provides in `LD_DIR`:

| File        | Used by                     | Contract                                                        |
|-------------|-----------------------------|-----------------------------------------------------------------|
| `startup.S` | kernels, CoreMark, Dhrystone | sets `sp`, copies `.text` to code memory and `.rodata` to `.bss` to data memory, calls `main`, then `tail exit` |
| `crt.S`     | FreeRTOS                    | sets `mtvec` to `freertos_risc_v_trap_handler`, then as above   |
| `linker.ld` | all C programs              | provides `_end`, `_stack`, `__freertos_irq_stack_top`, `.tohost` |
| `rom.S`, `rom.ld` | `rom`                 | boot loader, may include `encoding.h`                           |

Files written to `OUT_DIR`:

```
riscv/<name>.riscv   ELF of every program
dump/<name>.dump     disassembly (objdump -M numeric --disassemble-all)
bin/rom.bin          raw image of the boot loader
```

The prefixes of the output names can be used with the cores' `PROGRAM`
variable: `PROGRAM=rv32ui` runs all base ISA tests, `PROGRAM=kernel` all
kernels.

All programs end by writing `(code << 1) | 1` to the address of the symbol
`tohost`, the convention of riscv-tests. The testbench prints this value, so
**1 means pass** for every program; any other value is a failure.

Console output goes to the data register of the console UART at `0x03001000`. Time is
measured with `mcycle`/`minstret` and with the CLINT `mtime` register at
`0x0200BFF8`. Both addresses are in `runtime/include/platform.h`.

## Adding a kernel

Create `kernels/<name>/main.c`. Every directory with a `main.c` is built as
`kernel-<name>` without changes to the Makefile. A kernel includes
`runtime.h`, runs its work `ITERATIONS` times between `perf_start()` and
`perf_stop()` and returns `report(...)` from `main`. Keep code and data
small, the cores run programs from their tightly integrated memories.
