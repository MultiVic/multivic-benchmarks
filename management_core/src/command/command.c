#include "command.h"
#include "../../../common/common.h"
#include "../lib/dma.h"
#include "../lib/timer.h"
#include "../lib/uart.h"
#include <stdint.h>

static timer_t timer;
static uint64_t timer_start;
static uint64_t timer_stop;

static uint32_t vicuna_status_address(uint32_t core_id,
                                      ExecutionSettings *settings) {
    return settings->vicuna_data_start +
           settings->vicuna_data_offset * core_id +
           settings->vicuna_status_offset;
}

static uint32_t prng_state = 123456789;
static uint32_t pseudo_random() {
    prng_state = prng_state * 1664525 + 1013904223;
    return prng_state;
}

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
    }
}

void execute_mem_command(MemCommand *command, ExecutionSettings *settings) {

    if (settings->debug_over_uart) {
        uart_printf("Mem Command:\n\tsource:%u\ntarget:%u\n\tsize:%u\n",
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
        .target_bus = 1,
        .source_bus = 1,
    };

    execute_mem_command(&mem_command, settings);

    while (status.vector_status != command.target_status) {

        if (settings->debug_over_uart) {
            uart_printf("waiting for status of core %u", command.core);
        }

        for (int i = 0; i < settings->time_between_polls_wait_done; i++) {
            asm volatile("nop");
        }

        execute_mem_command(&mem_command, settings);
    }

    if (settings->debug_over_uart) {
        uart_printf("status_set");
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
    uart_printf("High part: %u, Low part: %u\n", high, low);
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
