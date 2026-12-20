
/*
 * Bare-metal FlexCAN1 CAN-FD driver for MCXN236.
 *
 * Register definitions are from inc/mcxn236_regs.h.
 */
#include <stddef.h>
#include "mcxn236_regs.h"
#include "can1_fd.h"


/* Clocking  */

#define CAN_PE_CLK_HZ            48000000UL   /* FlexCAN1 protocol engine clock */
#define FRO_HF_48MHZ             48000000UL
#define FRO_HF_144MHZ           144000000UL

/* SYSCON FLEXCAN1CLKSEL.SEL encoding for FRO_HF */
#define FLEXCAN_CLKSEL_FRO_HF    3U


/* Bit timing (segment lengths in time quanta)*/

/* Nominal phase: 500 kbit/s */
#define NOM_PRESC     1U
#define NOM_PROPSEG  46U
#define NOM_PSEG1    30U
#define NOM_PSEG2    19U
#define NOM_RJW      16U
#define NOM_TQ       (1U + NOM_PROPSEG + NOM_PSEG1 + NOM_PSEG2)   /* 96 */

/* Data phase with BRS: 2 Mbit/s */
#define DAT_PRESC     1U
#define DAT_PROPSEG   9U
#define DAT_PSEG1     8U
#define DAT_PSEG2     6U
#define DAT_RJW       6U
#define DAT_TQ       (1U + DAT_PROPSEG + DAT_PSEG1 + DAT_PSEG2)   /* 24 */

/* TDC offset at the data-phase sample point, in protocol-engine clock cycles */
#define DAT_TDCOFF   ((DAT_PROPSEG + DAT_PSEG1 + 1U) * DAT_PRESC)  /* 18 */

_Static_assert(CAN_PE_CLK_HZ / (NOM_PRESC * NOM_TQ) == 500000UL, "nominal bit rate must be 500 kbit/s");
_Static_assert(CAN_PE_CLK_HZ % (NOM_PRESC * NOM_TQ) == 0UL, "nominal bit rate not exact");
_Static_assert(CAN_PE_CLK_HZ / (DAT_PRESC * DAT_TQ) == 2000000UL, "data bit rate must be 2 Mbit/s");
_Static_assert(CAN_PE_CLK_HZ % (DAT_PRESC * DAT_TQ) == 0UL, "data bit rate not exact");
_Static_assert(NOM_PRESC == DAT_PRESC, "use equal prescalers for reliable TDC");
_Static_assert(NOM_PROPSEG >= 1U && NOM_PROPSEG <= 64U, "CBT.EPROPSEG range");
_Static_assert(NOM_PSEG1 >= 1U && NOM_PSEG1 <= 32U, "CBT.EPSEG1 range");
_Static_assert(NOM_PSEG2 >= 2U && NOM_PSEG2 <= 32U, "CBT.EPSEG2 range");
_Static_assert(NOM_RJW <= NOM_PSEG2, "nominal RJW must not exceed PSEG2");
_Static_assert(DAT_PROPSEG <= 31U, "FDCBT.FPROPSEG range (field holds the value directly)");
_Static_assert(DAT_PSEG1 >= 1U && DAT_PSEG1 <= 8U, "FDCBT.FPSEG1 range");
_Static_assert(DAT_PSEG2 >= 2U && DAT_PSEG2 <= 8U, "FDCBT.FPSEG2 range");
_Static_assert(DAT_RJW <= DAT_PSEG2, "data RJW must not exceed PSEG2");
_Static_assert(DAT_TDCOFF <= (CAN_FDCTRL_TDCOFF_MASK >> CAN_FDCTRL_TDCOFF_SHIFT), "TDCOFF range");


/* Message buffer definitions */

/* Message buffer CS.CODE values */
#define MB_CODE_RX_INACTIVE  0x0U
#define MB_CODE_RX_EMPTY     0x4U
#define MB_CODE_RX_FULL      0x2U
#define MB_CODE_RX_OVERRUN   0x6U
#define MB_CODE_TX_INACTIVE  0x8U
#define MB_CODE_TX_ABORT     0x9U
#define MB_CODE_TX_DATA      0xCU

