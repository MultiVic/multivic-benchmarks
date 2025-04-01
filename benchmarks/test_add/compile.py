import sys
sys.path.append("../../compile_helper/command")
sys.path.append("../../compile_helper/")
sys.path.append("../../compile_helper/linker")
import Section
import Commands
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
    f"vicuna_text_{program_name}", f"*vector_program_{program_name}.o(.text)", 0x10)
sections.append(section)

# Create commands
commands.append(Commands.ResetTimeCommand())
# size can be left empty if copying a whole section
commands.append(Commands.MemCommand(section, Commands.Core(
    core_id).getTextAddress(), 0, Commands.BUS_XBAR, Commands.BUS_XBAR))
core_0_status_management = 1
core_0_status_vicuna = 0
commands.append(Commands.SetStatusCommand(core_id, new_entry,
                section, core_0_status_management, core_0_status_vicuna))
core_0_status_vicuna != core_0_status_vicuna
commands.append(Commands.StartTimerCommand())

commands.append(Commands.WaitTillDoneCommand(core_id, 1))
commands.append(Commands.StopTimerCommand())
commands.append(Commands.PrintTimerCommand())

# Create command provider and linkerscript
Commands.create_command_provider(
    "./build/command_provider.c", commands, sections, symbols)
Section.modifyLdFile("./build/lld_link.ld", sections)
