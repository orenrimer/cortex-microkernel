// A minimal driver for the UART on the mps2-an386 board (ARM's "CMSDK APB UART").
// Sending only, no interrupts: each byte waits until the UART can take it.
#include "uart.h"
#include <stdarg.h>   // va_list: comes with the compiler, not with a C library

#define UART0_BASE   0x40004000u
#define UART_DATA    (*(volatile uint32_t *)(UART0_BASE + 0x00))
#define UART_STATE   (*(volatile uint32_t *)(UART0_BASE + 0x04))  // bit 0: send buffer full
#define UART_CTRL    (*(volatile uint32_t *)(UART0_BASE + 0x08))  // bit 0: enable sending
#define UART_BAUDDIV (*(volatile uint32_t *)(UART0_BASE + 0x10))

void uart_init(void) {
  UART_BAUDDIV = 217u;   // 25 MHz / 115200. QEMU ignores the speed, a real board doesn't
  UART_CTRL    = 1u;
}

void uart_putc(char c) {
  while (UART_STATE & 1u) { }
  UART_DATA = (uint32_t)(uint8_t)c;
}

void uart_puts(const char *s) {
  while (*s) uart_putc(*s++);
}

void uart_write(const char *p, uint32_t len) {
  while (len--) uart_putc(*p++);
}

void uart_hex(uint32_t v) {
  uart_puts("0x");
  for (int shift = 28; shift >= 0; shift -= 4)
    uart_putc("0123456789ABCDEF"[(v >> shift) & 0xFu]);
}

void uart_dec(uint32_t v) {
  char buf[10];
  int n = 0;
  do { buf[n++] = (char)('0' + v % 10u); v /= 10u; } while (v);
  while (n) uart_putc(buf[--n]);
}

// A very small printf. It knows only these formats:
//   %u  a uint32_t in decimal        %x  a uint32_t as 0x0000ABCD
//   %s  a string that ends with 0    %c  one character       %%  a percent sign
// Every %u and %x argument must be 32 bits wide. There is no width, no padding, and no
// check that the arguments match the format: a wrong argument prints garbage.
void uart_printf(const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  for (; *fmt; fmt++) {
    if (*fmt != '%') { uart_putc(*fmt); continue; }
    fmt++;
    switch (*fmt) {
      case 'u': uart_dec(va_arg(args, uint32_t));        break;
      case 'x': uart_hex(va_arg(args, uint32_t));        break;
      case 's': uart_puts(va_arg(args, const char *));   break;
      case 'c': uart_putc((char)va_arg(args, int));      break;   // a char is passed as an int
      case '%': uart_putc('%');                          break;
      case 0:   va_end(args);                            return;  // the format ended with a lone %
      default:  uart_putc('%'); uart_putc(*fmt);         break;   // unknown: print it as written
    }
  }
  va_end(args);
}
