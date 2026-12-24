// Test "unknown_call": a task that makes a call with an unknown number is stopped.
//
//   bad:  period 10, the higher priority. It has permission for every number, so it
//         isn't the permission check that stops it.
//   good: period 10, the lower priority. It must not notice.
//
// The bad task sleeps once first, to show that it runs normally until the bad call.
#include <stdint.h>
#include "test_table.h"
#include "uart.h"
#include "main.h"

static void bad_task(void) {
  uart_puts("bad: started\n");
  sleep_until_next_period();

  uart_puts("bad: calling\n");
  // SVC_INVALID is the first number that isn't a call, also after calls are added.
  __asm volatile("svc %0" : : "i"(SVC_INVALID) : "r0", "r1", "memory");
  uart_puts("bad: still running\n");

  for (;;) {
    sleep_until_next_period();
  }
}

static void good_task(void) {
  uint32_t runs = 0u;

  for (;;) {
    runs++;
    uart_printf("good: run %u\n", runs);
    sleep_until_next_period();
  }
}

TEST_TASK_TABLE_CALLS(bad_task, "bad", 10u, 0xFFFFFFFFu,
                      good_task, "good", 10u, CALLS_DEFAULT);

// The run ends at tick 45.
const uint32_t run_ticks = 45u;
