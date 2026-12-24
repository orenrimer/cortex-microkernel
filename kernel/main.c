// The kernel starts here. For now it only shows that the build, the startup code and
// the debug output work. Replace the body as the milestones go on.
#include <stdbool.h>
#include "boot.h"
#include "regs.h"
#include "uart.h"
#include "config.h"
#include "TCB.h"
#include "main.h"
#include "mpu.h"
#include "task_table.h"


// The task table itself is not in the kernel: see kernel/task_table.h.
// check_task_table() checks its rows at startup.

// One TCB per row of the task table. Filled in by init_tasks().
// The kernel doesn't know the number of rows at build time, so there is room for MAX_TASKS.
static TCB task_blocks[MAX_TASKS];

static TCB* curr_task;

// Global tick count
static volatile uint32_t tick_count;


// Check the rules for the task table, runs once at startup, and halts on a bad row.
static void check_task_table(void) {
  // the number of rows.
  if (task_count == 0u || task_count > MAX_TASKS) {
    uart_printf("task table: %u tasks, must be 1 to %u\n", task_count, MAX_TASKS);
    halt();
  }

  // the idle task: priority and period must be 0
  if (task_table[0].priority != 0u || task_table[0].period != 0u) {
    uart_puts("task table: the idle task must have priority 0 and period 0\n");
    halt();
  }

  // every task's stack, idle too, must fit one MPU region
  for (uint32_t i = 0; i < task_count; i++) {
    const TASK_ENTRY* t = &task_table[i];
    uint32_t size = t->stackSize;

    // check task stack size is power of 2 
    if (size == 0u || (size & (size - 1u)) != 0u) {
      uart_printf("task table: task %s: the stack size must be a power of 2\n", t->name);
      halt();
    }

    if ((uint32_t)t->pStackLimit % size != 0u) {
      uart_printf("task table: task %s: the stack must start at a multiple of its size\n", t->name);
      halt();
    }
  }

  //every other task: priority above 0 (idle must be the lowest) and period above 0
  for (uint32_t i = 1; i < task_count; i++) {
    const TASK_ENTRY* t = &task_table[i];

    if (t->priority == 0u || t->period == 0u) {
      uart_printf("task table: task %s must have a priority and a period above 0\n", t->name);
      halt();
    }
  }
}


// Fill in each TCB from its row in the task table.
static void init_tasks(void) {
  for (uint32_t i = 0; i < task_count; i++) {
    const TASK_ENTRY* t = &task_table[i];
    TCB* tcb = &task_blocks[i];

    tcb->task_data = t;
    // The stack grows down, so it starts at the highest address: limit + size.
    tcb->pTopOfStack = (uint32_t*)((uint32_t)t->pStackLimit + t->stackSize);
    tcb->state = READY;             // every task's first period starts at tick 0
    tcb->wakeTick = 0u;
    tcb->missedDeadlines = 0u;
  }
}


// set the PendSV and SysTick priorities
static void init_priority(void) {
  SCB_SHPR3 = (PRIO_FIELD(PRIO_SYSTICK) << SCB_SHPR3_SYSTICK_POS)
            | (PRIO_FIELD(PRIO_PENDSV) << SCB_SHPR3_PENDSV_POS);
  uart_printf("SHPR3: %x\n", SCB_SHPR3);
}


// What a task's saved state looks like on its stack, from the lowest address up:
// R4-R11, saved by the PendSV handler, then the exception frame, saved by the CPU.
#define CONTEXT_FRAME_WORDS     8u      // R4 to R11
#define TASK_FRAME_WORDS    (CONTEXT_FRAME_WORDS + EXC_FRAME_WORDS)
#define TASK_FRAME_BYTES    (TASK_FRAME_WORDS * sizeof(uint32_t))

// A task's function must never return. If it does, it lands here and stays.
// Later this calls the exit system call.
static void task_returned(void) {
  for (;;) {
  }
}


