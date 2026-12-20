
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

#if defined(ROLE_TX) == defined(ROLE_RX)
#error "Define exactly one of ROLE_TX or ROLE_RX (use make ROLE=TX or make ROLE=RX)"
#endif


#define APP_CAN_ID           0x123U
#define APP_PAYLOAD_LEN      64U   
#define APP_TX_PERIOD_MS     500U
#define APP_RX_TIMEOUT_MS   2000U

static void fatal(void)
{
    board_led_set(LED_RED, true);
    for (;;) {
        __WFI();
    }
}

 
#if defined(ROLE_TX)

volatile uint32_t g_tx_sent;
volatile uint32_t g_tx_not_acked;

static void app_run(void)
{
    can1_fd_frame_t frame = {
        .id  = APP_CAN_ID,
        .len = APP_PAYLOAD_LEN,
        .edl = true,
        .brs = true,
    };
    uint8_t  seq  = 0U;
    uint32_t next = board_millis();

    for (;;) {
        while ((int32_t)(board_millis() - next) < 0) {
            __WFI();
        }
        next += APP_TX_PERIOD_MS;

        for (uint32_t i = 0U; i < APP_PAYLOAD_LEN; i++) {
            frame.data[i] = (uint8_t)(seq + i);
        }

        can1_fd_status_t st = can1_fd_send(&frame);
        if (st == CAN1_FD_BUSY) {
            /* Last frame got no ACK within a whole period: drop it and retry with this one. */
            g_tx_not_acked++;
            board_led_set(LED_RED, true);
            (void)can1_fd_abort_tx();
            st = can1_fd_send(&frame);
        } else if (st == CAN1_FD_OK) {
            board_led_set(LED_RED, false);
        }

        if (st == CAN1_FD_OK) {
            g_tx_sent++;
            seq++;
            board_led_toggle(LED_GREEN);
        }
    }
}

#else /* ROLE_RX */

volatile uint32_t g_rx_ok;
volatile uint32_t g_rx_bad;
volatile uint32_t g_rx_overrun;
volatile uint32_t g_rx_seq_gaps;

static bool payload_ok(const can1_fd_frame_t *f)
{
    if (f->id != APP_CAN_ID || f->len != APP_PAYLOAD_LEN || !f->edl || !f->brs) {
        return false;
    }
    for (uint32_t i = 1U; i < APP_PAYLOAD_LEN; i++) {
        if (f->data[i] != (uint8_t)(f->data[0] + i)) {
            return false;
        }
    }
    return true;
}

static void app_run(void)
{
    can1_fd_frame_t frame;
    uint32_t last_rx  = board_millis();
    bool     have_seq = false;
    uint8_t  exp_seq  = 0U;

    for (;;) {
        can1_fd_status_t st = can1_fd_receive(&frame);

        if (st == CAN1_FD_OK || st == CAN1_FD_OVERRUN) {
            last_rx = board_millis();
            board_led_set(LED_BLUE, false);

            if (st == CAN1_FD_OVERRUN) {
                g_rx_overrun++;
            }

            if (payload_ok(&frame) && st == CAN1_FD_OK) {
                g_rx_ok++;
                if (have_seq && frame.data[0] != exp_seq) {
                    g_rx_seq_gaps++;
                }
                exp_seq  = (uint8_t)(frame.data[0] + 1U);
                have_seq = true;
                board_led_set(LED_RED, false);
                board_led_toggle(LED_GREEN);
            } else {
                g_rx_bad++;
                board_led_set(LED_RED, true);
            }
        } else if ((uint32_t)(board_millis() - last_rx) > APP_RX_TIMEOUT_MS) {
            board_led_set(LED_BLUE, true);
        }
    }
}

#endif

int main(void)
{
    board_led_init();
    board_systick_init();

    if (can1_fd_init(APP_CAN_ID) != CAN1_FD_OK) {
        fatal();
    }

    app_run();
    return 0; /* not reached */
}
