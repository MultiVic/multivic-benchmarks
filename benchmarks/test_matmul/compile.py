# Copyright (c) 2025 Maximilian Kirschner
# Licensed under the MIT license. See LICENSE file in the project root for details.
# SPDX-License-Identifier: MIT

import sys
sys.path.append("../../compile_helper/command")
sys.path.append("../../compile_helper/")
sys.path.append("../../compile_helper/linker")
import Section
import Commands as C # Import C for Core, MemCommand, etc. and the new MatMulManagementCommand
import subprocess
import ObjectFile
import os
from itertools import product

program_dir = "./program"
custom_env = os.environ.copy()
result_clean = subprocess.run(
    ["make", "clean"], cwd=program_dir, env=custom_env)

commands = []
sections = []
symbols = []
program_name = 0

# generate object files
custom_env["BUILD_NAME"] = f"{program_name}"
result_make = subprocess.run("make", cwd=program_dir, env=custom_env)
if result_make.returncode != 0:
    print("Make failed")

########### Object File manipulation ###########
object_file = ObjectFile.ObjectFile(program_name, program_name)
# entries:
entry_working_on_1 = object_file.globalize_and_rename("entry_working_on_1")
symbols.append(entry_working_on_1)
entry_working_on_2 = object_file.globalize_and_rename("entry_working_on_2")
symbols.append(entry_working_on_2)

MATRIX_SIZE = 1024
BLOCK_WIDTH = 256
num_blocks = MATRIX_SIZE // BLOCK_WIDTH
num_cores = 2 # Assuming 2 cores as per original logic

# matrix_c = C.DataDec("matrix_c", "int8_t", MATRIX_SIZE * MATRIX_SIZE)
# symbols.append(matrix_c)
# commands.append(C.RandomDataCommand(matrix_c))

# Calculate offsets relative to core instruction base address
# Use original values as offsets relative to core instruction base address
row_a1_offset = 0x100200
row_a2_offset = row_a1_offset + MATRIX_SIZE
block_b_offset = row_a2_offset + MATRIX_SIZE
row_c1_offset = block_b_offset + MATRIX_SIZE * BLOCK_WIDTH
row_c2_offset = row_c1_offset + MATRIX_SIZE

# Print offsets for verification
print(f"row_a1_offset: {hex(row_a1_offset)}")
print(f"row_a2_offset: {hex(row_a2_offset)}")
print(f"block_b_offset: {hex(block_b_offset)}")
print(f"row_c1_offset: {hex(row_c1_offset)}")
print(f"row_c2_offset: {hex(row_c2_offset)}")

# Create Sections
section_text = Section.Section(
    f"vicuna_text_{program_name}", f"*vector_program_{program_name}.o(.text)")
sections.append(section_text)
section_data = Section.Section(
    f"vicuna_data_{program_name}", f"*vector_program_{program_name}.o(.data)")
sections.append(section_data)

commands.append(C.PrintCommand(f"Matrix Multiplication, with {MATRIX_SIZE}x{MATRIX_SIZE} matrices on {num_cores} cores"))

matrix_a_mm = 0x0
matrix_b_mm = matrix_a_mm + MATRIX_SIZE * MATRIX_SIZE
matrix_c_mm = matrix_b_mm + MATRIX_SIZE * MATRIX_SIZE

commands.append(C.RandomDmaFillCommand(matrix_a_mm, MATRIX_SIZE * MATRIX_SIZE))
commands.append(C.RandomDmaFillCommand(matrix_b_mm, MATRIX_SIZE * MATRIX_SIZE))
commands.append(C.RandomDmaFillCommand(matrix_c_mm, MATRIX_SIZE * MATRIX_SIZE))

commands.append(C.PrintCommand("Initialized Main Memory"))

########### Setup Commands ###########
for i in range(1):
    commands.append(C.ResetTimeCommand())
    for j in range(num_cores):
        # Load program text to both cores
        commands.append(C.MemCommand(section_text, C.Core(j).getTextBaseAddress(), source_bus=C.BUS_XBAR, target_bus=C.BUS_XBAR))
    commands.append(C.StartTimerCommand())

    # Instantiate the new MatMulManagementCommand
    matmul_command = C.MatMulManagementCommand(
        matrix_size=MATRIX_SIZE,
        block_width=BLOCK_WIDTH,
        num_cores=num_cores,
        matrix_a_mm=matrix_a_mm,
        matrix_b_mm=matrix_b_mm,
        matrix_c_mm=matrix_c_mm,
        row_a1_offset=row_a1_offset,
        row_a2_offset=row_a2_offset, # Pass both offsets, C code might use them later
        block_b_offset=block_b_offset,
        row_c1_offset=row_c1_offset,
        row_c2_offset=row_c2_offset, # Pass both offsets
        entry_symbol=entry_working_on_1, # Pass the symbol name string
        section=section_text # Pass the section object containing the symbol
    )
    commands.append(matmul_command)

    commands.extend([
        C.StopTimerCommand(),
        C.PrintTimerCommand(),
    ])

# commands.append(C.MemCommand(matrix_c_mm, matrix_c, source_bus=C.BUS_DDR, target_bus=C.BUS_XBAR))
# commands.append(C.PrintArrayCommand(matrix_c.name, MATRIX_SIZE*MATRIX_SIZE, width=MATRIX_SIZE))

# size can be left empty if copying a whole section

# Create command provider and linkerscript
C.create_command_provider(
    "./build/command_provider.c", commands, sections, symbols)
Section.modifyLdFile("./build/lld_link.ld", sections)
