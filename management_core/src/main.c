#include "lib/dma.h"
#include "lib/uart.h"
#include <stdint.h>
#include "../../common/common.h"

uint32_t  vicuna0_status0_pos = 0x300000 + STATUS0_OFFSET;
struct Status test = {1,0};
int main(void) {

  // Test printing via UART connection
  uart_printf("Testing the DMA peripheral\n");

  dma_t dma = DMA_FROM_BASE_ADDR(DMA_BASE);

  // For the management core global addresses are equivalent to the local
  // addresses. But this is not guaranteed for all cores.
  dma_transaction_address_t src = {.address = (uint32_t)&test,
                                   .asid = kCrossbar};
  dma_transaction_address_t dst = {.address = (uint32_t)vicuna0_status0_pos,
                                   .asid = kCrossbar};
  dma_transaction_t transaction = {
      .source = src,
      .destination = dst,
      .src_config = {.wrap = false,
                     .increment = false}, // I dont know what this does
      .dst_config = {.wrap = false,
                     .increment = false}, // I dont know what this does
      .chunk_size = sizeof(struct Status),
      .total_size = sizeof(struct Status),
      .width = kDmaTransWidth4Byte};

  // Give the DMA access to the management core data scratchpad
  dma_set_memory_range(dma, 0x00100000, 0x10000);

  dma_configure(dma, transaction);

  uart_printf("DMA configured\n");

  dma_start(dma, kDmaCopyOpcode);

  uart_printf("DMA started\n");

  dma_poll_status(dma, kDmaStatusDone);

  uart_printf("DMA transfer complete\n");

  // Print contents of array
  for (int i = 0; i < 16; i++) {
    //uart_printf("array[%d] = %d\n", i, array[i]);
  }

  // Print contents of dst_array
  for (int i = 0; i < 16; i++) {
    //uart_printf("dst_array[%d] = %d\n", i, dst_array[i]);
  }

  while (1) {
    asm volatile("wfi");
  }
  return 0;
}
