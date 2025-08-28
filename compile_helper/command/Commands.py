# Copyright (c) 2025 Maximilian Kirschner, Ben Krusekamp
# Licensed under the MIT license. See LICENSE file in the project root for details.
# SPDX-License-Identifier: MIT

import sys
sys.path.append("../linker/")
import Section
import os

BUS_DDR = 0
BUS_XBAR = 1


class Core:
    def __init__(self, core_id):
        self.core_id = core_id

    def getTextAddress(self):
        return 0x00200000 * (self.core_id+1) + 0x1000

    def getDataAddress(self):
        return self.getTextAddress() + 0x00100000

    def getTextBaseAddress(self):
        return 0x00200000 * (self.core_id+1)

    def getDataBaseAddress(self):
        return 0x200000 * (self.core_id+1) + 0x100000


class DataDec:
    def __init__(self, name, type, length):
        self.name = name
        self.type = type
        self.length = length

    def toCDec(self):
        return f"static {self.type} {self.name}[{self.length}];"


class VicunaData:
    def __init__(self, symbol_name, core_id, section):
        self.symbol_name = symbol_name
        self.core_id = core_id


class StatusReadyCommand:
    def __init__(self, jump_addrs):
        self.jump_addrs = jump_addrs


class MemCommand:
    def __init__(self, source, target, size=None, source_bus=None, target_bus=None, source_offset=None, target_offset=None):
        self.size = size

        if isinstance(target, DataDec):
            if target_offset is not None:
                self.target_address = f"(uint32_t)&{target.name}[{target_offset}]"
            else:
                self.target_address = f"(uint32_t)&{target.name}"
            self.size = f"{target.length} * sizeof({target.type})"
            self.target_bus = BUS_XBAR
        elif isinstance(target, VicunaData):
            self.target_address = f""
            self.target_bus = BUS_XBAR
        else:
            self.target_address = target
            self.target_bus = target_bus

        if isinstance(source, Section.Section):
            self.source_address = f"(uint32_t)&{source.getStartSymbol()}"
            self.size = f"(uint32_t)&{source.getEndSymbol()} - (uint32_t)&{source.getStartSymbol()}"
            self.source_bus = BUS_XBAR
        elif isinstance(source, DataDec):
            if source_offset is not None:
                self.source_address = f"(uint32_t)&{source.name}[{source_offset}]"
            else:
                self.source_address = f"(uint32_t)&{source.name}"
            self.size = f"{source.length} * sizeof({source.type})"
            self.source_bus = BUS_XBAR
        else:
            self.source_address = source
            self.source_bus = source_bus

        if size is not None and size != 0:
            self.size = size

    def toCList(self, name) -> str:
        return f"""{{ .type = MEM, .command.mem = &{name} }}"""

    def toCCode(self, name) -> str:
        return f"""
    static MemCommand {name};
    {name}.source_address = (uint32_t){self.source_address};
    {name}.source_bus = {self.source_bus};
    {name}.target_address = (uint32_t){self.target_address};
    {name}.target_bus = {self.target_bus};
    {name}.size = {self.size};"""


class SetStatusCommand:
    def __init__(self, core, entry_symbol, section):
        self.core = core
        self.entry_symbol = entry_symbol
        self.section = section
        self.status_man = 1
        self.status_vic = 0

    def toCList(self, name) -> str:
        return f"""{{ .type = MEM, .command.mem = &{name} }}"""

    def toCCode(self, name) -> str:
        return f"""
    static struct VicunaStatus {name}_vicuna_status = {{0,{self.status_man},{self.status_vic} }};
    {name}_vicuna_status.entry_function = (EntryFunction)&{self.entry_symbol}- (uint32_t)&{self.section.getStartSymbol()} + (uint32_t)&VECTOR_PROGRAM_OFFSET;
    static MemCommand {name};
    {name}.source_address = (uint32_t)&{name}_vicuna_status;
    {name}.source_bus = 1;
    {name}.target_address = (uint32_t){Core(self.core).getDataBaseAddress()} + STATUS0_OFFSET;
    {name}.target_bus = 1;
    {name}.size = sizeof(struct VicunaStatus);"""


