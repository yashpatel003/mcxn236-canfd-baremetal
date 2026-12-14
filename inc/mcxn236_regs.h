
/* Minimal register definitions for the MCXN236 peripherals used by this project. */
#ifndef MCXN236_REGS_H
#define MCXN236_REGS_H

#include <stddef.h>
#include <stdint.h>

#define __I   volatile const   /* read-only  */
#define __O   volatile         /* write-only */
#define __IO  volatile         /* read/write */

/* Field helper: place value v into field NAME using NAME_SHIFT / NAME_MASK. */
#define REG_FIELD(name, v)  ((((uint32_t)(v)) << name##_SHIFT) & name##_MASK)


/* Core (Cortex-M33, ARMv8-M) - System Control Space                        */


#define SCB_VTOR_ADDR   0xE000ED08UL                    /* Vector Table Offset           */
#define SCB_CPACR_ADDR  0xE000ED88UL                    /* Coprocessor Access Control    */
#define SCB_VTOR      (*(__IO uint32_t *)SCB_VTOR_ADDR)
#define SCB_CPACR     (*(__IO uint32_t *)SCB_CPACR_ADDR)
#define SCB_CPACR_CP10_CP11_FULL   ((3UL << 20) | (3UL << 22))

#define __WFI()  __asm volatile ("wfi")
#define __DSB()  __asm volatile ("dsb 0xF" ::: "memory")
#define __ISB()  __asm volatile ("isb 0xF" ::: "memory")


/* SYSCON0 - clock gates, resets, clock muxes/dividers                      */


typedef struct {
         uint8_t  RESERVED_0[0x108];
    __IO uint32_t PRESETCTRL2;              /* 0x108 Peripheral Reset Control 2           */
         uint8_t  RESERVED_1[0x120 - 0x10C];
    __O  uint32_t PRESETCTRLSET[4];         /* 0x120 write 1 = put peripheral in reset    */
         uint8_t  RESERVED_2[0x140 - 0x130];
    __O  uint32_t PRESETCTRLCLR[4];         /* 0x140 write 1 = release peripheral reset   */
         uint8_t  RESERVED_3[0x220 - 0x150];
    __O  uint32_t AHBCLKCTRLSET[4];         /* 0x220 write 1 = enable bus clock           */
         uint8_t  RESERVED_4[0x380 - 0x230];
    __IO uint32_t AHBCLKDIV;                /* 0x380 System (AHB/core) clock divider      */
         uint8_t  RESERVED_5[0x400 - 0x384];
    __IO uint32_t NVM_CTRL;                 /* 0x400 NVM control                          */
         uint8_t  RESERVED_6[0x5A8 - 0x404];
    __IO uint32_t FLEXCAN1CLKSEL;           /* 0x5A8 FlexCAN1 functional clock select     */
    __IO uint32_t FLEXCAN1CLKDIV;           /* 0x5AC FlexCAN1 functional clock divider    */
         uint8_t  RESERVED_7[0x824 - 0x5B0];
    __IO uint32_t LPCAC_CTRL;               /* 0x824 Flash cache (LPCAC) control          */
         uint8_t  RESERVED_8[0xE44 - 0x828];
    __IO uint32_t ECC_ENABLE_CTRL;          /* 0xE44 RAM ECC enable                       */
} SYSCON_Type;

#define SYSCON0_BASE  0x40000000UL
#define SYSCON        ((SYSCON_Type *)SYSCON0_BASE)

/* AHBCLKCTRL0 / PRESETCTRL0 */
#define SYSCON_AHBCLKCTRL0_PORT4_MASK        (1UL << 17)
#define SYSCON_AHBCLKCTRL0_GPIO4_MASK        (1UL << 23)
#define SYSCON_PRESETCTRL0_PORT4_RST_MASK    (1UL << 17)
#define SYSCON_PRESETCTRL0_GPIO4_RST_MASK    (1UL << 23)

#define SYSCON_NVM_CTRL_DIS_MBECC_ERR_DATA_MASK  (1UL << 17)
#define SYSCON_LPCAC_CTRL_DIS_LPCAC_MASK         (1UL << 0)


/* SPC0 / ITRC0 / GDET0..1 - Glitch detector configuration                  */


