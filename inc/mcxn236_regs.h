/*
 * mcxn236_regs.h - hand-written, minimal register map for this project.
 *
 * Only the registers and bitfields this project touches are defined here.
 * Every offset, base address, mask and shift was taken from the MCXN23x
 * Reference Manual / NXP PERI_*.h. `make regcheck` checks each value against the
 * NXP SDK headers, so a typo here fails the build check, not the hardware.
 *
 * Names deliberately match NXP's (CAN_Type, CAN_MCR_FRZ_MASK, ...) so code reads
 * the same as the RM and the cross-check can use one list of names for both.
 *
 * Base addresses are the NON-SECURE aliases (0x4xxx_xxxx). The core runs Secure
 * out of reset, but these peripherals are reachable through both aliases while
 * TrustZone stays unconfigured (default after reset).
 */
#ifndef MCXN236_REGS_H
#define MCXN236_REGS_H

#include <stddef.h>
#include <stdint.h>

#define __I   volatile const   /* read-only  */
#define __O   volatile         /* write-only */
#define __IO  volatile         /* read/write */

/* Field helper: place value v into field NAME using NAME_SHIFT / NAME_MASK. */
#define REG_FIELD(name, v)  ((((uint32_t)(v)) << name##_SHIFT) & name##_MASK)

/* ======================================================================== */
/* Core (Cortex-M33, ARMv8-M) - System Control Space                        */
/* ======================================================================== */

#define SCB_VTOR_ADDR   0xE000ED08UL                    /* Vector Table Offset           */
#define SCB_CPACR_ADDR  0xE000ED88UL                    /* Coprocessor Access Control    */
#define SCB_VTOR      (*(__IO uint32_t *)SCB_VTOR_ADDR)
#define SCB_CPACR     (*(__IO uint32_t *)SCB_CPACR_ADDR)
#define SCB_CPACR_CP10_CP11_FULL   ((3UL << 20) | (3UL << 22))

#define __WFI()  __asm volatile ("wfi")
#define __DSB()  __asm volatile ("dsb 0xF" ::: "memory")
#define __ISB()  __asm volatile ("isb 0xF" ::: "memory")

/* ======================================================================== */
/* SYSCON0 - clock gates, resets, clock muxes/dividers                      */
/* ======================================================================== */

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

/* AHBCLKCTRL0 / PRESETCTRL0 (index 0) */
#define SYSCON_AHBCLKCTRL0_PORT4_MASK        (1UL << 17)
#define SYSCON_AHBCLKCTRL0_GPIO4_MASK        (1UL << 23)
#define SYSCON_PRESETCTRL0_PORT4_RST_MASK    (1UL << 17)
#define SYSCON_PRESETCTRL0_GPIO4_RST_MASK    (1UL << 23)

#define SYSCON_NVM_CTRL_DIS_MBECC_ERR_DATA_MASK  (1UL << 17)
#define SYSCON_LPCAC_CTRL_DIS_LPCAC_MASK         (1UL << 0)

/* ======================================================================== */
/* SPC0 / ITRC0 / GDET0..1 - only for the glitch-detector reset disable     */
/* that NXP's SystemInit() does at boot (see src/startup.c)                 */
/* ======================================================================== */

typedef struct {
         uint8_t  RESERVED_0[0x100];
    __IO uint32_t ACTIVE_CFG;               /* 0x100 Active power mode configuration */
         uint8_t  RESERVED_1[0x144 - 0x104];
    __IO uint32_t GLITCH_DETECT_SC;         /* 0x144 Glitch detect status/control    */
         uint8_t  RESERVED_2[0x300 - 0x148];
    __IO uint32_t CORELDO_CFG;              /* 0x300 LDO_CORE configuration          */
} SPC_Type;

#define SPC0_BASE  0x40045000UL
#define SPC0       ((SPC_Type *)SPC0_BASE)
#define SPC_ACTIVE_CFG_GLITCH_DETECT_DISABLE_MASK (1UL << 12)
#define SPC_GLITCH_DETECT_SC_LOCK_MASK            (1UL << 16)

typedef struct {
         uint8_t  RESERVED_0[0x8];
    __IO uint32_t OUT_SEL[7][2];            /* 0x008 trigger source IN0..IN15 selectors */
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
    __IO uint32_t GDET_ENABLE1;             /* 0x008 GDET enable */
} GDET_Type;

#define GDET0_BASE  0x40024000UL
#define GDET1_BASE  0x40025000UL
#define GDET0       ((GDET_Type *)GDET0_BASE)
#define GDET1       ((GDET_Type *)GDET1_BASE)

/* ======================================================================== */
/* PORT4 - pin mux / pad control                                            */
/* ======================================================================== */

typedef struct {
         uint8_t  RESERVED_0[0x80];
    __IO uint32_t PCR[32];                  /* 0x080 Pin Control n */
} PORT_Type;

#define PORT4_BASE  0x4011A000UL
#define PORT4       ((PORT_Type *)PORT4_BASE)

#define PORT_PCR_MUX_MASK   (0xFUL << 8)
#define PORT_PCR_MUX_SHIFT  8U
#define PORT_PCR_MUX(x)     REG_FIELD(PORT_PCR_MUX, x)

/* ======================================================================== */
/* GPIO4 - LED data/direction                                               */
/* ======================================================================== */

typedef struct {
         uint8_t  RESERVED_0[0x44];
    __O  uint32_t PSOR;                     /* 0x044 set   output (write 1) */
    __O  uint32_t PCOR;                     /* 0x048 clear output (write 1) */
    __O  uint32_t PTOR;                     /* 0x04C toggle output          */
         uint8_t  RESERVED_1[0x54 - 0x50];
    __IO uint32_t PDDR;                     /* 0x054 direction (1 = output) */
} GPIO_Type;

#define GPIO4_BASE  0x4009E000UL
#define GPIO4       ((GPIO_Type *)GPIO4_BASE)

/* Layout self-checks (offsets from the reference manual) */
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

#endif /* MCXN236_REGS_H */
