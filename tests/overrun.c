// Test "overrun": a task runs past its period on purpose, and its miss counter goes up.
//
//   clock: period 10, the higher priority. It only counts its own runs.
//   late:  period 20, the lower priority.
//
// The late task starts at tick 0 and works, without sleeping, until the clock task has
// run 5 more times. That is tick 50. The periods of the late task that started at
// ticks 20 and 40 found it still busy, so it has 2 misses. From then on it sleeps on
// time (ticks 60 and 80), and the counter must stay at 2.
//
// The length of the overrun is measured in runs of the clock task, not in loop passes,
// so the result doesn't change with the compiler.
#include <stdint.h>
#include "test_table.h"
#include "uart.h"
#include "main.h"

#define OVERRUN_CLOCK_RUNS  5u

// How many times the clock task ran. The late task reads it.
static volatile uint32_t clock_runs;

static void clock_task(void) {
  for (;;) {
    clock_runs++;
    sleep_until_next_period();
  }
}

static void late_task(void) {
  uint32_t start = clock_runs;
  while (clock_runs - start < OVERRUN_CLOCK_RUNS) {
  }
  uart_puts("late: overrun over\n");

  uint32_t on_time = 0u;
  for (;;) {
    sleep_until_next_period();
    on_time++;
    uart_printf("late: on time %u\n", on_time);
  }
}

// clock: period 10, the higher priority. late: period 20.
TEST_TASK_TABLE(clock_task, "clock", 10u, late_task, "late", 20u);

// The run ends at tick 95.
const uint32_t run_ticks = 95u;
