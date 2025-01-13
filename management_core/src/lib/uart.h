#ifndef UART_H
#define UART_H

#include <stdarg.h>
#include <stdint.h>

#define UART0_BASE 0x80001000

#define UART_RX_REG 0
#define UART_TX_REG 4
#define UART_STATUS_REG 8

#define UART_STATUS_RX_EMPTY 1
#define UART_STATUS_TX_FULL 2

#define UART_EOF -1

void uart_putc(char c);
char uart_getc(void);

void uart_write(int n, const char *buf);
void uart_read(int n, char *buf);

int uart_puts(const char *str);
void uart_gets(char *buf, int size);

int uart_printf(const char* format, ...);

#endif
