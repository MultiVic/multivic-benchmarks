# Copyright (c) 2025 Ben Krusekamp
# Licensed under the MIT license. See LICENSE file in the project root for details.
# SPDX-License-Identifier: MIT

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
symbols.append(entry_final)
entries = [[None] * 2 for _ in range(2)]
for core_id, entry_id in product(range(2), range(2)):
    entry = object_file.globalize_and_rename(f"entryV{core_id}_{entry_id}")
    entries[core_id][entry_id] = entry
    symbols.append(entry)

data1_pos = 0x100300
data2_pos = 0x100400

# Create Sections
section_text = Section.Section(
    f"vicuna_text_{program_name}", f"*vector_program_{program_name}.o(.text)")
sections.append(section_text)
section_data = Section.Section(
    f"vicuna_data_{program_name}", f"*vector_program_{program_name}.o(.data)")
sections.append(section_data)

# Declare Data
data = []
for i in range(6):
    ele = C.DataDec(f"data{i}", "uint8_t", 256)
    data.append(ele)
    symbols.append(ele)
    commands.append(C.RandomDataCommand(ele))

data_result = C.DataDec("data_result", "uint8_t", 256)
symbols.append(data_result)
commands.append(C.RandomDataCommand(data_result))

########### Setup Commands ###########
commands.extend([C.ResetTimeCommand(),
                 # for both cores
                 C.MemCommand(section_text, C.Core(
                     0).getTextAddress(), 0, C.BUS_XBAR, C.BUS_XBAR),
                 C.MemCommand(section_text, C.Core(
                     1).getTextAddress(), 0, C.BUS_XBAR, C.BUS_XBAR),
                 C.StartTimerCommand(),
                 ])


def load_and_calc(entry, mem1, mem2, core, entry_section):
    if mem1 is not None:
        commands.append(C.MemCommand(
            mem1, core.getTextBaseAddress() + data1_pos, target_bus=C.BUS_XBAR))
    if mem2 is not None:
        commands.append(C.MemCommand(
            mem2, core.getTextBaseAddress() + data2_pos, target_bus=C.BUS_XBAR))
    commands.append(C.SetStatusCommand(core.core_id, entry, entry_section))


def wait(core_id):
    commands.append(C.WaitTillDoneCommand(core_id))


load_and_calc(entries[0][0], data[0], data[1], C.Core(0), section_text)
load_and_calc(entries[1][0], data[3], data[4], C.Core(1), section_text)
wait(0)
load_and_calc(entries[0][1], None, data[2], C.Core(0), section_text)
wait(1)
load_and_calc(entries[1][1], None, data[5], C.Core(1), section_text)
wait(0)
wait(1)
# now we copy the result of core 1 into the second operant of core 0
commands.append(C.MemCommand(
    C.Core(1).getTextBaseAddress() + data1_pos, C.Core(0).getTextBaseAddress() + data2_pos, size=256,source_bus=C.BUS_XBAR,target_bus=C.BUS_XBAR))
load_and_calc(entry_final, None, None, C.Core(0), section_text)
wait(0)
commands.append(C.MemCommand(
    C.Core(0).getTextBaseAddress() + data1_pos, data_result, source_bus=C.BUS_XBAR))

commands.extend([
    C.StopTimerCommand(),
    C.PrintTimerCommand(),
])
# size can be left empty if copying a whole section

# Create command provider and linkerscript
C.create_command_provider(
    "./build/command_provider.c", commands, sections, symbols)
Section.modifyLdFile("./build/lld_link.ld", sections)
