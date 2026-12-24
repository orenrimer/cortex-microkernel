#ifndef MAIN_H
#define MAIN_H

#include <stdint.h>

// The calls a task may make to the kernel. Each one executes an svc instruction.

// Every call returns a status, one of SVC_STATUS in config.h. SVC_OK means it worked.

// Sleep until the task's next period starts.
// Returns SVC_OK after the sleep. A task with period 0 (the idle task) can't sleep:
// the call returns SVC_ERR_REFUSED at once.
uint32_t sleep_until_next_period(void);

// Store the current tick count in *outTickCount. Always returns SVC_OK.
uint32_t get_tick_count(uint32_t* outTickCount);

// End this task for good. It never runs again, so the call doesn't return and has no
// status. The idle task can't end: for it the call does nothing and returns.
void stop_task(void);

// Print size bytes, starting at text. At most MAX_WRITE_LENGTH (config.h) in one call.
// The text must be a string constant or on this task's own stack.
// Returns SVC_OK, or SVC_ERR_BAD_ARG, and then nothing is printed.
uint32_t task_write(const char* text, uint32_t size);

#endif // MAIN_H
