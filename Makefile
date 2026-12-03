ROOT := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))

.DEFAULT_GOAL := all
.SUFFIXES:
.DELETE_ON_ERROR:

ifeq ($(findstring jobserver,$(MAKEFLAGS))$(filter -j%,$(MAKEFLAGS)),)
MAKEFLAGS += -j$(shell nproc 2>/dev/null || echo 4)
endif

ifeq ($(wildcard $(ROOT)/third_party/riscv-tests/env/p/riscv_test.h),)
$(error submodules are missing: run "git submodule update --init --recursive" in $(ROOT))
endif

include $(ROOT)/mk/config.mk
include $(ROOT)/mk/program.mk
include $(ROOT)/mk/isa.mk

STARTUP := $(LD_DIR)/startup.S
LINKER  := $(LD_DIR)/linker.ld

# kernels: every directory below kernels/ is one program named kernel-<dir>
KERNELS := $(sort $(notdir $(patsubst %/,%,$(dir $(wildcard $(ROOT)/kernels/*/main.c)))))
$(foreach k,$(KERNELS),$(eval $(call program,kernel-$(k),$(wildcard $(ROOT)/kernels/$(k)/*.c),,$(STARTUP),$(LINKER))))

# coremark: sources compiled in place from the submodule with our port
COREMARK_DIR := $(ROOT)/third_party/coremark
COREMARK_SRC := $(addprefix $(COREMARK_DIR)/,core_list_join.c core_main.c core_matrix.c core_state.c core_util.c) \
                $(ROOT)/ports/coremark/core_portme.c
COREMARK_CFLAGS := -I$(ROOT)/ports/coremark -I$(COREMARK_DIR) -DPERFORMANCE_RUN=1 \
                   -DFLAGS_STR='"$(strip $(OPT_FLAGS))"'
$(eval $(call program,coremark,$(COREMARK_SRC),$(COREMARK_CFLAGS),$(STARTUP),$(LINKER)))

# dhrystone: the riscv-tests sources are included by our wrapper
DHRYSTONE_DIR := $(ROOT)/third_party/riscv-tests/benchmarks/dhrystone
DHRYSTONE_SRC := $(ROOT)/ports/dhrystone/dhrystone.c $(DHRYSTONE_DIR)/dhrystone.c
DHRYSTONE_CFLAGS := -std=gnu99 -I$(ROOT)/ports/dhrystone -I$(DHRYSTONE_DIR) \
                    -Wno-implicit-int -Wno-implicit-function-declaration -Wno-return-type
$(eval $(call program,dhrystone,$(DHRYSTONE_SRC),$(DHRYSTONE_CFLAGS),$(STARTUP),$(LINKER)))

# freertos: kernel from the submodule, application and config from ports/freertos
FREERTOS_DIR := $(ROOT)/third_party/freertos-kernel
FREERTOS_PORT := $(FREERTOS_DIR)/portable/GCC/RISC-V
FREERTOS_SRC := $(addprefix $(FREERTOS_DIR)/,tasks.c list.c queue.c) \
                $(FREERTOS_PORT)/port.c $(FREERTOS_PORT)/portASM.S \
                $(ROOT)/ports/freertos/main.c
FREERTOS_CFLAGS := -I$(ROOT)/ports/freertos -I$(FREERTOS_DIR)/include -I$(FREERTOS_PORT) \
                   -I$(FREERTOS_PORT)/chip_specific_extensions/RISCV_MTIME_CLINT_no_extensions
$(eval $(call program,freertos,$(FREERTOS_SRC),$(FREERTOS_CFLAGS),$(LD_DIR)/crt.S,$(LINKER)))

# rom: boot loader of the core, sources live in the core's ld/ directory
$(RISCV_DIR)/rom.riscv: $(LD_DIR)/rom.S $(LD_DIR)/rom.ld $(FLAGS_STAMP)
	@mkdir -p $(@D) $(BUILD_DIR)/rom
	$(CC) $(ARCH_FLAGS) -static -nostdlib -nostartfiles -I$(ROOT)/runtime/include \
	  -MMD -MP -MT $@ -MF $(BUILD_DIR)/rom/rom.d -T $(LD_DIR)/rom.ld $< -o $@

$(BIN_DIR)/rom.bin: $(RISCV_DIR)/rom.riscv
	@mkdir -p $(@D)
	$(OBJCOPY) -O binary $< $@

DEPS += $(BUILD_DIR)/rom/rom.d

outputs = $(foreach p,$(1),$(RISCV_DIR)/$(p).riscv $(DUMP_DIR)/$(p).dump)

GROUP_isa       := $(ISA_TESTS)
GROUP_kernels   := $(addprefix kernel-,$(KERNELS))
GROUP_coremark  := coremark
GROUP_dhrystone := dhrystone
GROUP_freertos  := freertos
GROUPS          := isa kernels coremark dhrystone freertos

.PHONY: all $(GROUPS) $(addprefix kernel-,$(KERNELS)) rom list help clean

all: $(GROUPS) rom

$(foreach g,$(GROUPS),$(eval $(g): $(call outputs,$(GROUP_$(g)))))
$(foreach k,$(KERNELS),$(eval kernel-$(k): $(call outputs,kernel-$(k))))

rom: $(call outputs,rom) $(BIN_DIR)/rom.bin

$(STARTUP) $(LINKER) $(LD_DIR)/crt.S $(LD_DIR)/rom.S $(LD_DIR)/rom.ld:
	$(error $@ not found: set BASEDIR to the root of the core or LD_DIR to its ld/ directory)

list:
	@echo "ARCH      : $(ARCH)"
	@echo "ABI       : $(ABI)"
	@echo "isa suites: $(addprefix rv$(XLEN),$(ISA_SUITES))"
	@echo "isa tests : $(words $(ISA_TESTS))"
	@echo "kernels   : $(addprefix kernel-,$(KERNELS))"
	@echo "programs  : coremark dhrystone freertos rom"
	@echo "output    : $(RISCV_DIR) $(DUMP_DIR) $(BIN_DIR)"

help:
	@echo "make [all|isa|kernels|kernel-<name>|coremark|dhrystone|freertos|rom|list|clean]"
	@echo "variables: RISCV ARCH ABI BASEDIR LD_DIR OUT_DIR ITERATIONS OPT_FLAGS EXTRA_CFLAGS EXTRA_LDFLAGS"

clean:
	rm -rf $(BUILD_DIR)
	rm -f $(foreach g,$(GROUPS),$(call outputs,$(GROUP_$(g)))) $(call outputs,rom) $(BIN_DIR)/rom.bin

-include $(DEPS)
