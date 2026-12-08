#ifndef TASKS_H
#define TASKS_H

// The entry function of each task. The task table in the kernel points at these.
void idle_task(void);
void task1(void);

#endif // TASKS_H
