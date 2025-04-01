#include "../../common/common.h"
#include "command/command.h"
#include "command/command_provider.h"
#include "lib/dma.h"
#include <stdint.h>

int main(void) {
    // Give the DMA access to the management core data scratchpad
    // TODO: move this into the execute_mem_command
    dma_set_memory_range(DMA_FROM_BASE_ADDR(DMA_BASE), 0x00100000, 0x10000);
    ExecutionSettings execution_settings;

    Command *commands;
    uint32_t size;
    commands = getCommands(&size, &execution_settings);
    for (int i = 0; i < size; i++) {
        execute_command(commands[i], &execution_settings);
    }

    while (1) {
        asm volatile("wfi");
    }
    return 0;
}
