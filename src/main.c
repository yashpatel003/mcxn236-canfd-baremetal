/*
 * "hello world" for the MCU: blink the red LED.
 *
 * Proves: startup.c runs (vector table, stack, .data/.bss), the linker script
 * places code correctly, and PORT4/GPIO4 register access works.
 * Delay is a crude busy loop (no timer yet, that comes in step 2).
 */
#include <stdint.h>
#include "mcxn236_regs.h"

#define LED_RED_PIN  18U            /* P4_18, active-low */

static void delay(volatile uint32_t n)
{
    while (n-- != 0U) {
    }
}

int main(void)
{
    /* 1. Clock on for PORT4 (pin mux) and GPIO4 (data), release them from reset. */
    SYSCON->AHBCLKCTRLSET[0] = SYSCON_AHBCLKCTRL0_PORT4_MASK | SYSCON_AHBCLKCTRL0_GPIO4_MASK;
    SYSCON->PRESETCTRLCLR[0] = SYSCON_PRESETCTRL0_PORT4_RST_MASK | SYSCON_PRESETCTRL0_GPIO4_RST_MASK;

    /* 2. P4_18 as GPIO (MUX = 0). */
    PORT4->PCR[LED_RED_PIN] = PORT_PCR_MUX(0U);

    /* 3. Output, start high (LED off). */
    GPIO4->PSOR  = 1UL << LED_RED_PIN;
    GPIO4->PDDR |= 1UL << LED_RED_PIN;

    /* 4. Blink forever. */
    for (;;) {
        GPIO4->PTOR = 1UL << LED_RED_PIN;
        delay(2000000U);
    }
}
