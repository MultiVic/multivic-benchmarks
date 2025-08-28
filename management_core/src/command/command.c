// Copyright (c) 2025 Maximilian Kirschner, Ben Krusekamp
// Licensed under the MIT license. See LICENSE file in the project root for details.
// SPDX-License-Identifier: MIT

#include "command.h"
#include "../../../common/common.h"
#include "../lib/dma.h"
#include "../lib/timer.h"
#include "../lib/uart.h"
#include <stdint.h>

static timer_t timer;
static uint64_t timer_start;
static uint64_t timer_stop;

// Static buffer for the RANDOM_DMA_FILL command
#define RANDOM_DMA_BUFFER_SIZE 256
static uint8_t random_dma_buffer[RANDOM_DMA_BUFFER_SIZE];

static uint32_t vicuna_status_address(uint32_t core_id,
                                     ExecutionSettings *settings) {
    // Calculate the base address for the core's data section
    uint32_t core_data_base = settings->vicuna_data_start + settings->vicuna_data_offset * core_id;
    // Add the status offset
    return core_data_base + STATUS0_OFFSET; // Use STATUS0_OFFSET from common.h
}

// Helper to get core's instruction base address
static uint32_t vicuna_instr_base_address(uint32_t core_id, ExecutionSettings *settings) {
    return settings->vicuna_instr_start + settings->vicuna_instr_offset * core_id;
}


static uint32_t prng_state = 123456789;
static uint32_t pseudo_random() {
    prng_state = prng_state * 1664525 + 1013904223;
    return prng_state;
}

// --- MatMulManagement Helper Functions ---

static void mat_mul_wait(uint32_t core_id, ExecutionSettings *settings) {
    WaitTillDoneCommand wait_cmd = { .core = core_id, .target_status = 1 }; // Wait for vector_status = 1 (done)
    execute_wait_till_done_command(wait_cmd, settings);
}

static void mat_mul_load_row_a(uint32_t row, uint32_t core_id, MatMulManagementCommand *matmul_cmd, ExecutionSettings *settings) {
    uint32_t source_addr = matmul_cmd->matrix_a_mm + (row * matmul_cmd->matrix_size);
    // Assuming row_a1 is always used for simplicity, matching original python logic structure
    uint32_t target_addr = vicuna_instr_base_address(core_id, settings) + matmul_cmd->row_a1_offset;
    MemCommand mem_cmd = {
        .source_address = source_addr,
        .target_address = target_addr,
        .size = matmul_cmd->matrix_size,
        .source_bus = 0, // kMainMemory (From DDR)
        .target_bus = 1  // kCrossbar (To Core L1 via XBar)
    };
    execute_mem_command(&mem_cmd, settings);
}

static void mat_mul_load_block_b(uint32_t block_col_idx, uint32_t core_id, MatMulManagementCommand *matmul_cmd, ExecutionSettings *settings) {
    BlockMemCommand block_cmd = {
        .source_address = matmul_cmd->matrix_b_mm + block_col_idx * matmul_cmd->block_width,
        .target_address = vicuna_instr_base_address(core_id, settings) + matmul_cmd->block_b_offset,
        .row_size_bytes = matmul_cmd->block_width,
        .num_rows = matmul_cmd->matrix_size,
        .source_stride = matmul_cmd->matrix_size, // Stride in main memory (row-major)
        .target_stride = matmul_cmd->block_width, // Stride in core memory (contiguous block)
        .source_bus = 0, // kMainMemory (From DDR)
        .target_bus = 1  // kCrossbar (To Core L1 via XBar)
    };
    execute_block_mem_command(&block_cmd, settings);
}

