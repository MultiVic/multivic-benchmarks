#include "command.h"
#include "../../../common/common.h"
#include "../lib/dma.h"
#include "../lib/uart.h"
#include <stdint.h>

static uint32_t vicuna_status_address(uint32_t core_id,
                                      ExecutionSettings *settings) {
    return settings->vicuna_data_start +
           settings->vicuna_data_offset * core_id +
           settings->vicuna_status_offset;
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
    // TODO: timer peripheral
    for (int i = 0; i < command.duration; i++) {
        asm volatile("nop");
    }
}
void execute_wait_till_done_command(WaitTillDoneCommand command,
                                    ExecutionSettings *settings) {
    volatile struct VicunaStatus status;
    MemCommand mem_command = {
        .source_address = (uint32_t)&status,
        .target_address = vicuna_status_address(command.core, settings),
        .size = sizeof(struct VicunaStatus),
        .target_bus = 1,
        .source_bus = 1,
    };
    execute_mem_command(&mem_command, settings);
    while (status.vector_status != command.target_status) {
        if (settings->debug_over_uart) {
            uart_printf("waiting for status of core %u", command.core);
        }
        // TODO: timer peripheral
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
    uart_printf("%s", command->message);
}
