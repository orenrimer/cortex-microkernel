# Tests

One test = one build of the kernel plus one QEMU run.

- `tests/NAME.expect` describes what the output must contain.
- The runner builds the kernel with `make TEST=NAME`. That adds `-DTEST_NAME` to the
  compiler flags, so kernel or task code can do `#ifdef TEST_NAME`.
- Test code that doesn't belong in the kernel goes in `tests/*.c`. Those files are part of
  every kernel build, so wrap their content in `#ifdef TEST_NAME`.

## The .expect file

    # a comment
    this text must appear
    then this text, somewhere after the first
    !this text must not appear anywhere

Lines are plain text, matched in order. A line that starts with `!` is forbidden text.

## Rules

- **Every test must end by itself.** Kernel code calls `halt()`, which ends the QEMU run.
  A run that hits the timeout (5 seconds) fails, even if all the expected text appeared.
- A task can't call `halt()`: it's a kernel register. The kernel decides when a test ends,
  for example after a number of ticks.
- QEMU runs with `-icount shift=5`, so a run repeats exactly. Still check ticks and
  outcomes, never instruction or loop counts: those change with the compiler and QEMU.
- The build uses `-Werror`. A warning in test code fails the test.

Run all tests: `make test`. Run some: `python3 tools/run_tests.py boot other_name`.
