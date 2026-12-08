// Probe 1: an unprivileged task on PSP makes an SVC call.
// Result (QEMU 11.1.3, GCC 16.2.0, -O0 and -O2):
// - In the task, CONTROL reads 3: unprivileged, on PSP.
// - The handler finds the frame on PSP (EXC_RETURN bit 2 is set).
// - The call number is the low byte of the instruction 2 bytes before the stacked PC.
// - The argument is the stacked R0, frame[0].
// - A value written to frame[0] comes back to the task in R0.
// Not tested: an SVC from the main stack (the MSP path).
#include "boot.h"
#include "regs.h"
#include "uart.h"


static uint32_t task_stack[256];          // the task's own stack, 1 KB


// The task. Runs unprivileged, on PSP.
void task(void) {
  uint32_t ctrl;
  // 1. read CONTROL and print it
  __asm volatile("mrs %0, control \n" : "=r"(ctrl));

  uart_printf("probe 1: control value is = %x\n", ctrl);

  // 2. make SVC call number 1 with the argument 5, and print the result
  uint32_t res;
  __asm volatile(
                "mov r0, #5 \n" 
                "svc #1 \n"
                "mov %0, r0" : "=r"(res) : : "r0"
              );

  uart_printf("res: %x\n", res);

  // 3. make SVC call number 2: ask the kernel to end the probe
  __asm volatile("svc #2");
}


uint32_t get_sp(uint32_t lr_value, uint32_t msp, uint32_t psp) {
  if ((lr_value & 0x4u) == 0) {
    return msp;
  } else {
    return psp;
  }
}


// The C part of the SVC handler. `frame` points at the 8 words the CPU pushed.
void SVC_Handler_c(uint32_t *frame) {
  // read the call number
  uint16_t* pSVC =  ((uint16_t*)frame[6]) - 1; 
  uint16_t svc_num = *pSVC & 0x00ff;

  switch (svc_num)
  {
  case 1:
    // call 1: read the argument, print both, store the result (for example argument * 2)
    uint32_t arg = (uint32_t)frame[0];
    uart_printf("call %u: %x\n", svc_num, arg);
    frame[0] = (uint32_t)(arg * 2);
    break;
  case 2:
    // call 2: print a line and call halt()
    uart_puts("task has called halt\n");
    halt();
    break;
  default:
    break;
  }
}


// The entry of the SVC handler: find the frame, pass it to the C part.
__attribute__((naked)) void SVC_Handler(void) {
    __asm volatile(
                  "mov r0, lr \n"
                  "mrs r1, msp \n"
                  "mrs r2, psp \n"
                  "push {r4, lr} \n"
                  "bl get_sp \n"
                  "bl SVC_Handler_c \n"
                  "pop {r4, lr} \n"
                  "bx lr"
                );
}


__attribute__((naked)) void switch_to_psp(){
  __asm volatile(
                "mrs r0, control \n"
                "orr r0, r0, #0x3 \n"
                "msr control, r0 \n"
                "isb \n"
                "BX LR"
              );
}


int main(void) {
  uart_puts("probe 1: svc from an unprivileged task\n");
  // point PSP at the top of task_stack
  __asm volatile("msr psp, %0"  : : "r"(task_stack + 256));
  // switch Thread mode to PSP and unprivileged
  switch_to_psp();
  // call task()
  task();
}