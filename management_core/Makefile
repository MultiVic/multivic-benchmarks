# Copyright (c) 2025 Ben Krusekamp
# Licensed under the MIT license. See LICENSE file in the project root for details.
# SPDX-License-Identifier: MIT

SW_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
SRC_DIR := $(SW_DIR)src

RISCV_CC         :=clang-19 --target=riscv32
RISCV_DUMP          := llvm-objdump-17
RISCV_OBCP          := llvm-objcopy-17
ARCH                := rv32im
CC_SPECIFIC_OPTIONS := -fuse-ld=lld -Wno-unused-command-line-argument -g3 -O2
LD_SCRIPT           := $(SW_DIR)lld_link.ld


RISCV_FLAGS := -march=$(ARCH) -mabi=ilp32 -static -mcmodel=medany             \
               -fvisibility=hidden -nostdlib -nostartfiles -Wall              \
               $(CC_SPECIFIC_OPTIONS)

CFLAGS := $(CFLAGS) -I$(SRC_DIR)

BUILD_DIR := $(SW_DIR)build

SRCS := $(shell find $(SRC_DIR)/lib $(SRC_DIR)/$(PROG) -name '*.c')
OBJS := $(BUILD_DIR)/crt0.o $(subst $(SRC_DIR), $(BUILD_DIR), $(SRCS:.c=.o))

# add crt0 to object files

build: $(OBJS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	mkdir -p $(@D)
	$(RISCV_CC) $(RISCV_FLAGS) $(CFLAGS) -c -o $@ $<

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.S
	mkdir -p $(@D)
	$(RISCV_CC) $(RISCV_FLAGS) $(ASFLAGS) -c -o $@ $<

clean:
	rm -rf $(BUILD_DIR)/*

include $(SW_DIR)toolchain.mk
