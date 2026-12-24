#ifndef TASKS_H
#define TASKS_H

#include <stdint.h>

// The entry function of each task. The task table in the kernel points at these.
void idle_task(void);
void task1(void);

// Printing from a task, through the write system call. The task needs permission for it.

// Print a string that ends with 0. At most MAX_WRITE_LENGTH characters: a longer string,
// or one with no 0 at the end, is cut there.
void task_puts(const char* text);

// Print text, then the number, then a newline. It is one system call, so no other task can
// print in the middle of the line. A text that is too long is cut, the number never is.
void task_put_number(const char* text, uint32_t number);

#endif // TASKS_H
