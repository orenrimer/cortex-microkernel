// Test "periods": two periodic tasks with different periods.
//
//   fast: period 10, the higher priority
//   slow: period 30, the lower priority
//
// What it shows:
//  - each task runs once in each of its periods. The run ends at tick 95, so fast
//    runs 10 times (ticks 0, 10 ... 90) and slow starts 4 times (ticks 0, 30, 60, 90).
//  - the fast task preempts the slow one. In each period the slow task works, without
//    sleeping, for 10 ticks. The fast task's next period starts in that time, so its line
//    must appear between the slow task's two lines.
//  - nobody misses a deadline.
//
// The slow task's work is measured in ticks, not in loop passes, so the result doesn't
// change with the compiler.
#include <stdint.h>
#include "test_table.h"
#include "main.h"

static void fast_task(void) {
  uint32_t runs = 0u;

  for (;;) {
    runs++;
    task_put_number("fast: run ", runs);
    sleep_until_next_period();
  }
}

static void slow_task(void) {
  uint32_t runs = 0u;
  uint32_t start = 0u;
  uint32_t now = 0u;

  for (;;) {
    runs++;
    task_put_number("slow: run ", runs);

    // Work until the fast task's next period has started.
    get_tick_count(&start);
    do {
      get_tick_count(&now);
    } while (now < start + 10u);

    task_put_number("slow: done at tick ", now);
    sleep_until_next_period();
  }
}

// fast: period 10, the higher priority. slow: period 30.
TEST_TASK_TABLE(fast_task, "fast", 10u, slow_task, "slow", 30u);

// The run ends at tick 95.
const uint32_t run_ticks = 95u;