#define FDCTRL_MBDSR_64B     3U
#define MB_COUNT_64B         CAN_MB_SIZE_MB_64B_GROUP_MB_64B_COUNT    /* 7 */
#define MB_WORDS_64B         CAN_MB_SIZE_MB_64B_GROUP_MB_64B_WORD_64B_COUNT  /* 16 */

/* RXIMR ID-word layout: bit 31 compares RTR; bit 30 compares IDE when EACEN is set */
#define RXIMR_RTR_MASK       (1UL << 31)
#define RXIMR_IDE_MASK       (1UL << 30)

#define CAN_STD_ID_MAX       0x7FFU
#define SPIN_TIMEOUT         200000UL

#define TX_MB  (&CAN1->MB_64B[CAN1_FD_TX_MB])
#define RX_MB  (&CAN1->MB_64B[CAN1_FD_RX_MB])

_Static_assert(CAN1_FD_TX_MB < MB_COUNT_64B && CAN1_FD_RX_MB < MB_COUNT_64B, "MB index out of 64-byte region");


static bool wait_set(volatile uint32_t *reg, uint32_t mask)
{
    for (uint32_t i = 0U; i < SPIN_TIMEOUT; i++) {
        if ((*reg & mask) != 0U) {
            return true;
        }
    }
    return false;
}

static bool wait_clear(volatile uint32_t *reg, uint32_t mask)
{
    for (uint32_t i = 0U; i < SPIN_TIMEOUT; i++) {
        if ((*reg & mask) == 0U) {
            return true;
        }
    }
    return false;
}

static const uint8_t s_dlc_to_len[16] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 12, 16, 20, 24, 32, 48, 64 };

uint8_t can1_fd_dlc_to_len(uint32_t dlc)
{
    return s_dlc_to_len[dlc & 0xFU];
}

int32_t can1_fd_len_to_dlc(uint32_t len)
{
    for (uint32_t dlc = 0U; dlc < 16U; dlc++) {
        if (s_dlc_to_len[dlc] == len) {
            return (int32_t)dlc;
        }
    }
    return -1;
}

/* Clock and pin setup */

static can1_fd_status_t can1_clock_init(void)
{
    /* Enable FRO_HF peripheral clock output. Exclude the lock and W1C error
     * bits from the write. */
    uint32_t csr = SCG0->FIRCCSR & ~(SCG_FIRCCSR_LK_MASK | SCG_FIRCCSR_FIRCERR_MASK);
    SCG0->FIRCCSR = csr;
    SCG0->FIRCCSR = csr | SCG_FIRCCSR_FIRC_FCLK_PERIPH_EN_MASK;
    if (!wait_set(&SCG0->FIRCCSR, SCG_FIRCCSR_FIRCVLD_MASK)) {
        return CAN1_FD_TIMEOUT;
    }

    /* Select FRO_HF and divide it down to the 48 MHz FlexCAN1 clock. */
    uint32_t fro_hf = ((SCG0->FIRCCFG & SCG_FIRCCFG_RANGE_MASK) != 0U) ? FRO_HF_144MHZ : FRO_HF_48MHZ;
    uint32_t div    = fro_hf / CAN_PE_CLK_HZ;           /* 1 or 3 */

    SYSCON->FLEXCAN1CLKSEL = SYSCON_FLEXCAN1CLKSEL_SEL(FLEXCAN_CLKSEL_FRO_HF);
    SYSCON->FLEXCAN1CLKDIV = SYSCON_FLEXCAN1CLKDIV_HALT_MASK | SYSCON_FLEXCAN1CLKDIV_DIV(div - 1U);
    SYSCON->FLEXCAN1CLKDIV = SYSCON_FLEXCAN1CLKDIV_DIV(div - 1U);                 /* Release clock divider halt */
    if (!wait_clear(&SYSCON->FLEXCAN1CLKDIV, SYSCON_FLEXCAN1CLKDIV_UNSTAB_MASK)) {
        return CAN1_FD_TIMEOUT;
    }

    /* Enable PORT4 and FlexCAN1 clocks, then reset FlexCAN1. */
    SYSCON->AHBCLKCTRLSET[0] = SYSCON_AHBCLKCTRL0_PORT4_MASK;
    SYSCON->AHBCLKCTRLSET[2] = SYSCON_AHBCLKCTRL2_FLEXCAN1_MASK;
    SYSCON->PRESETCTRLCLR[0] = SYSCON_PRESETCTRL0_PORT4_RST_MASK;
    SYSCON->PRESETCTRLSET[2] = SYSCON_PRESETCTRL2_FLEXCAN1_RST_MASK;
    SYSCON->PRESETCTRLCLR[2] = SYSCON_PRESETCTRL2_FLEXCAN1_RST_MASK;
    if (!wait_clear(&SYSCON->PRESETCTRL2, SYSCON_PRESETCTRL2_FLEXCAN1_RST_MASK)) {
        return CAN1_FD_TIMEOUT;
    }
    return CAN1_FD_OK;
}

