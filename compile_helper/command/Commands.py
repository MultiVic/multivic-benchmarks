class StatusReadyCommand:
    def __init__(self, jump_addrs):
        self.jump_addrs=jump_addrs;


class MemCommand:
    def __init__(self, source_address,target_address,size,source_bus,target_bus):
        self.source_address = source_address
        self.target_address = target_address
        self.size = size
        self.source_bus = source_bus
        self.target_bus = target_bus

    def toCCode(self) -> str:
        return f"""
        {{
            .type = MEM,
            .command.mem = &((MemCommand){{
                .source_address = (uint32_t){self.source_address},
                .source_bus = {self.source_bus},
                .target_address = (uint32_t){self.target_address},
                .target_bus = {self.target_bus},
                .size = {self.size}
            }})
        }};
        """.strip()

class WaitCommand:
    def __init__(self, duration):
        self.duration = duration

class WaitTillDoneCommand:
    def __init__(self, core, target_status):
        self.core = core
        self.target_status = target_status

def generateCFunction(commands: list, function_name: str) -> str:
    commands_code = ",\n        ".join([cmd.toCCode() for i, cmd in enumerate(commands)])
    return f"""
    Command* {function_name}() {{
        static Command commands[] = {{
            {commands_code}
        }};
        return commands;
    }}
    """.strip()