// Write a first saved state onto each task's stack, as if the task had been
// interrupted just before its first instruction.
static void init_tasks_stack(void) {
  for (uint32_t i = 0; i < task_count; i++) {
    const TASK_ENTRY *t = &task_table[i];
    TCB *tcb = &task_blocks[i];

    if (t->stackSize < TASK_FRAME_BYTES) {
      uart_printf("task %s: stack too small\n", t->name);
      halt();
    }

    uint32_t *pStack = tcb->pTopOfStack;

    // The exception frame
    *(--pStack) = XPSR_T;                                   // xPSR
    *(--pStack) = (uint32_t)t->task_handler & ~1u;          // PC: the task's first instruction, bit 0 clear
    *(--pStack) = (uint32_t)task_returned;                  // LR: where the task goes if it returns
    
    // R12, R3, R2, R1, R0, R11 down to R4
    for (uint32_t j = 0; j < EXC_FRAME_WORDS + CONTEXT_FRAME_WORDS - 3u; j++) {   
      *(--pStack) = 0u;
    }

    tcb->pTopOfStack = pStack;
  }
}


// Clock cycles in one tick, minus 1: the counter counts from this value down to 0.
#define TICK_RELOAD     ((SYSTEM_CLOCK_HZ / TICK_HZ) - 1u)

_Static_assert(TICK_RELOAD <= SYST_RVR_MAX, "one tick is too long for the SysTick reload value");


// Start the tick. Called from SVC_Handler, which the tick can't interrupt: the first tick
// is then handled only after the first task has started.
__attribute__((used)) static void init_sys_tick(void) {
  SYST_RVR = TICK_RELOAD;
  SYST_CVR = 0u;            // any write clears it, so the first tick is a full one
  SYST_CSR = SYST_CSR_CLKSOURCE | SYST_CSR_TICKINT | SYST_CSR_ENABLE;
}

// Temporary: the run ends after run_ticks ticks. The normal value is in
// kernel/run_ticks.c. A test sets its own length by defining run_ticks in its file.
extern const uint32_t run_ticks;


// Runs once per tick.
void SysTick_Handler(void) {
  tick_count++;

  if (tick_count >= run_ticks) {
    uart_printf("ticks: %u\n", tick_count);
    for (uint32_t i = 1; i < task_count; i++) {
      uart_printf("%s: missed %u\n", task_blocks[i].task_data->name, task_blocks[i].missedDeadlines);
    }
    uart_puts("kernel: halt\n");
    halt();
  }

  for (uint32_t i = 1 ; i < task_count ; i++) {
    TCB* tcb = &task_blocks[i];
    uint32_t period = tcb->task_data->period;

    // if a new period starts on exactly this tick, and the task is
    // still running or still waiting for its turn, it did not finish its last period.
    if (tick_count % period == 0 && tcb->state != BLOCKED && tcb->state != STOPPED) {
      tcb->missedDeadlines++;
    } 

    // check which tasks needs to be unblocked
    if (tcb->wakeTick <= tick_count && tcb->state == BLOCKED) {
      tcb->state = READY;
    }
  }

  // request a task switch. PendSV runs when this handler returns.
  SCB_ICSR = SCB_ICSR_PENDSVSET;
}


uint32_t sleep_until_next_period(void) {
  uint32_t status;

  __asm volatile(
                "svc #1 \n"   // SVC_SLEEP
                "mov %0, r0 \n"
                : "=r"(status) 
                : : "r0"
              );     
  return status;
}


static void sys_sleep_until_next_period(uint32_t* frame){
  uint32_t period = curr_task->task_data->period;

  // A task with no period (the idle task) can't sleep
  if (period == 0u) {
    frame[0] = SVC_ERR_REFUSED;
    return;
  }

  // set the wake time to the next periodic 
  curr_task->wakeTick = tick_count - (tick_count % period) + period;
  // mark it as blocked
  curr_task->state = BLOCKED;
  // request a context switch
  SCB_ICSR = SCB_ICSR_PENDSVSET;
  frame[0] = SVC_OK;
}


void stop_task(void) {
  __asm volatile("svc #3");     // SVC_STOP
}


// Stop the running task for good and request a switch. Two ways lead here: the task
// asked to end (the stop call), or it made a call it may not make.
// The idle task is never stopped: the scheduler needs it to be able to run.
static void sys_stop_current_task(void) {
  if (curr_task->task_data->period == 0) {
    return;
  }

  uart_printf("task %s: stopped\n", curr_task->task_data->name);
  curr_task->state = STOPPED;
  SCB_ICSR = SCB_ICSR_PENDSVSET;
}


uint32_t get_tick_count(uint32_t* outTickCount) {
  uint32_t status;
  uint32_t tick;

  __asm volatile(
                "svc #2 \n"   // SVC_GET_TICK
                "mov %0, r0 \n"
                "mov %1, r1" 
                : "=r"(status), "=r"(tick)
                : : "r0", "r1"
                );

  *outTickCount = tick;
  return status;
}


