# Copyright TU Wien
# Licensed under the Solderpad Hardware License v2.1, see LICENSE.txt for details
# SPDX-License-Identifier: Apache-2.0 WITH SHL-2.1


# Generic Makefile for RV32IMV applications
# Specify program name with PROG, object files with OBJ

#PROG   ?= default
SW_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
SRC_DIR := $(SW_DIR)src

COMPILER ?= llvm
ifeq ($(COMPILER),gcc)
    RISCV_CC            := riscv32-unknown-elf-gcc
    RISCV_DUMP          := riscv32-unknown-elf-objdump
    RISCV_OBCP          := riscv32-unknown-elf-objcopy
    ARCH                := rv32imv
    LD_SCRIPT           := $(SW_DIR)link.ld
else ifeq ($(COMPILER),llvm)
    # Pick the first clang executable in $PATH with version >= 17, or the
    # default clang if there is no clang >= 17; the individual steps are:
    #  - find all files containing 'clang*' in all directories in $PATH
    #  - use sed to select all those that match 'clang-[0-9]+'
    #  - use awk to select all those that end with a number >= 17
    #  - append 'clang' to that list in case there is no clang >= 17
    #  - select the first executable from that list
    RISCV_CC            := $(shell find `echo $$PATH | sed 's/:/ /g'`         \
                             -maxdepth 1 -name 'clang*' |                     \
                             sed -n '/clang-[0-9][0-9]*$$/p' |                \
                             awk -F"-" '$$NF>=17' | (cat && echo clang) |     \
                             head -n 1) --target=riscv32
    RISCV_DUMP          := llvm-objdump-19
    RISCV_OBCP          := llvm-objcopy-19
    ARCH                := rv32imzve32x
    CC_SPECIFIC_OPTIONS := -fuse-ld=lld -Wno-unused-command-line-argument -g3
    LD_SCRIPT           := $(SW_DIR)lld_link.ld
endif


RISCV_FLAGS := -march=$(ARCH) -mabi=ilp32 -static -mcmodel=medany             \
               -fvisibility=hidden -nostdlib -nostartfiles -Wall              \
               $(CC_SPECIFIC_OPTIONS)

CFLAGS := $(CFLAGS) -I$(SRC_DIR)

BUILD_DIR := $(SW_DIR)build
EXE := $(BUILD_DIR)/test.elf
BIN := $(BUILD_DIR)/test.bin


SRCS := $(shell find $(SRC_DIR)/ -name '*.c')
OBJS := $(subst $(SRC_DIR), $(BUILD_DIR), $(SRCS:.c=.o))

# add crt0 to object files
RISCV_OBJ :=  $(BUILD_DIR)/crt0.o $(OBJS)

all: $(OBJS) $(EXE) vmem

dump: $(EXE)
	$(RISCV_DUMP) -D $<

$(EXE): $(RISCV_OBJ) $(LD_SCRIPT)
	$(RISCV_CC) $(RISCV_FLAGS) -T $(LD_SCRIPT) $(LDFLAGS) $(RISCV_OBJ) -o $@

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	mkdir -p $(@D)
	$(RISCV_CC) $(RISCV_FLAGS) $(CFLAGS) -c -o $@ $<

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.S
	mkdir -p $(@D)
	$(RISCV_CC) $(RISCV_FLAGS) $(ASFLAGS) -c -o $@ $<

# currently unusable due to problems with byte order
# (see https://github.com/riscv/riscv-tools/issues/168#issuecomment-554973539)
#%.vmem: %.elf
#	$(OBJCOPY) -O verilog --verilog-data-width 4 $^ $@

# workaround (requires srecord):
# note: start address must be reset manually because it is lost in bin file
vmem: $(BIN)
	srec_cat $^ -binary -crop 0x000000 0x010000                   -byte-swap 4 -o $(BUILD_DIR)/rom.vmem -vmem
	srec_cat $^ -binary -crop 0x100000 0x110000 -offset -0x100000 -byte-swap 4 -o $(BUILD_DIR)/ram.vmem -vmem
$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf
	$(RISCV_OBCP) -O binary $^ $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

clean:
	rm -rf $(BUILD_DIR)/*

include $(SW_DIR)toolchain.mk