class RandomDataCommand:
    def __init__(self, data):
        self.data = data

    def toCList(self, name):
        return f"""{{ .type = RANDOM_DATA, .command.random = &{name} }}"""

    def toCCode(self, name):
        return f"""
    static RandomDataCommand {name};
    {name}.start = (uint32_t)&{self.data.name};
    {name}.size = {self.data.length} * sizeof({self.data.type});"""


class WaitCommand:
    def __init__(self, duration):
        self.duration = duration

    def toCList(self, name) -> str:
        return f"""{{ .type = WAIT, .command.wait.duration = {self.duration} }}"""

    def toCCode(self, name) -> str:
        return ""


class PrintCommand:
    def __init__(self, message):
        self.message = message

    def toCList(self, name) -> str:
        return f"""{{ .type = PRINT, .command.print = &{name} }}"""

    def toCCode(self, name) -> str:
        return f"""
    static PrintCommand {name};
    {name}.message = "{self.message}";"""



class WaitTillDoneCommand:
    def __init__(self, core, target_status=1):
        self.core = core
        self.target_status = target_status

    def toCList(self, name) -> str:
        return f"""{{ .type = WAIT_TILL_DONE, .command.wait_till_done = {{ .core = {self.core}, .target_status = {self.target_status} }} }}"""

    def toCCode(self, name) -> str:
        return ""


class ResetTimeCommand:
    def toCList(self, name) -> str:
        return "{ .type = RESET_TIMER }"

    def toCCode(self, name) -> str:
        return ""


class StartTimerCommand:
    def toCList(self, name) -> str:
        return "{ .type = START_TIMER }"

    def toCCode(self, name) -> str:
        return ""


class StopTimerCommand:
    def toCList(self, name) -> str:
        return "{ .type = STOP_TIMER }"

    def toCCode(self, name) -> str:
        return ""


class PrintTimerCommand:
    def toCList(self, name) -> str:
        return "{ .type = PRINT_TIMER }"

    def toCCode(self, name) -> str:
        return ""


class PrintArrayCommand:
    def __init__(self, array_ptr, size, offset=0, width=0):
        self.array_ptr = array_ptr
        self.size = size
        self.width = width  # Width of the matrix (elements per row)
        self.offset = offset

    def toCList(self, name) -> str:
        return f"""{{ .type = PRINT_ARRAY, .command.print_array = &{name} }}"""

    def toCCode(self, name) -> str:
        return f"""
    static PrintArrayCommand {name};
    {name}.array_ptr = (int8_t*)&{self.array_ptr}[{self.offset}];
    {name}.size = {self.size};
    {name}.width = {self.width};"""


class RandomDmaFillCommand:
   def __init__(self, target_address, total_size):
       self.target_address = target_address
       self.total_size = total_size

   def toCList(self, name) -> str:
       return f"""{{ .type = RANDOM_DMA_FILL, .command.random_dma_fill = &{name} }}"""

   def toCCode(self, name) -> str:
       return f"""
   static RandomDmaFillCommand {name};
   {name}.target_address = {self.target_address};
   {name}.total_size = {self.total_size};"""

class BlockMemCommand:
    def __init__(self, source_address, target_address, row_size_bytes, num_rows, source_stride, target_stride, source_bus, target_bus):
        self.source_address = source_address
        self.target_address = target_address
        self.row_size_bytes = row_size_bytes
        self.num_rows = num_rows
        self.source_stride = source_stride
        self.target_stride = target_stride
        self.source_bus = source_bus
        self.target_bus = target_bus

    def toCList(self, name) -> str:
        return f"""{{ .type = BLOCK_MEM, .command.block_mem = &{name} }}"""

    def toCCode(self, name) -> str:
        return f"""
    static BlockMemCommand {name};
    {name}.source_address = {self.source_address};
    {name}.target_address = {self.target_address};
    {name}.row_size_bytes = {self.row_size_bytes};
    {name}.num_rows = {self.num_rows};
    {name}.source_stride = {self.source_stride};
    {name}.target_stride = {self.target_stride};
    {name}.source_bus = {self.source_bus};
    {name}.target_bus = {self.target_bus};"""

