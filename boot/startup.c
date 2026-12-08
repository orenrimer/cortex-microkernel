// Startup code: the vector table, the reset handler, and a catch-all for exceptions
// that have no handler yet.
#include "boot.h"
#include "regs.h"
#include "uart.h"

int main(void);
void Reset_Handler(void);

// ---- halt ---------------------------------------------------------------------------
// Asks for a system reset. QEMU runs with -no-reboot, so a reset request ends the run.
void halt(void) {
  SCB_AIRCR = 0x05FA0004u;   // 0x05FA: the key the register demands. Bit 2: SYSRESETREQ
  for (;;) { }
}

// ---- catch-all ----------------------------------------------------------------------
// Every exception without its own handler lands here. It prints what it knows and stops.
// To handle an exception yourself, define a function with the handler's name
// (for example `void SVC_Handler(void)`) in any .c file. Yours replaces this one.
void Default_Handler(void) {
  uint32_t ipsr;
  __asm volatile("MRS %0, IPSR" : "=r"(ipsr));
  uart_puts("\n*** unhandled exception ");  uart_dec(ipsr);
  uart_puts("  CFSR=");   uart_hex(SCB_CFSR);
  uart_puts("  HFSR=");   uart_hex(SCB_HFSR);
  uart_puts("  MMFAR=");  uart_hex(SCB_MMFAR);
  uart_puts("  BFAR=");   uart_hex(SCB_BFAR);
  uart_puts("\n");
  halt();
}

#define WEAK __attribute__((weak, alias("Default_Handler")))
void NMI_Handler(void)        WEAK;
void HardFault_Handler(void)  WEAK;
void MemManage_Handler(void)  WEAK;
void BusFault_Handler(void)   WEAK;
void UsageFault_Handler(void) WEAK;
void SVC_Handler(void)        WEAK;
void DebugMon_Handler(void)   WEAK;
void PendSV_Handler(void)     WEAK;
void SysTick_Handler(void)    WEAK;

// ---- vector table -------------------------------------------------------------------
// Entry 0 is the first value of MSP. Entries 1-15 are the core exceptions.
// The kernel uses no device interrupts, so the table ends at entry 15.
__attribute__((section(".isr_vector"), used))
void (*const vectors[16])(void) = {
  (void (*)(void))&_estack,   //  0  initial MSP
  Reset_Handler,              //  1
  NMI_Handler,                //  2
  HardFault_Handler,          //  3
  MemManage_Handler,          //  4
  BusFault_Handler,           //  5
  UsageFault_Handler,         //  6
  0, 0, 0, 0,                 //  7-10 reserved
  SVC_Handler,                // 11
  DebugMon_Handler,           // 12
  0,                          // 13 reserved
  PendSV_Handler,             // 14
  SysTick_Handler,            // 15
};

// ---- reset --------------------------------------------------------------------------
// Runs first, privileged, in Thread mode, on MSP.
void Reset_Handler(void) {
  // 1. Copy the initial values of .data from the code region to RAM.
  uint32_t *src = &_la_data;
  uint32_t *dst = &_sdata;
  while (dst < &_edata) *dst++ = *src++;

  // 2. Fill .bss with zeros.
  for (dst = &_sbss; dst < &_ebss; ) *dst++ = 0;

  // 3. Debug output, then main. The FPU is left off on purpose.
  uart_init();
  main();

  // main isn't supposed to return in a kernel. If it does, stop.
  uart_puts("\n*** main returned\n");
  halt();
}
