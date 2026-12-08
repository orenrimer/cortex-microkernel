// A probe is a small program of its own: this one file plus the startup code.
// It doesn't use anything from kernel/ or tasks/.
//
//   cp probes/template.c probes/my_probe.c
//   make probe P=my_probe
//
// To catch an exception, define its handler here, for example:
//   void MemManage_Handler(void) { ... halt(); }
#include "boot.h"
#include "regs.h"
#include "uart.h"

int main(void) {
  uart_puts("probe: template\n");
  halt();
}
