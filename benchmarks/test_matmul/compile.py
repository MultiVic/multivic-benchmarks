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

MATRIX_SIZE = 8
BLOCK_WIDTH = 4

row_a1 = 0x100200
row_a2 = row_a1 + MATRIX_SIZE
block_b = row_a2 + MATRIX_SIZE
row_c1 = block_b + MATRIX_SIZE * BLOCK_WIDTH
row_c2 = row_c1 + MATRIX_SIZE

# Create Sections
section_text = Section.Section(
    f"vicuna_text_{program_name}", f"*vector_program_{program_name}.o(.text)")
sections.append(section_text)
section_data = Section.Section(
    f"vicuna_data_{program_name}", f"*vector_program_{program_name}.o(.data)")
sections.append(section_data)

# Declare Data
matrix_a = C.DataDec("matrix_a", "uint8_t", MATRIX_SIZE * MATRIX_SIZE)
matrix_b = C.DataDec("matrix_b", "uint8_t", MATRIX_SIZE * MATRIX_SIZE)
matrix_c = C.DataDec("matrix_c", "uint8_t", MATRIX_SIZE * MATRIX_SIZE)
symbols.append(matrix_a)
symbols.append(matrix_b)
symbols.append(matrix_c)
commands.append(C.RandomDataCommand(matrix_a))
commands.append(C.RandomDataCommand(matrix_b))
commands.append(C.RandomDataCommand(matrix_c))

########### Setup Commands ###########
commands.extend([C.ResetTimeCommand(),
                 # for both cores
                 C.MemCommand(section_text, C.Core(
                     0).getTextAddress(), 0, C.BUS_XBAR, C.BUS_XBAR),
                 C.MemCommand(section_text, C.Core(
                     1).getTextAddress(), 0, C.BUS_XBAR, C.BUS_XBAR),
                 C.StartTimerCommand(),
                 ])

# Print Input Matrices

def wait(core_id):
    commands.append(C.WaitTillDoneCommand(core_id))

def load_row_a(row, core, buf1):
    destination = C.Core(core).getTextBaseAddress() + row_a1 if buf1 else C.Core(core).getTextBaseAddress() + row_a2
    commands.append(C.MemCommand(matrix_a, destination, size=MATRIX_SIZE, source_bus=C.BUS_XBAR, target_bus=C.BUS_XBAR, source_offset=row * MATRIX_SIZE))

def load_block_b(block, core):
    destination = C.Core(core).getTextBaseAddress() + block_b
    for i in range(MATRIX_SIZE):
        commands.append(C.MemCommand(matrix_b, destination + i * BLOCK_WIDTH, size=BLOCK_WIDTH, source_bus=C.BUS_XBAR, target_bus=C.BUS_XBAR, source_offset=(i* MATRIX_SIZE + block * BLOCK_WIDTH)))

def load_row_b(row, block, core, buf1):
    destination = C.Core(core).getTextBaseAddress() + block_b + row * BLOCK_WIDTH
    commands.append(C.MemCommand(matrix_b, destination, size=BLOCK_WIDTH, source_bus=C.BUS_XBAR, target_bus=C.BUS_XBAR, source_offset=row * MATRIX_SIZE + block * BLOCK_WIDTH))
    

def store_row_c(row, block, core, buf1):
    source = C.Core(core).getTextBaseAddress() + row_c1 if buf1 else C.Core(core).getTextBaseAddress() + row_c2
    commands.append(C.MemCommand(source, matrix_c, size=BLOCK_WIDTH, target_bus=C.BUS_XBAR, source_bus=C.BUS_XBAR, target_offset=row * MATRIX_SIZE+ block * BLOCK_WIDTH))
        
def run(core_id):
    commands.append(C.SetStatusCommand(core_id, entry_working_on_1, section_text))

num_blocks = MATRIX_SIZE // BLOCK_WIDTH
num_cores = 2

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