// The task finds the status in R0 and the tick in R1: the CPU loads both from the frame.
static void sys_get_tick(uint32_t* frame) {
  frame[0] = SVC_OK;
  frame[1] = tick_count;
}


// What SVC_Handler_c tells the assembly in SVC_Handler to do next. A private signal between the two
typedef enum {
  SVC_NEXT_RETURN           = 0,   // the call was handled (or refused): pop and return
  SVC_NEXT_START_FIRST_TASK = 1    // SVC_INIT from main: go to the init branch
} SVC_NEXT;


// Every call that gets a pointer from a task must first ask if the task may read this memory itsel.
// The whole range must be in the task's own stack, or the code and constants. 
static bool task_can_read(uint32_t start, uint32_t size) {
  uint32_t end = start + size;

  // the addition wrapped around past 0xFFFFFFFF
  if (end < start) {
    return false;
  }

  uint32_t stack_start = (uint32_t)curr_task->task_data->pStackLimit;
  uint32_t stack_end   = stack_start + curr_task->task_data->stackSize;

  uint32_t code_start = (uint32_t)&_code_start;
  uint32_t code_end   = (uint32_t)&_etext;

  bool in_stack = start >= stack_start && end <= stack_end;
  bool in_code  = start >= code_start  && end <= code_end;

  return in_stack || in_code;
}


uint32_t task_write(const char* text, uint32_t size) {
  uint32_t status;
  __asm volatile(
                "mov r0, %1 \n"
                "mov r1, %2 \n"
                "svc #4 \n"  
                "mov %0, r0 \n"
                : "=r"(status): "r"(text), "r"(size) : "r0", "r1", "memory"
              );
  return status;
}


static void sys_write(uint32_t* frame) {
  uint32_t text = frame[0];
  uint32_t size = frame[1];

  // a refused call prints nothing.
  if (size > MAX_WRITE_LENGTH || !task_can_read(text, size)) {
    frame[0] = SVC_ERR_BAD_ARG;
    return;
  }

  uart_write((const char*)text, size);
  frame[0] = SVC_OK;
}


// Every svc ends up here. It finds which call was made, runs it, and tells the assembly
// what to do next (SVC_NEXT). A call's status goes to the task through the frame, not
// through this function's return value.
uint32_t SVC_Handler_c(uint32_t* frame, uint32_t exc_return_val) {
  // The call number is in the svc instruction itself: the one just before the stacked PC
  uint16_t* pSVC = (uint16_t*)frame[EXC_FRAME_PC] - 1;
  uint16_t svc_num  = *pSVC & SVC_NUMBER_MASK;

  // Only main may start the first task.
  if (svc_num == SVC_INIT && !(exc_return_val & EXC_RETURN_SP)) {
    return SVC_NEXT_START_FIRST_TASK;
  }

  // A number that doesn't exist. This comes before the mask check, which uses it as a bit position.
  if (svc_num >= SVC_INVALID) {
    frame[0] = SVC_ERR_UNKNOWN;
    sys_stop_current_task();
    return SVC_NEXT_RETURN;
  }

  // A call the task has no permission for. The task is stopped, so only idle, which is
  // never stopped, gets to see the status.
  if (!(curr_task->task_data->allowedCalls & CALL_BIT(svc_num))) {
    frame[0] = SVC_ERR_REFUSED;
    sys_stop_current_task();
    return SVC_NEXT_RETURN;
  }

  switch (svc_num)
  {
  case SVC_SLEEP:
    sys_sleep_until_next_period(frame);
    break;
  case SVC_GET_TICK:
    sys_get_tick(frame);
    break;
  case SVC_STOP:
    sys_stop_current_task();
    break;
  case SVC_WRITE:
    sys_write(frame);
    break;
  default:
    sys_stop_current_task();
    break;
  }

  return SVC_NEXT_RETURN;
}

// The assembly in SVC_Handler compares the return value of SVC_Handler_c with a bare
// digit. This ties that digit to the enum.
_Static_assert(SVC_NEXT_RETURN == 0 && SVC_NEXT_START_FIRST_TASK == 1, 
              "update the digit in the cmp in SVC_Handler");

        
