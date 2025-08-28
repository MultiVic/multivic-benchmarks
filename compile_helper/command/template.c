// Copyright (c) 2025 Maximilian Kirschner, Ben Krusekamp
// Licensed under the MIT license. See LICENSE file in the project root for details.
// SPDX-License-Identifier: MIT

#include "../../../common/common.h"
#include "../lib/dma.h"
#include "command.h"
#include <stdint.h>

/*EXTERN*/

extern const uint32_t VECTOR_PROGRAM_OFFSET;

Command *getCommands(uint32_t *size,ExecutionSettings *settings) {
    // set dma base
    dma_set_memory_range(DMA_FROM_BASE_ADDR(DMA_BASE), 0x00100000, 0x3000000);
    static ExecutionSettings execution_settings = {
        .dma_adress = DMA_FROM_BASE_ADDR(DMA_BASE),
        .debug_over_uart = /*DEBUG*/,
        .vicuna_instr_start = 0x00200000,
        .vicuna_data_start = 0x00300000,
        .vicuna_data_offset = 0x00200000,
        .vicuna_instr_offset = 0x00200000,
        .vicuna_status_offset = STATUS0_OFFSET};

    *settings = execution_settings;

    /*COMMANDS*/

    static Command commands[] = {
        /*COMMAND_LIST*/
    };
    *size = /*SIZE*/;

    return commands;
}