static void mat_mul_store_row_c(uint32_t row, uint32_t block_col_idx, uint32_t core_id, MatMulManagementCommand *matmul_cmd, ExecutionSettings *settings) {
    // Assuming row_c1 is always used for simplicity
    uint32_t source_addr = vicuna_instr_base_address(core_id, settings) + matmul_cmd->row_c1_offset;
    uint32_t target_addr = matmul_cmd->matrix_c_mm + (row * matmul_cmd->matrix_size + block_col_idx * matmul_cmd->block_width);
    MemCommand mem_cmd = {
        .source_address = source_addr,
        .target_address = target_addr,
        .size = matmul_cmd->block_width, // Only store the relevant block width
        .source_bus = 1, // kCrossbar (From Core L1 via XBar)
        .target_bus = 0  // kMainMemory (To DDR)
    };
    execute_mem_command(&mem_cmd, settings);
}

static void mat_mul_run(uint32_t core_id, MatMulManagementCommand *matmul_cmd, ExecutionSettings *settings) {
    struct VicunaStatus status_to_set;
    // Calculate absolute entry function address relative to the start of the core's instruction memory
    status_to_set.entry_function = (EntryFunction)(matmul_cmd->entry_function_offset); // Offset is already relative to core's instr start
    status_to_set.management_status = 1; // Signal core to start
    status_to_set.vector_status = 0;     // Core should set this to 1 when done

    MemCommand set_status_cmd = {
        .source_address = (uint32_t)&status_to_set,
        .target_address = vicuna_status_address(core_id, settings),
        .size = sizeof(struct VicunaStatus),
        .source_bus = 1, // kCrossbar (Status struct is in Management Core's memory)
        .target_bus = 1  // kCrossbar (Target is Vicuna Core's data memory)
    };
    execute_mem_command(&set_status_cmd, settings);
}

// --- End MatMulManagement Helper Functions ---


void execute_command(Command command, ExecutionSettings *settings) {
    switch (command.type) {
    case MEM:
        execute_mem_command(command.command.mem, settings);
        break;
    case WAIT:
        execute_wait_command(command.command.wait, settings);
        break;
    case WAIT_TILL_DONE:
        execute_wait_till_done_command(command.command.wait_till_done,
                                       settings);
        break;
    case PRINT:
        execute_print_command(command.command.print, settings);
        break;
    case RESET_TIMER:
        execute_reset_timer(settings);
        break;
    case START_TIMER:
        execute_start_timer(settings);
        break;
    case STOP_TIMER:
        execute_stop_timer(settings);
        break;
    case PRINT_TIMER:
        execute_print_timer(settings);
        break;
    case RANDOM_DATA:
        execute_random_command(command.command.random, settings);
        break;
    case PRINT_ARRAY:
        execute_print_array_command(command.command.print_array, settings);
        break;
   case RANDOM_DMA_FILL:
       execute_random_dma_fill_command(command.command.random_dma_fill, settings);
       break;
   case BLOCK_MEM:
       execute_block_mem_command(command.command.block_mem, settings);
       break;
   case MAT_MUL_MANAGEMENT: // <-- Add this case
       execute_mat_mul_management_command(command.command.mat_mul, settings);
       break;
   }
}

void execute_mem_command(MemCommand *command, ExecutionSettings *settings) {

    if (settings->debug_over_uart) {
        uart_printf("Mem Command:\n\tsource:%x\n\ttarget:%x\n\tsize:%u\n",
                    command->source_address, command->target_address,
                    command->size);
    }

    dma_t dma = DMA_FROM_BASE_ADDR(settings->dma_adress);

    int source_bus = command->source_bus ? kCrossbar : kMainMemory;
    dma_transaction_address_t source = {.address = command->source_address,
                                        .asid = source_bus};

    int target_bus = command->target_bus ? kCrossbar : kMainMemory;
    dma_transaction_address_t target = {.address = command->target_address,
                                        .asid = target_bus};

    dma_transaction_t transaction = {
        .source = source,
        .destination = target,
        // as we only call dma_start once before reconfiguring the dma, wrap and
        // increment do nothing.
        .src_config = {.wrap = false, .increment = false},
        .dst_config = {.wrap = false, .increment = false},
        .chunk_size = command->size,
        .total_size = command->size,
        .width = kDmaTransWidth4Byte};

    if (settings->debug_over_uart) {
        uart_printf("\tsource bus: %u\n\ttarget bus: %u\n", transaction.source.asid,
            transaction.destination.asid);
    }

    dma_configure(dma, transaction);
    dma_start(dma, kDmaCopyOpcode);

    if (settings->debug_over_uart) {
        uart_printf("\tstarted transaction\n");
    }

    dma_poll_status(dma, kDmaStatusDone);

    if (settings->debug_over_uart) {
        uart_printf("\ttransaction complete\n");
    }
}

