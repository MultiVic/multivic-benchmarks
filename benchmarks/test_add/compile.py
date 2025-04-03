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
core_id = 0

# generate object files
custom_env["BUILD_NAME"] = f"{program_name}"
result_make = subprocess.run("make", cwd=program_dir, env=custom_env)
if result_make.returncode != 0:
    print("Make failed")

########### Object File manipulation ########### 
object_file = ObjectFile.ObjectFile(program_name, program_name)
# entries:
entry_final = object_file.globalize_and_rename("entry_final")
data1 = object_file.globalize_and_rename("data1")
data2 = object_file.globalize_and_rename("data2")
symbols.extend([entry_final,data1,data2])
entries = [[None] * 2 for _ in range(2)]
for core_id, entry_id in product(range(2), range(2)):
    entry = object_file.globalize_and_rename(f"entryV{core_id}_{entry_id}")
    entries[core_id][entry_id] = entry
    symbols.append(entry)

data1_pos = 0x100300
data2_pos = 0x100400


object_file1 = ObjectFile.ObjectFile(program_name, "1")
# entries:
data3 = object_file1.globalize_and_rename("data1")
data4 = object_file1.globalize_and_rename("data2")
# Create Sections
section_text = Section.Section(
    f"vicuna_text_{program_name}", f"*vector_program_{program_name}.o(.text)")
sections.append(section_text)
section_data = Section.Section(
        f"vicuna_data_{program_name}", f"*vector_program_{program_name}.o(.data)")
sections.append(section_data)

section_text = Section.Section(
    f"vicuna_text_1", f"*vector_program_1.o(.text)")
sections.append(section_text)
########### Setup Commands ########### 
commands.extend([C.ResetTimeCommand(),
                 # for both cores
                 C.MemCommand(section_text, C.Core(
                     0).getTextAddress(), 0, C.BUS_XBAR, C.BUS_XBAR),
                 C.MemCommand(section_text, C.Core(
                     1).getTextAddress(), 0, C.BUS_XBAR, C.BUS_XBAR),
                 C.StartTimerCommand(),
                 ])

# We start of by copying "A" and "D" into data1 of the cores as their init values.
commands.extend([C.ResetTimeCommand(),
                 C.MemCommand(section_text, C.Core(
                     core_id).getTextAddress(), 0, C.BUS_XBAR, C.BUS_XBAR),
                 C.SetStatusCommand(core_id, entry_final,
                                    section_text),

                 C.StartTimerCommand(),
                 C.WaitTillDoneCommand(core_id, 1),
                 C.StopTimerCommand(),
                 C.PrintTimerCommand(),
                 ])
# size can be left empty if copying a whole section

# Create command provider and linkerscript
C.create_command_provider(
    "./build/command_provider.c", commands, sections, symbols)
Section.modifyLdFile("./build/lld_link.ld", sections)
