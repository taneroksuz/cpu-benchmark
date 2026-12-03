RUNTIME_SRC := $(wildcard $(ROOT)/runtime/*.c)
RUNTIME_OBJ := $(patsubst /%,$(BUILD_DIR)/runtime/%.o,$(abspath $(RUNTIME_SRC)))
RUNTIME_LIB := $(BUILD_DIR)/runtime/libruntime.a

$(BUILD_DIR)/runtime/%.c.o: /%.c $(FLAGS_STAMP)
	@mkdir -p $(@D)
	$(CC) $(RUNTIME_CFLAGS) -c $< -o $@

$(RUNTIME_LIB): $(RUNTIME_OBJ)
	@rm -f $@
	$(AR) rcs $@ $^

DEPS += $(RUNTIME_OBJ:.o=.d)

# $(call program,name,sources,cflags,startup,linker-script)
define program
$(1)_OBJ := $$(patsubst /%,$(BUILD_DIR)/$(1)/%.o,$$(abspath $(2) $(4)))

$(BUILD_DIR)/$(1)/%.c.o: /%.c $(FLAGS_STAMP)
	@mkdir -p $$(@D)
	$$(CC) $$(CFLAGS) $(3) -c $$< -o $$@

$(BUILD_DIR)/$(1)/%.S.o: /%.S $(FLAGS_STAMP)
	@mkdir -p $$(@D)
	$$(CC) $$(ASFLAGS) $(3) -c $$< -o $$@

$(RISCV_DIR)/$(1).riscv: $$($(1)_OBJ) $(RUNTIME_LIB) $(5)
	@mkdir -p $$(@D)
	$$(CC) $$(LDFLAGS) -T $(5) -o $$@ $$($(1)_OBJ) $(RUNTIME_LIB)

DEPS += $$($(1)_OBJ:.o=.d)
PROGRAMS += $(1)
endef

$(DUMP_DIR)/%.dump: $(RISCV_DIR)/%.riscv
	@mkdir -p $(@D)
	$(OBJDUMP) $(OBJDUMP_FLAGS) $< > $@
