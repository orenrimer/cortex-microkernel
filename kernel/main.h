#ifndef MAIN_H
#define MAIN_H

// The calls a task may make to the kernel. Each one executes an svc instruction.

// sleep until the task's next period starts.
// It does nothing for a task with period 0 (the idle task).
void sleep_until_next_period(void);

#endif // MAIN_H
