#include "lib/uart.h"
#include <riscv_vector.h>
#include <stdint.h>

int main(void) {
  // the result of this uart, will be checked in the uart0.log file
  int var = 0;
  while (1) {
      uart_printf("var:%d \n",var);
      var++;
  }

  return 0;
}
