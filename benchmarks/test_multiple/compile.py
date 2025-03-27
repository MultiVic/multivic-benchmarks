import subprocess
import os
import sys
sys.path.append("../../compile_helper/command")
sys.path.append("../../compile_helper/")
sys.path.append("../../compile_helper/linker")
import Commands
import Section
programs = []

program_dir = "./program"
custom_env = os.environ.copy()

result_clean = subprocess.run(["make", "clean"], cwd=program_dir,env=custom_env)
commands = []
sections = []
for i in range(5):
    custom_env["ADDITION_VALUE"]=str(i);
    custom_env["BUILD_NAME"]=f"{i}";
    result = subprocess.run("make", cwd=program_dir,env=custom_env)
    commands.append(Commands.MemCommand(0,0,0,0,0))
    sections.append(Section.Section(".test-name",".source(.text)",0x10))
print(Commands.generateCFunction(commands,"provider"))
Section.modifyLdFile("./build/link.ld",sections)


# create load_instructions
#    -> create spin lock
# create abstraction for auto loader 
