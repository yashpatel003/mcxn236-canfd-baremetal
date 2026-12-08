/*
 * startup.c - hand-written startup for MCXN236 (Cortex-M33), replaces NXP's
 * startup_MCXN236.S + system_MCXN236.c.
 *
 * Reset sequence:
 *   1. Hardware loads MSP from vector[0] and jumps to vector[1] (Reset_Handler).
 *   2. Point VTOR at our table, set MSPLIM (stack-overflow guard).
 *   3. Enable the FPU (CP10/CP11), because we build with -mfloat-abi=hard.
 *   4. Chip setup copied from NXP SystemInit(): RAM ECC off, flash cache on,
 *      multi-bit ECC bus error on, glitch-detector resets off.
 *   5. Copy .data from flash to RAM, zero .bss.
 *   6. Call main().
 */
#include <stddef.h>
#include <stdint.h>
#include "mcxn236_regs.h"

/* Symbols from linker/mcxn236_flash.ld */
extern uint32_t __data_load__;   /* .data initial values in flash */
extern uint32_t __data_start__;
extern uint32_t __data_end__;
extern uint32_t __bss_start__;
extern uint32_t __bss_end__;
extern uint32_t __StackTop;
extern uint32_t __StackLimit;

extern int main(void);

void Reset_Handler(void);
void Default_Handler(void);

/* Core exceptions: weak, so any file can override them by defining the same name. */
void NMI_Handler(void)          __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void)    __attribute__((weak, alias("Default_Handler")));
void MemManage_Handler(void)    __attribute__((weak, alias("Default_Handler")));
void BusFault_Handler(void)     __attribute__((weak, alias("Default_Handler")));
void UsageFault_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void SecureFault_Handler(void)  __attribute__((weak, alias("Default_Handler")));
void SVC_Handler(void)          __attribute__((weak, alias("Default_Handler")));
void DebugMon_Handler(void)     __attribute__((weak, alias("Default_Handler")));
void PendSV_Handler(void)       __attribute__((weak, alias("Default_Handler")));
void SysTick_Handler(void)      __attribute__((weak, alias("Default_Handler")));
/* Only the IRQ this project could use gets a name; all others go to Default_Handler. */
void CAN1_IRQHandler(void)      __attribute__((weak, alias("Default_Handler")));

#define NUM_IRQS        156U                 /* MCXN236: IRQ 0..155 */
#define CAN1_IRQ        63U
#define VEC(irq)        (16U + (irq))        /* vector index of an external IRQ */
#define NUM_VECTORS     VEC(NUM_IRQS)        /* 172 */

typedef void (*vector_t)(void);

/*
 * Vector table. Entries 8..10 (0x20..0x28) must stay 0: the boot ROM reads
 * them as image length/type, and 0 means "plain image".
 */
__attribute__((section(".isr_vector"), used))
const vector_t g_vectors[NUM_VECTORS] = {
    [0]  = (vector_t)(uintptr_t)&__StackTop,  /* initial MSP */
    [1]  = Reset_Handler,
    [2]  = NMI_Handler,
    [3]  = HardFault_Handler,
    [4]  = MemManage_Handler,
    [5]  = BusFault_Handler,
    [6]  = UsageFault_Handler,
    [7]  = SecureFault_Handler,
    [8]  = 0,
    [9]  = 0,
    [10] = 0,
    [11] = SVC_Handler,
    [12] = DebugMon_Handler,
    [13] = 0,
    [14] = PendSV_Handler,
    [15] = SysTick_Handler,
    [VEC(0) ... VEC(CAN1_IRQ) - 1U]          = Default_Handler,
    [VEC(CAN1_IRQ)]                           = CAN1_IRQHandler,
    [VEC(CAN1_IRQ) + 1U ... NUM_VECTORS - 1U] = Default_Handler,
};

/* Unexpected interrupt or fault: stop here so a debugger shows where we are. */
void Default_Handler(void)
{
    for (;;) {
    }
}

