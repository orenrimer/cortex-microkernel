// What boot/startup.c gives to the rest of the code.
#pragma once
#include <stdint.h>

// Stop the system. In QEMU this ends the run (the Makefile passes -no-reboot).
// On a real board it would reset the chip. Works only from privileged code.
void halt(void) __attribute__((noreturn));

// Symbols from link.ld. They have no storage: only their ADDRESS means something.
// Use them like this:  uint32_t top = (uint32_t)&_estack;
extern uint32_t _code_start, _code_size, _ram_start, _ram_size;
extern uint32_t _estack, _etext, _sdata, _edata, _la_data, _sbss, _ebss;
