
#ifndef CAN1_FD_H
#define CAN1_FD_H

#include <stdint.h>
#include <stdbool.h>

/* Message buffer assignments. */
#define CAN1_FD_TX_MB        0U
#define CAN1_FD_RX_MB        1U
#define CAN1_FD_MAX_PAYLOAD  64U

typedef struct {
    uint32_t id;        /* 11-bit standard identifier */
    uint8_t  len;       /* payload length in bytes */
    bool edl;           /* FD frame */
    bool brs;           /* Bit Rate Switch */
    bool esi;           /* Error State Indicator (RX only) */
    uint16_t timestamp; /* FlexCAN free-running timer at SOF (RX only) */
    uint8_t data[CAN1_FD_MAX_PAYLOAD];
} can1_fd_frame_t;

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

/* Queue a frame in MB0. Returns CAN1_FD_BUSY if the previous one has not been send yet */
can1_fd_status_t can1_fd_send(const can1_fd_frame_t *frame);

/* Abort a pending MB0 transmission.*/
can1_fd_status_t can1_fd_abort_tx(void);

/* Returns CAN1_FD_OK / CAN1_FD_OVERRUN with *frame filled, or CAN1_FD_EMPTY. */
can1_fd_status_t can1_fd_receive(can1_fd_frame_t *frame);

/* DLC <-> length helpers */
uint8_t can1_fd_dlc_to_len(uint32_t dlc);
int32_t can1_fd_len_to_dlc(uint32_t len);

/* Read the FlexCAN error and status registers. */
uint32_t can1_fd_esr1(void);
uint32_t can1_fd_ecr(void);

#endif
