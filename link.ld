/* cortex-microkernel linker script, for QEMU's mps2-an386 board.
 *
 * On this board the program memory at address 0 is RAM, not flash. It's named CODE here.
 * The layout is still the one a flash board uses: .data is stored in CODE and copied to
 * RAM by the reset handler.
 *
 * Both sizes are powers of 2 and both regions start at a multiple of their size.
 * That is what an MPU region needs.
 */
ENTRY(Reset_Handler)

MEMORY {
  CODE (rx)  : ORIGIN = 0x00000000, LENGTH = 256K
  RAM  (rw)  : ORIGIN = 0x20000000, LENGTH = 128K
}

_code_start = ORIGIN(CODE);
_code_size  = LENGTH(CODE);
_ram_start  = ORIGIN(RAM);
_ram_size   = LENGTH(RAM);

/* The main stack (MSP) starts at the top of RAM and grows down. */
_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS {
  .text : {
    KEEP(*(.isr_vector))      /* the vector table must be first, at address 0 */
    *(.text*)
    *(.rodata*)
    . = ALIGN(4);
    _etext = .;
  } > CODE

  .data : {
    _sdata = .;
    *(.data*)
    . = ALIGN(4);
    _edata = .;
  } > RAM AT> CODE
  _la_data = LOADADDR(.data);  /* where .data's initial values sit in CODE */

  .bss (NOLOAD) : {
    _sbss = .;
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
  } > RAM

  /* TODO (milestone 3): the task memory blocks go here.
   * Each block: size a power of 2, start a multiple of the size.
   * Use ASSERT(condition, "message") so a misplaced block fails the build. */

  /DISCARD/ : { *(.ARM.exidx*) *(.ARM.attributes) *(.comment) }
}