typedef struct {
         uint8_t  RESERVED_0[0x100];
    __IO uint32_t ACTIVE_CFG;               /* 0x100 Active power mode configuration */
         uint8_t  RESERVED_1[0x144 - 0x104];
    __IO uint32_t GLITCH_DETECT_SC;         /* 0x144 Glitch detector control */
         uint8_t  RESERVED_2[0x300 - 0x148];
    __IO uint32_t CORELDO_CFG;              /* 0x300 Core LDO configuration */
} SPC_Type;

#define SPC0_BASE  0x40045000UL
#define SPC0       ((SPC_Type *)SPC0_BASE)
#define SPC_ACTIVE_CFG_GLITCH_DETECT_DISABLE_MASK (1UL << 12)
#define SPC_GLITCH_DETECT_SC_LOCK_MASK            (1UL << 16)

typedef struct {
         uint8_t  RESERVED_0[0x8];
    __IO uint32_t OUT_SEL[7][2];            /* 0x008 Trigger input selectors */
} ITRC_Type;

#define ITRC0_BASE  0x40026000UL
#define ITRC0       ((ITRC_Type *)ITRC0_BASE)
#define ITRC_OUT_SEL_IN0_SELn_MASK   (0x3UL << 0)
#define ITRC_OUT_SEL_IN0_SELn_SHIFT  0U
#define ITRC_OUT_SEL_IN0_SELn(x)     REG_FIELD(ITRC_OUT_SEL_IN0_SELn, x)
#define ITRC_OUT_SEL_IN9_SELn_MASK   (0x3UL << 18)
#define ITRC_OUT_SEL_IN9_SELn_SHIFT  18U
#define ITRC_OUT_SEL_IN9_SELn(x)     REG_FIELD(ITRC_OUT_SEL_IN9_SELn, x)

typedef struct {
         uint8_t  RESERVED_0[0x8];
    __IO uint32_t GDET_ENABLE1;             /* 0x008 Glitch detector enable */
} GDET_Type;

#define GDET0_BASE  0x40024000UL
#define GDET1_BASE  0x40025000UL
#define GDET0       ((GDET_Type *)GDET0_BASE)
#define GDET1       ((GDET_Type *)GDET1_BASE)


/* PORT4 - Pin multiplexing and pad configuration                           */


typedef struct {
         uint8_t  RESERVED_0[0x80];
    __IO uint32_t PCR[32];                  /* 0x080 Pin Control */
} PORT_Type;

#define PORT4_BASE  0x4011A000UL
#define PORT4       ((PORT_Type *)PORT4_BASE)

#define PORT_PCR_MUX_MASK   (0xFUL << 8)
#define PORT_PCR_MUX_SHIFT  8U
#define PORT_PCR_MUX(x)     REG_FIELD(PORT_PCR_MUX, x)


/* GPIO4 - GPIO data and direction                                           */


typedef struct {
         uint8_t  RESERVED_0[0x44];
    __O  uint32_t PSOR;                     /* 0x044 Set output */
    __O  uint32_t PCOR;                     /* 0x048 Clear output */
    __O  uint32_t PTOR;                     /* 0x04C Toggle output */
         uint8_t  RESERVED_1[0x54 - 0x50];
    __IO uint32_t PDDR;                     /* 0x054 Port direction */
} GPIO_Type;

#define GPIO4_BASE  0x4009E000UL
#define GPIO4       ((GPIO_Type *)GPIO4_BASE)

