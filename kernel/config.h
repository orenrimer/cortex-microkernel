#ifndef CONFIG_H
#define CONFIG_H

// The kernel's choices in one place. 

#define MAX_TASKS           8u          // rows in the task table, the idle task included
#define TICK_HZ             1000u       // ticks per second, so one tick is 1 ms

// System call numbers: the number in the svc instruction.
typedef enum {
    SVC_INIT    = 0,    // start the first task. From main only, never from a task
    SVC_SLEEP   = 1,    // sleep_until_next_period
    SVC_GET_TICK = 2,   // get_tick
    SVC_STOP     = 3,  // stop task
    SVC_WRITE    = 4,   // task_write
    SVC_INVALID         // not a call number: SVC_Handler_c returns it for a call to refuse
} SVC_CALL;

// A task's permissions (allowedCalls in its table row) are a bitmask: bit N set means the
// task may make call number N. A row that leaves the field out gets 0: no calls at all.
#define CALL_BIT(call)      (1u << (call))

// What every task except idle gets. A task that needs more adds to it:
//   CALLS_DEFAULT | CALL_BIT(SVC_WRITE)
#define CALLS_DEFAULT       (CALL_BIT(SVC_SLEEP) | CALL_BIT(SVC_GET_TICK) | CALL_BIT(SVC_STOP))

// What a system call returns in R0. A call's real result, if it has one, is in R1.
typedef enum {
    SVC_OK          = 0,    // the call worked
    SVC_ERR_UNKNOWN = 1,    // the call number doesn't exist
    SVC_ERR_BAD_ARG = 2,    // an argument was refused
    SVC_ERR_REFUSED = 3     // the call exists, but is not valid for this task (the idle task can't sleep)
} SVC_STATUS;

// The most bytes one task_write may send. No task switch can happen during a call, so this
// is also the longest one call can hold up the other tasks.
#define MAX_WRITE_LENGTH    64u

// Exception priorities, as levels: 0 is the highest, PRIO_LEVELS - 1 (15) the lowest.

#define PRIO_SYSTICK        8u                  // above PendSV, so the tick is never held up by a switch
#define PRIO_PENDSV         (PRIO_LEVELS - 1u)  // lowest of all: a switch only happens when no other handler is running

#endif // CONFIG_H
