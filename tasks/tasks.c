#include "tasks.h"
#include "uart.h"

// Runs when no other task is ready. Lowest priority, never sleeps.
void idle_task(void) {
  uart_puts("idle: started\n");
  for (;;) {
  }
}

// Placeholder for the first periodic task. It does no work yet.
void task1(void) {
  uart_puts("task1: started\n");
  for (;;) {
  }
}
