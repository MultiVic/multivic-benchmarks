#include "command.h"
#include "../../../common/common.h"
#include "../lib/dma.h"
#include "../lib/uart.h"
#include <stdint.h>

void execute_mem_command(MemCommand *command, ExecutionSettings *settings) {

  if (settings->debug_over_uart) {
    uart_printf("Mem Command:\n\tsource:%u\ntarget:%u\n\tsize:%u\n",
                command->source_address, command->target_address,
                command->size);
  }

  dma_t dma = DMA_FROM_BASE_ADDR(settings->dma_adress);

  int source_bus = command->source_bus ? kCrossbar : kMainMemory;
  dma_transaction_address_t source = {
      .address = command->source_address,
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
