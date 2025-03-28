#include "../../common/common.h"
#include "command/command.h"
#include "lib/dma.h"
#include "lib/uart.h"
#include <stdint.h>

uint32_t vicuna0_status0_pos = 0x300000 + STATUS0_OFFSET;
extern const uint32_t load_start_text_vector;
// TODO: Very weird behaviour. If the size is set to the size, the program
// crashes. For this reason start is added onto it, idk
extern const uint32_t load_size_text_vector;
extern const uint32_t VECTOR_PROGRAM_OFFSET;

// extern EntryFunction entry;
extern EntryFunction entry;
struct VicunaStatus vicuna0_status = {0, 1, 0};

int main(void) {
    // Give the DMA access to the management core data scratchpad
    // TODO: move this into the execute_mem_command
    dma_set_memory_range(DMA_FROM_BASE_ADDR(DMA_BASE), 0x00100000, 0x10000);
    vicuna0_status.entry_function = (EntryFunction)&entry -
                                    (uint32_t)&load_start_text_vector +
                                    (uint32_t)&VECTOR_PROGRAM_OFFSET;

    ExecutionSettings execution_settings = {
        .dma_adress = DMA_FROM_BASE_ADDR(DMA_BASE),
        .debug_over_uart = 0,
        .vicuna_instr_start = 0x00200000,
        .vicuna_data_start = 0x00300000,
        .vicuna_data_offset = 0x00200000,
        .vicuna_instr_offset = 0x00200000,
        .vicuna_status_offset = STATUS0_OFFSET};

    MemCommand command_get_status = {
        .source_address = (uint32_t)&vicuna0_status,
        .source_bus = 1,
        .target_address = (uint32_t)vicuna0_status0_pos,
        .target_bus = 1,
        .size = sizeof(struct VicunaStatus)};

    MemCommand command_load_instr = {.source_address =
        (uint32_t)&load_start_text_vector,
        .source_bus = 1,
        .target_address = 0x201000,
        .target_bus = 1,
        .size = (uint32_t)&load_size_text_vector};

    PrintCommand print_test = {.message = "test\n"};

    WaitTillDoneCommand wait_command = {.core = 0, .target_status = 1};
    Command commands[] = {
        {.type = MEM, .command = {.mem = &command_load_instr}},
        {.type = MEM, .command = {.mem = &command_get_status}},
        {.type = WAIT_TILL_DONE, .command = {.wait_till_done = wait_command}},
        {.type = PRINT, .command = {.print = &print_test}}};

    for (int i = 0; i < 4; i++) {
        execute_command(commands[i], &execution_settings);
    }

    while (1) {
        asm volatile("wfi");
    }
    return 0;
}
