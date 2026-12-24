#ifndef TCB_H
#define TCB_H

#include <stdint.h>


typedef enum {
    BLOCKED,    // sleeping until wakeTick
    READY,      // can run, waiting for the CPU
    RUNNING,    // on the CPU now
    STOPPED     // done for good: it exited or faulted
} TASK_STATE;


// One row of the task table: what's fixed about a task, set at build time.
// The table is const, so it sits in the read-only code area.
typedef struct {
    void (*task_handler) (void);   // where the task starts running
    uint32_t* pStackLimit;      // lowest address of the task's stack. PSP must stay above it
    uint32_t stackSize;         // in bytes
    uint32_t period;            // in ticks. The task runs once per period
    uint32_t priority;          // bigger number = higher priority
    uint32_t allowedCalls;    // which system calls the task may make: bit N is call number N
    const char* name;           // for debug only
} TASK_ENTRY;


// What changes while a task runs. Lives in RAM.
typedef struct {
    const TASK_ENTRY* task_data;      // this task's row in the task table
    uint32_t* pTopOfStack;      // saved PSP while the task isn't running
    TASK_STATE state;
    uint32_t wakeTick;          // the tick when a BLOCKED task becomes READY
    uint32_t missedDeadlines;   // periods the task didn't finish in time. Counted by the deadline monitor
} TCB;

#endif // TCB_H
