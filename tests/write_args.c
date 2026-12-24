// Test "write_args": the kernel checks the pointer and the length of task_write.
//
//   writer: period 10, the higher priority. It may call task_write.
//   other:  period 10, the lower priority. Its stack is one of the targets.
//
// Each case prints its name and a "[", makes the call, and prints "]" and the status.
// So whatever the call printed is between the brackets, and "[]" means nothing was.
// Status 0 is SVC_OK, 2 is SVC_ERR_BAD_ARG.
#include <stdint.h>
#include "test_table.h"
#include "boot.h"
#include "uart.h"
#include "main.h"

// Exactly MAX_WRITE_LENGTH + 1 characters.
static const char long_text[] =
  "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdefX";
_Static_assert(sizeof(long_text) - 1u == MAX_WRITE_LENGTH + 1u, "long_text has the wrong length");

// In RAM, but not on the writer's stack.
static char global_text[] = "global";

static void try_write(const char* name, uint32_t start, uint32_t size) {
  uart_printf("%s: [", name);
  uint32_t status = task_write((const char*)start, size);
  uart_printf("] %u\n", status);
}

static void writer_task(void) {
  // Row 1 is this task, row 2 is the other one.
  uint32_t stack_start = (uint32_t)task_table[1].pStackLimit;
  uint32_t stack_end   = stack_start + task_table[1].stackSize;
  uint32_t other_stack = (uint32_t)task_table[2].pStackLimit;

  char local_text[] = "local";

  // Allowed.
  try_write("constant", (uint32_t)"hello", 5u);
  try_write("own stack", (uint32_t)local_text, 5u);
  try_write("longest", (uint32_t)long_text, MAX_WRITE_LENGTH);
  try_write("empty", (uint32_t)long_text, 0u);

  // Refused: too long.
  try_write("too long", (uint32_t)long_text, MAX_WRITE_LENGTH + 1u);

  // Refused: memory that isn't the task's.
  try_write("kernel stack", (uint32_t)&_estack - 16u, 16u);
  try_write("global", (uint32_t)global_text, 6u);
  try_write("other task", other_stack, 16u);

  // Refused: only a part of the range is the task's.
  try_write("one byte past the stack", stack_end - 16u, 17u);
  try_write("one byte before the stack", stack_start - 1u, 16u);
  try_write("one byte past the code", (uint32_t)&_etext - 16u, 17u);

  // Refused: start + size passes 0xFFFFFFFF and comes out as 0x10.
  try_write("wraps around", 0xFFFFFFF0u, 32u);

  // A bad argument is an error, not a reason to stop the task.
  uart_puts("writer: done\n");
  for (;;) {
    sleep_until_next_period();
  }
}

static void other_task(void) {
  for (;;) {
    sleep_until_next_period();
  }
}

TEST_TASK_TABLE_CALLS(writer_task, "writer", 10u, CALLS_DEFAULT | CALL_BIT(SVC_WRITE),
                      other_task, "other", 10u, CALLS_DEFAULT);

// The run ends at tick 15.
const uint32_t run_ticks = 15u;
