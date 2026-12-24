#include "tasks.h"
#include "config.h"
#include "main.h"

// Print a string that ends with 0, through the write system call. At most MAX_WRITE_LENGTH
// characters: a longer string, or one with no 0 at the end, is cut there.
static void task_puts(const char* text) {
  uint32_t length = 0u;
  while (length < MAX_WRITE_LENGTH && text[length] != '\0') {
    length++;
  }
  task_write(text, length);
}


// Runs when no other task is ready. Lowest priority, never sleeps. It makes no system calls,
// so it prints nothing.
void idle_task(void) {
  for (;;) {
  }
}


void task1(void) {
  task_puts("task1: started\n");

  for (;;) {
      task_puts("task1: running\n");
      sleep_until_next_period();
  }
}
