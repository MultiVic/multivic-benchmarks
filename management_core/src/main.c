// Copyright (c) 2025 Maximilian Kirschner, Ben Krusekamp
// Licensed under the MIT license. See LICENSE file in the project root for details.
// SPDX-License-Identifier: MIT

#include "../../common/common.h"
#include "command/command.h"
#include "command/command_provider.h"
#include <stdint.h>

int main(void) {
    ExecutionSettings execution_settings;
    Command *commands;
    uint32_t size;

    for(int i = 0; i < 100; i++) {
        commands = getCommands(&size, &execution_settings);

        for (int i = 0; i < size; i++) {
            execute_command(commands[i], &execution_settings);
        }    
    }

    while (1) {
        asm volatile("wfi");
    }

    return 0;
}