/* Verify register offsets against the reference manual. */
_Static_assert(offsetof(SYSCON_Type, PRESETCTRL2)     == 0x108, "SYSCON layout");
_Static_assert(offsetof(SYSCON_Type, PRESETCTRLSET)   == 0x120, "SYSCON layout");
_Static_assert(offsetof(SYSCON_Type, PRESETCTRLCLR)   == 0x140, "SYSCON layout");
_Static_assert(offsetof(SYSCON_Type, AHBCLKCTRLSET)   == 0x220, "SYSCON layout");
_Static_assert(offsetof(SYSCON_Type, AHBCLKDIV)       == 0x380, "SYSCON layout");
_Static_assert(offsetof(SYSCON_Type, NVM_CTRL)        == 0x400, "SYSCON layout");
_Static_assert(offsetof(SYSCON_Type, FLEXCAN1CLKSEL)  == 0x5A8, "SYSCON layout");
_Static_assert(offsetof(SYSCON_Type, FLEXCAN1CLKDIV)  == 0x5AC, "SYSCON layout");
_Static_assert(offsetof(SYSCON_Type, LPCAC_CTRL)      == 0x824, "SYSCON layout");
_Static_assert(offsetof(SYSCON_Type, ECC_ENABLE_CTRL) == 0xE44, "SYSCON layout");
_Static_assert(offsetof(SPC_Type, ACTIVE_CFG)         == 0x100, "SPC layout");
_Static_assert(offsetof(SPC_Type, GLITCH_DETECT_SC)   == 0x144, "SPC layout");
_Static_assert(offsetof(SPC_Type, CORELDO_CFG)        == 0x300, "SPC layout");
_Static_assert(offsetof(ITRC_Type, OUT_SEL[4][1])     == 0x02C, "ITRC layout");
_Static_assert(offsetof(GDET_Type, GDET_ENABLE1)      == 0x008, "GDET layout");
_Static_assert(offsetof(PORT_Type, PCR[16])           == 0x0C0, "PORT layout");
_Static_assert(offsetof(GPIO_Type, PSOR)              == 0x044, "GPIO layout");
_Static_assert(offsetof(GPIO_Type, PDDR)              == 0x054, "GPIO layout");


/* SysTick and core clock configuration                                     */


#define SCB_SHPR3_ADDR  0xE000ED20UL                    /* SysTick priority */
#define SCB_SHPR3     (*(__IO uint32_t *)SCB_SHPR3_ADDR)
#define __NVIC_PRIO_BITS  3U                            /* Priority bits */

typedef struct {
    __IO uint32_t CTRL;    /* 0x0 Control and Status */
    __IO uint32_t LOAD;    /* 0x4 Reload Value       */
    __IO uint32_t VAL;     /* 0x8 Current Value      */
    __I  uint32_t CALIB;   /* 0xC Calibration        */
} SysTick_Type;

#define SysTick_BASE                0xE000E010UL
#define SysTick                     ((SysTick_Type *)SysTick_BASE)
#define SysTick_CTRL_ENABLE_Msk     (1UL << 0)
#define SysTick_CTRL_TICKINT_Msk    (1UL << 1)
#define SysTick_CTRL_CLKSOURCE_Msk  (1UL << 2)   /* 1 = processor clock */

#define SYSCON_AHBCLKDIV_DIV_MASK            0xFFUL
#define SYSCON_AHBCLKDIV_DIV_SHIFT           0U

/* SCG0 - System Clock Generator (FIRC / FRO_HF) */
typedef struct {
         uint8_t  RESERVED_0[0x10];
    __I  uint32_t CSR;                      /* 0x010 Clock Status (SCS = core clock source) */
         uint8_t  RESERVED_1[0x300 - 0x14];
    __IO uint32_t FIRCCSR;                  /* 0x300 FIRC Control/Status                    */
         uint8_t  RESERVED_2[0x308 - 0x304];
    __IO uint32_t FIRCCFG;                  /* 0x308 FIRC Configuration (RANGE 48/144 MHz)  */
} SCG_Type;

#define SCG0_BASE  0x40044000UL
#define SCG0       ((SCG_Type *)SCG0_BASE)

#define SCG_CSR_SCS_MASK                     (0xFUL << 24)
#define SCG_CSR_SCS_SHIFT                    24U
#define SCG_FIRCCFG_RANGE_MASK               (1UL << 0)    /* 0 = 48 MHz, 1 = 144 MHz */

_Static_assert(offsetof(SCG_Type, CSR)                == 0x010, "SCG layout");
_Static_assert(offsetof(SCG_Type, FIRCCSR)            == 0x300, "SCG layout");
_Static_assert(offsetof(SCG_Type, FIRCCFG)            == 0x308, "SCG layout");


/* FlexCAN1 clock, reset and pin configuration                               */


/* AHBCLKCTRL2 / PRESETCTRL2 */
#define SYSCON_AHBCLKCTRL2_FLEXCAN1_MASK     (1UL << 15)
#define SYSCON_PRESETCTRL2_FLEXCAN1_RST_MASK (1UL << 15)

