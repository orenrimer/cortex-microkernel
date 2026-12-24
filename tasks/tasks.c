#include "tasks.h"
#include "config.h"
#include "main.h"

void task_puts(const char* text) {
  uint32_t length = 0u;
  while (length < MAX_WRITE_LENGTH && text[length] != '\0') {
    length++;
  }
  task_write(text, length);
}


void task_put_number(const char* text, uint32_t number) {
  char line[MAX_WRITE_LENGTH];
  char digits[10];                    // the largest uint32_t has 10 digits
  uint32_t length = 0u;
  uint32_t count = 0u;

  // the last digit comes out first
  do {
    digits[count++] = (char)('0' + number % 10u);
    number /= 10u;
  } while (number != 0u);

  // the text, leaving room for the digits and the newline
  while (length < MAX_WRITE_LENGTH - count - 1u && text[length] != '\0') {
    line[length] = text[length];
    length++;
  }

  while (count > 0u) {
    line[length++] = digits[--count];
  }
  line[length++] = '\n';

  task_write(line, length);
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