# --- New MatMulManagementCommand Class ---
class MatMulManagementCommand:
    def __init__(self, matrix_size, block_width, num_cores,
                 matrix_a_mm, matrix_b_mm, matrix_c_mm,
                 row_a1_offset, row_a2_offset, block_b_offset, row_c1_offset, row_c2_offset,
                 entry_symbol, section):
        self.matrix_size = matrix_size
        self.block_width = block_width
        self.num_cores = num_cores
        self.matrix_a_mm = matrix_a_mm
        self.matrix_b_mm = matrix_b_mm
        self.matrix_c_mm = matrix_c_mm
        self.row_a1_offset = row_a1_offset
        self.row_a2_offset = row_a2_offset
        self.block_b_offset = block_b_offset
        self.row_c1_offset = row_c1_offset
        self.row_c2_offset = row_c2_offset
        self.entry_symbol = entry_symbol
        self.section = section # The Section object containing the entry symbol

    def toCList(self, name) -> str:
        return f"""{{ .type = MAT_MUL_MANAGEMENT, .command.mat_mul = &{name} }}"""

    def toCCode(self, name) -> str:
        # Calculate entry function offset relative to the start of the section
        # This offset will be added to the core's instruction base address in the C handler
        entry_function_offset_str = f"(uint32_t)&{self.entry_symbol} - (uint32_t)&{self.section.getStartSymbol()}"

        # Generate C code for struct initialization
        code = f"""
    static MatMulManagementCommand {name};
    {name}.matrix_size = {self.matrix_size};
    {name}.block_width = {self.block_width};
    {name}.num_cores = {self.num_cores};
    {name}.matrix_a_mm = {self.matrix_a_mm};
    {name}.matrix_b_mm = {self.matrix_b_mm};
    {name}.matrix_c_mm = {self.matrix_c_mm};
    {name}.row_a1_offset = {self.row_a1_offset};
    {name}.row_a2_offset = {self.row_a2_offset};
    {name}.block_b_offset = {self.block_b_offset};
    {name}.row_c1_offset = {self.row_c1_offset};
    {name}.row_c2_offset = {self.row_c2_offset};
    {name}.entry_function_offset = {entry_function_offset_str};"""
        return code

# --- End New MatMulManagementCommand Class ---
def create_command_provider(output_path: str, commands: list, sections: list, symbols: list):
    extern_declarations = []
    command_declarations = []
    command_list = []
    for section in sections:
        extern_declarations.append(section.toExternDeclaration())

    for symbol in symbols:
        if isinstance(symbol, DataDec):
            extern_declarations.append(symbol.toCDec())
        else:
            extern_declarations.append(f"extern const uint32_t {symbol};")

    for i, command in enumerate(commands):
        name = f"command_{i}"
        command_list.append(command.toCList(name))
        command_declarations.append(command.toCCode(name))

    script_dir = os.path.dirname(os.path.abspath(__file__))
    template_path = os.path.join(script_dir, "template.c")

    try:
        with open(template_path, "r", encoding="utf-8") as file:
            content = file.read()

            debug = 1 if os.getenv("DEBUG") else 0
        modified_content = content.replace("/*EXTERN*/", "\n".join(
            extern_declarations)).replace("/*COMMANDS*/", "\n".join(command_declarations)).replace("/*COMMAND_LIST*/", ",\n        ".join(command_list)).replace("/*SIZE*/", str(len(commands))).replace("/*DEBUG*/", str(debug))

        with open(output_path, 'w', encoding='utf-8') as file:
            file.write(modified_content)

        print(f"command_provider.c file written to {output_path}")

    except Exception as e:
        print(f"Error:{e}")
