// Memory protection: which memory a task may use. The MPU checks every access.
#include "boot.h"
#include "regs.h"
#include "mpu.h"

// The MPU regions of the running task. Everything else is a fault for it.
#define MPU_REGION_CODE     0u      // the shared code and constants. Never changes
#define MPU_REGION_STACK    1u      // the running task's stack. Changes at every switch


// The MPU takes a number N instead of a size, and the region has 2^(N+1) bytes.
// size must be a power of 2, so its count of trailing zero bits is its exponent.
static uint32_t mpu_size_field(uint32_t size) {
  return ((uint32_t)__builtin_ctz(size) - 1u) << MPU_RASR_SIZE_POS;
}


void mpu_set_task_stack(const TASK_ENTRY* t) {
  MPU_RNR = MPU_REGION_STACK;
  MPU_RASR = 0u;        // off while it changes: the new address may not fit the old size
  MPU_RBAR = (uint32_t)t->pStackLimit;
  MPU_RASR = MPU_RASR_ENABLE | mpu_size_field(t->stackSize) | MPU_RASR_READ_WRITE | MPU_RASR_XN
           | MPU_RASR_C | MPU_RASR_S;

  // wait until all earlier memory reads and writes are finished to makes sure the 
  // new region settings have reached the MPU.
  __asm volatile("dsb" ::: "memory");
}


void init_mpu(void) {
  MPU_RNR = MPU_REGION_CODE;
  MPU_RBAR = (uint32_t)&_code_start;
  MPU_RASR = MPU_RASR_ENABLE | mpu_size_field((uint32_t)&_code_size) | MPU_RASR_READ_ONLY | MPU_RASR_C;

  // a blocked access raises MemManage, and not HardFault
  SCB_SHCSR |= SCB_SHCSR_MEMFAULTENA;

  // PRIVDEFENA: the kernel may still use every address that is in no region
  MPU_CTRL = MPU_CTRL_ENABLE | MPU_CTRL_PRIVDEFENA;
  __asm volatile("dsb \n isb" ::: "memory");
}
