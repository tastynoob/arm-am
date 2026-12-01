ARCH ?= arm64-minivirt
APP ?= basic
APP_NAME ?= $(notdir $(APP))
APP_DIR ?= apps/$(APP)

# Local machine paths (QEMU, toolchain, gem5).  Copy config.local.mk.example
# and adjust it, or override the variables on the make command line.
-include config.local.mk

TOOLCHAIN_DIR ?= $(wildcard $(HOME)/tools/arm-gnu-toolchain-13.2.Rel1)
CROSS_COMPILE ?= $(if $(TOOLCHAIN_DIR),$(TOOLCHAIN_DIR)/bin/,)aarch64-none-elf-
QEMU ?= qemu-system-aarch64
CPU ?= neoverse-n2
MEMORY ?= 2G
UART_BASE ?= 0x13000000

# The gem5 tree must contain the --bare-metal QEMU-aligned platform change
# (see gem5/README.md and gem5/patch_baremetal_qemu_aligned.py).
#
# The current bare-metal interface takes the flat .bin image through
# --generic-arm-cpt --raw-cpt (not --kernel <elf>), and can cross-check it
# against QEMU with --enable-difftest.
GEM5_HOME ?= $(HOME)/workspace/GEM5-kmhv3-aarch64
GEM5 ?= $(GEM5_HOME)/build/ARM/gem5.fast
GEM5_CONFIG ?= configs/example/idealkmhv3_arm.py
GEM5_OUTDIR ?= $(BUILD_DIR)/m5out-gem5/$(APP_NAME)
DIFFTEST_REF_SO ?= $(HOME)/workspace/qemu/build/libqemu-aarch64-difftest.so
GEM5_DIFFTEST ?= $(if $(wildcard $(DIFFTEST_REF_SO)),--enable-difftest --difftest-ref-so $(DIFFTEST_REF_SO))
GEM5_ARGS ?=

CC := $(CROSS_COMPILE)gcc
CXX := $(CROSS_COMPILE)g++
OBJCOPY := $(CROSS_COMPILE)objcopy
OBJDUMP := $(CROSS_COMPILE)objdump

# Everything app-specific lives in apps/<app>/app.mk: the test list, the
# source location for each test, and the app's compile-time parameters.  The
# root only provides the common compiler setup and the generic build/run
# loops over TESTS.
-include $(APP_DIR)/app.mk

# TEST selects one of the app's tests; this is the only common selection rule.
ifneq ($(strip $(TEST)),)
ifeq ($(filter $(TEST),$(TESTS)),)
$(error unknown test '$(TEST)' in $(APP); available: $(TESTS))
endif
TESTS := $(TEST)
endif

COMMON_BUILD ?= build/$(ARCH)/common
BUILD_DIR ?= build/$(ARCH)/$(APP)

ELF := $(BUILD_DIR)/$(APP_NAME).elf
BIN := $(BUILD_DIR)/$(APP_NAME).bin

BASE_CPPFLAGS := -Iam/include
BASE_CFLAGS := -march=armv9-a -ffreestanding -fno-pic -fno-pie \
	-fno-stack-protector -ffunction-sections -fdata-sections -O2 \
	-Wall -Wextra -MMD -MP
BASE_ASFLAGS := -march=armv9-a -ffreestanding -fno-pic -fno-pie \
	-fno-stack-protector -MMD -MP
LDFLAGS := -nostdlib -static -no-pie \
	-Wl,-T,am/src/platform/mini-virt/linker.ld -Wl,--gc-sections \
	-Wl,--build-id=none -Wl,--no-warn-rwx-segments

CPPFLAGS := $(BASE_CPPFLAGS) -I$(APP_DIR) -I$(APP_DIR)/include \
	-DBENCH_APP=\"$(APP)\" -DBENCH_TEST=\"$(APP_NAME)\" $(APP_CPPFLAGS)
CFLAGS := $(BASE_CFLAGS) -std=gnu17 $(APP_CFLAGS)
CXXFLAGS := $(BASE_CFLAGS) $(APP_CFLAGS) -std=c++17 -fno-exceptions -fno-rtti \
	-fno-threadsafe-statics
ASFLAGS := $(BASE_ASFLAGS)

RUNTIME_OBJECTS := $(COMMON_BUILD)/start.o $(COMMON_BUILD)/newlib_syscalls.o \
	$(COMMON_BUILD)/platform.o $(COMMON_BUILD)/am.o \
	$(COMMON_BUILD)/ioe.o $(COMMON_BUILD)/klib.o \
	$(COMMON_BUILD)/libc_shim.o
