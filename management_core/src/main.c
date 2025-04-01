#include "../../common/common.h"
#include "command/command.h"
#include "command/command_provider.h"
#include <stdint.h>

int main(void) {
    // Give the DMA access to the management core data scratchpad
    // TODO: move this into the execute_mem_command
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
