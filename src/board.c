
/* Board initialization and basic hardware functions for FRDM-MCXN236. */

#include "mcxn236_regs.h"
#include "board.h"

#define FIRC_48MHZ   48000000UL
#define FIRC_144MHZ 144000000UL
#define SIRC_12MHZ   12000000UL
#define RESET_CORE_CLOCK_HZ 48000000UL   /* Default core clock after reset */

#define SCG_SCS_SIRC 2U
#define SCG_SCS_FIRC 3U

static volatile uint32_t s_millis;

uint32_t board_fro_hf_hz(void)
{
    return ((SCG0->FIRCCFG & SCG_FIRCCFG_RANGE_MASK) != 0U) ? FIRC_144MHZ : FIRC_48MHZ;
}

uint32_t board_core_clock_hz(void)
{
    uint32_t scs = (SCG0->CSR & SCG_CSR_SCS_MASK) >> SCG_CSR_SCS_SHIFT;
    uint32_t src;

    switch (scs) {
    case SCG_SCS_FIRC: src = board_fro_hf_hz(); break;
    case SCG_SCS_SIRC: src = SIRC_12MHZ;        break;
    default:           src = RESET_CORE_CLOCK_HZ; break;
    }

    uint32_t div = ((SYSCON->AHBCLKDIV & SYSCON_AHBCLKDIV_DIV_MASK) >> SYSCON_AHBCLKDIV_DIV_SHIFT) + 1U;
    return src / div;
}

void SysTick_Handler(void)
{
    s_millis++;
}

void board_systick_init(void)
{
    uint32_t core_hz = board_core_clock_hz();

    SysTick->CTRL = 0U;
    SysTick->LOAD = (core_hz / 1000U) - 1U;
    SysTick->VAL  = 0U;

    /* Set SysTick interrupt priority to the lowest level. */
    SCB_SHPR3 = (SCB_SHPR3 & 0x00FFFFFFUL) |
                ((((1UL << __NVIC_PRIO_BITS) - 1UL) << (8U - __NVIC_PRIO_BITS)) << 24);

    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk;
}

uint32_t board_millis(void)
{
    return s_millis;
}

void board_delay_ms(uint32_t ms)
{
    uint32_t start = s_millis;
    while ((uint32_t)(s_millis - start) < ms) {
        __WFI();
    }
}

void board_led_init(void)
{
    /* Enable PORT4 and GPIO4 clocks and release both peripherals from reset. */
    SYSCON->AHBCLKCTRLSET[0] = SYSCON_AHBCLKCTRL0_PORT4_MASK | SYSCON_AHBCLKCTRL0_GPIO4_MASK;
    SYSCON->PRESETCTRLCLR[0] = SYSCON_PRESETCTRL0_PORT4_RST_MASK | SYSCON_PRESETCTRL0_GPIO4_RST_MASK;

    const uint32_t mask = (1UL << BOARD_LED_RED_PIN) | (1UL << BOARD_LED_GREEN_PIN) | (1UL << BOARD_LED_BLUE_PIN);

    /* Configure LED pins for GPIO operation. */
    PORT4->PCR[BOARD_LED_RED_PIN]   = PORT_PCR_MUX(0U);
    PORT4->PCR[BOARD_LED_GREEN_PIN] = PORT_PCR_MUX(0U);
    PORT4->PCR[BOARD_LED_BLUE_PIN]  = PORT_PCR_MUX(0U);

    GPIO4->PSOR = mask;   /* LEDs off */
    GPIO4->PDDR |= mask;  /* Configure pins as outputs */
}

void board_led_set(board_led_t led, bool on)
{
    uint32_t bit = 1UL << (uint32_t)led;
    if (on) {
        GPIO4->PCOR = bit;
    } else {
        GPIO4->PSOR = bit;
    }
}

void board_led_toggle(board_led_t led)
{
    GPIO4->PTOR = 1UL << (uint32_t)led;
}
