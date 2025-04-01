import sys
sys.path.append("../../compile_helper/command")
sys.path.append("../../compile_helper/")
sys.path.append("../../compile_helper/linker")
import Section
import Commands
import subprocess
import os

program_dir = "./program"
custom_env = os.environ.copy()

result_clean = subprocess.run(
    ["make", "clean"], cwd=program_dir, env=custom_env)
commands = []
sections = []
for i in range(1):
    # generate object files
    custom_env["ADDITION_VALUE"] = str(i)
    custom_env["BUILD_NAME"] = f"{i}"
    result_make = subprocess.run("make", cwd=program_dir, env=custom_env)
    if result_make.returncode != 0:
        print("Make failed")

    # unite object files
    unite_cmd = f"ld.lld -r $(find ./program/build/{i} -type f -name \"*.o\") -o ./build/vector_program_{i}.o"
    result_unite = subprocess.run(["sh", "-c", unite_cmd])
    if result_unite.returncode != 0:
        print("Uniting the object files into one large one failed")

    # compact
    section = Section.Section(
        f"vicuna_text_{i}", f"*vector_program_{i}.o(.text)", 0x10)
    sections.append(section)

    commands.append(Commands.PrintCommand("test-4\\n"))
    commands.append(Commands.ResetTimeCommand())
    commands.append(Commands.StartTimerCommand())
    commands.append(Commands.MemCommand(section, Commands.Core(
        0).getTextAddress(), 0, Commands.BUS_XBAR, Commands.BUS_XBAR))
    commands.append(Commands.WaitCommand(10))
    commands.append(Commands.PrintCommand("test-5\\n"))
    commands.append(Commands.StopTimerCommand())
    commands.append(Commands.PrintTimerCommand())
# print(Commands.generateCFunction(commands,"provider"))
Commands.create_command_provider(
    "./build/command_provider.c", commands, sections, [])
Section.modifyLdFile("./build/lld_link.ld", sections)


# create load_instructions
#    -> create spin lock
# create abstraction for auto loader
