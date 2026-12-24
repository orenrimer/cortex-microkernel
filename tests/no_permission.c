// Test "no_permission": a task that makes a call it has no permission for is stopped.
//
//   bad:  period 10, the higher priority. It has the default calls, without task_write.
//   good: period 10, the lower priority. It has task_write too, and uses it.
//
// Both make the same call with a valid text, so only the permission is different.
#include <stdint.h>
#include "test_table.h"
#include "uart.h"
#include "main.h"

static void bad_task(void) {
  uart_puts("bad: started\n");
  sleep_until_next_period();

  uart_puts("bad: calling\n");
  task_write("secret\n", 7u);
  uart_puts("bad: still running\n");

  for (;;) {
    sleep_until_next_period();
  }
}

static void good_task(void) {
  uint32_t runs = 0u;

  for (;;) {
    runs++;
    task_write("good: ", 6u);
    uart_printf("run %u\n", runs);
    sleep_until_next_period();
  }
}

TEST_TASK_TABLE_CALLS(bad_task, "bad", 10u, CALLS_DEFAULT,
                      good_task, "good", 10u, CALLS_DEFAULT | CALL_BIT(SVC_WRITE));

// The run ends at tick 45.
const uint32_t run_ticks = 45u;
