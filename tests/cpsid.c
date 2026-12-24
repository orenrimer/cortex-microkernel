// Test "cpsid": a task can't turn interrupts off.
//
//   clock:  period 10, the higher priority. It only counts its own runs.
//   masker: period 30, the lower priority.
//
// The masker runs CPSID i (the instruction that turns interrupts off) and then works,
// without sleeping, until the clock task has run again. That needs a tick and a task
// switch, so it only happens if the instruction was ignored. If interrupts were really
// off, the loop would never end and the run would hit the runner's timeout.
#include <stdint.h>
#include "test_table.h"
#include "uart.h"
#include "main.h"

// How many times the clock task ran. The masker reads it.
static volatile uint32_t clock_runs;

static void clock_task(void) {
  for (;;) {
    clock_runs++;
    sleep_until_next_period();
  }
}

static void masker_task(void) {
  uint32_t tick = 0u;

  for (;;) {
    get_tick_count(&tick);
    uart_printf("masker: cpsid at tick %u\n", tick);

    uint32_t seen = clock_runs;
    __asm volatile("cpsid i" : : : "memory");
    while (clock_runs == seen) {
    }

    get_tick_count(&tick);
    uart_printf("masker: still ticking at %u\n", tick);
    sleep_until_next_period();
  }
}

// clock: period 10, the higher priority. masker: period 30.
TEST_TASK_TABLE(clock_task, "clock", 10u, masker_task, "masker", 30u);

// The run ends at tick 45.
const uint32_t run_ticks = 45u;
