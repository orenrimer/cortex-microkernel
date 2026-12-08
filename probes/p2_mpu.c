// Probe 2: an unprivileged task writes outside its MPU regions.
// What to find out: which fault, which CFSR bits, what MMFAR holds.
// Result (QEMU 11.1.3, GCC 16.2.0, -O0 and -O2):
// - MemManage, CFSR = 0x82: DACCVIOL (bit 1, a data access was blocked)
//   and MMARVALID (bit 7, MMFAR holds the address).
// - MMFAR = 0x20001000, the exact address the task wrote to.
#include "boot.h"
#include "regs.h"
#include "uart.h"


// The task's stack. Aligned to its own size, as an MPU region must be.
__attribute__((aligned(1024))) static uint32_t task_stack[256];


void MemManage_Handler(void) {
  uart_printf("CFSR: %x\n", SCB_CFSR);
  uart_printf("MMFAR: %x\n", SCB_MMFAR);
  halt();
}


// Runs unprivileged. 0x20001000 is RAM outside both regions, so this should fault.
void task(void) {
  *((uint32_t*)0x20001000) = 1;
}


// Thread mode: unprivileged (bit 0) and on PSP (bit 1).
__attribute__((naked)) void switch_to_unprivileged(void) {
    __asm volatile(
                  "mrs r0, control \n"
                  "orr r0, r0, #3 \n"
                  "msr control, r0 \n"
                  "isb \n"
                  "bx lr"
                );
}


void mpu_setup(void) {
  // Region 0: code region, 256 KB at 0, read-only for everyone, code may run.
  // Needed because the task's own code lives here.
  MPU_RNR = 0;
  MPU_RBAR = (uint32_t)&_code_start;
  MPU_RASR = MPU_RASR_ENABLE | (17u << MPU_RASR_SIZE_POS) | (0x6u << MPU_RASR_AP_POS);

  // Region 1: the task stack, 1 KB, read-write for everyone, no code.
  MPU_RNR = 1;
  MPU_RBAR = (uint32_t)task_stack;
  MPU_RASR = MPU_RASR_ENABLE | (9u << MPU_RASR_SIZE_POS) | (0x3u << MPU_RASR_AP_POS) | (MPU_RASR_XN);

  // Before the MPU goes on, so an MPU fault reaches our handler and not HardFault.
  SCB_SHCSR |= SCB_SHCSR_MEMFAULTENA;

  // MPU on. PRIVDEFENA: when privileged code touches an address no region covers,
  // it's allowed, as if the MPU were off. 
  MPU_CTRL = (MPU_CTRL_ENABLE) | (MPU_CTRL_PRIVDEFENA);
  __asm volatile("dsb \n isb" ::: "memory");   
}


int main(void) {
  uart_printf("MPU: %x\n", MPU_TYPE);

  mpu_setup();

  // Point PSP at the task's stack, the area region 1 allows
  __asm volatile("msr psp, %0" : : "r"(task_stack + 256));

  // Switch to unprivileged and to PSP. MSP is outside both regions,
  // so the task's first push would fault there.
  switch_to_unprivileged();
  task();

  // Only reached if the task didn't fault. Unprivileged, so this halt() itself faults.
  halt();
}