__attribute__((naked)) void SVC_Handler(void) {
   __asm volatile(
                "tst lr, #4 \n"
                "ite eq \n"
                "mrseq r0, msp \n"
                "mrsne r0, psp \n"
                "mov r1, lr \n"
                "push {r4, lr}\n"

                "bl SVC_Handler_c \n"
                "cmp r0, #1 \n"                // 1 is SVC_NEXT_START_FIRST_TASK
                "beq init \n"

                "svc_exit: \n"                // the way out for every call but init
                "pop {r4, lr} \n"             // undo the push at the top, which gives the
                "bx lr \n"                    // task its R4 back and restores EXC_RETURN
                
                "init: \n"                     // first task startup - set the mode into unprivileged with psp
                "pop {r4, lr} \n"              // undo the push above. LR is replaced below
                "bl init_sys_tick \n"
                "bl pick_next_task \n"
                "ldmia r0!, {r4-r11} \n"
                "msr psp, r0 \n"
                "mrs r0, control \n"
                "orr r0, r0, #1 \n"            // bit 0: unprivileged
                "msr control, r0 \n"
                "isb \n"
                "ldr lr, =0xFFFFFFFD \n"       // EXC_RETURN: to Thread mode, on PSP
                "bx lr \n"
              );
}


__attribute__((used)) static uint32_t* pick_next_task(void) {
  // The pick is valid only after tcb_save_context(), which turns a RUNNING task into READY.
  // A task that is still RUNNING here means a caller skipped the save which is a kernel bug.
  if (curr_task != 0 && curr_task->state == RUNNING) {
    uart_puts("kernel: pick_next_task called before the context was saved\n");
    halt();
  }

  // Start from the task that was running, if it can still run: between tasks of equal
  // priority it keeps the CPU (no time slicing). Otherwise (first pick, or it is blocked or stopped) start
  // from the idle task, which can always run.
  curr_task = (curr_task != 0 && curr_task->state == READY) ? curr_task : &task_blocks[0];
  
  for (uint32_t i = 1; i < task_count; i++) {
    TCB* tcb = &task_blocks[i];

    if (tcb->state == READY && tcb->task_data->priority > curr_task->task_data->priority){
        curr_task = &task_blocks[i];
    }
  }

  curr_task->state = RUNNING;
  mpu_set_task_stack(curr_task->task_data);
  return curr_task->pTopOfStack;
}


__attribute__((used)) static void tcb_save_context(uint32_t* psp) {
  curr_task->pTopOfStack = psp;

  // A task that is still RUNNING was preempted: it stays ready, to get the CPU back later.
  // A task that asked to sleep is already BLOCKED here, and must stay that way.
  if (curr_task->state == RUNNING) {
    curr_task->state = READY;
  }
}


__attribute__((naked)) void PendSV_Handler (void) {
  __asm volatile(
                "push {r1, lr} \n"
                "mrs r0, psp \n"
                "stmdb r0!, {r4-r11} \n"

                "bl tcb_save_context \n"
                "bl pick_next_task \n"

                "ldmia r0!, {r4-r11} \n"
                "msr psp, r0 \n"

                "pop {r1, lr} \n"
                "bx lr"
              );
}


int main(void) {
  uart_puts("kernel: boot\n");
  uart_printf("MPU regions: %u\n", (MPU_TYPE >> 8) & 0xffu);
  uart_printf("main stack top: %x\n", (uint32_t)&_estack);

  init_priority();

  check_task_table();

  init_tasks();

  init_tasks_stack();

  // list the tasks
  for (uint32_t i = 0; i < task_count; i++) {
    const TCB *tcb = &task_blocks[i];
    const TASK_ENTRY *t = tcb->task_data;
    uart_printf("task %u: %s, priority %u, period %u, stack %x to %x, saved sp %x\n",
                i, t->name, t->priority, t->period,
                (uint32_t)t->pStackLimit, (uint32_t)t->pStackLimit + t->stackSize,
                (uint32_t)tcb->pTopOfStack);
    uart_printf("  frame: pc %x, lr %x, xpsr %x\n",
                tcb->pTopOfStack[TASK_FRAME_WORDS - 2u], tcb->pTopOfStack[TASK_FRAME_WORDS - 3u],
                tcb->pTopOfStack[TASK_FRAME_WORDS - 1u]);
  }

  init_mpu();

  // start the tick and the first task. This never returns.
  __asm volatile("svc #0");     // SVC_INIT

  for (;;) {}
}