#define SYSCON_FLEXCAN1CLKSEL_SEL_MASK       0x7UL
#define SYSCON_FLEXCAN1CLKSEL_SEL_SHIFT      0U
#define SYSCON_FLEXCAN1CLKSEL_SEL(x)         REG_FIELD(SYSCON_FLEXCAN1CLKSEL_SEL, x)

#define SYSCON_FLEXCAN1CLKDIV_DIV_MASK       0xFFUL
#define SYSCON_FLEXCAN1CLKDIV_DIV_SHIFT      0U
#define SYSCON_FLEXCAN1CLKDIV_DIV(x)         REG_FIELD(SYSCON_FLEXCAN1CLKDIV_DIV, x)
#define SYSCON_FLEXCAN1CLKDIV_HALT_MASK      (1UL << 30)
#define SYSCON_FLEXCAN1CLKDIV_UNSTAB_MASK    (1UL << 31)

#define SCG_FIRCCSR_FIRC_FCLK_PERIPH_EN_MASK (1UL << 5)    /* FRO_HF peripheral clock enable */
#define SCG_FIRCCSR_LK_MASK                  (1UL << 23)   /* Register lock */
#define SCG_FIRCCSR_FIRCVLD_MASK             (1UL << 24)   /* FIRC valid */
#define SCG_FIRCCSR_FIRCERR_MASK             (1UL << 26)   /* FIRC error flag (W1C) */

#define PORT_PCR_IBE_MASK   (1UL << 12)        /* Input buffer enable */
#define PORT_PCR_IBE_SHIFT  12U
#define PORT_PCR_IBE(x)     REG_FIELD(PORT_PCR_IBE, x)


/* FlexCAN1 - CAN and CAN-FD register definitions                            */


#define CAN_MB_SIZE_MB_GROUP_MB_COUNT                   32U  /* 8-byte MB count */
#define CAN_MB_SIZE_MB_64B_GROUP_MB_64B_COUNT            7U  /* 64-byte MB count */
#define CAN_MB_SIZE_MB_64B_GROUP_MB_64B_WORD_64B_COUNT  16U  /* Words per 64-byte MB */
#define CAN_RXIMR_COUNT                                 32U
#define CAN_ERFFEL_COUNT                                32U

typedef struct {
    __IO uint32_t MCR;                      /* 0x000 Module Configuration */
    __IO uint32_t CTRL1;                    /* 0x004 Control 1 */
    __IO uint32_t TIMER;                    /* 0x008 Free-running timer */
         uint8_t  RESERVED_0[0x10 - 0x0C];
    __IO uint32_t RXMGMASK;                 /* 0x010 RX global mask */
    __IO uint32_t RX14MASK;                 /* 0x014 RX MB14 mask */
    __IO uint32_t RX15MASK;                 /* 0x018 RX MB15 mask */
    __IO uint32_t ECR;                      /* 0x01C Error counters */
    __IO uint32_t ESR1;                     /* 0x020 Error and Status 1 */
         uint8_t  RESERVED_1[0x28 - 0x24];
    __IO uint32_t IMASK1;                   /* 0x028 MB interrupt masks */
         uint8_t  RESERVED_2[0x30 - 0x2C];
    __IO uint32_t IFLAG1;                   /* 0x030 MB interrupt flags (W1C) */
    __IO uint32_t CTRL2;                    /* 0x034 Control 2 */
         uint8_t  RESERVED_3[0x48 - 0x38];
    __IO uint32_t RXFGMASK;                 /* 0x048 Legacy RX FIFO global mask */
         uint8_t  RESERVED_4[0x50 - 0x4C];
    __IO uint32_t CBT;                      /* 0x050 Nominal bit timing */
         uint8_t  RESERVED_5[0x80 - 0x54];
    union {                                 /* 0x080 Message buffer RAM */
        struct {
            __IO uint32_t CS;
            __IO uint32_t ID;
            __IO uint32_t WORD0;
            __IO uint32_t WORD1;
        } MB[CAN_MB_SIZE_MB_GROUP_MB_COUNT];            /* 8-byte MB layout, 0x10 stride */
        struct {
            __IO uint32_t CS;
            __IO uint32_t ID;
            __IO uint32_t WORD[CAN_MB_SIZE_MB_64B_GROUP_MB_64B_WORD_64B_COUNT];
        } MB_64B[CAN_MB_SIZE_MB_64B_GROUP_MB_64B_COUNT]; /* 64-byte MB layout, 0x48 stride */
    };
         uint8_t  RESERVED_6[0x880 - 0x280];
    __IO uint32_t RXIMR[CAN_RXIMR_COUNT];   /* 0x880 Individual RX masks */
         uint8_t  RESERVED_7[0xC00 - 0x900];
    __IO uint32_t FDCTRL;                   /* 0xC00 CAN-FD control */
    __IO uint32_t FDCBT;                    /* 0xC04 Data-phase bit timing */
         uint8_t  RESERVED_8[0x3000 - 0xC08];
    __IO uint32_t ERFFEL[CAN_ERFFEL_COUNT]; /* 0x3000 Enhanced RX FIFO filters */
} CAN_Type;