void execute_wait_command(WaitCommand command, ExecutionSettings *settings) {
    for (int i = 0; i < command.duration; i++) {
        asm volatile("nop");
    }
}
void execute_wait_till_done_command(WaitTillDoneCommand command,
                                    ExecutionSettings *settings) {
    volatile struct VicunaStatus status;

    MemCommand mem_command = {
        .target_address = (uint32_t)&status,
        .source_address = vicuna_status_address(command.core, settings),
        .size = sizeof(struct VicunaStatus),
        .target_bus = 1, // CORRECTED: Read status into Management Core memory (XBar)
        .source_bus = 1, // CORRECTED: Read status from Vicuna Core memory (XBar)
    };

    // Initial read
    execute_mem_command(&mem_command, settings);

    while (status.vector_status != command.target_status) {

        if (settings->debug_over_uart) {
            uart_printf("waiting for status %u of core %u (current: %u)\n", command.target_status, command.core, status.vector_status);
        }

        for (int i = 0; i < settings->time_between_polls_wait_done; i++) {
            asm volatile("nop");
        }

        // Poll again
        execute_mem_command(&mem_command, settings);
    }

    if (settings->debug_over_uart) {
        uart_printf("status %u reached for core %u\n", command.target_status, command.core);
    }
}

void execute_print_command(PrintCommand *command, ExecutionSettings *settings) {
    uart_printf("%s\n", command->message);
}

void execute_reset_timer(ExecutionSettings *settings) {
    timer = TIMER_FROM_BASE_ADDR(TIMER_BASE);
    timer_tick_params_t params = {.increment = 1, .prescale = 1};

    timer_reset(timer);
    timer_set_tick_params(timer, 0, params);
    timer_counter_set_enabled(timer, 0, true);
}

void execute_start_timer(ExecutionSettings *settings) {
    timer_counter_read(timer, 0, &timer_start);
}
void execute_stop_timer(ExecutionSettings *settings) {
    timer_counter_read(timer, 0, &timer_stop);
}

void execute_print_timer(ExecutionSettings *settings) {
    uint32_t high = (uint32_t)((timer_stop - timer_start) >> 32);
    uint32_t low = (uint32_t)(timer_stop - timer_start);
    uart_printf("Timer duration: High part: %u, Low part: %u\n", high, low);
}

void execute_random_command(RandomDataCommand *command,
                            ExecutionSettings *settings) {
    uint8_t *ptr = (uint8_t *)command->start;

    for (unsigned i = 0; i < command->size; i++) {
        ptr[i] = (uint8_t)pseudo_random();
    }
}

void execute_print_array_command(PrintArrayCommand *command, ExecutionSettings *settings) {
    int8_t *array = command->array_ptr;
    unsigned size = command->size;
    unsigned width = command->width;

    if (width == 0) {
        // Print as a single-row array
        width = size;  // All elements in one row
    }

    uart_printf("Array [%u]: {\n", size);
    for (unsigned i = 0; i < size; i++) {
        // Add indentation at the start of each row
        if (i % width == 0) {
            uart_printf("  ");
        }

        uart_printf("%d", array[i]);

        // Add comma if not the last element
        if (i < size - 1) {
            uart_printf(", ");
        }

        // Add a line break at the end of each row or for the last element
        if ((i + 1) % width == 0 || i == size - 1) {
            uart_printf("\n");
        }
    }
    uart_printf("}\n");
}

