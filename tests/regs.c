// Test "regs": the context switch keeps R4-R11.
//
// These are the registers the kernel saves and restores itself, in PendSV_Handler (the
// CPU saves the others). Each task fills them with its own pattern, lets the other task
// run, and then checks that every register still holds its value.
//
//   a: period 10, the higher priority. It holds its pattern across a sleep.
//   b: period 30, the lower priority. It holds its pattern while it works for 10 ticks.
//      Task a preempts it in that time, so a's line must appear before b's.
//
// Both tasks use the same eight registers with different values, so a switch that
// saved or restored one of them wrongly shows up as a wrong value in the other task.
// Register Rn holds base + n: a wrong register, or two that were swapped, is caught.
#include <stdint.h>
#include "test_table.h"
#include "main.h"

#define PATTERN_A   0xAAAA0000u
#define PATTERN_B   0x55550000u

// Fill R4-R11 with base + 4 ... base + 11, sleep until the next period, then check
// them. Returns 1 if all eight are unchanged, 0 if not.
__attribute__((naked)) static uint32_t regs_hold_over_sleep(__attribute__((unused)) uint32_t base) {
  __asm volatile(
    "push {r4-r11, lr} \n"
    "push {r0, r1} \n"                   // keep base. r1 only keeps the stack aligned to 8
    "add r4, r0, #4 \n"
    "add r5, r0, #5 \n"
    "add r6, r0, #6 \n"
    "add r7, r0, #7 \n"
    "add r8, r0, #8 \n"
    "add r9, r0, #9 \n"
    "add r10, r0, #10 \n"
    "add r11, r0, #11 \n"
    "bl sleep_until_next_period \n"
    "pop {r0, r1} \n"
    "sub r3, r4, r0 \n"
    "cmp r3, #4 \n"
    "bne 9f \n"
    "sub r3, r5, r0 \n"
    "cmp r3, #5 \n"
    "bne 9f \n"
    "sub r3, r6, r0 \n"
    "cmp r3, #6 \n"
    "bne 9f \n"
    "sub r3, r7, r0 \n"
    "cmp r3, #7 \n"
    "bne 9f \n"
    "sub r3, r8, r0 \n"
    "cmp r3, #8 \n"
    "bne 9f \n"
    "sub r3, r9, r0 \n"
    "cmp r3, #9 \n"
    "bne 9f \n"
    "sub r3, r10, r0 \n"
    "cmp r3, #10 \n"
    "bne 9f \n"
    "sub r3, r11, r0 \n"
    "cmp r3, #11 \n"
    "bne 9f \n"
    "mov r0, #1 \n"
    "pop {r4-r11, pc} \n"
    "9: \n"
    "mov r0, #0 \n"
    "pop {r4-r11, pc} \n"
  );
}

// Fill R4-R11 with base + 4 ... base + 11, work until end_tick, then check them.
// Returns 1 if all eight are unchanged, 0 if not.
__attribute__((naked)) static uint32_t regs_hold_until_tick(__attribute__((unused)) uint32_t base,
                                                            __attribute__((unused)) uint32_t end_tick) {
  __asm volatile(
    "push {r4-r11, lr} \n"
    "add r4, r0, #4 \n"
    "add r5, r0, #5 \n"
    "add r6, r0, #6 \n"
    "add r7, r0, #7 \n"
    "add r8, r0, #8 \n"
    "add r9, r0, #9 \n"
    "add r10, r0, #10 \n"
    "add r11, r0, #11 \n"
    "mov r2, r0 \n"                     // the call below changes R0 and R1 only
    "mov r3, r1 \n"
    "1: \n"
    "svc #2 \n"                         // SVC_GET_TICK: the tick comes back in R1
    "cmp r1, r3 \n"
    "blo 1b \n"                         // before end_tick: keep working
    "mov r0, r2 \n"
    "sub r3, r4, r0 \n"
    "cmp r3, #4 \n"
    "bne 9f \n"
    "sub r3, r5, r0 \n"
    "cmp r3, #5 \n"
    "bne 9f \n"
    "sub r3, r6, r0 \n"
    "cmp r3, #6 \n"
    "bne 9f \n"
    "sub r3, r7, r0 \n"
    "cmp r3, #7 \n"
    "bne 9f \n"
    "sub r3, r8, r0 \n"
    "cmp r3, #8 \n"
    "bne 9f \n"
    "sub r3, r9, r0 \n"
    "cmp r3, #9 \n"
    "bne 9f \n"
    "sub r3, r10, r0 \n"
    "cmp r3, #10 \n"
    "bne 9f \n"
    "sub r3, r11, r0 \n"
    "cmp r3, #11 \n"
    "bne 9f \n"
    "mov r0, #1 \n"
    "pop {r4-r11, pc} \n"
    "9: \n"
    "mov r0, #0 \n"
    "pop {r4-r11, pc} \n"
  );
}

static void regs_a_task(void) {
  uint32_t ok = 0u;

  for (;;) {
    if (regs_hold_over_sleep(PATTERN_A)) {
      ok++;
      task_put_number("a: registers ok ", ok);
    } else {
      task_puts("a: registers wrong\n");
    }
  }
}

static void regs_b_task(void) {
  uint32_t ok = 0u;
  uint32_t start = 0u;

  for (;;) {
    get_tick_count(&start);
    if (regs_hold_until_tick(PATTERN_B, start + 10u)) {
      ok++;
      task_put_number("b: registers ok ", ok);
    } else {
      task_puts("b: registers wrong\n");
    }
    sleep_until_next_period();
  }
}

// a: period 10, the higher priority. b: period 30.
TEST_TASK_TABLE(regs_a_task, "a", 10u, regs_b_task, "b", 30u);

// The run ends at tick 95.
const uint32_t run_ticks = 95u;
