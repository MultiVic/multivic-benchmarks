import os
import Section
import sys
sys.path.append("../linker/")


class StatusReadyCommand:
    def __init__(self, jump_addrs):
        self.jump_addrs = jump_addrs


class MemCommand:
    def __init__(self, source, target, size, source_bus, target_bus):
        self.source = source
        self.target = target
        # TODO: is target address always = target?
        self.target_address = target
        self.size = size
        self.source_bus = source_bus
        self.target_bus = target_bus
        if isinstance(source, Section.Section):
            self.source_address = f"(uint32_t)&{source.getStartSymbol()}"
            self.size = f"(uint32_t)&{source.getEndSymbol()} - (uint32_t)&{source.getStartSymbol()}"
        else:
            self.source_address = source

    def toCList(self,name) -> str:
        return f"""
            {{ .type = MEM,
            .command.mem = &{name}
        }}
        """

    def toCCode(self,name) -> str:
        return f"""
            static MemCommand {name};
            {name}.source_address = (uint32_t){self.source_address};
            {name}.source_bus = {self.source_bus};
            {name}.target_address = (uint32_t){self.target_address};
            {name}.target_bus = {self.target_bus};
            {name}.size = {self.size};
        """.strip()


class WaitCommand:
    def __init__(self, duration):
        self.duration = duration


class WaitTillDoneCommand:
    def __init__(self, core, target_status):
        self.core = core
        self.target_status = target_status


def generateCFunction(commands: list, function_name: str) -> str:
    commands_code = ",\n        ".join(
        [cmd.toCCode() for i, cmd in enumerate(commands)])
    return f"""
    Command* {function_name}() {{
        static Command commands[] = {{
            {commands_code}
        }};
        return commands;
    }}
    """.strip()


def create_command_provider(output_path: str, commands: list, sections: list, symbols: list):
    extern_declarations = []
    command_declarations = []
    command_list = []
    size = commands.__len__
    for section in sections:
        extern_declarations.append(section.toExternDeclaration())

    for symbol in symbols:
        extern_declarations.append(section.toExternDeclaration())

    for i, command in enumerate(commands):
        name = f"command_{i}"
        command_list.append(command.toCList(name))
        command_declarations.append(command.toCCode(name))

    script_dir = os.path.dirname(os.path.abspath(__file__))
    template_path = os.path.join(script_dir, "command_provider.c")

    try:
        with open(template_path, "r", encoding="utf-8") as file:
            content = file.read()

        modified_content = content.replace("/*EXTERN*/", "\n".join(
            extern_declarations)).replace("/*COMMANDS*/", ",\n".join(command_declarations)).replace("/*COMMAND_LIST*/", ",\n".join(command_list)).replace("/*SIZE*/", str(len(commands)))

        with open(output_path, 'w', encoding='utf-8') as file:
            file.write(modified_content)

        print(f"command_provider.c file written to {output_path}")

    except Exception as e:
        print(f"Error:{e}")
