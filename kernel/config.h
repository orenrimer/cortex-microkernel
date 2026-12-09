#ifndef CONFIG_H
#define CONFIG_H

// The kernel's choices in one place. 

#define MAX_TASKS           8u          // rows in the task table, the idle task included
#define TICK_HZ             1000u       // ticks per second, so one tick is 1 ms

// System call numbers: the number in the svc instruction.
typedef enum {
    SVC_INIT    = 0,    // start the first task. From main only, never from a task
    SVC_SLEEP   = 1,    // sleep_until_next_period
    SVC_INVALID         // not a call number: SVC_Handler_c returns it for a call to refuse
} SVC_CALL;

// Exception priorities, as levels: 0 is the highest, PRIO_LEVELS - 1 (15) the lowest.

#define PRIO_SYSTICK        8u                  // above PendSV, so the tick is never held up by a switch
#define PRIO_PENDSV         (PRIO_LEVELS - 1u)  // lowest of all: a switch only happens when no other handler is running

#endif // CONFIG_H