static void can1_pins_init(void)
{
    /* P4_15: CAN1_RXD, ALT11 with input buffer enabled */
    PORT4->PCR[15] = PORT_PCR_MUX(11U) | PORT_PCR_IBE(1U);
    /* P4_16: CAN1_TXD, ALT11 */
    PORT4->PCR[16] = PORT_PCR_MUX(11U);
}

/* FlexCAN1 controller */

static bool can1_enter_freeze(void)
{
    CAN1->MCR |= CAN_MCR_FRZ_MASK | CAN_MCR_HALT_MASK;
    return wait_set(&CAN1->MCR, CAN_MCR_FRZACK_MASK);
}

static bool can1_exit_freeze(void)
{
    CAN1->MCR &= ~(CAN_MCR_FRZ_MASK | CAN_MCR_HALT_MASK);
    if (!wait_clear(&CAN1->MCR, CAN_MCR_FRZACK_MASK)) {
        return false;
    }
    return wait_clear(&CAN1->MCR, CAN_MCR_NOTRDY_MASK);
}

/*
 * Clear all FlexCAN RAM while the module is in Freeze Mode:
 * message buffers, individual RX masks, global masks, and ERFF entries.
 *
 * MCXN236 FlexCAN has no memory-error-control block
 * (FSL_FEATURE_FLEXCAN_HAS_MEMORY_ERROR_CONTROL == 0). CTRL2[WRMFRZ]
 * is therefore not implemented; bit 28 is reserved. These RAM locations
 * are writable in Freeze Mode.
 */
static void can1_ram_init(void)
{
    for (size_t i = 0U; i < CAN_MB_SIZE_MB_GROUP_MB_COUNT; i++) {
        CAN1->MB[i].CS    = 0U;
        CAN1->MB[i].ID    = 0U;
        CAN1->MB[i].WORD0 = 0U;
        CAN1->MB[i].WORD1 = 0U;
    }
    for (size_t i = 0U; i < CAN_RXIMR_COUNT; i++) {
        CAN1->RXIMR[i] = 0U;
    }
    for (size_t i = 0U; i < CAN_ERFFEL_COUNT; i++) {
        CAN1->ERFFEL[i] = 0U;
    }
    CAN1->RXMGMASK = 0U;
    CAN1->RX14MASK = 0U;
    CAN1->RX15MASK = 0U;
    CAN1->RXFGMASK = 0U;
}

