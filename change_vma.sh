# Copyright (c) 2025 Ben Krusekamp
# Licensed under the MIT license. See LICENSE file in the project root for details.
# SPDX-License-Identifier: MIT

for sec in $(riscv32-unknown-elf-objdump -h ./build/out.elf | awk '/vicuna_text/ {print $2}'); do
    riscv32-unknown-elf-objcopy --change-section-vma $sec=0x1000 ./build/out.elf
done
for sec in $(riscv32-unknown-elf-objdump -h ./build/out.elf | awk '/vicuna_data/ {print $2}'); do
    riscv32-unknown-elf-objcopy --change-section-vma $sec=0x100200 ./build/out.elf
done