#define CAN1_BASE  0x400D8000UL
#define CAN1       ((CAN_Type *)CAN1_BASE)

/* MCR - Module Configuration Register */
#define CAN_MCR_MAXMB_MASK       (0x7FUL << 0)
#define CAN_MCR_MAXMB_SHIFT      0U
#define CAN_MCR_MAXMB(x)         REG_FIELD(CAN_MCR_MAXMB, x)
#define CAN_MCR_IDAM_MASK        (0x3UL << 8)
#define CAN_MCR_FDEN_MASK        (1UL << 11)
#define CAN_MCR_AEN_MASK         (1UL << 12)
#define CAN_MCR_LPRIOEN_MASK     (1UL << 13)
#define CAN_MCR_PNET_EN_MASK     (1UL << 14)
#define CAN_MCR_DMA_MASK         (1UL << 15)
#define CAN_MCR_IRMQ_MASK        (1UL << 16)
#define CAN_MCR_SRXDIS_MASK      (1UL << 17)
#define CAN_MCR_LPMACK_MASK      (1UL << 20)
#define CAN_MCR_FRZACK_MASK      (1UL << 24)
#define CAN_MCR_SOFTRST_MASK     (1UL << 25)
#define CAN_MCR_NOTRDY_MASK      (1UL << 27)
#define CAN_MCR_HALT_MASK        (1UL << 28)
#define CAN_MCR_RFEN_MASK        (1UL << 29)
#define CAN_MCR_FRZ_MASK         (1UL << 30)
#define CAN_MCR_MDIS_MASK        (1UL << 31)

/* CTRL2 - Control Register 2 */
#define CAN_CTRL2_ISOCANFDEN_MASK  (1UL << 12)
#define CAN_CTRL2_EACEN_MASK       (1UL << 16)
#define CAN_CTRL2_RRS_MASK         (1UL << 17)
#define CAN_CTRL2_TASD_MASK        (0x1FUL << 19)
#define CAN_CTRL2_TASD_SHIFT       19U
#define CAN_CTRL2_TASD(x)          REG_FIELD(CAN_CTRL2_TASD, x)

/* CBT - Nominal bit timing */
#define CAN_CBT_EPSEG2_MASK      (0x1FUL << 0)
#define CAN_CBT_EPSEG2_SHIFT     0U
#define CAN_CBT_EPSEG2(x)        REG_FIELD(CAN_CBT_EPSEG2, x)
#define CAN_CBT_EPSEG1_MASK      (0x1FUL << 5)
#define CAN_CBT_EPSEG1_SHIFT     5U
#define CAN_CBT_EPSEG1(x)        REG_FIELD(CAN_CBT_EPSEG1, x)
#define CAN_CBT_EPROPSEG_MASK    (0x3FUL << 10)
#define CAN_CBT_EPROPSEG_SHIFT   10U
#define CAN_CBT_EPROPSEG(x)      REG_FIELD(CAN_CBT_EPROPSEG, x)
#define CAN_CBT_ERJW_MASK        (0x1FUL << 16)
#define CAN_CBT_ERJW_SHIFT       16U
#define CAN_CBT_ERJW(x)          REG_FIELD(CAN_CBT_ERJW, x)
#define CAN_CBT_EPRESDIV_MASK    (0x3FFUL << 21)
#define CAN_CBT_EPRESDIV_SHIFT   21U
#define CAN_CBT_EPRESDIV(x)      REG_FIELD(CAN_CBT_EPRESDIV, x)
#define CAN_CBT_BTF_MASK         (1UL << 31)