void execute_random_dma_fill_command(RandomDmaFillCommand *command,
                                     ExecutionSettings *settings) {
    if (settings->debug_over_uart) {
        uart_printf("Random DMA Fill Command:\n\ttarget:%u\n\tsize:%u\n",
                    command->target_address, command->total_size);
    }

    // 1. Fill the static buffer with random data
    for (unsigned i = 0; i < RANDOM_DMA_BUFFER_SIZE; i++) {
        random_dma_buffer[i] = (uint8_t)pseudo_random();
    }

    dma_t dma = DMA_FROM_BASE_ADDR(settings->dma_adress);
    uint32_t current_target_address = command->target_address;
    uint32_t remaining_total_size = command->total_size;

    // 2. Perform DMA transfers
    while (remaining_total_size > 0) {
        uint32_t current_chunk_size = (remaining_total_size >= RANDOM_DMA_BUFFER_SIZE)
                                        ? RANDOM_DMA_BUFFER_SIZE
                                        : remaining_total_size;

        dma_transaction_address_t source = {
            .address = (uint32_t)random_dma_buffer,
            .asid = kCrossbar // Assuming local buffer is accessible via crossbar
        };

        dma_transaction_address_t target = {
            .address = current_target_address,
            .asid = kMainMemory // Target is main memory
        };

        dma_transaction_t transaction = {
            .source = source,
            .destination = target,
            .src_config = {.wrap = false, .increment = false},
            .dst_config = {.wrap = false, .increment = false},
            .chunk_size = current_chunk_size, // Transfer full buffer or remainder
            .total_size = current_chunk_size,
            .width = kDmaTransWidth4Byte // Use 4-byte width as specified
        };

        if (settings->debug_over_uart) {
            uart_printf("\tStarting DMA chunk: target=%u, size=%u\n",
                        current_target_address, current_chunk_size);
        }

        dma_configure(dma, transaction);
        dma_start(dma, kDmaCopyOpcode);
        dma_poll_status(dma, kDmaStatusDone);

        if (settings->debug_over_uart) {
            uart_printf("\tDMA chunk complete.\n");
        }

        current_target_address += current_chunk_size;
        remaining_total_size -= current_chunk_size;
    }

    if (settings->debug_over_uart) {
        uart_printf("Random DMA Fill complete.\n");
    }
}

void execute_block_mem_command(BlockMemCommand *command,
                               ExecutionSettings *settings) {
    if (settings->debug_over_uart) {
        uart_printf("Block Mem Command:\n"
                    "\tsource_addr: %x\n"
                    "\ttarget_addr: %x\n"
                    "\trow_size: %u\n"
                    "\tnum_rows: %u\n"
                    "\tsrc_stride: %u\n"
                    "\ttgt_stride: %u\n"
                    "\tsrc_bus: %u\n"
                    "\ttgt_bus: %u\n",
                    command->source_address, command->target_address,
                    command->row_size_bytes, command->num_rows,
                    command->source_stride, command->target_stride,
                    command->source_bus, command->target_bus);
    }

    dma_t dma = DMA_FROM_BASE_ADDR(settings->dma_adress);
    int source_bus_id = command->source_bus ? kCrossbar : kMainMemory;
    int target_bus_id = command->target_bus ? kCrossbar : kMainMemory;

    for (uint32_t i = 0; i < command->num_rows; ++i) {
        uint32_t current_source_address =
            command->source_address + i * command->source_stride;
        uint32_t current_target_address =
            command->target_address + i * command->target_stride;

        if (settings->debug_over_uart) {
            uart_printf("\tRow %u: src=%x, dst=%x, size=%u\n", i,
                        current_source_address, current_target_address,
                        command->row_size_bytes);
        }

        dma_transaction_address_t source = {.address = current_source_address,
                                            .asid = source_bus_id};
        dma_transaction_address_t target = {.address = current_target_address,
                                            .asid = target_bus_id};

        dma_transaction_t transaction = {
            .source = source,
            .destination = target,
            .src_config = {.wrap = false, .increment = true}, // Increment within row
            .dst_config = {.wrap = false, .increment = true}, // Increment within row
            .chunk_size = command->row_size_bytes,
            .total_size = command->row_size_bytes,
            .width = kDmaTransWidth4Byte // Assuming 4-byte width is appropriate
        };

        dma_configure(dma, transaction);
        dma_start(dma, kDmaCopyOpcode);
        dma_poll_status(dma, kDmaStatusDone);

        if (settings->debug_over_uart) {
            uart_printf("\tRow %u complete.\n", i);
        }
    }

    if (settings->debug_over_uart) {
        uart_printf("Block Mem complete.\n");
    }
}

