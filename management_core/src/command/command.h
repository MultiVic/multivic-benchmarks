// Copyright (c) 2025 Maximilian Kirschner, Ben Krusekamp
// Licensed under the MIT license. See LICENSE file in the project root for details.
// SPDX-License-Identifier: MIT

#ifndef COMMAND_H
#define COMMAND_H

#include "command_declarations.h"

/**
 * Contains information about how to execute commands.
 */
typedef struct {
    unsigned debug_over_uart : 1;
    void *dma_adress;
    unsigned time_between_polls_wait_done : 32;
    unsigned vicuna_instr_start : 32;
    unsigned vicuna_data_start : 32;
    unsigned vicuna_instr_offset : 32;
    unsigned vicuna_data_offset : 32;
    unsigned vicuna_status_offset : 32;
} ExecutionSettings;

/**
 * Executes any command with given settings.
 * Acts as a wrapper around all specific execute commands.
 *
 * @param command The command to be executed.
 * @param settings The settings used to execute the command.
 */
void execute_command(Command command, ExecutionSettings *settings);

void execute_mem_command(MemCommand *command, ExecutionSettings *settings);
void execute_wait_command(WaitCommand command, ExecutionSettings *settings);
void execute_wait_till_done_command(WaitTillDoneCommand command, ExecutionSettings *settings);
void execute_print_command(PrintCommand *command, ExecutionSettings *settings);
void execute_reset_timer(ExecutionSettings *settings);
void execute_start_timer(ExecutionSettings *settings);
void execute_stop_timer(ExecutionSettings *settings);
void execute_print_timer(ExecutionSettings *settings);
void execute_random_command(RandomDataCommand *command,ExecutionSettings *settings);
void execute_print_array_command(PrintArrayCommand *command, ExecutionSettings *settings);
void execute_random_dma_fill_command(RandomDmaFillCommand *command, ExecutionSettings *settings);
void execute_block_mem_command(BlockMemCommand *command, ExecutionSettings *settings);
void execute_mat_mul_management_command(MatMulManagementCommand *command, ExecutionSettings *settings);

#endif // COMMAND_H
