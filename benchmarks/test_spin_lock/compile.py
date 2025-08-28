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

# unite object files
object_file = ObjectFile.ObjectFile(program_name, program_name)
new_entry = object_file.globalize_and_rename("entry")
symbols.append(new_entry)

# Create Sections
section = Section.Section(
    f"vicuna_text_{program_name}", f"*vector_program_{program_name}.o(.text)")
sections.append(section)
# Create commandsk
core_0_status_management = 1
core_0_status_vicuna = 0
commands.extend([C.ResetTimeCommand(),
                 C.MemCommand(section, C.Core(
                     core_id).getTextAddress(), 0, C.BUS_XBAR, C.BUS_XBAR),
                 C.SetStatusCommand(core_id, new_entry,
                                    section),

                 C.StartTimerCommand(),
                 C.WaitTillDoneCommand(core_id, 1),
                 C.StopTimerCommand(),
                 C.PrintTimerCommand(),
                 ])
core_0_status_vicuna != core_0_status_vicuna
# size can be left empty if copying a whole section

# Create command provider and linkerscript
C.create_command_provider(
    "./build/command_provider.c", commands, sections, symbols)
Section.modifyLdFile("./build/lld_link.ld", sections)
