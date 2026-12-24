// Test "cpsid": a task can't turn interrupts off.
//
//   clock:  period 10, the higher priority. It prints its run number.
//   masker: period 30, the lower priority.
//
// The masker runs CPSID i (the instruction that turns interrupts off) and then works,
// without sleeping, for 10 ticks. The clock task must run in that time. Both need the tick
// interrupt, so they only happen if the instruction was ignored. If interrupts were really
// off, the masker's next system call would be a fault.
#include <stdint.h>
#include "test_table.h"
#include "main.h"

static void clock_task(void) {
  uint32_t runs = 0u;

  for (;;) {
    runs++;
    task_put_number("clock: run ", runs);
    sleep_until_next_period();
  }
}

static void masker_task(void) {
  uint32_t start = 0u;
  uint32_t now = 0u;

  for (;;) {
    get_tick_count(&start);
    task_put_number("masker: cpsid at tick ", start);

    __asm volatile("cpsid i" : : : "memory");
    do {
      get_tick_count(&now);
    } while (now < start + 10u);

    task_put_number("masker: still ticking at ", now);
    sleep_until_next_period();
  }
}

// clock: period 10, the higher priority. masker: period 30.
TEST_TASK_TABLE(clock_task, "clock", 10u, masker_task, "masker", 30u);

// The run ends at tick 45.
const uint32_t run_ticks = 45u;
