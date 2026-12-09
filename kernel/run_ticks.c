// Temporary: how many ticks a run lasts before the kernel halts.
//
// Weak (a definition the linker drops when another file defines the same name): a test
// sets its own length by defining run_ticks in its file.
//
// It must stay in a file of its own. In the same file as the code that reads it, the
// compiler at -O2 uses the 50 directly and a test's value is ignored (seen in a test run).
#include <stdint.h>

__attribute__((weak)) const uint32_t run_ticks = 50u;
