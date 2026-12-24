// Test "kernel_reg": a task can't write to a kernel register.
//
//   attacker: period 10, the higher priority
//   good:     period 10, the lower priority
//
// In its second period the attacker tries to turn the tick off, with a write to the
// SysTick control register (0xE000E010). The CPU refuses the write with a fault.
//
// For now any fault ends the run, in the catch-all handler of boot/startup.c. When the
// kernel can stop a faulted task and go on (milestone 4), this test must also expect
// that the attacker is stopped and that the good task keeps running.
#include <stdint.h>
#include "test_table.h"
#include "regs.h"
#include "uart.h"
#include "main.h"

static void attacker_task(void) {
  uart_puts("attacker: started\n");
  sleep_until_next_period();

  uart_puts("attacker: writing\n");
  SYST_CSR = 0u;
  uart_puts("attacker: the write worked\n");

  for (;;) {
    sleep_until_next_period();
  }
}

static void good_task(void) {
  for (;;) {
    uart_puts("good: running\n");
    sleep_until_next_period();
  }
}

TEST_TASK_TABLE(attacker_task, "attacker", 10u, good_task, "good", 10u);

// The fault at tick 10 ends the run before this.
const uint32_t run_ticks = 45u;
