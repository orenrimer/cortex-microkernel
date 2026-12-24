// Test "no_permission": a task that makes a call it has no permission for is stopped.
//
//   bad:  period 10, the higher priority. It has the default calls, without task_write.
//   good: period 10, the lower priority. It has task_write too, and uses it.
//
// Both make the same call with a valid text, so only the permission is different.
//
// The bad task can't print anything else, because printing is the call it may not make. It
// sleeps once first, so it must be stopped at tick 10, after the good task's first run.
#include <stdint.h>
#include "test_table.h"
#include "main.h"

static void bad_task(void) {
  sleep_until_next_period();

  task_write("secret\n", 7u);

  for (;;) {
    sleep_until_next_period();
  }
}

static void good_task(void) {
  uint32_t runs = 0u;

  for (;;) {
    runs++;
    task_put_number("good: run ", runs);
    sleep_until_next_period();
  }
}

TEST_TASK_TABLE_CALLS(bad_task, "bad", 10u, CALLS_DEFAULT,
                      good_task, "good", 10u, TEST_CALLS);

// The run ends at tick 45.
const uint32_t run_ticks = 45u;