can1_fd_status_t can1_fd_init(uint32_t rx_id)
{
    if (rx_id > CAN_STD_ID_MAX) {
        return CAN1_FD_BAD_LEN;
    }

    can1_fd_status_t st = can1_clock_init();
    if (st != CAN1_FD_OK) {
        return st;
    }
    can1_pins_init();

    /* Enable the module, perform a soft reset, and enter Freeze Mode. */
    CAN1->MCR &= ~CAN_MCR_MDIS_MASK;
    if (!wait_clear(&CAN1->MCR, CAN_MCR_LPMACK_MASK)) {
        return CAN1_FD_TIMEOUT;
    }
    CAN1->MCR |= CAN_MCR_SOFTRST_MASK;
    if (!wait_clear(&CAN1->MCR, CAN_MCR_SOFTRST_MASK)) {
        return CAN1_FD_TIMEOUT;
    }
    if (!can1_enter_freeze()) {
        return CAN1_FD_TIMEOUT;
    }

    /* Clear message buffers and filter RAM before configuration. */
    can1_ram_init();

    /* Configure CAN-FD, individual RX masks, TX abort, and MBs 0..1. */
    uint32_t mcr = CAN1->MCR;
    mcr &= ~(CAN_MCR_MAXMB_MASK | CAN_MCR_RFEN_MASK | CAN_MCR_DMA_MASK | CAN_MCR_PNET_EN_MASK |
             CAN_MCR_LPRIOEN_MASK | CAN_MCR_IDAM_MASK);
    mcr |= CAN_MCR_FRZ_MASK | CAN_MCR_HALT_MASK |
           CAN_MCR_FDEN_MASK |                 /* Enable CAN-FD mode */
           CAN_MCR_IRMQ_MASK |                 /* Use individual RXIMR masks */
           CAN_MCR_SRXDIS_MASK |               /* Disable self-reception */
           CAN_MCR_AEN_MASK |                  /* Enable automatic TX abort */
           CAN_MCR_MAXMB(CAN1_FD_RX_MB);       /* Highest message buffer index */
    CAN1->MCR = mcr;

    /* CBT provides bit timing; disable legacy CTRL1 options. */
    CAN1->CTRL1 = 0U;

    /* Enable ISO CAN-FD and IDE/RTR comparison for RX matching. */
    CAN1->CTRL2 = CAN_CTRL2_ISOCANFDEN_MASK | CAN_CTRL2_EACEN_MASK | CAN_CTRL2_RRS_MASK |
                  CAN_CTRL2_TASD(0x16U);

    /* Nominal phase bit timing: 500 kbit/s. */
    CAN1->CBT = CAN_CBT_BTF_MASK |
                CAN_CBT_EPRESDIV(NOM_PRESC - 1U) |
                CAN_CBT_ERJW(NOM_RJW - 1U) |
                CAN_CBT_EPROPSEG(NOM_PROPSEG - 1U) |
                CAN_CBT_EPSEG1(NOM_PSEG1 - 1U) |
                CAN_CBT_EPSEG2(NOM_PSEG2 - 1U);

    /* Data phase bit timing: 2 Mbit/s. */
    CAN1->FDCBT = CAN_FDCBT_FPRESDIV(DAT_PRESC - 1U) |
                  CAN_FDCBT_FRJW(DAT_RJW - 1U) |
                  CAN_FDCBT_FPROPSEG(DAT_PROPSEG) |      /* FPROPSEG uses the direct value */
                  CAN_FDCBT_FPSEG1(DAT_PSEG1 - 1U) |
                  CAN_FDCBT_FPSEG2(DAT_PSEG2 - 1U);

    /* Enable BRS, configure 64-byte message buffers, and enable TDC. */
    CAN1->FDCTRL = CAN_FDCTRL_FDRATE_MASK |
                   CAN_FDCTRL_MBDSR0(FDCTRL_MBDSR_64B) |
                   CAN_FDCTRL_TDCEN_MASK |
                   CAN_FDCTRL_TDCOFF(DAT_TDCOFF);

    /* MB0: TX buffer, initially inactive. */
    TX_MB->ID = 0U;
    TX_MB->CS = CAN_CS_CODE(MB_CODE_TX_INACTIVE);

    /* MB1: RX buffer, exact standard-ID match including IDE and RTR. */
    CAN1->RXIMR[CAN1_FD_RX_MB] = RXIMR_RTR_MASK | RXIMR_IDE_MASK | CAN_ID_STD_MASK;
    RX_MB->ID = CAN_ID_STD(rx_id);
    RX_MB->CS = CAN_CS_CODE(MB_CODE_RX_EMPTY);       /* Hardware sets IDE/EDL/BRS on reception */

    /* Polling mode: disable MB interrupts and clear pending status flags. */
    CAN1->IMASK1 = 0U;
    CAN1->IFLAG1 = 0xFFFFFFFFUL;
    CAN1->ESR1   = CAN1->ESR1;                     /* Clear latched W1C error flags */

    if (!can1_exit_freeze()) {
        return CAN1_FD_TIMEOUT;
    }
    return CAN1_FD_OK;
}

