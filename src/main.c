
/*
 * FlexCAN1 CAN-FD initialization and status monitoring.
 *
 * Green LED: can1_fd_init() completed successfully.
 * Red LED:   initialization failed; check g_can_status in the debugger.
 *
 */
#include "mcxn236_regs.h"
#include "board.h"
#include "can1_fd.h"

volatile can1_fd_status_t g_can_status;
volatile uint32_t g_esr1;
volatile uint32_t g_ecr;

int main(void)
{
    board_led_init();
    board_systick_init();

    g_can_status = can1_fd_init(0x123U);
    board_led_t led = (g_can_status == CAN1_FD_OK) ? LED_GREEN : LED_RED;

    for (;;) {
        g_esr1 = can1_fd_esr1();
        g_ecr  = can1_fd_ecr();
        board_led_toggle(led);
        board_delay_ms(500U);
    }
}
