// Test "periods": two periodic tasks with different periods.
//
//   fast: period 10, the higher priority
//   slow: period 30, the lower priority
//
// What it shows:
//  - each task runs once in each of its periods. The run ends at tick 95, so fast
//    runs 10 times (ticks 0, 10 ... 90) and slow starts 4 times (ticks 0, 30, 60, 90).
//  - the fast task preempts the slow one. In each period the slow task waits, without
//    sleeping, until it sees that the fast task ran again. It can only see that if the
//    fast task took the CPU away from it in the middle of its work.
//  - nobody misses a deadline.
//
// The slow task's work has no loop count: it ends when the fast task has run, so the
// result doesn't change with the compiler.
#include <stdint.h>
#include "test_table.h"
#include "uart.h"
#include "main.h"

// How many times the fast task ran. The slow task reads it.
static volatile uint32_t fast_runs;

static void fast_task(void) {
  for (;;) {
    fast_runs++;
    uart_printf("fast: run %u\n", fast_runs);
    sleep_until_next_period();
  }
}

static void slow_task(void) {
  uint32_t runs = 0u;
  uint32_t preempted = 0u;

  for (;;) {
    runs++;
    uart_printf("slow: run %u\n", runs);

    // Work until the fast task has run once more. That takes until the fast task's
    // next period starts, and it means this task was preempted.
    uint32_t seen = fast_runs;
    while (fast_runs == seen) {
    }

    preempted++;
    uart_printf("slow: preempted %u\n", preempted);
    sleep_until_next_period();
  }
}

// fast: period 10, the higher priority. slow: period 30.
TEST_TASK_TABLE(fast_task, "fast", 10u, slow_task, "slow", 30u);

// The run ends at tick 95.
const uint32_t run_ticks = 95u;
