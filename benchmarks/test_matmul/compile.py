import sys
sys.path.append("../../compile_helper/command")
sys.path.append("../../compile_helper/")
sys.path.append("../../compile_helper/linker")
import Section
import Commands as C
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
num_cores = 2

row_a1 = 0x100200
row_a2 = row_a1 + MATRIX_SIZE
block_b = row_a2 + MATRIX_SIZE
row_c1 = block_b + MATRIX_SIZE * BLOCK_WIDTH
row_c2 = row_c1 + MATRIX_SIZE

print(f"row_a1: {hex(row_a1)}")
print(f"row_a2: {hex(row_a2)}")
print(f"block_b: {hex(block_b)}")
print(f"row_c1: {hex(row_c1)}")
print(f"row_c2: {hex(row_c2)}")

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
commands.extend([C.ResetTimeCommand(),
                 # for both cores
                 C.MemCommand(section_text, C.Core(
                     0).getTextAddress(), 0, C.BUS_XBAR, C.BUS_XBAR),
                 C.MemCommand(section_text, C.Core(
                     1).getTextAddress(), 0, C.BUS_XBAR, C.BUS_XBAR),
                 C.StartTimerCommand(),
                 ])


def wait(core_id):
    commands.append(C.WaitTillDoneCommand(core_id))

def load_row_a(row, core, buf1):
    destination = C.Core(core).getTextBaseAddress() + row_a1 if buf1 else C.Core(core).getTextBaseAddress() + row_a2
    commands.append(C.MemCommand(matrix_a_mm + (row * MATRIX_SIZE), destination, size=MATRIX_SIZE, source_bus=C.BUS_DDR, target_bus=C.BUS_XBAR))

def load_block_b(block, core):
    # Append a single BlockMemCommand with parameters calculated inline
    commands.append(C.BlockMemCommand(
        source_address=matrix_b_mm + block * BLOCK_WIDTH,
        target_address=C.Core(core).getTextBaseAddress() + block_b,
        row_size_bytes=BLOCK_WIDTH,
        num_rows=MATRIX_SIZE,
        source_stride=MATRIX_SIZE, # Stride in main memory (matrix B is row-major)
        target_stride=BLOCK_WIDTH, # Stride in core memory (block is stored contiguously row-by-row)
        source_bus=C.BUS_DDR,
        target_bus=C.BUS_XBAR
    ))

def store_row_c(row, block, core, buf1):
    source = C.Core(core).getTextBaseAddress() + row_c1 if buf1 else C.Core(core).getTextBaseAddress() + row_c2
    commands.append(C.MemCommand(source, matrix_c_mm + (row * MATRIX_SIZE+ block * BLOCK_WIDTH), size=BLOCK_WIDTH, source_bus=C.BUS_XBAR, target_bus=C.BUS_DDR))
        
def run(core_id):
    commands.append(C.SetStatusCommand(core_id, entry_working_on_1, section_text))

for i in range(num_blocks//num_cores):
    for r in range(MATRIX_SIZE):
        for c in range(num_cores):
            if r == 0:
                load_block_b(i+c, c)
            if r > 0:
                wait(c)
                store_row_c(r-1, i+c, c, True)
            load_row_a(r, c, True)
            run(c)
    for c in range(num_cores):
        wait(c)
        store_row_c(MATRIX_SIZE-1, i+c, c, True)

commands.extend([
    C.StopTimerCommand(),
    C.PrintTimerCommand(),
])

# size can be left empty if copying a whole section

# Create command provider and linkerscript
C.create_command_provider(
    "./build/command_provider.c", commands, sections, symbols)
Section.modifyLdFile("./build/lld_link.ld", sections)
