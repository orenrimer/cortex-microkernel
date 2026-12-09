#include "tasks.h"
#include "uart.h"
#include "main.h"

// Runs when no other task is ready. Lowest priority, never sleeps.
void idle_task(void) {
  uart_puts("idle: started\n");
  for (;;) {
  }
}


void task1(void) {
  uart_puts("task1: started\n");

  for (;;) {
      uart_puts("task1: running\n");
      sleep_until_next_period();
  }
}
