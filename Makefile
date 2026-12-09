# cortex-microkernel: build for an emulated Cortex-M4 (QEMU machine mps2-an386)
#
#   make                  build the kernel image      -> build/kernel/cortex-microkernel.elf
#   make run              build it and run it in QEMU
#   make debug            run in QEMU, stopped, waiting for GDB on port 1234
#   make probe P=name     build and run probes/name.c as a program of its own
#   make TEST=name        build the kernel with -DTEST_name -> build/test-name/
#   make test             run every test in tests/ (see tools/run_tests.py)
#   make clean
#   make OPT=-O2 ...      the same, with optimization (run `make clean` first)

CROSS   ?= arm-none-eabi-
CC      := $(CROSS)gcc
QEMU    ?= qemu-system-arm
QFLAGS  := -M mps2-an386 -display none -monitor none -serial stdio -no-reboot -icount shift=5

# -mfloat-abi=soft : no FPU instructions. The FPU stays off: the context switch saves
#                    R4-R11 only, and floating point would add more registers to save.
# -ffreestanding   : no C library. lib/mem.c has the two functions the compiler may call.
OPT     ?= -O0
CFLAGS  := -mcpu=cortex-m4 -mthumb -mfloat-abi=soft $(OPT) -g3 -std=gnu11 \
           -Wall -Wextra -Werror -ffreestanding -Iinclude -Ikernel -Itasks
LDFLAGS := -nostdlib -T link.ld

# Code that every image needs: startup, debug output, memcpy/memset
BASE := $(wildcard boot/*.c drivers/*.c lib/*.c)

ifdef P
  # one probe: the base plus a single file from probes/
  OUT := build/probe-$(P)
  SRC := $(BASE) probes/$(P).c
else
  OUT := build/$(if $(TEST),test-$(TEST),kernel)
  # A test's own code, tests/NAME.c, is part of that test's build only. Not every test
  # has such a file, and the normal kernel has no test code at all.
  SRC := $(BASE) $(wildcard kernel/*.c tasks/*.c) $(if $(TEST),$(wildcard tests/$(TEST).c))
  CFLAGS += $(if $(TEST),-DTEST_$(TEST))
endif

ELF := $(OUT)/cortex-microkernel.elf
OBJ := $(SRC:%.c=$(OUT)/%.o)

all: $(ELF)

$(ELF): $(OBJ) link.ld
	$(CC) $(CFLAGS) $(OBJ) $(LDFLAGS) -Wl,-Map=$(OUT)/cortex-microkernel.map -lgcc -o $@

$(OUT)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

run: $(ELF)
	$(QEMU) $(QFLAGS) -kernel $(ELF)

debug: $(ELF)
	$(QEMU) $(QFLAGS) -S -gdb tcp::1234 -kernel $(ELF)

probe: run

test:
	python3 tools/run_tests.py

clean:
	rm -rf build

-include $(OBJ:.o=.d)
.PHONY: all run debug probe test clean
