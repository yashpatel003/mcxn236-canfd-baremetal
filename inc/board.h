
#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include <stdint.h>

/* FRDM-MCXN236 board definitions and basic hardware functions. */

#define BOARD_LED_RED_PIN    18U
#define BOARD_LED_GREEN_PIN  19U
#define BOARD_LED_BLUE_PIN   17U

/* LED GPIO pin assignments. The LEDs are active-low. */
typedef enum {
    LED_RED   = BOARD_LED_RED_PIN,
    LED_GREEN = BOARD_LED_GREEN_PIN,
    LED_BLUE  = BOARD_LED_BLUE_PIN,
} board_led_t;

/* Return the configured FRO_HF frequency in Hz (48 MHz or 144 MHz). */
uint32_t board_fro_hf_hz(void);

/* Return the current core clock frequency in Hz. */
uint32_t board_core_clock_hz(void);

/* Configure SysTick to generate an interrupt every 1 ms. */
void board_systick_init(void);

/* Return the elapsed time in milliseconds since SysTick initialization. */
uint32_t board_millis(void);

/* Delay execution for the specified number of milliseconds. */
void board_delay_ms(uint32_t ms);

/* Initialize the RGB LED GPIO pins and turn all LEDs off. */
void board_led_init(void);

/* Set the state of the selected LED. */
void board_led_set(board_led_t led, bool on);

/* Toggle the state of the selected LED. */
void board_led_toggle(board_led_t led);

#endif 
