#ifndef MPU_H
#define MPU_H

#include "TCB.h"

// Turn the MPU on, with the shared code as a read-only region. Called once, at startup,
// before the first task starts.
void init_mpu(void);

// Let the task that runs next use its own stack, and no other task's. Called at every
// switch, and for the first task.
void mpu_set_task_stack(const TASK_ENTRY* t);

#endif // MPU_H