// --- Implementation for MatMulManagement ---
void execute_mat_mul_management_command(MatMulManagementCommand *command, ExecutionSettings *settings) {
    if (settings->debug_over_uart) {
        uart_printf("Executing MatMul Management Command:\n"
                    "\tMatrix Size: %u\n"
                    "\tBlock Width: %u\n"
                    "\tNum Cores: %u\n",
                    command->matrix_size, command->block_width, command->num_cores);
    }

    uint32_t num_blocks = command->matrix_size / command->block_width;

    // Outer loop iterates through sets of blocks assigned to cores
    for (uint32_t i = 0; i < num_blocks / command->num_cores; ++i) {
        // Inner loop iterates through rows of matrix A
        for (uint32_t r = 0; r < command->matrix_size; ++r) {
            // Loop through each core
            for (uint32_t c = 0; c < command->num_cores; ++c) {
                uint32_t current_block_col_idx = i * command->num_cores + c; // Calculate the actual block column index

                if (r == 0) {
                    // Load the block of B for the current core at the beginning of processing a block column set
                    if (settings->debug_over_uart) uart_printf("Core %u: Loading Block B %u\n", c, current_block_col_idx);
                    mat_mul_load_block_b(current_block_col_idx, c, command, settings);
                }

                if (r > 0) {
                    // Wait for the previous row calculation to complete
                    if (settings->debug_over_uart) uart_printf("Core %u: Waiting for row %u\n", c, r - 1);
                    mat_mul_wait(c, settings);
                    // Store the result row C calculated in the previous iteration
                    if (settings->debug_over_uart) uart_printf("Core %u: Storing Row C %u (Block %u)\n", c, r - 1, current_block_col_idx);
                    mat_mul_store_row_c(r - 1, current_block_col_idx, c, command, settings);
                }

                // Load the current row of A
                if (settings->debug_over_uart) uart_printf("Core %u: Loading Row A %u\n", c, r);
                mat_mul_load_row_a(r, c, command, settings);

                // Tell the core to start processing the loaded row A and block B
                if (settings->debug_over_uart) uart_printf("Core %u: Running for row %u\n", c, r);
                mat_mul_run(c, command, settings);
            }
        }
        // After processing all rows for a set of blocks, wait for the last row calculation and store the result
        for (uint32_t c = 0; c < command->num_cores; ++c) {
             uint32_t current_block_col_idx = i * command->num_cores + c;
             if (settings->debug_over_uart) uart_printf("Core %u: Waiting for final row %u\n", c, command->matrix_size - 1);
             mat_mul_wait(c, settings);
             if (settings->debug_over_uart) uart_printf("Core %u: Storing final Row C %u (Block %u)\n", c, command->matrix_size - 1, current_block_col_idx);
             mat_mul_store_row_c(command->matrix_size - 1, current_block_col_idx, c, command, settings);
        }
    }

     if (settings->debug_over_uart) {
        uart_printf("MatMul Management Command Complete.\n");
    }
}