/* FDCTRL - CAN-FD control */
#define CAN_FDCTRL_TDCOFF_MASK   (0x1FUL << 8)
#define CAN_FDCTRL_TDCOFF_SHIFT  8U
#define CAN_FDCTRL_TDCOFF(x)     REG_FIELD(CAN_FDCTRL_TDCOFF, x)
#define CAN_FDCTRL_TDCEN_MASK    (1UL << 15)
#define CAN_FDCTRL_MBDSR0_MASK   (0x3UL << 16)
#define CAN_FDCTRL_MBDSR0_SHIFT  16U
#define CAN_FDCTRL_MBDSR0(x)     REG_FIELD(CAN_FDCTRL_MBDSR0, x)
#define CAN_FDCTRL_FDRATE_MASK   (1UL << 31)

/* FDCBT - Data-phase bit timing */
#define CAN_FDCBT_FPSEG2_MASK    (0x7UL << 0)
#define CAN_FDCBT_FPSEG2_SHIFT   0U
#define CAN_FDCBT_FPSEG2(x)      REG_FIELD(CAN_FDCBT_FPSEG2, x)
#define CAN_FDCBT_FPSEG1_MASK    (0x7UL << 5)
#define CAN_FDCBT_FPSEG1_SHIFT   5U
#define CAN_FDCBT_FPSEG1(x)      REG_FIELD(CAN_FDCBT_FPSEG1, x)
#define CAN_FDCBT_FPROPSEG_MASK  (0x1FUL << 10)
#define CAN_FDCBT_FPROPSEG_SHIFT 10U
#define CAN_FDCBT_FPROPSEG(x)    REG_FIELD(CAN_FDCBT_FPROPSEG, x)
#define CAN_FDCBT_FRJW_MASK      (0x7UL << 16)
#define CAN_FDCBT_FRJW_SHIFT     16U
#define CAN_FDCBT_FRJW(x)        REG_FIELD(CAN_FDCBT_FRJW, x)
#define CAN_FDCBT_FPRESDIV_MASK  (0x3FFUL << 20)
#define CAN_FDCBT_FPRESDIV_SHIFT 20U
#define CAN_FDCBT_FPRESDIV(x)    REG_FIELD(CAN_FDCBT_FPRESDIV, x)

/* Message buffer control/status word */
#define CAN_CS_TIME_STAMP_MASK   (0xFFFFUL << 0)
#define CAN_CS_TIME_STAMP_SHIFT  0U
#define CAN_CS_DLC_MASK          (0xFUL << 16)
#define CAN_CS_DLC_SHIFT         16U
#define CAN_CS_DLC(x)            REG_FIELD(CAN_CS_DLC, x)
#define CAN_CS_CODE_MASK         (0xFUL << 24)
#define CAN_CS_CODE_SHIFT        24U
#define CAN_CS_CODE(x)           REG_FIELD(CAN_CS_CODE, x)
#define CAN_CS_ESI_MASK          (1UL << 29)
#define CAN_CS_BRS_MASK          (1UL << 30)
#define CAN_CS_EDL_MASK          (1UL << 31)

/* Message buffer ID word (standard ID in bits 28:18). */
#define CAN_ID_STD_MASK          (0x7FFUL << 18)
#define CAN_ID_STD_SHIFT         18U
#define CAN_ID_STD(x)            REG_FIELD(CAN_ID_STD, x)

/* Verify FlexCAN register offsets. */
_Static_assert(offsetof(CAN_Type, IFLAG1)             == 0x030, "CAN layout");
_Static_assert(offsetof(CAN_Type, CBT)                == 0x050, "CAN layout");
_Static_assert(offsetof(CAN_Type, MB[1].CS)           == 0x090, "CAN layout");
_Static_assert(offsetof(CAN_Type, MB_64B[1].CS)       == 0x0C8, "CAN layout");
_Static_assert(offsetof(CAN_Type, RXIMR)              == 0x880, "CAN layout");
_Static_assert(offsetof(CAN_Type, FDCTRL)             == 0xC00, "CAN layout");
_Static_assert(offsetof(CAN_Type, FDCBT)              == 0xC04, "CAN layout");
_Static_assert(offsetof(CAN_Type, ERFFEL)             == 0x3000, "CAN layout");

#endif
