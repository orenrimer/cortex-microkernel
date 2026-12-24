# cortex-microkernel

A Cortex-M4 kernel that contains task faults: tasks run unprivileged, each with its own
memory and time budget, and reach the kernel only through checked system calls. It runs in
QEMU (machine `mps2-an386`) with an automatic test suite.

Work in progress. So far: startup code, a linker script, debug output, a build, a test
runner, and most of the scheduler. A fixed task table, a 1 ms tick, a context switch in
PendSV, tasks that run unprivileged on their own stacks, and a first system call through
`SVC`: sleep until the next period. A task that makes an unknown call is stopped. Memory
protection, the other system calls, fault handling and time budgets are not written yet.

## Install (once), on macOS

    xcode-select --install                  # make and python3, if you don't have them yet
    brew install qemu
    brew install --cask gcc-arm-embedded    # compiler and debugger (arm-none-eabi-gdb)

Use the `gcc-arm-embedded` cask. The plain `arm-none-eabi-gcc` formula has no debugger.
The `make` that comes with macOS is enough. Don't install another one.

Check the tools:

    arm-none-eabi-gcc --version
    arm-none-eabi-gdb --version
    qemu-system-arm --version
    python3 --version

Tested on macOS with arm-none-eabi-gcc 16.2.0 and QEMU 11.1.3. The base was first built
on Linux, with arm-none-eabi-gcc 13.2.1 and QEMU 8.2.2.

## Commands

| Command | What it does |
|---|---|
| `make` | builds the kernel: `build/kernel/cortex-microkernel.elf` |
| `make run` | builds and runs it in QEMU. The output appears in the terminal |
| `make probe P=name` | builds and runs `probes/name.c` as a program of its own |
| `make test` | runs every test in `tests/` |
| `make debug` | runs in QEMU, stopped at the first instruction, waiting for GDB on port 1234 |
| `make clean` | deletes `build/` |

Expected output of `make run` (the task list in the middle is left out here):

    kernel: boot
    MPU regions: 8
    main stack top: 0x20020000
    SHPR3: 0x80F00000
    ...
    task1: started
    task1: running
    task1: running
    task1: running
    task1: running
    task1: running
    ticks: 50
    kernel: halt

`task1` has a period of 10 ticks, so it prints once every 10 ticks and sleeps in between.
The idle task runs while it sleeps.

If a program doesn't halt, stop QEMU with Ctrl-C.

**GDB in a terminal:** run `make debug` in one terminal, and in a second one:

    arm-none-eabi-gdb build/kernel/cortex-microkernel.elf -ex "target remote :1234"

**VS Code:** F5 debugs the kernel. To debug a probe, open its file, pick
"Debug the open probe on QEMU" in the Run and Debug panel, then F5.

## Folders

    boot/startup.c    vector table, reset handler, catch-all exception handler, halt()
    link.ld           memory layout
    include/          boot.h (halt, linker symbols), regs.h (core register addresses), uart.h
    drivers/uart.c    debug output
    lib/mem.c         memcpy and memset (the build has no C library)
    kernel/           the kernel
    tasks/            the unprivileged tasks
    probes/           milestone 0 experiments, one file each. See probes/README.md
    tests/            NAME.expect files, and test code. See tests/README.md
    tools/            the test runner

The Makefile builds every `.c` file in `kernel/`, `tasks/` and `tests/`. A new file needs
no change to the Makefile.

## Rules of the code base

- **No C library.** There is no `printf`. Use `uart_puts`, `uart_hex`, `uart_dec`.
- **`halt()`** ends the QEMU run. It writes a reset request to a kernel register, so it
  works from privileged code only.
- **A catch-all handler.** An exception with no handler prints its number, CFSR, HFSR,
  MMFAR and BFAR, then halts. To handle an exception, define a function with its name:
  `HardFault_Handler`, `MemManage_Handler`, `BusFault_Handler`, `UsageFault_Handler`,
  `SVC_Handler`, `PendSV_Handler`, `SysTick_Handler`.
- **The FPU is off**, and the code is built with software floating point.
- **The system clock is 25 MHz** (`SYSTEM_CLOCK_HZ` in `regs.h`).
- **Warnings are errors** (`-Wall -Wextra -Werror`). A warning stops the build.
- **QEMU runs with `-icount shift=5`.** Its clock advances 32 ns for each instruction, not
  with host time, so a run repeats exactly.
- **`-O0 -g3`:** no optimization, full debug information. Try `-O2` now and then:
  `make clean && make OPT=-O2 run`, then `make clean` again. It finds missing `volatile`.

## Design choices

- **Output goes through the board's UART**, not semihosting. The UART needs no library,
  and once the MPU is on, a task can't reach it.
- **The code region is 256 KB and RAM is 128 KB.** Both are powers of 2, so one MPU region
  can cover each.
- **The main stack starts at the top of RAM.**
- **The task memory blocks aren't in `link.ld` yet.** It's marked with a TODO there.

## Limits

- **The tick counter overflows after about 49.7 days** (32 bits, 1000 ticks per second). The
  kernel doesn't handle it: around the overflow a task can wake too early, and one period can
  have the wrong length.
