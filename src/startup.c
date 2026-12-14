
/*
 * startup.c - Bare-metal startup for MCXN236 (Cortex-M33).
 * Replaces startup_MCXN236.S and system_MCXN236.c.
 */
#include <stddef.h>
#include <stdint.h>
#include "mcxn236_regs.h"

/* Linker symbols from mcxn236_flash.ld */
extern uint32_t __data_load__;   /* .data load address in flash */
extern uint32_t __data_start__;
extern uint32_t __data_end__;
extern uint32_t __bss_start__;
extern uint32_t __bss_end__;
extern uint32_t __StackTop;
extern uint32_t __StackLimit;

extern int main(void);

void Reset_Handler(void);
void Default_Handler(void);

/* Core exception handlers; weak aliases allow application overrides. */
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

/* Project-specific interrupt handler; other IRQs use Default_Handler. */
void CAN1_IRQHandler(void)      __attribute__((weak, alias("Default_Handler")));

#define NUM_IRQS        156U                 /* External IRQs 0..155 */
#define CAN1_IRQ        63U
#define VEC(irq)        (16U + (irq))        /* External IRQ vector index */
#define NUM_VECTORS     VEC(NUM_IRQS)        /* 172 total vectors */

typedef void (*vector_t)(void);

/*
 * Interrupt vector table.
 * Keep entries 8..10 (0x20..0x28) zero; the boot ROM uses these fields
 * for image metadata. Zero selects a plain image.
 */
__attribute__((section(".isr_vector"), used))
const vector_t g_vectors[NUM_VECTORS] = {
    [0]  = (vector_t)(uintptr_t)&__StackTop,  /* Initial MSP */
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

/* Halt on an unhandled exception or interrupt for debugger inspection. */
void Default_Handler(void)
{
    for (;;) {
    }
}

/* Device initialization based on NXP SystemInit(). */
static void chip_init(void)
{
    /* Disable SRAM ECC to use the full 224 KB as normal RAM. */
    SYSCON->ECC_ENABLE_CTRL = 0U;
    /* Enable bus errors for multi-bit flash ECC errors on data reads. */
    SYSCON->NVM_CTRL &= ~SYSCON_NVM_CTRL_DIS_MBECC_ERR_DATA_MASK;
    /* Enable the flash cache (LPCAC). */
    SYSCON->LPCAC_CTRL &= ~SYSCON_LPCAC_CTRL_DIS_LPCAC_MASK;

    /* Disable analog glitch-detector reset routing. */
    ITRC0->OUT_SEL[4][0] = (ITRC0->OUT_SEL[4][0] & ~ITRC_OUT_SEL_IN9_SELn_MASK) | ITRC_OUT_SEL_IN9_SELn(2U);
    ITRC0->OUT_SEL[4][1] = (ITRC0->OUT_SEL[4][1] & ~ITRC_OUT_SEL_IN9_SELn_MASK) | ITRC_OUT_SEL_IN9_SELn(2U);
    SPC0->ACTIVE_CFG       |= SPC_ACTIVE_CFG_GLITCH_DETECT_DISABLE_MASK;
    SPC0->GLITCH_DETECT_SC &= ~SPC_GLITCH_DETECT_SC_LOCK_MASK;
    SPC0->GLITCH_DETECT_SC  = 0x3CU;
    SPC0->GLITCH_DETECT_SC |= SPC_GLITCH_DETECT_SC_LOCK_MASK;

    /* Disable digital glitch-detector reset routing. */
    ITRC0->OUT_SEL[4][0] = (ITRC0->OUT_SEL[4][0] & ~ITRC_OUT_SEL_IN0_SELn_MASK) | ITRC_OUT_SEL_IN0_SELn(2U);
    ITRC0->OUT_SEL[4][1] = (ITRC0->OUT_SEL[4][1] & ~ITRC_OUT_SEL_IN0_SELn_MASK) | ITRC_OUT_SEL_IN0_SELn(2U);
    GDET0->GDET_ENABLE1 = 0U;
    GDET1->GDET_ENABLE1 = 0U;

    /* Route the PMC bandgap buffer to the ADC. */
    SPC0->CORELDO_CFG |= (1UL << 24);
}

/*
 * Provide local memset()/memcpy() implementations for the -nostdlib build.
 * GCC may generate calls to these functions even with -ffreestanding.
 * Prevent loop-pattern optimization from replacing these loops with
 * memset()/memcpy() calls.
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

    SCB_CPACR |= SCB_CPACR_CP10_CP11_FULL;     /* Enable FPU before FP instructions */
    __DSB();
    __ISB();

    chip_init();

    /* Initialize .data from flash, then clear .bss. */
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
