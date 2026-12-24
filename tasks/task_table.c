// The normal task table. See kernel/task_table.h.
// Both are weak: a test that defines its own table replaces them.
#include <stdint.h>
#include "config.h"
#include "task_table.h"
#include "tasks.h"

#define IDLE_STACK_BYTES   512u
#define TASK1_STACK_BYTES  1024u

// Each task's stack is the only memory it may write, so it must fit one MPU region: the size
// is a power of 2, and the address is a multiple of the size.
static uint32_t idle_stack[IDLE_STACK_BYTES / sizeof(uint32_t)] __attribute__((aligned(IDLE_STACK_BYTES)));
static uint32_t task1_stack[TASK1_STACK_BYTES / sizeof(uint32_t)] __attribute__((aligned(TASK1_STACK_BYTES)));


__attribute__((weak)) const TASK_ENTRY task_table[] = {
    {
        .task_handler   = idle_task,
        .pStackLimit = idle_stack,
        .stackSize   = sizeof(idle_stack),
        .period      = 0u,              // the idle task never sleeps
        .priority    = 0u,              // lowest
        .allowedCalls = 0u,           // it makes no system calls
        .name        = "idle",
    },
    {
        .task_handler   = task1,
        .pStackLimit = task1_stack,
        .stackSize   = sizeof(task1_stack),
        .period      = 10u,
        .priority    = 1u,
        .allowedCalls = CALLS_DEFAULT | CALL_BIT(SVC_WRITE),
        .name        = "task1",
    },
};

__attribute__((weak)) const uint32_t task_count = sizeof(task_table) / sizeof(task_table[0]);
