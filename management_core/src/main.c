#include "../../common/common.h"
#include "lib/dma.h"
#include "lib/uart.h"
#include <stdint.h>

uint32_t vicuna0_status0_pos = 0x300000 + STATUS0_OFFSET;
extern uint32_t __load_start_text_vector;
// TODO: Very weird behaviour. If the size is set to the size, the program
// crashes. For this reason start is added onto it, idk
extern uint32_t __load_size_text_vector;

extern EntryFunction entry;
struct Status test = {1, 0, 0};
void dma_blocking(dma_t dma, dma_transaction_t transaction) {
  dma_configure(dma, transaction);

  uart_printf("DMA configured\n");

  dma_start(dma, kDmaCopyOpcode);

  uart_printf("DMA started\n");

  dma_poll_status(dma, kDmaStatusDone);

  uart_printf("DMA transfer complete\n");
}

int main(void) {
  test.entry_function = entry;

  // Test printing via UART connection
  uart_printf("Testing the DMA peripheral\n");

  dma_t dma = DMA_FROM_BASE_ADDR(DMA_BASE);

  // addresses. But this is not guaranteed for all cores.
  dma_transaction_address_t status_src = {.address = (uint32_t)&test,
                                          .asid = kCrossbar};
  dma_transaction_address_t status_dst = {
      .address = (uint32_t)vicuna0_status0_pos, .asid = kCrossbar};
  dma_transaction_t status_transaction = {
      .source = status_src,
      .destination = status_dst,
      .src_config = {.wrap = false,
                     .increment = false}, // I dont know what this does
      .dst_config = {.wrap = false,
                     .increment = false}, // I dont know what this does
      .chunk_size = sizeof(struct Status),
      .total_size = sizeof(struct Status),
      .width = kDmaTransWidth4Byte};

  // Give the DMA access to the management core data scratchpad
  dma_set_memory_range(dma, 0x00100000, 0x10000);

  dma_transaction_address_t text_src = {.address = __load_start_text_vector,
                                        .asid = kCrossbar};
  dma_transaction_address_t text_dst = {.address = 0x201000, .asid = kCrossbar};
  dma_transaction_t text_transaction = {
      .source = text_src,
      .destination = text_dst,
      .src_config = {.wrap = false,
                     .increment = false}, // I dont know what this does
      .dst_config = {.wrap = false,
                     .increment = false}, // I dont know what this does
      //.chunk_size = __load_size_text_vector,
      //.total_size = __load_size_text_vector,
      .chunk_size = __load_size_text_vector - __load_start_text_vector,
      .total_size = __load_size_text_vector - __load_start_text_vector,
      //.chunk_size = 0x208,
      //.total_size = 0x208,
      .width = kDmaTransWidth4Byte};
  dma_blocking(dma, text_transaction);
  uart_printf("Testing the DMA peripheral\n");
  dma_blocking(dma, status_transaction);

  // For the management core global addresses are equivalent to the local
  // Print contents of array
  for (int i = 0; i < 16; i++) {
    // uart_printf("array[%d] = %d\n", i, array[i]);
  }

  // Print contents of dst_array
  for (int i = 0; i < 16; i++) {
    // uart_printf("dst_array[%d] = %d\n", i, dst_array[i]);
  }

  while (1) {
    asm volatile("wfi");
  }
  return 0;
}
