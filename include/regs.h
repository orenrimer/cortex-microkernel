// Addresses of the Cortex-M4 core registers the kernel uses.
#pragma once
#include <stdint.h>

#define REG(a) (*(volatile uint32_t *)(a))

// System control block (SCB)
#define SCB_ICSR    REG(0xE000ED04)   // PendSV and SysTick pending bits
#define SCB_VTOR    REG(0xE000ED08)
#define SCB_AIRCR   REG(0xE000ED0C)   // reset request, priority grouping
#define SCB_CCR     REG(0xE000ED14)   // divide-by-zero and unaligned traps
#define SCB_SHPR1   REG(0xE000ED18)   // priorities: MemManage, BusFault, UsageFault
#define SCB_SHPR2   REG(0xE000ED1C)   // priority: SVC
#define SCB_SHPR3   REG(0xE000ED20)   // priorities: PendSV, SysTick
#define SCB_SHCSR   REG(0xE000ED24)   // enable bits for MemManage, BusFault, UsageFault
#define SCB_CFSR    REG(0xE000ED28)   // why a fault happened
#define SCB_HFSR    REG(0xE000ED2C)
#define SCB_MMFAR   REG(0xE000ED34)   // address of a MemManage fault
#define SCB_BFAR    REG(0xE000ED38)   // address of a BusFault
#define SCB_CPACR   REG(0xE000ED88)   // FPU access. Left at 0: the FPU is off

// System control block bits
#define SCB_ICSR_PENDSVSET      (1u << 28)
#define SCB_SHCSR_MEMFAULTENA   (1u << 16)    // MemManage enable bit, set to 1 to enable 
#define SCB_SHPR3_PENDSV_POS    16u           // PendSV priority field, bits 23:16
#define SCB_SHPR3_SYSTICK_POS   24u           // SysTick priority field, bits 31:24

// Exception priorities. A priority field is 8 bits wide, but a chip has only the upper
// PRIO_BITS of them. 
#define PRIO_BITS               4u
#define PRIO_LEVELS             (1u << PRIO_BITS)
#define PRIO_FIELD(level)       ((uint32_t)(level) << (8u - PRIO_BITS))   // level -> 8-bit field value

// The exception frame: the 8 words the CPU pushes on exception entry and pops on return.
// From the lowest address up: R0, R1, R2, R3, R12, LR, PC, xPSR.
#define EXC_FRAME_WORDS         8u
#define EXC_FRAME_PC            6u            // index of the stacked PC in the frame

// EXC_RETURN: the value in LR while a handler runs. It says where the handler returns to.
#define EXC_RETURN_SP           (1u << 2)     // 1 = the interrupted code used PSP (a task), 0 = MSP

// The svc instruction is 16 bits: 0xDF in the high byte, the call number in the low byte.
#define SVC_NUMBER_MASK         0xFFu
#define XPSR_T                  (1u << 24)    // Thumb bit. Must be 1

// SysTick
#define SYST_CSR    REG(0xE000E010)
#define SYST_RVR    REG(0xE000E014)
#define SYST_CVR    REG(0xE000E018)

// SysTick bits
#define SYST_CSR_ENABLE      (1u << 0)     // the counter runs
#define SYST_CSR_TICKINT     (1u << 1)     // reaching 0 raises the SysTick exception
#define SYST_CSR_CLKSOURCE   (1u << 2)     // 1 = count the CPU clock, 0 = an external clock
#define SYST_RVR_MAX         0x00ffffffu   // the reload value is 24 bits wide

// Memory protection unit (MPU)
#define MPU_TYPE    REG(0xE000ED90)                     // how many regions exist
#define MPU_CTRL    REG(0xE000ED94)
#define MPU_RNR     REG(0xE000ED98)                     // which region RBAR and RASR refer to
#define MPU_RBAR    REG(0xE000ED9C)                     // the region's start address
#define MPU_RASR    REG(0xE000EDA0)                     // the region's size and permissions

// MPU bits
#define MPU_RASR_ENABLE             1u                 // Region enable bit
#define MPU_RASR_SIZE_POS           1u
#define MPU_RASR_AP_POS             24u
#define MPU_RASR_READ_WRITE         (0x3u << MPU_RASR_AP_POS)   // everyone may read and write
#define MPU_RASR_READ_ONLY          (0x6u << MPU_RASR_AP_POS)   // everyone may read, nobody may write, not even the kernel
#define MPU_RASR_C                  (1u << 17)         // normal memory. All 0 means "strongly ordered", where an unaligned access is a fault
#define MPU_RASR_S                  (1u << 18)         // shareable: the usual setting for RAM
#define MPU_RASR_XN                 (1u << 28)         // Instruction access disable bit: 0 = enabled, 1 = disabled
#define MPU_CTRL_ENABLE             1u                 // Enables the MPU
#define MPU_CTRL_PRIVDEFENA         (1u << 2)          // Enables privileged software access to the default memory map


// NVIC (not needed until a device interrupt is used)
#define NVIC_ISER0  REG(0xE000E100)
#define NVIC_ISPR0  REG(0xE000E200)
#define NVIC_IPR(n) (*(volatile uint8_t *)(0xE000E400 + (n)))

// The board's system clock in QEMU, for the SysTick reload value
#define SYSTEM_CLOCK_HZ 25000000u
