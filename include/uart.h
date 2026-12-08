// Debug output through the board's first UART. QEMU shows it in the terminal.
// Privileged code only: once the MPU is on, a task can't reach the UART's address.
#pragma once
#include <stdint.h>

void uart_init(void);
void uart_putc(char c);
void uart_puts(const char *s);          // a string that ends with 0
void uart_write(const char *p, uint32_t len);
void uart_hex(uint32_t v);              // 0x0000ABCD
void uart_dec(uint32_t v);              // 43981
void uart_printf(const char *fmt, ...);  // only %u %x %s %c %%. See drivers/uart.c
