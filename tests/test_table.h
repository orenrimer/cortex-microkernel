#ifndef TEST_TABLE_H
#define TEST_TABLE_H

// For a test that brings its own tasks: TEST_TASK_TABLE defines the task table for that
// test's build, in place of the normal one in tasks/task_table.c. The kernel is not
// changed and doesn't know about it. See kernel/task_table.h.
//
// The table has the idle task, a high-priority task and a low-priority task. Both tasks
// may make the calls in CALLS_DEFAULT, and task_write. TEST_TASK_TABLE_CALLS is the same
// table, but the test says which calls each of the two may make.
//
// A test also says how long its run is, by defining run_ticks in its own file:
//     const uint32_t run_ticks = 95u;
// Without that, the run has the kernel's normal length.

#include <stdint.h>
#include "config.h"
#include "task_table.h"
#include "tasks.h"          // idle_task

// The run ends after this many ticks. The kernel has a default; a test defines its own.
extern const uint32_t run_ticks;

#define TEST_IDLE_STACK_BYTES   512u
#define TEST_TASK_STACK_BYTES   1024u

#define TEST_CALLS              (CALLS_DEFAULT | CALL_BIT(SVC_WRITE))

#define TEST_TASK_TABLE(high_fn, high_name, high_period, low_fn, low_name, low_period)  \
    TEST_TASK_TABLE_CALLS(high_fn, high_name, high_period, TEST_CALLS,                  \
                          low_fn, low_name, low_period, TEST_CALLS)

#define TEST_TASK_TABLE_CALLS(high_fn, high_name, high_period, high_calls,              \
                              low_fn, low_name, low_period, low_calls)                  \
    static uint32_t test_idle_stack[TEST_IDLE_STACK_BYTES / sizeof(uint32_t)]           \
        __attribute__((aligned(TEST_IDLE_STACK_BYTES)));                                \
    static uint32_t test_high_stack[TEST_TASK_STACK_BYTES / sizeof(uint32_t)]           \
        __attribute__((aligned(TEST_TASK_STACK_BYTES)));                                \
    static uint32_t test_low_stack[TEST_TASK_STACK_BYTES / sizeof(uint32_t)]            \
        __attribute__((aligned(TEST_TASK_STACK_BYTES)));                                \
    const TASK_ENTRY task_table[] = {                                                   \
        { .task_handler = idle_task, .pStackLimit = test_idle_stack,                    \
          .stackSize = sizeof(test_idle_stack), .period = 0u, .priority = 0u,           \
          .allowedCalls = 0u, .name = "idle" },                                         \
        { .task_handler = (high_fn), .pStackLimit = test_high_stack,                    \
          .stackSize = sizeof(test_high_stack), .period = (high_period),                \
          .priority = 2u, .allowedCalls = (high_calls), .name = (high_name) },          \
        { .task_handler = (low_fn), .pStackLimit = test_low_stack,                      \
          .stackSize = sizeof(test_low_stack), .period = (low_period),                  \
          .priority = 1u, .allowedCalls = (low_calls), .name = (low_name) },            \
    };                                                                                  \
    const uint32_t task_count = sizeof(task_table) / sizeof(task_table[0])

#endif // TEST_TABLE_H
