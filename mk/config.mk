RISCV     ?= riscv-none-elf-
ARCH      ?= rv32imc_zicsr_zifencei

XLEN      := $(if $(findstring rv64,$(ARCH)),64,32)
ABI       ?= $(if $(filter 64,$(XLEN)),lp64,$(if $(findstring rv32e,$(ARCH)),ilp32e,ilp32))

BASEDIR   ?= $(ROOT)/out
OUT_DIR   ?= $(BASEDIR)
LD_DIR    ?= $(BASEDIR)/ld
BUILD_DIR ?= $(ROOT)/build/$(ARCH)
RISCV_DIR ?= $(OUT_DIR)/riscv
DUMP_DIR  ?= $(OUT_DIR)/dump
BIN_DIR   ?= $(OUT_DIR)/bin

ITERATIONS ?= 10

CC        := $(RISCV)gcc
AR        := $(RISCV)ar
OBJDUMP   := $(RISCV)objdump
OBJCOPY   := $(RISCV)objcopy

OPT_FLAGS ?= -O2 -fno-common -funroll-loops -finline-functions -funroll-all-loops \
             -falign-functions=8 -falign-jumps=8 -falign-loops=8 -finline-limit=1000 \
             -mtune=sifive-7-series -fno-tree-loop-distribute-patterns \
             --param fsm-scale-path-stmts=3

ARCH_FLAGS    := -march=$(ARCH) -mabi=$(ABI)
CFLAGS        := $(ARCH_FLAGS) $(OPT_FLAGS) -std=gnu11 -Wall -MMD -MP \
                 -I$(ROOT)/runtime/include -DITERATIONS=$(ITERATIONS) $(EXTRA_CFLAGS)
RUNTIME_CFLAGS := $(ARCH_FLAGS) -Os -std=gnu11 -Wall -MMD -MP -I$(ROOT)/runtime/include $(EXTRA_CFLAGS)
ASFLAGS       := $(ARCH_FLAGS) -MMD -MP -I$(ROOT)/runtime/include $(EXTRA_CFLAGS)
LDFLAGS       := $(ARCH_FLAGS) -static -nostartfiles -Wl,--no-warn-rwx-segments $(EXTRA_LDFLAGS)
OBJDUMP_FLAGS := -M numeric --disassemble-all --disassemble-zeroes

FLAGS_STAMP := $(BUILD_DIR)/flags.stamp
FLAGS_TEXT  := $(CC) $(CFLAGS) $(RUNTIME_CFLAGS) $(ASFLAGS) $(LDFLAGS) $(LD_DIR)

ifeq ($(filter clean list help,$(MAKECMDGOALS)),)
ifneq ($(FLAGS_TEXT),$(file <$(FLAGS_STAMP)))
$(shell mkdir -p $(BUILD_DIR))
$(file >$(FLAGS_STAMP),$(FLAGS_TEXT))
endif
endif
