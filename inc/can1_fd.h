
#ifndef CAN1_FD_H
#define CAN1_FD_H

#include <stdint.h>

/* Message buffer assignments. */
#define CAN1_FD_TX_MB        0U
#define CAN1_FD_RX_MB        1U
#define CAN1_FD_MAX_PAYLOAD  64U

typedef enum {
    CAN1_FD_OK = 0,
    CAN1_FD_BUSY,        /* Previous transmission is still pending. */
    CAN1_FD_EMPTY,       /* No new frame available. */
    CAN1_FD_OVERRUN,     /* A new frame overwrote the previous RX frame. */
    CAN1_FD_BAD_LEN,     /* Payload length is not supported by CAN-FD DLC. */
    CAN1_FD_TIMEOUT,     /* Hardware operation timed out. */
} can1_fd_status_t;

/* Initialize FlexCAN1 for CAN-FD operation and enable the CAN interface.
 * rx_id specifies the standard ID accepted by the RX message buffer.
 */
can1_fd_status_t can1_fd_init(uint32_t rx_id);

/* Read the FlexCAN error and status registers. */
uint32_t can1_fd_esr1(void);
uint32_t can1_fd_ecr(void);

#endif
