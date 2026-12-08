# Probes (milestone 0)

Small experiments, one file each, with no kernel. The goal is to see each behavior
yourself, in your QEMU version, before the kernel depends on it.

Run one with `make probe P=name` (the file is `probes/name.c`). Start from `template.c`.

| # | Probe | What to find out |
|---|---|---|
| 1 | an unprivileged task on PSP makes one `SVC` call | the handler runs, reads the call number and an argument, and returns a result in R0 |
| 2 | one MPU region, then a write outside it from unprivileged code | which fault, which CFSR bits, what MMFAR holds |
| 3 | a task fault with a good stack | the stacked PC points at the faulting instruction. EXC_RETURN is `0xFFFFFFFD` |
| 4 | a nearly full stack, then `SVC` | CFSR = `0x10` (MSTKERR). Where PSP points afterwards |
| 5 | task code writes below its block (not an exception entry) | untested so far: is the frame pushed, or does the push fail too? Which CFSR bits are set? |
| 6 | a privileged write outside every region | it passes. This is why the context switch must check PSP before saving |
| 7 | probe 4 again, and the fault handler returns | is the `SVC` still pending (bit 15 of SHCSR)? Does the `SVC` handler run after the fault handler? What happens if you clear the bit and return? |
| 8 | two faults in a row, without clearing CFSR after the first | CFSR at the second fault holds the bits of both |

Write the result of each probe in a comment at the top of its file.
