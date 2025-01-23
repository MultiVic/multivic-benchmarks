#include "lib/dma.h"
#include "lib/uart.h"
#include <stdint.h>

int8_t array[16] __attribute__((aligned(4))) = {1, 2,  3,  4,  5,  6,  7,  8,
                                                9, 10, 11, 12, 13, 14, 15, 16};

int main(void) {
  int8_t dst_array[16];

  // Test printing via UART connection
  uart_printf("Testing the DMA peripheral\n");
  uart_printf("Copy data from array: %x to dst_array: %x\n", array, dst_array);

  dma_t dma = DMA_FROM_BASE_ADDR(DMA_BASE);

  // For the management core global addresses are equivalent to the local
  // addresses. But this is not guaranteed for all cores.
  dma_transaction_address_t src = {.address = (uint32_t)array,
                                   .asid = kCrossbar};
  dma_transaction_address_t dst = {.address = (uint32_t)dst_array,
                                   .asid = kCrossbar};
  dma_transaction_t transaction = {
      .source = src,
      .destination = dst,
      .src_config = {.wrap = false,
                     .increment = false}, // I dont know what this does
      .dst_config = {.wrap = false,
                     .increment = false}, // I dont know what this does
      .chunk_size = 16,
      .total_size = 16,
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
    uart_printf("array[%d] = %d\n", i, array[i]);
  }

  // Print contents of dst_array
  for (int i = 0; i < 16; i++) {
    uart_printf("dst_array[%d] = %d\n", i, dst_array[i]);
  }

  while (1) {
    asm volatile("wfi");
  }
  return 0;
}