/* Same chip setup as NXP SystemInit(), limited to what matters */
static void chip_init(void)
{
    /* All 224 KB of SRAM usable as normal RAM (ECC off). */
    SYSCON->ECC_ENABLE_CTRL = 0U;
    /* Bus error on multi-bit flash ECC error when reading data. */
    SYSCON->NVM_CTRL &= ~SYSCON_NVM_CTRL_DIS_MBECC_ERR_DATA_MASK;
    /* Flash cache (LPCAC) on. */
    SYSCON->LPCAC_CTRL &= ~SYSCON_LPCAC_CTRL_DIS_LPCAC_MASK;

    /* Analog glitch detector (aGDET): don't let it trigger CHIP_RESET. */
    ITRC0->OUT_SEL[4][0] = (ITRC0->OUT_SEL[4][0] & ~ITRC_OUT_SEL_IN9_SELn_MASK) | ITRC_OUT_SEL_IN9_SELn(2U);
    ITRC0->OUT_SEL[4][1] = (ITRC0->OUT_SEL[4][1] & ~ITRC_OUT_SEL_IN9_SELn_MASK) | ITRC_OUT_SEL_IN9_SELn(2U);
    SPC0->ACTIVE_CFG       |= SPC_ACTIVE_CFG_GLITCH_DETECT_DISABLE_MASK;
    SPC0->GLITCH_DETECT_SC &= ~SPC_GLITCH_DETECT_SC_LOCK_MASK;
    SPC0->GLITCH_DETECT_SC  = 0x3CU;
    SPC0->GLITCH_DETECT_SC |= SPC_GLITCH_DETECT_SC_LOCK_MASK;

    /* Digital glitch detector (dGDET): same. */
    ITRC0->OUT_SEL[4][0] = (ITRC0->OUT_SEL[4][0] & ~ITRC_OUT_SEL_IN0_SELn_MASK) | ITRC_OUT_SEL_IN0_SELn(2U);
    ITRC0->OUT_SEL[4][1] = (ITRC0->OUT_SEL[4][1] & ~ITRC_OUT_SEL_IN0_SELn_MASK) | ITRC_OUT_SEL_IN0_SELn(2U);
    GDET0->GDET_ENABLE1 = 0U;
    GDET1->GDET_ENABLE1 = 0U;

    /* Route the PMC bandgap buffer to the ADC (NXP default, harmless here). */
    SPC0->CORELDO_CFG |= (1UL << 24);
}

/*
 * GCC may emit calls to memset()/memcpy() for struct initialisation or copies,
 * even with -ffreestanding. We link with -nostdlib, so we provide them here.
 * no-tree-loop-distribute-patterns stops GCC from turning these loops (and the
 * .data/.bss loops below) back into memset()/memcpy() calls.
 */
#define NO_LIBCALL __attribute__((optimize("no-tree-loop-distribute-patterns")))

NO_LIBCALL void *memset(void *dst, int c, size_t n)
{
    uint8_t *d = dst;
    while (n-- != 0U) {
        *d++ = (uint8_t)c;
    }
    return dst;
}

NO_LIBCALL void *memcpy(void *restrict dst, const void *restrict src, size_t n)
{
    uint8_t *d = dst;
    const uint8_t *s = src;
    while (n-- != 0U) {
        *d++ = *s++;
    }
    return dst;
}

__attribute__((noreturn)) NO_LIBCALL
void Reset_Handler(void)
{
    __asm volatile ("cpsid i");

    SCB_VTOR = (uint32_t)(uintptr_t)g_vectors;
    __asm volatile ("msr msplim, %0" : : "r" (&__StackLimit));

    SCB_CPACR |= SCB_CPACR_CP10_CP11_FULL;     /* FPU on before any FP instruction */
    __DSB();
    __ISB();

    chip_init();

    /* C runtime: initialised data, then zeroed data. */
    const uint32_t *src = &__data_load__;
    for (uint32_t *dst = &__data_start__; dst < &__data_end__; ) {
        *dst++ = *src++;
    }
    for (uint32_t *dst = &__bss_start__; dst < &__bss_end__; ) {
        *dst++ = 0U;
    }

    __asm volatile ("cpsie i");

    (void)main();
    for (;;) {
    }
}
