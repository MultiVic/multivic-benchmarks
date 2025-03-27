SW_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
SRC_DIR := $(SW_DIR)src

RISCV_CC         :=clang-19 --target=riscv32
RISCV_DUMP          := llvm-objdump-19
RISCV_OBCP          := llvm-objcopy-19
ARCH                := rv32imzve32x
CC_SPECIFIC_OPTIONS := -fuse-ld=lld -Wno-unused-command-line-argument -g3
LD_SCRIPT           := $(SW_DIR)lld_link.ld


RISCV_FLAGS := -march=$(ARCH) -mabi=ilp32 -static -mcmodel=medany             \
               -fvisibility=hidden -nostdlib -nostartfiles -Wall              \
               $(CC_SPECIFIC_OPTIONS)

CFLAGS := $(CFLAGS) -I$(SRC_DIR) -I$(COMMON_PATH)

BUILD_DIR_TOP := $(SW_DIR)build
BUILD_DIR ?= $(BUILD_DIR_TOP)/$(BUILD_NAME)

SRCS := $(shell find $(SRC_DIR)/lib $(SRC_DIR)/$(PROG) -name '*.c')
OBJS := $(subst $(SRC_DIR), $(BUILD_DIR), $(SRCS:.c=.o))

# add crt0 to object files

build: $(OBJS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	mkdir -p $(@D)
	$(RISCV_CC) $(RISCV_FLAGS) $(CFLAGS) -DADDITION_VALUE=$(ADDITION_VALUE) -c -o $@ $<

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.S
	mkdir -p $(@D)
	$(RISCV_CC) $(RISCV_FLAGS) $(ASFLAGS) -c -o $@ $<

clean:
	rm -rf $(BUILD_DIR_TOP)/*

include $(SW_DIR)toolchain.mk