APP_OBJECT := $(BUILD_DIR)/$(APP_NAME).o
ifneq ($(strip $(APP_ASM_SOURCE)),)
APP_ASM_OBJECT := $(BUILD_DIR)/$(APP_NAME)-asm.o
endif
DEPFILES := $(RUNTIME_OBJECTS:.o=.d) $(APP_OBJECT:.o=.d) $(APP_ASM_OBJECT:.o=.d)

# Rebuild objects when compile flags (e.g. TEST_TYPE/INST/UART_BASE) change.
# The stamp file is only touched when its contents actually differ.
COMMON_STAMP := $(COMMON_BUILD)/.build-config
APP_STAMP := $(BUILD_DIR)/.$(APP_NAME).build-config

APP_NAMES := $(notdir $(patsubst %/,%,$(wildcard apps/*/)))

.PHONY: all build run gem5-run test-build test-run test-gem5-run check-tests \
	clean list help cputest cputest-build cputest-gem5 FORCE

.DEFAULT_GOAL := all

check-tests:
	@if [ -z "$(strip $(TESTS))" ]; then \
		echo "$(APP_DIR)/app.mk must define TESTS" >&2; \
		exit 1; \
	fi

# Build every test of this app; each test is one recursive one-bin build into
# the app build directory, so bin files are build/<app>/<test>.bin.
all: check-tests
	@set -e; for test in $(TESTS); do \
		printf '\n== %s/%s ==\n' '$(APP)' "$$test"; \
		$(MAKE) --no-print-directory \
			APP=$(APP) APP_NAME=$$test \
			APP_SOURCE=$(call TEST_SRC,$$test) \
			BUILD_DIR=$(BUILD_DIR) \
			test-build; \
	done

build: all

run: check-tests
	@set -e; for test in $(TESTS); do \
		printf '\n== %s/%s ==\n' '$(APP)' "$$test"; \
		$(MAKE) --no-print-directory \
			APP=$(APP) APP_NAME=$$test \
			APP_SOURCE=$(call TEST_SRC,$$test) \
			BUILD_DIR=$(BUILD_DIR) \
			test-run; \
	done

gem5-run: check-tests
	@set -e; for test in $(TESTS); do \
		printf '\n== %s/%s ==\n' '$(APP)' "$$test"; \
		$(MAKE) --no-print-directory \
			APP=$(APP) APP_NAME=$$test \
			APP_SOURCE=$(call TEST_SRC,$$test) \
			BUILD_DIR=$(BUILD_DIR) \
			test-gem5-run; \
	done

# Internal one-test targets: APP_NAME/APP_SOURCE/BUILD_DIR are supplied by
# the loops above.  They are also what non-app suites (cputest) reuse.
test-build: $(BIN)

test-run: $(BIN)
	$(QEMU) -M mini-virt,platform=bm -cpu $(CPU) -smp 1 -m $(MEMORY) \
		-nographic -monitor none -kernel $(BIN)

# gem5 --bare-metal: image entry 0x80000000; RAM size is independent.
# SimpleUart is at 0x13000000; EOT (0x4) exits, HLT #0 is fallback.
# The bare-metal interface loads the flat .bin image, not the ELF.
test-gem5-run: $(BIN)
	cd $(GEM5_HOME) && $(GEM5) -d $(abspath $(GEM5_OUTDIR)) \
		$(GEM5_CONFIG) --raw-cpt --bare-metal \
		--generic-arm-cpt $(abspath $(BIN)) $(GEM5_DIFFTEST) $(GEM5_ARGS)

list:
	@printf 'apps:   %s\n' '$(APP_NAMES)'
	@printf 'suites: cputest\n'

help:
	@printf '%s\n' \
		'make APP=<app> build       build every test in an app' \
		'make APP=<app> TEST=<t>    build only one test' \
		'make APP=<app> run         build and run every test under QEMU' \
		'make APP=<app> TEST=<t> run' \
		'make APP=<app> gem5-run    run the raw .bin on gem5 (--bare-metal)' \
		'make APP=throughput run          all throughput tests' \
		'make APP=throughput TEST=alu run one throughput test' \
		'make APP=stream_ld FOOTPRINT=64M PASSES=2 run' \
		'make cputest               build and run tests/cputest on QEMU' \
		'make cputest-build         build tests/cputest only' \
		'make cputest-gem5          run tests/cputest on gem5' \
		'make APP=mem_test_latency INST=16 run' \
		'make APP=mem_test_bw TEST_TYPE=cache run' \
		'make clean                 remove build/' \
		'' \
		'Overridable: ARCH APP TEST QEMU CPU MEMORY UART_BASE GEM5_HOME GEM5 GEM5_CONFIG GEM5_OUTDIR DIFFTEST_REF_SO GEM5_ARGS TOOLCHAIN_DIR CROSS_COMPILE'

$(COMMON_BUILD) $(BUILD_DIR):
	@mkdir -p $@

FORCE:

$(COMMON_STAMP): FORCE | $(COMMON_BUILD)
	@printf '%s\n' '$(BASE_CPPFLAGS)' '$(BASE_CFLAGS)' '$(BASE_ASFLAGS)' \
		'UART_BASE=$(UART_BASE)' > $@.tmp
	@if cmp -s $@.tmp $@; then rm -f $@.tmp; else mv $@.tmp $@; fi

$(APP_STAMP): FORCE | $(BUILD_DIR)
	@printf '%s\n' '$(APP_SOURCE)' '$(CPPFLAGS)' '$(CFLAGS)' \
		'$(CXXFLAGS)' $(if $(APP_ASM_SOURCE),'$(APP_ASM_SOURCE)' '$(ASFLAGS)') > $@.tmp
	@if cmp -s $@.tmp $@; then rm -f $@.tmp; else mv $@.tmp $@; fi

$(RUNTIME_OBJECTS): $(COMMON_STAMP)

$(COMMON_BUILD)/start.o: am/src/arm64/start.S | $(COMMON_BUILD)
	$(CC) $(ASFLAGS) -x assembler-with-cpp -c $< -o $@

$(COMMON_BUILD)/newlib_syscalls.o: am/src/arm64/newlib_syscalls.c | $(COMMON_BUILD)
	$(CC) $(BASE_CPPFLAGS) $(BASE_CFLAGS) -mcmodel=large -c $< -o $@

$(COMMON_BUILD)/platform.o: am/src/platform/mini-virt/platform.c | $(COMMON_BUILD)
	$(CC) $(BASE_CPPFLAGS) $(BASE_CFLAGS) -DUART_BASE=$(UART_BASE)UL -c $< -o $@

$(COMMON_BUILD)/libc_shim.o: am/src/arm64/libc_shim.c | $(COMMON_BUILD)
	$(CC) $(BASE_CPPFLAGS) $(BASE_CFLAGS) -march=armv8-a \
		-mgeneral-regs-only -fno-builtin -c $< -o $@

$(COMMON_BUILD)/am.o: am/src/arm64/am.c | $(COMMON_BUILD)
	$(CC) $(BASE_CPPFLAGS) $(BASE_CFLAGS) -mcmodel=large -c $< -o $@

$(COMMON_BUILD)/ioe.o: am/src/arm64/ioe.c | $(COMMON_BUILD)
	$(CC) $(BASE_CPPFLAGS) $(BASE_CFLAGS) -c $< -o $@

$(COMMON_BUILD)/klib.o: am/src/arm64/klib.c | $(COMMON_BUILD)
	$(CC) $(BASE_CPPFLAGS) $(BASE_CFLAGS) -c $< -o $@

$(APP_OBJECT): $(APP_SOURCE) $(APP_STAMP) | $(BUILD_DIR)
ifeq ($(suffix $(APP_SOURCE)),.cpp)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@
else
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@
endif

ifneq ($(strip $(APP_ASM_SOURCE)),)
$(APP_ASM_OBJECT): $(APP_ASM_SOURCE) $(APP_STAMP) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(ASFLAGS) -c $< -o $@
endif

$(ELF): $(RUNTIME_OBJECTS) $(APP_OBJECT) $(APP_ASM_OBJECT) am/src/platform/mini-virt/linker.ld
	$(CC) $(LDFLAGS) -o $@ $(RUNTIME_OBJECTS) $(APP_OBJECT) $(APP_ASM_OBJECT) \
		-Wl,--start-group -lc -lm -lgcc -Wl,--end-group

$(BIN): $(ELF)
	$(OBJCOPY) -O binary $< $@

cputest:
	@$(MAKE) --no-print-directory -f tests/cputest/suite.mk \
		ROOT=$(CURDIR) ARCH=$(ARCH) QEMU="$(QEMU)" CPU=$(CPU) \
		MEMORY=$(MEMORY) all run

cputest-build:
	@$(MAKE) --no-print-directory -f tests/cputest/suite.mk \
		ROOT=$(CURDIR) ARCH=$(ARCH) all

cputest-gem5:
	@$(MAKE) --no-print-directory -f tests/cputest/suite.mk \
		ROOT=$(CURDIR) ARCH=$(ARCH) GEM5="$(GEM5)" \
		GEM5_HOME="$(GEM5_HOME)" GEM5_CONFIG="$(GEM5_CONFIG)" \
		GEM5_ARGS="$(GEM5_ARGS)" all run-gem5

clean:
	rm -rf build

-include $(DEPFILES)