/* Transmit - MB0 */
can1_fd_status_t can1_fd_send(const can1_fd_frame_t *frame)
{
    const uint32_t flag = 1UL << CAN1_FD_TX_MB;

    int32_t dlc = can1_fd_len_to_dlc(frame->len);
    if (dlc < 0 || frame->id > CAN_STD_ID_MAX) {
        return CAN1_FD_BAD_LEN;
    }
    
    uint32_t code = (TX_MB->CS & CAN_CS_CODE_MASK) >> CAN_CS_CODE_SHIFT;
    if (code == MB_CODE_TX_DATA) {
        return CAN1_FD_BUSY;                         /* previous frame still pending */
    }
    CAN1->IFLAG1 = flag;                             /* clear stale completion flag */

    uint32_t words = ((uint32_t)can1_fd_dlc_to_len((uint32_t)dlc) + 3U) / 4U;
    for (uint32_t w = 0U; w < words; w++) {
        uint32_t v = 0U;
        for (uint32_t b = 0U; b < 4U; b++) {
            uint32_t idx = (w * 4U) + b;
            uint8_t byte = (idx < frame->len) ? frame->data[idx] : 0U;
            v |= (uint32_t)byte << (24U - (8U * b));
        }
        TX_MB->WORD[w] = v;
    }

    TX_MB->ID = CAN_ID_STD(frame->id);

    uint32_t cs = CAN_CS_CODE(MB_CODE_TX_DATA) | CAN_CS_DLC((uint32_t)dlc);
    if (frame->edl) {
        cs |= CAN_CS_EDL_MASK;
        if (frame->brs) {
            cs |= CAN_CS_BRS_MASK;
        }
    }
    TX_MB->CS = cs;                                  /* activates the MB */
    return CAN1_FD_OK;
}

can1_fd_status_t can1_fd_abort_tx(void)
{
    const uint32_t flag = 1UL << CAN1_FD_TX_MB;

    uint32_t code = (TX_MB->CS & CAN_CS_CODE_MASK) >> CAN_CS_CODE_SHIFT;
    if (code != MB_CODE_TX_DATA) {
        return CAN1_FD_OK;                           /* nothing pending */
    }
    TX_MB->CS = (TX_MB->CS & ~CAN_CS_CODE_MASK) | CAN_CS_CODE(MB_CODE_TX_ABORT);
    if (!wait_set(&CAN1->IFLAG1, flag)) {
        return CAN1_FD_TIMEOUT;
    }
    CAN1->IFLAG1 = flag;
    TX_MB->CS = CAN_CS_CODE(MB_CODE_TX_INACTIVE);
    return CAN1_FD_OK;
}

/* Receive (MB1)  */
can1_fd_status_t can1_fd_receive(can1_fd_frame_t *frame)
{
    const uint32_t flag = 1UL << CAN1_FD_RX_MB;

    if ((CAN1->IFLAG1 & flag) == 0U) {
        return CAN1_FD_EMPTY;
    }

    uint32_t cs   = RX_MB->CS;                        /* reading CS locks the MB */
    uint32_t code = (cs & CAN_CS_CODE_MASK) >> CAN_CS_CODE_SHIFT;
    uint32_t id   = RX_MB->ID;

    frame->id        = (id & CAN_ID_STD_MASK) >> CAN_ID_STD_SHIFT;
    frame->len       = can1_fd_dlc_to_len((cs & CAN_CS_DLC_MASK) >> CAN_CS_DLC_SHIFT);
    frame->edl       = (cs & CAN_CS_EDL_MASK) != 0U;
    frame->brs       = (cs & CAN_CS_BRS_MASK) != 0U;
    frame->esi       = (cs & CAN_CS_ESI_MASK) != 0U;
    frame->timestamp = (uint16_t)((cs & CAN_CS_TIME_STAMP_MASK) >> CAN_CS_TIME_STAMP_SHIFT);

    uint32_t words = ((uint32_t)frame->len + 3U) / 4U;
    for (uint32_t w = 0U; w < words; w++) {
        uint32_t v = RX_MB->WORD[w];
        for (uint32_t b = 0U; b < 4U; b++) {
            uint32_t idx = (w * 4U) + b;
            if (idx < frame->len) {
                frame->data[idx] = (uint8_t)(v >> (24U - (8U * b)));
            }
        }
    }

    (void)CAN1->TIMER;                                /* global unlock of the MB */
    CAN1->IFLAG1 = flag;                              /* w1c; MB returns to EMPTY */

    return (code == MB_CODE_RX_OVERRUN) ? CAN1_FD_OVERRUN : CAN1_FD_OK;
}
uint32_t can1_fd_esr1(void)
{
    return CAN1->ESR1;
}

uint32_t can1_fd_ecr(void)
{
    return CAN1->ECR;
}
