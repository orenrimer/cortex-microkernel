#ifndef TASK_TABLE_H
#define TASK_TABLE_H

#include <stdint.h>
#include "TCB.h"

// The task table: one row per task, fixed at build time. Row 0 must be the idle task.
//
// The kernel only uses the table. It is defined outside the kernel:
//  - tasks/task_table.c has the normal one.
//  - a test may define its own, in its file in tests/. The normal one is marked weak
//    (a definition the linker drops when another file defines the same name), so the
//    test's table replaces it with no change in the kernel.
extern const TASK_ENTRY task_table[];
extern const uint32_t task_count;       // number of rows

#endif // TASK_TABLE_H
