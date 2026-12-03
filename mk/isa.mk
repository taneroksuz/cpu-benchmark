ISA_ROOT   := $(ROOT)/third_party/riscv-tests/isa
ISA_ENV    := $(ROOT)/third_party/riscv-tests/env/p
ISA_MACROS := $(ISA_ROOT)/macros/scalar

ISA_PARTS   := $(subst _, ,$(ARCH))
ISA_LETTERS := $(patsubst rv$(XLEN)%,%,$(firstword $(ISA_PARTS)))
ISA_EXTS    := $(wordlist 2,$(words $(ISA_PARTS)),$(ISA_PARTS))
isa_has      = $(findstring $(1),$(ISA_LETTERS))

ISA_SUITES := ui \
  $(if $(call isa_has,m)$(call isa_has,g),um) \
  $(if $(call isa_has,a)$(call isa_has,g),ua) \
  $(if $(call isa_has,c),uc) \
  $(if $(call isa_has,b),uzba uzbb uzbs) \
  $(foreach z,$(ISA_EXTS),$(if $(wildcard $(ISA_ROOT)/rv$(XLEN)u$(z)/Makefrag),u$(z))) \
  $(if $(filter zicsr,$(ISA_EXTS))$(call isa_has,g),mi)
ISA_SUITES := $(sort $(strip $(ISA_SUITES)))

$(foreach s,$(ISA_SUITES),$(eval include $(ISA_ROOT)/rv$(XLEN)$(s)/Makefrag))

ISA_TESTS := $(foreach s,$(ISA_SUITES),$(addprefix rv$(XLEN)$(s)-p-,$(rv$(XLEN)$(s)_sc_tests)))

ISA_FLAGS := $(ARCH_FLAGS) -static -mcmodel=medany -fvisibility=hidden -nostdlib -nostartfiles \
             -I$(ISA_ENV) -I$(ISA_MACROS) -T$(ISA_ENV)/link.ld

define isa_suite
$(RISCV_DIR)/rv$(XLEN)$(1)-p-%.riscv: $(ISA_ROOT)/rv$(XLEN)$(1)/%.S $(FLAGS_STAMP)
	@mkdir -p $$(@D) $(BUILD_DIR)/isa
	$$(CC) $(ISA_FLAGS) -MMD -MP -MT $$@ -MF $(BUILD_DIR)/isa/rv$(XLEN)$(1)-p-$$*.d $$< -o $$@
endef

$(foreach s,$(ISA_SUITES),$(eval $(call isa_suite,$(s))))

DEPS += $(patsubst %,$(BUILD_DIR)/isa/%.d,$(ISA_TESTS))
