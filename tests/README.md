# Tests

One test = one build of the kernel plus one QEMU run.

- `tests/NAME.expect` describes what the output must contain.
- The runner builds the kernel with `make TEST=NAME`, into `build/test-NAME/`. That also
  adds `-DTEST_NAME` to the compiler flags. No code uses it today.
- A test's own code goes in `tests/NAME.c`. That file is compiled only in the build of
  test `NAME`. The normal kernel (`make`, `make run`) contains no test code.
- A test that needs its own tasks defines them in `tests/NAME.c` and puts them in a task
  table of its own with `TEST_TASK_TABLE(...)` from `tests/test_table.h`. That table
  replaces the normal one (`tasks/task_table.c`) for that build. The kernel is the same
  code in every build: don't add `#ifdef TEST_NAME` to `kernel/`.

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
- A test's tasks follow the rules of any task: print with `task_puts` and `task_put_number`,
  not with the UART, and don't share global variables. To wait, use `get_tick_count`.
- QEMU runs with `-icount shift=5`, so a run repeats exactly. Still check ticks and
  outcomes, never instruction or loop counts: those change with the compiler and QEMU.
- The build uses `-Werror`. A warning in test code fails the test.

Run all tests: `make test`. Run some: `python3 tools/run_tests.py boot other_name`.
